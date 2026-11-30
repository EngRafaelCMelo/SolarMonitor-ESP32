# Instalação, compilação e gravação

## Windows e ESP-IDF 6.1

Instale o ESP-IDF pelo instalador oficial Espressif, com alvo ESP32 e ferramentas Python/CMake/Ninja incluídas. No workspace examinado, o shell foi configurado por `C:\esp\v6.1\esp-idf\export.ps1`, `IDF_TOOLS_PATH=C:\Espressif` e Python 3.12. Use a versão já instalada em sua máquina e não copie caminhos cegamente.

```powershell
$env:IDF_TOOLS_PATH = 'C:\Espressif'
$env:PYTHONUTF8 = '1'
. 'C:\esp\v6.1\esp-idf\export.ps1'
idf.py --version
cd C:\Users\User\Desktop\wallaceu_2\SolarMonitor-ESP32
idf.py set-target esp32
idf.py build
```

Na primeira compilação, o Component Manager baixa dependências listadas em `main/idf_component.yml`. É necessário acesso à rede. `dependencies.lock` registra versões e hashes resolvidos e é versionado para builds reproduzíveis.

## Gravação

Ligue a placa por USB, localize a porta no Gerenciador de Dispositivos e execute `idf.py -p COMx flash monitor`. Pressione `Ctrl+]` para sair do monitor. Para apagar a configuração persistente conscientemente, use `idf.py erase-flash`; isso apaga NVS, histórico e estado do dispositivo.

## Simulador local

Python 3.10+ sem dependências externas: `python -m simulator.server`. A aplicação abre em `http://127.0.0.1:8000` e a API usa as mesmas rotas REST principais.

## Partições

O mapa declarado reserva 4 MB para NVS, metadados OTA, três imagens de aplicação e 512 KiB para LittleFS. Confirme o tamanho de flash do módulo antes de gravar. As imagens OTA são 1152 KiB cada; builds maiores falham ao gravar/gerar imagem e exigem revisar o mapa, não reduzir silenciosamente o espaço de dados.
