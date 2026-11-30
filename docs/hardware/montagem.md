# Montagem, componentes e limites elétricos

## Lista de materiais

| Item | Uso / observação |
|---|---|
| ESP32 DevKit convencional | alvo previsto; confirmar flash de 4 MB e pinagem |
| 2 × INA219 | medição do painel e do barramento de bateria; módulo/shunt devem ser identificados |
| Até 2 × DS18B20 + 4,7 kΩ | painel/ambiente; driver integrado, aguardando ensaio físico |
| RTC DS3231 | tempo offline; driver integrado, aguardando ensaio físico |
| Controlador de carga solar | obrigatório entre painel e bateria; selecionado segundo química e corrente |
| Fusíveis CC, cabos e conectores | dimensionados para corrente de curto e bitola; instalados próximos à fonte |
| Multímetro e carga CC resistiva | referência para calibração/validação |
| Bateria e painel identificados | não supor tensão, corrente ou química de componentes reaproveitados |

## Conexões previstas

| Sinal | ESP32 | Dispositivo | Endereço/detalhe |
|---|---|---|---|
| I²C SDA | GPIO 21 | INA219 ×2 e DS3231 | 0x40 painel, 0x41 bateria, 0x68 RTC |
| I²C SCL | GPIO 22 | mesmos dispositivos | barramento compartilhado |
| OneWire | GPIO 4 | DS18B20 ×2 | pull-up 4,7 kΩ para 3,3 V |
| Terra lógico | GND comum | ESP32 e módulos | verificar referência antes de energizar |

### Topologia simplificada

```mermaid
flowchart LR
 PV[Painel] --> IP[INA219 painel]
 IP --> CC[Controlador solar adequado]
 CC --> BAT[Bateria 12 V nominal]
 BAT --> IB[INA219 bateria]
 IB --> LOAD[Carga CC protegida]
 IP -. SDA/SCL .-> MCU[ESP32 GPIO 21/22]
 IB -. SDA/SCL .-> MCU
 RTC[DS3231] -. SDA/SCL .-> MCU
 T[DS18B20 + pull-up] -. GPIO 4 .-> MCU
```

O ponto de inserção do shunt depende do módulo e da topologia elétrica. Confirme o esquema do fabricante antes de ligar. O INA219 monitora shunt low-side/high-side dentro de limites específicos do CI/módulo; a medição de barramento do chip tem limite de 26 V (modo de 32 V de faixa referenciado na configuração não significa entrada segura em 32 V). Corrente máxima depende do resistor shunt, trilhas, conectores e refrigeração. Muitos módulos usam shunt 0,1 Ω com corrente contínua segura inferior à faixa de conversão. Não exceda o menor limite do chip/módulo/cabos.

O INA219 e a protoboard não são proteções. Use fusíveis, controlador de carga dimensionado, chaveamento e condutores apropriados. Não conecte um painel desconhecido diretamente à bateria ou ao ESP32. Verifique polaridade, tensão de circuito aberto e corrente de curto do painel com instrumentos apropriados antes de montar. Não permita que GPIO/I²C receba 5 V.

## Comissionamento

1. Sem bateria/painel, verifique SDA/SCL, alimentação 3,3 V e endereços I²C.
2. Identifique valor e potência nominal do shunt; defina essa resistência no driver/configuração. O valor inicial atual no código é apenas de referência `0,1 Ω`, não caracterização do módulo.
3. Ligue primeiro o ESP32 e teste um sensor por vez.
4. Compare a tensão com multímetro calibrado em vários pontos, sem exceder os limites do módulo.
5. Para corrente, use carga de teste e instrumento em série, nunca provoque curto na bateria.
6. Faça ensaios de carga/descarga somente pelo controlador externo apropriado.

Consulte [calibração](../calibracao/procedimento.md) e [plano experimental](../testes/plano.md). Até esses ensaios, nenhuma precisão é reivindicada.
