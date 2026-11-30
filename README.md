# SolarMonitor ESP32

**Analisador de Desempenho e Eficiência para Sistemas Fotovoltaicos Isolados**  
Antônio Duarte e Rafael Cabral · Universidade Federal do Rio Grande do Norte (UFRN) · Departamento de Engenharia Elétrica · ELE0629 — Tópicos Especiais em Sistemas Embarcados · 2026.2

O SolarMonitor mede tensão/corrente fotovoltaica e do barramento da bateria com INA219, calcula potência e energia por integração trapezoidal e hospeda um dashboard local no ESP32. O projeto separa firmware ESP-IDF, aquisição, processamento, armazenamento, conectividade, API e interface. Um simulador de computador em Python reutiliza os mesmos arquivos web e endpoints principais.

> **Estado do protótipo:** firmware ESP-IDF 6.1 compilado para ESP32 e simulador com testes Python aprovados. Não há validação em placa nem com sensores físicos. O PDF de requisitos da disciplina não estava no workspace; a matriz acadêmica é provisória.

## Começar pelo simulador local

Requer Python 3.10 ou superior; não há bibliotecas adicionais.

```powershell
cd SolarMonitor-ESP32
python -m simulator.server
```

Acesse `http://127.0.0.1:8000`. O simulador grava `simulator/data/telemetry_simulation.csv` e `settings.json` localmente; os arquivos não são incluídos no Git. Encerre com `Ctrl+C`.

## Preparar e compilar o firmware

Ambiente usado neste workspace: Windows, ESP-IDF v6.1, ESP32 clássico e Python gerenciado pelo instalador Espressif. Para outros sistemas, siga o [guia de instalação](docs/manual/instalacao_esp_idf.md).

```powershell
$env:IDF_TOOLS_PATH = 'C:\Espressif'
$env:PYTHONUTF8 = '1'
. 'C:\esp\v6.1\esp-idf\export.ps1'
cd C:\Users\User\Desktop\wallaceu_2\SolarMonitor-ESP32
idf.py set-target esp32   # somente na primeira compilação
idf.py build
```

Componentes externos estão declarados em `main/idf_component.yml`; versões resolvidas para este protótipo estão fixadas no `dependencies.lock` versionado. Na primeira compilação, o ESP-IDF Component Manager baixa LittleFS, MQTT, cJSON e os componentes DS18B20/OneWire. Confira as licenças nos metadados de cada componente.

## Gravar e abrir no ESP32

Conecte um ESP32 DevKit por USB e identifique a porta serial correta:

```powershell
idf.py -p COM5 flash monitor
```

Por padrão, inicia-se um AP WPA2 `SolarMonitor-ESP32` com senha de laboratório `SolarSetup-2026`; conecte e abra `http://192.168.4.1/`. Essa senha de demonstração deve ser trocada antes de qualquer implantação. O código de provisionamento de rede e autenticação administrativa ainda está incompleto, portanto não exponha este AP a redes não confiáveis.

Para usar sensores: SDA GPIO 21, SCL GPIO 22, INA219 painel em `0x40`, INA219 bateria em `0x41`, RTC DS3231 em `0x68`; até dois DS18B20 podem ser descobertos em GPIO 4. Os drivers compilam, mas não foram testados em bancada. Configure o modo REAL no dashboard. Se os INA219 estiverem ausentes, dados reais são inválidos; nenhuma leitura simulada os substitui. Ver [montagem](docs/hardware/montagem.md) e [calibração](docs/calibracao/procedimento.md).

## Funcionalidades presentes

- Aquisição FreeRTOS a cada 100 ms e fila de amostras limitada.
- Modo simulado com irradiância variável em ciclo diurno, sombra, carga, balanço simplificado da bateria e falha de sensor.
- Modo real com dois INA219 no mesmo ciclo de aquisição.
- Temperatura por DS18B20 e relógio local DS3231 com timestamp UTC quando o RTC indicar hora válida.
- Potência V×I, filtro de média móvel e integração trapezoidal por relógio monotônico no núcleo C.
- CSV em LittleFS, configuração do modo em NVS e página embarcada em flash do firmware.
- AP Wi-Fi e serviço HTTP; cliente MQTT com LWT está em integração.
- Interface sem CDN, com visão geral, sinótico, gráficos, exportação, calibração visual, cenários e estado do sistema.
- Simulador local usando o mesmo dashboard e contratos REST.

O estado item a item e as limitações estão em [PROGRESS.md](PROGRESS.md) e [limitações conhecidas](docs/software/limitacoes.md). Eficiência fotovoltaica não é calculada sem irradiância medida e área conhecida. Consumo da carga é indisponível fisicamente e, no simulador, identificado como estimado/simulado.

## Testes

```powershell
python -m pytest -q
```

Os testes locais não demonstram funcionamento em ESP32 nem validam sensores. O plano físico e critérios propostos estão em [plano de testes](docs/testes/plano.md). CI executa testes Python e compilação ESP-IDF em ambiente Linux quando configurado.

O app Unity dos testes C compila separadamente com `idf.py -C tests/unity build`. Para executar os quatro casos, grave o app de teste em uma placa de desenvolvimento (`idf.py -C tests/unity -p COMx flash monitor`); os casos ainda não foram executados nesta entrega.

## Documentação

- [Arquitetura e tarefas](docs/arquitetura/arquitetura.md)
- [Requisitos e rastreabilidade provisória](docs/requisitos/matriz.md)
- [API HTTP](docs/api/http.md) e [MQTT](docs/api/mqtt.md)
- [Dependências e licenças](docs/software/dependencias.md)
- [Montagem e lista de materiais](docs/hardware/montagem.md)
- [Instalação e gravação](docs/manual/instalacao_esp_idf.md)
- [Relatório técnico acadêmico](docs/relatorio/relatorio_tecnico.md)
- [Entregas da disciplina](docs/apresentacao/entregas.md)
- [Relatório de testes executados](docs/testes/relatorio_execucao.md)
- [Relatório final consolidado](FINAL_REPORT.md)
