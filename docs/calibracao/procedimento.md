# Procedimento de calibração

O modelo de firmware é `valor_calibrado = ganho × valor_bruto + offset`. Os parâmetros visuais do dashboard ainda não são persistidos pelo firmware; a API do simulador aceita e grava parâmetros apenas para desenvolvimento. Não use os parâmetros simulados como calibração real.

## Tensão

1. Inspecione shunt, módulo INA219 e ligações, sem energia.
2. Use fonte/arranjo de tensão estável dentro da faixa do módulo. Compare INA219 e multímetro em pelo menos cinco pontos distribuídos na faixa prevista.
3. Ajuste ganho e offset por regressão linear dos pares (bruto, referência). Reserve pontos independentes para verificar erro.
4. Registre instrumento, número de série, resolução, temperatura, faixa e data.

## Corrente

Use carga resistiva dimensionada, amperímetro de referência em série e fusível. Teste pontos positivos e negativos (carga e carregamento), observando convenção de sinal e limite térmico do shunt. Nunca use a entrada de corrente do multímetro em paralelo à bateria.

## Temperatura

Compare o DS18B20 com referência rastreável em pontos estáveis e sem exceder seu encapsulamento. Compensação de temperatura não está implementada na versão atual.

## Folha de registro

| Ponto | Grandeza/unidade | Bruto | Referência | Ganho/offset aplicado | Erro absoluto | Erro relativo (%) | Instrumento |
|---:|---|---:|---:|---:|---:|---:|---|
| 1 | | | | | | | |
| 2 | | | | | | | |
| 3 | | | | | | | |

Não preencha com dados estimados: resultados físicos permanecem pendentes até a execução no laboratório.
