# Relatório de testes executados

## Estado desta entrega

- **Testes automatizados Python:** `python -m pytest -q` — 6 passaram.
- **Testes Unity do núcleo C:** app em `tests/unity/` recompilado em ESP-IDF 6.1 com o núcleo atual; casos não foram executados porque exigem gravar o app em uma placa conectada.
- **Build ESP-IDF:** `idf.py build` concluiu com ESP-IDF 6.1 para ESP32. A primeira configuração identificou dependência JSON removida do core e migrou para `espressif/cjson`.
- **ESP32 físico:** não testado. Nenhum binário foi gravado em hardware.
- **Sensores físicos/calibração:** não testados; placa e instrumentos/sensores não estavam conectados à sessão de desenvolvimento.
- **Browser automatizado:** não executado.

## Registro

| Data | Comando/ensaio | Resultado observado | Evidência |
|---|---|---|---|
| 30/11/2026 | Inspeção do workspace e ESP-IDF | IDF v6.1 encontrado; PDF acadêmico ausente | saída local da inspeção |
| 30/11/2026 | `idf.py build` (primeira configuração) | Falhou: componente `json` não existe no IDF 6.1; migrado para `espressif/cjson` | log em `build/log` ignorado pelo Git |
| 30/11/2026 | `python -m pytest -q` | 6 passed | `tests/test_simulator.py` |
| 30/11/2026 | `idf.py build` | Projeto final compilado após integração DS18B20/DS3231; imagem 0x108130 bytes e storage LittleFS de 512 KiB criado | `build/solar_monitor_esp32.bin`, `build/storage.bin` |
| 30/11/2026 | `python -m pytest -q` | 6 passed | `tests/test_simulator.py` |
| 30/11/2026 | `idf.py build` em `tests/unity` | 4 casos Unity compilados; não executados em placa | `tests/unity/build/solar_core_unity_tests.bin` |

Não interpretar testes Python ou o build de firmware como ensaio com ESP32/sensores. O app Unity precisa ser gravado e executado na placa para obter resultado dos quatro casos C.
