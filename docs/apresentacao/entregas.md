# Entregas acadêmicas, apresentação e demonstração

O sequenciamento abaixo é uma proposta organizacional baseada no pedido recebido, não uma afirmação das etapas ou datas oficiais do professor. Revisar contra o PDF quando disponível.

## Pacotes de entrega

### Entrega 1 — Especificação e arquitetura

- Objetivo, escopo e limites; matriz provisória de requisitos.
- Diagrama de blocos, arquitetura por módulos, fluxos de energia e dados.
- Lista de riscos e pontos de decisão para conhecer painéis/bateria.
- Critério: requisitos oficiais confirmados e interfaces aceitas.

### Entrega 2 — Hardware, drivers e infraestrutura

- Mapa de partições, CMake/ESP-IDF e estrutura do repositório.
- Driver INA219 compilado; ensaio de endereços, DS18B20/RTC quando entregues.
- Diagrama de ligação, proteção física e plano de calibração.
- Critério: cada periférico responde e leituras inválidas são detectadas.

### Entrega 3 — Integração e funcionalidades

- API, dashboard, modo simulado e CSV/NVS.
- Integração Wi-Fi/MQTT e testes de falhas/armazenamento.
- Critério: integração reproduzível sem dependência de internet.

### Entrega 4 — Calibração, validação e otimização

- Registros preenchidos de comparação com instrumento de referência.
- Avaliação de jitter, heap/stack, retenção e erro.
- Critério: cumprir metas e requisitos confirmados, com desvios explicados.

### Entrega final — Protótipo e documentação

- Protótipo montado, firmware/binário identificado, manual e relatório atualizado.
- Demonstração distinguindo testes de computador, build, placa e sensores.
- Não marcar esta etapa como completa antes dos ensaios físicos.

## Roteiro oral (7–9 minutos)

1. (45 s) Problema: pequenos sistemas isolados e painéis reaproveitados com características desconhecidas.
2. (60 s) Objetivos e limites: monitoramento, controlador externo, sem proteção certificada.
3. (90 s) Arquitetura elétrica e limites do INA219; hipótese e confirmação de shunt/polaridade.
4. (90 s) Tarefas FreeRTOS, filas e acumulação trapezoidal por tempo monotônico.
5. (90 s) Dashboard local e SIMULATION/REAL; demonstrar falha sem fallback sintético.
6. (60 s) Persistência, API, MQTT/OTA e status real de implementação.
7. (60 s) Testes de software observados; deixar ensaios físicos como pendentes.
8. (45 s) Próximos passos e avaliação experimental.

## Demonstração prática

1. Execute o simulador local e mostre fonte marcada como SIMULAÇÃO.
2. Aplique cenários de sombra, noite, carga elevada e falha de sensor.
3. Mostre série temporal e CSV com `source=simulation`.
4. Troque para REAL sem sensor e confirme que o valor fica inválido (sem dados inventados).
5. Na placa, só demonstrar depois da gravação e dos sensores testados; identifique limitações conhecidas.

## Checklist

- [ ] Levar CSV/fonte claramente rotulados.
- [ ] Mostrar topologia e fusível/controlador externo.
- [ ] Confirmar polaridade do shunt e limite do módulo.
- [ ] Distinguir potência nominal de eficiência fotovoltaica.
- [ ] Informar o que foi compilado, testado no computador e testado fisicamente.
- [ ] Não apresentar estados simulados como resultados experimentais.

## Perguntas técnicas prováveis

**Por que ESP-IDF e não Arduino?** A disciplina enfatiza sistema embarcado e FreeRTOS; o projeto usa componentes C, CMake e drivers nativos do IDF.

**Como calcula energia com amostragem irregular?** Integra trapezoidal com Δt obtido por relógio monotônico e rejeita intervalos inválidos.

**O que significa rendimento mostrado?** O dashboard não afirma eficiência FV sem irradiância/área; valor relativo à potência nominal seria apenas aproveitamento.

**O que ocorre se sensor real falhar?** Amostra inválida e alarme/log em desenvolvimento; dados simulados não substituem falha real.

**O ESP32 controla bateria?** Não. Controlador solar apropriado realiza a proteção e controle de carga.

**O sistema está validado?** O firmware compila e os testes locais do simulador passaram. Placa e sensores físicos ainda não foram verificados.
