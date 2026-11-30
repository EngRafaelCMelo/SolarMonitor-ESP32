# Requisitos e rastreabilidade provisória

O PDF `Projetos_ELE0629_2026_2(1).pdf` não foi encontrado no diretório examinado. A tabela abaixo deriva do texto do pedido do projeto e **não substitui** os requisitos oficiais do professor. Identificadores oficiais, critérios e datas devem ser anexados após conferência do PDF.

| ID | Requisito solicitado | Elemento | Estado | Verificação |
|---|---|---|---|---|
| R01 | ESP-IDF/FreeRTOS/CMake sem Arduino | CMake, sdkconfig, tarefas | Implementado | `idf.py build` concluiu em ESP-IDF 6.1 |
| R02 | Medição FV e bateria INA219 | driver e aquisição | Parcial | compilação e teste em bancada pendentes |
| R03 | Simulação sem sensor, origem identificada | acquisition, simulator, UI, CSV | Implementado | pytest passou; revisão de source |
| R04 | Nenhum fallback simulado no modo real | acquisition | Implementado | coberto pelo contrato do simulador; ensaio embarcado pendente |
| R05 | Potência e energia trapezoidal em tempo monotônico | solar_core | Implementado | app Unity compilado; execução em placa pendente |
| R06 | DS18B20 e DS3231 | GPIO/I²C | Implementado no firmware | build concluído; ensaio em bancada pendente |
| R07 | LittleFS, NVS, CSV, recuperação/rotação | storage | Parcial | rotação/checkpoint/recovery pendentes |
| R08 | Dashboard local, sem CDN | web e HTTP | Implementado | fontes locais; teste de navegador/hardware pendente |
| R09 | API de status, telemetria, simulação e export | web_server | Parcial | rotas adicionais e validação/auth pendentes |
| R10 | MQTT JSON, topics e LWT | connectivity | Parcial | topic de status/LWT configurado; telemetria/config/TLS pendentes |
| R11 | OTA seguro com rollback | partições | Parcial | endpoint de upload ainda não criado |
| R12 | Proteção administrativa, sem segredos no Git | API/AP | Pendente | autenticação e provisionamento devem ser implementados |
| R13 | Simulador local com mesmo dashboard | simulator + web | Implementado | 6 testes Python passaram |
| R14 | Testes software reproduzíveis | tests + pytest | Implementado | pytest passou; Unity compilado, sem execução física |
| R15 | Ensaios físicos e calibração | plano de validação | Documentado como futuro | pendente sensores/placa/instrumentos |
| R16 | Documento acadêmico e entregas | docs | Parcial | PDF da disciplina ausente; resultados físicos não inventados |

## Requisitos não funcionais derivados

- Aquisição de 100 ms e rede desacoplada por fila finita.
- Operação local sem internet no desenho; Wi-Fi/MQTT não devem controlar o caminho de amostragem.
- Limites de faixa e tamanho nas rotas de simulação; mensagens JSON limitadas.
- Dados simulados identificados com `source=simulation` no CSV e na API.
- Dados de sensores inválidos não integram energia nem se tornam simulados.
- Módulos de potência e energia separados do driver e do meio de persistência.

**Conferência necessária:** substituir ou complementar cada linha com requisito literal, página do PDF, prioridade e critério aceito pelo professor.
