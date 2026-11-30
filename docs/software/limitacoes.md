# Limitações e riscos conhecidos

1. Requisitos do professor ainda não foram cotejados com o PDF, não localizado.
2. Drivers DS18B20 (até dois sensores em GPIO 4) e DS3231 (I²C 0x68) foram integrados e compilam, mas não foram validados em hardware. Não há sincronização NTP; o timestamp UTC depende de um RTC válido.
3. INA219 inicia com shunt 0,1 Ω e faixa 3,2 A como configuração preliminar. Não está validada para módulo físico. Conferir valor real, dissipação e sentido da corrente.
4. Leitura INA219 lê registradores sequencialmente e não implementa conversão de disparo sincronizada; a defasagem entre sensores não está caracterizada.
5. Modo REAL não possui recuperação individual/retry estruturado. Uma leitura falha marca a amostra inválida; revisão adicional do estado de cada sensor é necessária.
6. LittleFS grava CSV, mas ainda não rotaciona/limita arquivo, recupera cauda parcial, retém eventos ou salva checkpoint de energia. Sem espaço livre, gravação pode falhar.
7. Firmware usa AP com senha fixa de laboratório e não oferece autenticação para rotas administrativas; não é adequado para implantação nem rede não confiável.
8. Configuração STA não tem formulário de provisionamento. MQTT aponta para broker de exemplo e só publica estado; não há painel de configuração nem série de telemetria completa/TLS.
9. Partições reservam três slots de app para fábrica + duas OTA dentro de 4 MB; confirme a flash e tamanho final do firmware. OTA não tem endpoint de upload ainda.
10. O RTC fornece timestamp UTC após leitura válida. Não há NTP nem ajuste/provisionamento de hora pelo dashboard.
11. Diagnóstico/alarmes, histerese/debounce, event log, reconhecimento de alarme, heap stack/jitter e watchdog de aplicação estão incompletos.
12. A interface de calibração cobre protótipo visual; persistência embarcada e calibração DS18B20 não estão concluídas.
13. A simulação é um modelo didático simplificado, não um modelo elétrico completo de módulo, MPPT, química de bateria ou irradiância local.
14. Sem medição independente da carga, consumo aparece indisponível em real. Proporção potência/potência nominal é aproveitamento nominal, não eficiência fotovoltaica.
15. Nenhuma precisão, eficiência, autonomia ou desempenho experimental é afirmada até medições controladas.
