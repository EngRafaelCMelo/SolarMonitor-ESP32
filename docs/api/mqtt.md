# MQTT

O cliente usa o componente `espressif/mqtt` declarado no manifest. Conectividade inicia uma sessão MQTT de teste no endereço `mqtt://192.168.4.2:1883`, client id `solarmonitor-esp32`, e define Last Will em `solar/solarmonitor/status` (`{"online":false}` retido, QoS 1). Ao conectar, publica status online.

**Isso não constitui ainda a integração MQTT final.** Endereço, identidade, usuário/senha, TLS, frequência configurável e publicação de telemetria/eventos/diagnósticos não têm interface de configuração. Não publique este client id fixo em múltiplos ESP32 simultaneamente. Falha de broker não deve bloquear amostragem; publicação periódica e fila finita de telemetria precisam ser adicionadas.

Contrato futuro previsto:

| Tópico | Conteúdo esperado |
|---|---|
| `solar/{device_id}/telemetry` | JSON de amostra, origem, validade, timestamp/qualidade, sequência e firmware |
| `solar/{device_id}/events` | diagnóstico/alarmes com severidade e estado |
| `solar/{device_id}/status` | online/offline e LWT retido |
| `solar/{device_id}/diagnostics` | heap, fila, atraso, sensores e conectividade |

Mosquitto local para desenvolvimento: configure o serviço e porta 1883 na rede isolada do computador; não use broker público sem autenticação TLS. O modo local e a API web não dependem de broker.
