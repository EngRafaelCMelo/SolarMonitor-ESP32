# Manutenção e solução de problemas

## Atualização de software

Recompile com a versão ESP-IDF registrada, revise a partição mínima e gere `idf.py build`. OTA pelo dashboard ainda não está pronta; neste protótipo atualizações devem ser gravadas localmente por USB com `idf.py -p COMx flash`. Não interrompa a gravação serial.

## Diagnóstico rápido

| Sintoma | Verificações |
|---|---|
| Build não resolve componentes | confirme rede e manifesto `main/idf_component.yml`; preserve lockfile |
| Compilação passa, imagem não cabe | confira relatório de partição; slots OTA não podem ser reduzidos sem revisar mapa |
| Dashboard não abre | conecte ao AP, use `http://192.168.4.1/`, confira log serial e endereço |
| Modo REAL inválido | confira alimentação lógica, GND, SDA/SCL e endereço; use scanner I²C e multímetro |
| Valores deslocados ou sinal invertido | desligue com segurança, verifique shunt/polaridade e calibre com referência |
| CSV não cresce | LittleFS montado? veja logs, origem atual e espaço; rotação automática está pendente |
| MQTT offline | broker de exemplo `192.168.4.2:1883` não está configurado no sistema; a interface MQTT ainda é parcial |

## Preservar dados

Histórico REAL e SIMULATION fica em diretórios LittleFS diferentes. O `idf.py erase-flash` apaga todos os dados e NVS; só execute quando esse apagamento for desejado. Build/flash inicial grava a imagem seed da partição `storage`, então use com atenção em uma placa já usada: a gravação da imagem substitui o conteúdo LittleFS. Backup CSV antes de atualizar armazenamento é recomendado.

## Manutenção elétrica

Antes de reconfigurar fiação, desconecte fontes; inspecione fusíveis, torque, temperatura de shunt e polaridade. Não assuma valores de painel/bateria reaproveitados. Controlador externo permanece responsável pelo carregamento.
