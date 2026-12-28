# Revisão inicial de requisitos térmicos do firmware principal

## Objetivo e limites

Revisão documental do método elétrico de caracterização térmica (ETM) para o THERMA-2 no STM32F767. A referência fornecida é `src/Tradução - EIA_JEDEC Standard No. 51-1.docx`, incluindo os comentários da equipe. Este registro distingue decisões de projeto, observações da tradução e verificações pendentes. Não constitui declaração de conformidade nem substitui a edição oficial da norma.

A família JEDEC JESD51 trata de medições térmicas de semicondutores. JESD51-1 descreve o método elétrico. JESD51-2A trata de condições de convecção natural e JESD51-14 aborda a técnica de interface dupla transiente para determinados casos de caminho térmico único. A aplicabilidade depende da montagem e do método efetivamente usados. Consultar as edições oficiais antes de declarar conformidade.

## Decisões e comentários da equipe

| Comentários do Word | Tratamento nesta revisão |
| --- | --- |
| 0, 1, 3 | Material de apresentação sobre importância da medição e influência das condições de ensaio. Registrar montagem, ambiente e potência. |
| 2 | A simplificação pressupõe equilíbrio inicial com a referência e ambiente estável. Verificar essa hipótese antes da coleta. |
| 4, 5 | A equipe utiliza a abordagem dinâmica, com comutação entre aquecimento e medição. |
| 6 | Confirmar a corrente de medição adequada para DDR5 e LPDDR5. Verificar ausência de autoaquecimento significativo e leitura confiável. |
| 7, 10 | O comentário cita 25 a 85 °C em passos de 10 °C e a importância de separação térmica. O firmware atual usa 30 °C e espaçamento mínimo de 50 °C conforme decisão anterior. Confirmar qual perfil prevalece. |
| 8, 9 | Avaliar linearidade de Vf versus temperatura e registrar K com precisão suficiente. Preservar unidade e sinal. |
| 11, 12 | RTD e monitoramento contínuo em modo estático não integram o escopo atual. |
| 13 | Medir em bancada a latência real entre desligar aquecimento e concluir a leitura de Vf. O valor nominal de 30 µs não comprova a latência total. |
| 14, 15, 16 | A tradução descreve curva de resfriamento e possível regressão. A equipe questiona o procedimento e solicita avaliar regressão se necessária. Confirmar se haverá varredura de atrasos, modelo e critério de extrapolação. |
| 17 | Comentário apenas informativo sobre tempo de aquecimento. |

## Verificação do código existente

| Requisito | Evidência e situação |
| --- | --- |
| Calibração de K | `Application/procedure.c`, `fit_calibration`, ajusta Vf em mV contra temperatura em °C por mínimos quadrados. K = 1000 / inclinação em mV/°C, em °C/V, com sinal negativo. Calcula R² e resíduo máximo. Verificar critérios de rejeição por não linearidade. |
| Plano térmico | `Application/lot_qualification.c` calcula pontos entre 30 °C e o teto cadastrado, com separação mínima de 50 °C. Requer teto de pelo menos 80 °C. Os valores são configurados em `bench_config.h`. |
| Aptidão do lote | `lot_quality` exige 12 peças distintas e CV amostral estritamente menor que 3%. O critério de 12 e 3% é uma regra do projeto. Não atribuir esse número automaticamente ao JESD51-1. |
| Captura dinâmica | `mvp_tsp_switch`, `adc_service` e `tsp_real_step` usam timer e DMA. Primeiro disparo nominal em 30 µs e 32 amostras com período de 1 ms. Medir atraso efetivo e verificar erro por resfriamento. |
| Estufa | `oven_link` solicita e acompanha estabilidade por RS485. Contrato do retrofit no arquivo `PROTOCOLO_ESTUFA_RS485.md` requer validação com o parceiro. A proteção do TSP usa a leitura da case; o limite da estufa pertence à rotina de calibração. |
| Potência e resistência | Conferir no relatório a potência efetivamente dissipada no DUT, corrente e tensão de aquecimento e temperatura de referência. Resistência junção-cápsula depende das condições físicas de fluxo de calor e montagem. A diferença Tj menos Tcase dividida pela potência total deve ser identificada como estimativa quando essas condições não forem demonstradas. |
| Persistência | A Delta guarda os resultados de K e reenvia a qualificação. Ver `QUALIFICACAO_DELTA.md` e `ARQUIVAMENTO_DELTA.md`. Validar integração e recuperação após reinício. |

## Critérios de bancada e decisões pendentes

- Confirmar corrente de medição em cada família de memória, acesso elétrico ao parâmetro sensível à temperatura e sua influência de autoaquecimento.
- Medir com osciloscópio a comutação real, o instante da primeira amostra e a janela de aquisição. Caracterizar o atraso do circuito e o resfriamento inicial.
- Confirmar com a equipe o perfil 25–85 °C ou o plano de 30 °C até o teto, além dos limites aceitáveis de R² e resíduos.
- Definir e validar o critério de equilíbrio térmico e a duração de aquecimento. O limite de tempo configurado é proteção e não comprova regime permanente.
- Verificar a montagem na still air, a posição do termopar de case e a condição de referência. Documentar a potência e o caminho de dissipação antes de interpretar resistências derivadas.
- Validar com hardware as saídas habilitadas, a leitura de corrente, a estufa e os intertravamentos. No perfil atual os GPIOs de potência e a comutação permanecem bloqueados por padrão.
- Decidir se a correção de resfriamento será necessária e qual procedimento será aceito. A janela de amostragem existente não demonstra por si só a execução dessa correção.

## Referências

- Documento de tradução e comentários da equipe em `src/Tradução - EIA_JEDEC Standard No. 51-1.docx`.
- JEDEC JESD51-1, Integrated Circuit Thermal Measurement Method — Electrical Test Method.
- JEDEC JESD51-2A, condições ambientais de convecção natural.
- JEDEC JESD51-14, método de interface dupla transiente.
- Referência técnica complementar sobre métricas e condições de ensaio: https://www.analog.com/en/resources/technical-articles/thermal-characterization-of-ic-packages.html

Esta revisão é documental. Os itens de bancada permanecem pendentes até registro das evidências.