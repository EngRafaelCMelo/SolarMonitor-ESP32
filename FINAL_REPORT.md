# Relatório final — SolarMonitor ESP32

**Projeto:** Analisador de Desempenho e Eficiência para Sistemas Fotovoltaicos Isolados  
**Autores:** Antônio Duarte e Rafael Cabral · UFRN · Engenharia Elétrica · ELE0629 · 2026.2  
**Versão:** 0.1.0 · **Data:** 30/11/2026

## Resultado

Foi criado um projeto independente em `SolarMonitor-ESP32/`, preservando as três atividades FreeRTOS preexistentes do workspace. O firmware modular usa C/ESP-IDF 6.1 para ESP32, com aquisição a 100 ms, modo simulado, leitura de dois INA219 no modo real, até dois DS18B20, RTC DS3231, núcleo de energia/filtro, persistência CSV LittleFS e configuração de modo em NVS. O ESP32 hospeda uma UI web sem CDN, e um servidor Python usa a mesma interface para desenvolvimento.

## Implementado e verificado

- `idf.py build`: **concluiu** no ESP-IDF v6.1 para `esp32`.
- Binário: `build/solar_monitor_esp32.bin`, tamanho `0x108130` (1,081,648 bytes).
- Partição menor de app: `0x120000`; margem observada: `0x17ED0` (~8%).
- Testes computador: `python -m pytest -q` — **6 passed**.
- Núcleo C: app Unity com quatro casos compila; os casos exigem gravação e execução em placa, ainda não realizadas.
- Partições: NVS, OTA data, factory, OTA_0, OTA_1 e storage LittleFS de 512 KiB. A imagem LittleFS inicial é preparada durante `build` e incluída em `idf.py flash`.
- Componentes gerenciados e registrados em lockfile: LittleFS `joltwallet/littlefs 1.23.3`, MQTT `espressif/mqtt 1.1.0`, cJSON `espressif/cjson 1.7.19~2`, DS18B20 `espressif/ds18b20 0.4.0` e OneWire `espressif/onewire_bus 1.1.2`.

Os seis testes Python confirmam contratos básicos e comportamento do simulador local. O app Unity do núcleo C compilou, mas seus casos não foram executados. Nenhum firmware foi executado na placa.

## Estrutura principal

```text
SolarMonitor-ESP32/
├── main/                 inicialização e dependências
├── components/           core, INA219, DS18B20, DS3231, acquisition, storage, connectivity, web_server
├── web/                  HTML, JavaScript e CSS compartilhados
├── simulator/            API/simulador Python de computador
├── tests/                testes pytest do simulador/API
├── docs/                 arquitetura, hardware, requisitos, API, calibração, plano, relatório
├── littlefs/             conteúdo inicial do sistema de arquivos empacotado
├── partitions.csv        mapa para flash de 4 MB
└── .github/workflows/    CI de testes e build
```

## Executar e gravar

```powershell
cd SolarMonitor-ESP32
python -m simulator.server
```

Acesse `http://127.0.0.1:8000`. Para firmware, carregue o ambiente ESP-IDF indicado em [README.md](README.md), então `idf.py set-target esp32`, `idf.py build`, e `idf.py -p COMx flash monitor`. A página embarcada estará em `http://192.168.4.1/` após conectar-se ao AP, conforme o guia.

## Pendências que impedem declarar o sistema acadêmico completo

- O arquivo PDF da disciplina não foi encontrado, logo requisitos oficiais e datas não puderam ser rastreados.
- Placa não gravada e nenhum teste no ESP32 ou sensores físicos.
- NTP e validação em placa dos drivers DS18B20/DS3231 ainda pendentes; também faltam provisionamento Wi-Fi, calibração embarcada persistente, alarmes completos, diagnóstico de jitter/stack, retenção/rotação robusta, MQTT configurável com telemetria/TLS, autenticação administrativa e endpoint OTA.
- AP tem senha de laboratório fixa; não usar em rede não confiável.
- INA219 em código parte de shunt 0,1 Ω como valor preliminar; identificar o módulo e seus limites antes de ligar.
- Histórico ainda não tem rotação; a gravação contínua pode preencher LittleFS.

## Componentes previstos para montagem

ESP32 DevKit, dois módulos INA219 devidamente identificados, DS18B20 e resistores 4,7 kΩ, RTC DS3231, painel, bateria e controlador de carga adequados, cargas CC, fusíveis, cabos/conectores dimensionados e multímetro de referência. Não conecte painéis/baterias desconhecidos sem aferição e proteção.

## Documentos

- [README e instruções](README.md)
- [Progresso detalhado](PROGRESS.md)
- [Relatório acadêmico](docs/relatorio/relatorio_tecnico.md)
- [Matriz provisória de requisitos](docs/requisitos/matriz.md)
- [Plano físico futuro](docs/testes/plano.md)
- [Limitações](docs/software/limitacoes.md)
- [Apresentação e entregas](docs/apresentacao/entregas.md)
- [Relatório de execução de testes](docs/testes/relatorio_execucao.md)

O protótipo de software está compilável e o simulador local passou seus testes. A entrega final com validação física continua pendente.
