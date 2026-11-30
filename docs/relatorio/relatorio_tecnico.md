# Analisador de Desempenho e Eficiência para Sistemas Fotovoltaicos Isolados

**SolarMonitor ESP32**  
Antônio Duarte · Rafael Cabral  
Universidade Federal do Rio Grande do Norte — Departamento de Engenharia Elétrica  
ELE0629 — Tópicos Especiais em Sistemas Embarcados · Semestre 2026.2

> Relatório de desenvolvimento de software, versão 0.1.0. A validação física está pendente e nenhum resultado experimental é apresentado como realizado. Os requisitos oficiais do PDF da disciplina não puderam ser cotejados, pois o arquivo não estava no workspace.

## Resumo

Este trabalho apresenta a concepção de um supervisório local para análise de sistemas fotovoltaicos isolados de pequena escala, com ESP32 e ESP-IDF. O firmware organiza aquisição periódica, processamento, persistência e comunicação em módulos independentes. Dois sensores INA219 estão previstos para as medições elétrica do painel e do barramento de armazenamento. Um modo SIMULATION produz dados sintéticos rotulados e permite experimentar cenários sem hardware. A energia é calculada por integração trapezoidal com intervalo monotônico; a interface HTML/CSS/JavaScript roda no próprio microcontrolador. Também é fornecido simulador de desenvolvimento em Python que serve a mesma interface e os endpoints centrais. A versão atual compilou no ESP-IDF 6.1 para ESP32 clássico e produziu imagem menor que a menor partição de aplicação configurada. Testes locais do simulador passaram; ensaios com placa, sensores, RTC, temperatura e energia real permanecem pendentes.

**Palavras-chave:** sistemas fotovoltaicos isolados; ESP32; FreeRTOS; INA219; supervisório; Internet das Coisas.

## 1 Introdução e contextualização

Sistemas fotovoltaicos isolados convertem energia solar em energia elétrica para cargas sem dependência direta da rede pública. A operação pode envolver módulo FV, controlador de carga, bateria e cargas em corrente contínua. Monitorar tensão, corrente, potência e temperaturas ajuda a observar fluxos e indisponibilidades, desde que os instrumentos sejam conectados dentro dos limites elétricos do fabricante. O trabalho propõe um supervisório embarcado que continua acessível em rede local sem internet.

## 2 Justificativa e objetivos

Pequenos painéis reaproveitados têm características desconhecidas, então a instrumentação deve ser configurável e a montagem precedida de identificação elétrica. O objetivo geral é desenvolver um protótipo modular de monitoramento. Objetivos específicos: adquirir grandezas FV/bateria, calcular potência/energia, mostrar estado localmente, registrar histórico, comunicar eventos/telemetria futuramente e testar o software sem sensores.

## 3 Requisitos e metodologia

Os requisitos de desenvolvimento deste documento derivam do pedido de trabalho fornecido. O PDF da disciplina não foi localizado. A matriz [provisória](../requisitos/matriz.md) identifica a origem e o estado de cada requisito. O projeto foi organizado em CMake/ESP-IDF; um modelo de computador em Python reproduz a API principal e permite testar cenários. Os testes de software não equivalem a ensaios de hardware.

## 4 Fundamentação teórica

### 4.1 Potência e energia

Para tensão contínua `V` e corrente `I`, a potência instantânea é `P = V·I`. Energia ao longo de amostras irregulares é aproximada pela regra trapezoidal:

`E[k] = E[k−1] + (P[k] + P[k−1]) / 2 · Δt / 3600` Wh, com Δt em segundos.

O projeto usa relógio monotônico para Δt; intervalos com leitura inválida são descartados. Acumuladores de geração, carga e descarga permanecem separados. O sinal da corrente da bateria depende da polaridade definida na montagem e precisa ser conferido com instrumento de referência.

### 4.2 Eficiência

A eficiência de conversão do painel requer potência irradiada incidente: `ηFV = Pelétrica / (G·A)`, onde G é irradiância no plano e A área ativa. Sem sensor de irradiância e geometria conhecida, o sistema não afirma eficiência fotovoltaica. Potência medida dividida pela potência nominal é apenas aproveitamento relativo da potência nominal em condição desconhecida. Eficiência completa do sistema exige medições das fronteiras de energia, armazenamento e consumo.

### 4.3 INA219 e temperaturas

INA219 é monitor de corrente bidirecional, potência e tensão de barramento por I²C; a TI especifica barramento de modo comum até 26 V. A capacidade de corrente prática é limitada pelo resistor shunt, módulo, conexões e dissipação, portanto deve ser verificada para cada placa. O DS18B20 possui barramento 1-Wire e identificação única; sua conversão pode levar até centenas de milissegundos conforme resolução. A tarefa de temperatura dispara a conversão e lê o resultado posteriormente, fora do ciclo crítico. DS3231 é RTC I²C com bateria de backup. Drivers foram integrados e compilam, porém ainda não foram ensaiados em hardware.

## 5 Arquitetura de hardware

O caminho de potência previsto é painel → INA219 painel → controlador solar externo → bateria → INA219 bateria → carga. O ESP32 se conecta apenas aos lados de medição/shunt corretamente dimensionados. I²C padrão: SDA GPIO 21, SCL GPIO 22; endereços 0x40, 0x41 e RTC 0x68. DS18B20 está previsto no GPIO 4, pull-up 4,7 kΩ. Detalhes, limites e avisos estão no [manual de montagem](../hardware/montagem.md). O microcontrolador não implementa controle de carga.

## 6 Arquitetura de software e escalonamento

O firmware usa componentes C separados: `solar_core`, `ina219`, `acquisition`, `storage`, `connectivity` e `web_server`. `solar_sample` usa período de 100 ms por `vTaskDelayUntil` (prioridade 5), envia amostras em fila limitada; `solar_process` (prioridade 4) integra energia e persiste periodicamente. HTTP e eventos de rede pertencem a tarefas/serviços do ESP-IDF. Um mutex protege a cópia da última amostra e acumuladores. A versão atual ainda não expõe métricas de jitter, stack e prazo.

## 7 Aquisição, simulação, filtragem e calibração

Em modo real, dois INA219 são consultados no mesmo ciclo de 100 ms, com chamadas sequenciais; sua defasagem não foi medida. Uma leitura falha marca o ciclo inválido, sem substituir por simulação. A implementação do simulador gera irradiância cíclica simplificada, sombreamento, potência de carga e balanço de estado da bateria limitado a 0–100%; falha simulada também marca amostra inválida. Semente e controle de cenários estão disponíveis no dashboard do computador. O núcleo C oferece média móvel e transformação linear, embora a configuração embarcada pelo dashboard ainda não esteja ligada a NVS.

## 8 Persistência, tempo e comunicação

LittleFS em partição separada armazena CSV com sequência, tempo monotônico e origem em subpastas distintas para dados reais e simulados. A imagem inicial de LittleFS é incluída no alvo `flash`; em falha de mount, firmware não formata por conta própria. A política de rotação, retenção e checkpoints de energia está pendente. NVS armazena o modo. O driver DS3231 pode fornecer timestamp UTC quando a hora do RTC é válida; NTP não foi implementado. AP Wi-Fi local e cliente MQTT com Last Will estão em integração; provisioning, TLS, configuração de broker e publicação periódica ainda não estão concluídos.

## 9 API e interface web

O servidor HTTP embarcado fornece HTML, JS e CSS empacotados no firmware. O dashboard tem áreas de visão geral, gráficos, histórico CSV, calibração visual, simulação e sistema. O simulador local reaproveita os mesmos arquivos estáticos e endpoints de status, telemetria, modo, simulação, calibração e exportação. A API embarcada ainda não implementa autenticação, autorização e rotas administrativas completas. Portanto, a versão é protótipo e não deve ser exposta a uma rede não confiável.

## 10 OTA e segurança

O mapa tem partição otadata e dois slots OTA, e o rollback de aplicação está habilitado na configuração. O endpoint de upload autenticado, validação da imagem e confirmação da inicialização ainda não está implementado; assim, não se considera OTA entregue. Há senha provisória fixa do AP e isso precisa ser substituído por provisionamento seguro. Credenciais MQTT reais não entram no Git. Os limites elétricos e controle da bateria ficam sob proteção física/controlador externo.

## 11 Validação de software

Ambiente: Windows, ESP-IDF 6.1, Python 3.12. `idf.py build` concluiu para ESP32 e gerou `build/solar_monitor_esp32.bin` com tamanho 0x108130 bytes; partição mínima de app é 0x120000, deixando 0x17ED0 bytes (aproximadamente 8%). O build usa cJSON, MQTT, LittleFS, DS18B20 e OneWire. Testes `python -m pytest -q`: 6 passaram, cobrindo resposta API, dados inválidos, origem, separação/CSV e disponibilidade sem CDN. O app com quatro testes Unity C também compilou, mas não foi executado em placa. O relatório detalhado está em [execução de testes](../testes/relatorio_execucao.md).

Esses resultados demonstram build e simulador local apenas. A gravação física, I²C, precisão, temporização na placa, consumo/energia, OTA e execução prolongada não foram verificados.

## 12 Resultados experimentais

**Pendentes.** Não havia sensores/placa/instrumentos conectados a esta sessão. A tabela de ensaios e valores está vazia intencionalmente; consulte [plano de testes](../testes/plano.md).

## 13 Discussão e limitações

O software simulado reduz barreira inicial à exploração do dashboard e a separação por fonte impede que o modo real esconda falha com valores fabricados. A compilação para ESP32 comprova compatibilidade de APIs usadas no firmware no ambiente de desenvolvimento, mas não garante sensores montados corretamente. A maior limitação de engenharia é a cobertura ainda parcial dos requisitos amplos: validação física dos drivers térmico/RTC, segurança/admin, Wi-Fi provisioning, MQTT completo, OTA utilizável e robustez de retenção permanecem pendentes. Ver [lista de limitações](../software/limitacoes.md).

## 14 Trabalhos futuros e conclusão

Validar drivers DS18B20 e DS3231 em bancada; implementar NTP, autenticação e provisioning; completar MQTT TLS/configurável, alarmes com histerese, rotação/checkpoint LittleFS, OTA local autenticado com rollback verificado e métricas de FreeRTOS. Em seguida, consultar o PDF, montar com controlador solar apropriado, calibrar com instrumentos de referência e realizar ensaios físicos. A versão 0.1.0 demonstra uma base compilável e testável no computador, não um protótipo validado em campo.

## Referências

1. TEXAS INSTRUMENTS. *INA219 Zerø-Drift, Bidirectional Current/Power Monitor With I2C Interface*. Datasheet SBOS448, Rev. G. Disponível em: https://www.ti.com/lit/ds/symlink/ina219.pdf.
2. ANALOG DEVICES. *DS18B20: Programmable Resolution 1-Wire Digital Thermometer*. Datasheet, Rev. 6. Disponível em: https://www.analog.com/media/en/technical-documentation/data-sheets/DS18B20.pdf.
3. ANALOG DEVICES. *DS3231: Extremely Accurate I²C-Integrated RTC/TCXO/Crystal*. Datasheet, Rev. 10. Disponível em: https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf.
4. ESPRESSIF SYSTEMS. *ESP-IDF Programming Guide v6.1: I²C, FreeRTOS, HTTP Server e OTA*. https://docs.espressif.com/projects/esp-idf/en/stable/esp32/.
5. ARM LIMITED. *LittleFS: A little fail-safe filesystem designed for microcontrollers*. https://github.com/littlefs-project/littlefs.

## Apêndice A — Reprodutibilidade

No PowerShell: `python -m simulator.server`, abra `http://127.0.0.1:8000`; em outro terminal execute `python -m pytest -q`. Para compilar o firmware, veja [guia de instalação](../manual/instalacao_esp_idf.md). O ambiente resolvido registra dependências no `dependencies.lock` gerado localmente.
