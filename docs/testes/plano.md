# Plano de validação de software e ensaios físicos

Separar resultado **proposto** de requisito oficial; metas numéricas abaixo são critérios de engenharia iniciais e devem ser aprovadas pelo docente após leitura do PDF.

## Critérios de aceitação propostos

| Medida | Meta proposta | Como medir |
|---|---|---|
| Aquisição | 100 ms ± 10 ms em pelo menos 99% das amostras sob carga local | log monotônico/jitter durante 1 h |
| API local | resposta de telemetria < 500 ms em 99% das chamadas na LAN isolada | cliente de teste, 1000 requests |
| Energia software | erro absoluto < 0,1% em vetor sintético analítico sem falhas | testes determinísticos |
| Fonte dos dados | 100% dos registros contêm `real` ou `simulation` | inspeção CSV/JSON |
| Falhas | falha real não cria amostra sintética; intervalo inválido não integra energia | injetar erro/desconectar sensor |
| Persistência | após reiniciar, arquivo íntegro e acumulador conforme checkpoint definido | corte de alimentação controlado |
| Temperatura | erro conforme datasheet e sistema de referência, meta inicial ±1 °C | banho/ambiente estável |

Estes valores são **metas propostas**, não requisitos confirmados pelo professor nem resultados observados.

## Ensaios de bancada futuros

| # | Ensaio | Instrumento/observação | Registro e critério |
|---:|---|---|---|
| 1 | Comunicação I²C | scanner/analisador lógico | ACK em 0x40/0x41/0x68; tempos e tensões |
| 2 | INA219 individual | fonte com limite de corrente | leituras estáveis e sinal conforme polaridade |
| 3 | DS18B20 | termômetro de referência | erro absoluto/relativo por ponto |
| 4 | DS3231 | referência UTC confiável | horário e erro após 24 h |
| 5 | Calibração tensão | multímetro calibrado | pontos em faixa segura, erro e incerteza |
| 6 | Calibração corrente | amperímetro/carga em série | pontos +/−, shunt frio e dentro da especificação |
| 7 | Carga resistiva | carga dimensionada + fusível | potência e temperatura dos componentes |
| 8 | Diferentes iluminações | sensor irradiância/piranômetro | irradiância, P, V, I e timestamp |
| 9 | Sombreamento | máscara controlada | diferença antes/depois sem exceder limites |
| 10 | Carregamento bateria | controlador apropriado | corrente e sentido; sem comando pelo ESP32 |
| 11 | Descarregamento | carga dentro da especificação | corrente negativa conforme convenção |
| 12 | Desconexão Wi-Fi | AP/STA de teste | aquisição/log permanecem ativos |
| 13 | Falha MQTT | parar broker local | filas limitadas, retentativa, sem bloqueio de amostra |
| 14 | Interrupção de alimentação | fonte/chave controlada | CSV recuperável e perda limitada ao último checkpoint |
| 15 | Partição cheia | LittleFS de teste | evento STORAGE_FULL sem apagar arquivo silenciosamente |
| 16 | OTA válida/inválida | binários válidos/corrompidos | atualização autenticada e rollback confirmado |
| 17 | Execução prolongada | placa monitorada por 24 h | sem reset inesperado/vazamento/overflow |
| 18 | Jitter e deadlines | timestamp monotônico serializado | percentis, máximo, overruns |

## Planilha para resultados

| Ensaio/data | Condição | Referência/unidade | Medido/unidade | Erro absoluto | Erro relativo % | Aceito? | Responsável |
|---|---|---:|---:|---:|---:|---|---|
| | | | | | | | |

Não inserir valores até que o ensaio seja executado. Nenhum teste acima de #1 foi realizado neste workspace.
