# Dependências de terceiros e licenças

Versões exatas resolvidas e hashes estão no [`dependencies.lock`](../../dependencies.lock). Manifesto: [`main/idf_component.yml`](../../main/idf_component.yml).

| Componente | Versão resolvida | Licença da distribuição | Uso | Origem |
|---|---:|---|---|---|
| `joltwallet/littlefs` | 1.23.3 | MIT | sistema de arquivos flash | [repositório](https://github.com/joltwallet/esp_littlefs) |
| `espressif/mqtt` | 1.1.0 | Apache-2.0 | cliente MQTT do ESP-IDF | [repositório](https://github.com/espressif/esp-mqtt) |
| `espressif/cjson` | 1.7.19~2 | MIT | serialização/parsing JSON | [repositório cJSON](https://github.com/DaveGamble/cJSON) |
| `espressif/ds18b20` | 0.4.0 | Apache-2.0 | driver dos sensores de temperatura 1-Wire | [componente](https://components.espressif.com/components/espressif/ds18b20) |
| `espressif/onewire_bus` | 1.1.2 | Apache-2.0 | barramento 1-Wire e descoberta dos sensores | [componente](https://components.espressif.com/components/espressif/onewire_bus) |

As declarações foram verificadas nos manifests e arquivos `LICENSE` obtidos pelo Component Manager para as versões listadas. Ao redistribuir binários/fontes, preservar as notificações e textos de licença correspondentes. Componentes internos do ESP-IDF são cobertos pelas licenças publicadas pela Espressif; confira o arquivo LICENSE da versão de IDF utilizada.
