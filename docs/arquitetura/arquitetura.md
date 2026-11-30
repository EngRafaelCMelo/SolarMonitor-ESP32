# Arquitetura do SolarMonitor

## Diagrama de blocos

```mermaid
flowchart LR
 PV[Painel FV] --> CC[Controlador externo]
 CC --> BAT[Bateria]
 BAT --> LOAD[Carga CC]
 PV -->|INA219 0x40| MCU[ESP32 · ESP-IDF 6.1]
 BAT -->|INA219 0x41| MCU
 MCU --> ACQ[Acquisition · 100 ms]
 SIM[Simulador determinístico] --> ACQ
 ACQ -->|queue 8 × amostra| PROC[Processamento · energia/filtro]
 PROC --> STORE[LittleFS · CSV]
 PROC --> API[HTTP REST · dashboard]
 MCU --> NVS[NVS · modo/configuração]
 MCU --> WIFI[Wi-Fi AP/STA]
 WIFI --> MQTT[MQTT]
```

O controlador solar é equipamento externo e apropriado à química/corrente da bateria. O ESP32 apenas mede e informa; não comanda o carregamento.

## Tarefas e sincronização

| Tarefa | Prioridade | Período / bloqueio | Entrada → saída | Sincronização |
|---|---:|---|---|---|
| `solar_sample` | 5 | 100 ms, `vTaskDelayUntil` | sensores/simulador → amostra | fila limitada de 8 itens |
| `solar_process` | 4 | bloqueia na fila | amostra → última leitura e energia | mutex do estado; escrita CSV a cada 5 s |
| HTTP server | 2 (serviço IDF) | por requisição | GET/PUT → JSON/HTML | mutex apenas ao copiar estado |
| event loop Wi-Fi/MQTT | sistema | orientado a eventos | eventos de rede → reconnect/status | event loop ESP-IDF |

A fila cheia descarta a amostra nova e registra mensagem no log serial. Escritas LittleFS são feitas pela tarefa de processamento, nunca no ciclo elétrico. Métricas de jitter, stack das tarefas e tempos de aquisição ainda não são apresentadas na versão atual.

## Processamento

`solar_core` é C independente de periféricos. Calibração: `y = ganho × raw + offset`. A média móvel aceita apenas amostra válida e preenche progressivamente até o tamanho da janela. Integração de geração usa regra trapezoidal com delta de `esp_timer_get_time()` em microssegundos; energia é mantida em Wh. Potência de bateria positiva representa carga e negativa representa descarga, condicionada à polaridade de montagem e calibração. LittleFS separa CSV em `/littlefs/data/real/` e `/littlefs/data/simulation/`; a API exporta o histórico do modo ativo.

Uma amostra inválida limpa a âncora temporal da integração e, portanto, o intervalo inválido não é contabilizado. Tempo absoluto não é fornecido pelo firmware atual; o dashboard mostra uptime/tempo monotônico.

## Máquina de modos

```mermaid
stateDiagram-v2
 [*] --> SIMULATION: configuração inicial
 [*] --> REAL: modo persistido em NVS
 SIMULATION --> SIMULATION: parâmetros/cenários
 SIMULATION --> REAL: escolha explícita
 REAL --> REAL: sensores presentes
 REAL --> REAL: falha → amostra inválida
 REAL --> SIMULATION: escolha explícita
```

## Sequência de aquisição e registro

```mermaid
sequenceDiagram
 participant T as solar_sample (100 ms)
 participant D as Drivers INA219
 participant Q as Queue (8 amostras)
 participant P as solar_process
 participant E as Integrador
 participant L as LittleFS
 T->>D: ler painel e bateria no mesmo ciclo
 D-->>T: valores ou erro
 T->>Q: amostra com fonte, validade e tempo monotônico
 Q-->>P: recebe sem bloquear tarefa de amostragem
 P->>E: integrar se a amostra e o intervalo forem válidos
 P->>P: publicar última amostra sob mutex
 opt checkpoint de 5 s
   P->>L: anexar CSV no diretório da fonte ativa
 end
```

## Fluxo do processamento

```mermaid
flowchart TD
 A[Receber amostra] --> B{Válida?}
 B -- não --> C[Limpar âncora temporal]
 C --> D[Publicar diagnóstico como inválido]
 B -- sim --> E[Calcular V × I]
 E --> F{Existe amostra válida anterior?}
 F -- não --> G[Guardar potência e tempo monotônico]
 F -- sim --> H[Integrar trapézios com delta t real]
 H --> I[Separar energia gerada/carga/descarga]
 G --> J[Atualizar estado protegido por mutex]
 I --> J
 J --> K{Checkpoint a cada 5 s?}
 K -- sim --> L[CSV no LittleFS correspondente à origem]
 K -- não --> A
 L --> A
```

O modo selecionado é persistido em NVS. A troca não preenche lacunas de modo REAL com dados simulados. A simulação local e a embarcada mantêm simuladores separados para limitar dependências; ambas implementam o contrato de telemetria.

## Limitações arquiteturais presentes

Drivers DS18B20 e DS3231 compilam, mas aguardam validação física; NTP, alarmes completos, medição de consumo dedicado e execução independente de conectividade ainda estão em trabalho. A estimativa didática de bateria não é um algoritmo validado de SoC. Ver [PROGRESS.md](../../PROGRESS.md).
