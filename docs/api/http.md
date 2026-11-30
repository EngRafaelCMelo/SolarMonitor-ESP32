# API HTTP v1

Base URL: `http://192.168.4.1` no AP local, ou origem do simulador de computador. JSON UTF-8. Respostas de erro usam `{ "error": ..., "message": ... }` quando já implementadas.

| Método | Rota | Estado | Conteúdo |
|---|---|---|---|
| GET | `/api/v1/status` | Implementado | versão, modo, heap e estados básicos |
| GET | `/api/v1/telemetry` | Implementado | `source`, `valid`, sequência, tempo monotônico, FV, bateria, temperatura, energia e sensores |
| PUT | `/api/v1/simulation` | Implementado | irradiância 0–1400 W/m², ambiente −30–80 °C, carga 0–1000 W, SoC 0–1, sombra e falha |
| PUT | `/api/v1/mode` | Implementado | `{ "mode": "real" }` ou `simulation`, persistido em NVS no dispositivo |
| GET | `/api/v1/export` | Implementado | CSV de histórico, com origem |
| GET | `/api/v1/history` | Simulador | amostras locais recentes; firmware ainda não oferece paginação JSON |
| PUT | `/api/v1/calibration` | Simulador | valida e persiste os limites do simulador |
| POST | `/api/v1/simulation/scenario` | Simulador | `{ "scenario": "sunny" }` etc. |

Firmware e simulador compartilham as rotas usadas pela tela principal. APIs de Wi-Fi scan/connect, MQTT config, RTC, eventos detalhados, diagnóstico, reinício e OTA ainda não estão implementadas no firmware. Operações administrativas devem receber autenticação e proteção contra CSRF antes de implantação; essa proteção ainda está pendente.

## Exemplo

```json
{
  "source": "simulation",
  "valid": true,
  "time_valid": false,
  "sequence": 140,
  "monotonic_us": 14000000,
  "pv": {"voltage_v": 17.2, "current_a": 0.4, "power_w": 6.9},
  "battery": {"voltage_v": 12.1, "current_a": -0.1, "power_w": -1.2},
  "energy": {"generated_wh": 0.02, "charged_wh": 0.01, "discharged_wh": 0.03}
}
```

Valores são ilustrativos de formato, não resultados medidos. O dashboard rotula a origem. Uma resposta de modo REAL inválida deve continuar inválida e não significa zero físico.
