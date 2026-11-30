# Acompanhamento do desenvolvimento

**Atualizado em:** 30/11/2026  
**Versão:** 0.1.0 · **Alvo:** ESP32 DevKit · **ESP-IDF:** 6.1 instalado localmente

## Estado

| Área | Estado | Evidência / pendência |
|---|---|---|
| Inspeção do workspace | Concluído | Atividades existentes preservadas em pastas independentes. |
| PDF acadêmico | Pendente | `Projetos_ELE0629_2026_2(1).pdf` não foi localizado no workspace. Matriz do professor precisa ser conferida quando o PDF estiver disponível. |
| Projeto CMake e partições | Compilado | Alvo ESP32, NVS, LittleFS inicializado por imagem e slots factory + OTA_0 + OTA_1; firmware 0x108130 bytes, com 0x17ED0 bytes livres na menor partição. |
| Núcleo matemático | Implementado | Potência, média móvel com validade e energia trapezoidal por tempo monotônico; 4 casos Unity escritos. |
| INA219 | Implementado inicialmente | I²C mestre ESP-IDF, endereços 0x40/0x41 e leituras agrupadas no ciclo; requer verificação elétrica em bancada. |
| DS18B20 e DS3231 | Implementados no firmware, sem validação física | Até dois sensores OneWire em GPIO 4; driver RTC I²C valida data e flag de oscilador parado. Tarefa de relógio atualiza UTC. Barramento físico não testado. |
| SIMULATION embarcado | Implementado inicialmente | Irradiância/ciclo dia-noite, sombra, carga, temperatura, SoC limitado e falha de sensor. |
| Modo REAL | Parcial | Não usa fallback. Leituras inválidas são expostas; recuperação/retry e diagnosticar cada sensor ainda requerem revisão. |
| Processamento FreeRTOS | Parcial | Aquisição 100 ms, fila limitada, processamento e checkpoint CSV de 5 s; métricas de jitter/stack e alarme de overflow ainda não publicados. |
| LittleFS e NVS | Parcial | Mount sem formatação automática, CSV e modo NVS. Rotação, checkpoints de energia, retenção e recuperação de linha truncada ainda pendentes. |
| Wi-Fi | Parcial | AP local WPA2; provisionamento de STA não possui interface completa. |
| MQTT | Parcial | Cliente/LWT inicia para um broker de teste fixo; tópicos de telemetria/configuração TLS via interface ainda pendentes. |
| API e dashboard | Parcial | API de telemetria/status/simulação/modo/exportação e UI responsiva integrada. Autenticação, calibração embarcada e endpoints administrativos ainda pendentes. |
| OTA | Parcial | Partições com rollback habilitado; endpoint de upload/validação e confirmação pós-boot ainda pendentes. |
| Simulador local | Implementado | Python stdlib, armazenamento CSV local e mesma interface web. |
| Testes computador | Executado | 6 testes Python passaram. App Unity do núcleo C compilou; execução requer placa ESP32 e não foi realizada. |
| Hardware físico | Pendente | Não há resultados de sensores, calibração, ESP32 ou ensaios de potência. |

## Próximos itens prioritários

1. Completar autenticação administrativa, calibração persistente e OTA autenticado.
2. Validar DS18B20/DS3231 em bancada; concluir NTP, MQTT configurável e Wi-Fi provisioning.
3. Revisar persistência/rotação e métricas operacionais.
4. Executar os quatro testes Unity em placa e os ensaios físicos após montagem.
5. Conferir a matriz com o PDF quando o documento estiver disponível.
