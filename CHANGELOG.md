# Histórico de versões

## 0.1.0 — 2026-11-30

- Estrutura inicial ESP-IDF 6.1, alvo ESP32 clássico e partições OTA duplas.
- Núcleo C para calibração linear, média móvel e integração trapezoidal.
- Aquisição periódica FreeRTOS em modo simulado e leitura dupla INA219 em modo real.
- Persistência de histórico CSV em LittleFS e configuração do modo em NVS.
- Wi-Fi AP, cliente MQTT configurado e API HTTP com dashboard embarcado.
- Simulador local Python, mesma interface web e contratos REST compatíveis.
- Testes de software e documentação inicial; validação física permanece pendente.
