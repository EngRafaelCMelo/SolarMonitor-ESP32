# Manual do usuário

## Iniciar no computador

No diretório do projeto rode `python -m simulator.server`, depois acesse `http://127.0.0.1:8000`. A tela apresenta a fonte SIMULAÇÃO e não precisa de internet. Use o menu para alternar visão geral, gráficos, histórico CSV, parâmetros, cenários ou sistema.

Na página **Simulação**, sliders alteram irradiância base, ambiente, carga e SoC simplificados. Botões carregam casos ensolarado, nublado, sombra, noite, bateria baixa, carga alta, temperatura alta e falha de sensor. A falha deixa a amostra inválida. O modo REAL no simulador é deliberadamente inválido, porque o computador não possui aquisição física; ele não reutiliza os valores sintéticos.

Na página **Histórico**, exporte o CSV. Arquivos gerados ficam em `simulator/data`, fora do repositório. Fonte e validade constam em cada linha. Interface não é ferramenta de proteção e não comanda bateria.

## Iniciar no ESP32

1. Compile e grave conforme [guia de instalação](instalacao_esp_idf.md).
2. Conecte-se à rede Wi-Fi `SolarMonitor-ESP32` e abra `http://192.168.4.1/`.
3. Modo padrão: SIMULATION. Escolha REAL somente depois de montar e testar INA219.
4. Se os sensores não responderem, confira o estado de aquisição; amostras reais ficam inválidas.
5. Exporte CSV pelo botão histórico; o firmware exporta o arquivo da origem atualmente ativa.

O firmware é protótipo sem autenticação administrativa, AP com senha fixa de laboratório e sem provisioning. Não conecte o AP a uma rede de uso público e não utilize valores do simulador para decisão de segurança ou dimensionamento de instalação.

## Interpretação

- Corrente de bateria positiva significa carregamento segundo convenção pretendida; verifique a polaridade física.
- Energia em Wh integra somente amostras válidas após boot; períodos desligados não são estimados.
- Temperaturas do modo REAL dependem da presença e descoberta de DS18B20 em GPIO 4; o driver aguarda validação em bancada.
- Timestamp UTC depende de DS3231 com data/hora válida e oscilador ativo; não há NTP.
- A carga não é medida na configuração inicial e aparece como indisponível em hardware.
- Potência nominal não fornece irradiância; o sistema não calcula eficiência FV neste estado.
