# THERMA-2 para STM32F767ZIT6U

- [Diagramas das máquinas de estado](DIAGRAMAS_FSM.md)

- [Pinagem da shield F767](PINOUT_SHIELD_F767_MVP.xlsx)
- [Mapa Modbus atualizado para a Delta](MAPA_DOPSOFT_F767_MVP_W40221.xlsx)
- [Contrato de arquivamento e consulta](ARQUIVAMENTO_DELTA.md)

Execute `python fw/testbench/MVP_F767_Hardware_Bench/tools/build.py --production`
na raiz do repositório. O ELF e o BIN ficam em `Build/` nesta pasta.

A Delta continua mestre Modbus em UART4 e usa o mapa 4 da bancada. O alvo
aplica os comandos de prévia, aceite e descarte de offset a temperaturas reais
dos NOVUS 247, 246 e 245. Os offsets ficam em RAM e são aplicados nas leituras
enviadas à IHM. A falha 19 indica que a leitura necessária está indisponível.
A tela do Analyzer fica na raiz. O catálogo lista o último TSP concluído
retido na RAM, inclusive depois da confirmação da Delta.

O alvo mantém a potência bloqueada. A rotina TSP das duas fontes está ligada
aos drivers e rejeita partida enquanto as saídas estiverem bloqueadas.
A calibração de K usa o protocolo RS485 da estufa, ainda a validar com o retrofit. As rotinas da
bancada continuam disponíveis no build padrão.

## Selecao das fontes

Fonte 1 usa a tabela de oito reles em `Application/bench_config.h` do
projeto F767. Fonte 2 reserva PA4 para o DAC. O mesmo header define os
seletores ativos em LOW, o rele de alimentacao ativo em HIGH e os tempos.

| Sinal | GPIO inicial |
| --- | --- |
| Seletor da fonte 1 | PD10 |
| Seletor da fonte 2 | PE12 |
| Alimentacao das fontes | PD15 |
| Banco de reles, bits 0 a 2 | PD11, PD12, PD13 |
| Banco de reles, bits 3 a 7 | PE7, PE8, PE9, PE10, PE11 |

O driver abre a alimentacao e corta os seletores antes de programar o
banco, selecionar uma fonte e fechar o rele. O seletor da fonte 2 exige
confirmacao do comando do DAC. Os GPIOs de potencia ficam desabilitados
no build padrao. Durante o TSP, a sessao detem o comando do DAC da fonte 2.
A perda da Delta nao altera o DAC. Ao encerrar, o firmware abre o rele e
corta os seletores antes de zerar o DAC.

## Captura TSP no ADC1

`adc_tsp_start` pausa a aquisicao continua, rearma o DMA e executa a
comutacao por callback de GPIO antes de iniciar o TIM2. O timer dispara
a primeira conversao apos 30 us nominais e mais 31 conversoes a cada
1000 us. Se habilitado no build, o canal de corrente ocupa o segundo
rank do ADC e tem uma defasagem em relacao ao Vf.

Apos `ADC_TSP_READY`, leia a janela com `adc_tsp_raw` e chame
`adc_tsp_resume` para voltar ao monitoramento. A mesma recuperacao e
necessaria apos `ADC_TSP_FAILED`. O atraso configurado referencia o
disparo em relação ao início do timer. A latência entre a escrita do GPIO
e o início da contagem deve ser medida separadamente. Ele deve ser conferido no osciloscopio. O FSM do TSP registra a janela em RAM.

A interface `mvp_tsp_switch` liga a comutacao ao ADC. Ela exige a fonte
pronta antes de selecionar aquecimento e corta as fontes se falhar ao
armar a captura. A parada tambem cancela a janela e tenta restaurar a
aquisicao continua. O PD14 seleciona medicao em HIGH e aquecimento em LOW.
O GPIO permanece desabilitado no build padrao.

O TSP roda na still air. O teto usa o NOVUS 247, atribuído à case
em `MVP_CASE_NOVUS_ADDRESS`. Leitura inválida ou vencida gera falha 19.
O corte sinaliza falha 18 ao atingir o teto da IHM mais 1,0 °C, limitado
pelo máximo absoluto. As amostras armazenam também as três leituras
NOVUS, com validade individual. O ADC amostra Vf em alta velocidade.
As temperaturas usam as últimas leituras RS485 válidas disponíveis
e não têm a mesma resolução temporal do ADC.

O mapa 4 publica os dados da sessao em RAM. Falha 20 corresponde a ADC
ou captura e falha 21 a acionamento bloqueado ou indisponivel. Falha 22 sinaliza falha
no DAC da fonte 2 e permanece travada ate reiniciar o controlador. A corrente de medicao no baseline e a corrente de aquecimento no fim
da fase sao obtidas de blocos estabilizados do MAX471. As amostras logo
apos a comutacao ficam sem corrente, pois a resposta do sensor ainda
precisa ser caracterizada. Configure a sensibilidade em
`BENCH_CURRENT_UV_PER_A` e o zero em `BENCH_CURRENT_ZERO_UV`. Com
sensibilidade zero, a corrente fica indisponivel e o mapa legado
exibe zero. A sessao preserva internamente a validade de cada amostra.

## Calibração K e qualificação do lote

A Delta cadastra lote, part number e temperatura máxima. O firmware usa um
identificador numérico de part number associado ao cadastro da IHM. Cada
peça tem um ID numérico único no lote. São aceitos 12 resultados de K
de peças distintas. O teste usa a média do lote somente quando o desvio
padrão amostral dividido pelo módulo da média é estritamente menor que 3%.
A entrada manual de K não libera o TSP no alvo MVP. Falha 25 indica lote
sem qualificação.

O primeiro patamar é 30 °C. O último é a temperatura máxima cadastrada.
O número de intervalos é a parte inteira de (máxima − 30 °C) ÷ 50 °C.
O firmware distribui os intervalos em décimos de grau, com pelo menos
50 °C entre patamares e dois patamares no total. O cadastro com máxima
menor que 80 °C não gera plano de calibração.

| DOPSoft | Acesso | Dado |
| --- | --- | --- |
| W40066 | RW | ID do lote |
| W40103 | RW | Temperatura máxima do DUT em décimos de °C, enviada pelo cadastro |
| W40173 | RW | ID numérico do part number, de 1 a 65535 |
| W40174 | RW | ID da peça no lote, de 1 a 65535 |
| W40175 | R | Quantidade de peças calibradas do lote selecionado |
| W40176 | R | Dispersão em centésimos de ponto percentual, 65535 se indisponível |
| W40177 | R | 1 se o lote está apto ao TSP |
| W40178 | R | K médio assinado em °C/V para exibição |
| W40179–W40181 | R | Quantidade de patamares, inicial e alvo em décimos de °C |

O banco de dados da Delta mantém a qualificação persistente. A
[IHM transfere os resultados do lote selecionado](QUALIFICACAO_DELTA.md)
e o F767 recalcula a aptidão em RAM. Os campos legados W40071–W40073
permanecem reservados e não comandam os patamares do MVP.

A estufa será escrava RS485 no endereço reservado 244. O F767 solicita
o alvo, aguarda o sinal de estabilização, coleta Vf e confirma a coleta
antes de solicitar o próximo ponto. A estufa controla o aquecimento.
O timeout de espera serve para encerrar uma espera anormal, sem
substituir a indicação de estabilização da estufa ou as proteções dela.
O [contrato RS485 da estufa](PROTOCOLO_ESTUFA_RS485.md) define os
endereços que o retrofit precisa implementar. O F767 alterna as
transações da estufa com as dos NOVUS no barramento compartilhado.
Falha 23 indica problema de comunicação, estabilização ou confirmação
da estufa. O build padrão mantém as saídas bloqueadas.

Os tempos são independentes no header. O limite inicial de aquecimento
por corrente no TSP é 60 s, com corte antecipado por proteção.
W40069 não comanda essa duração no MVP. A espera da estufa é de até
10 min por patamar. Os dois valores são provisórios para bancada.


## Historico na Delta

A memoria persistente da IHM e o destino escolhido para os ensaios.
O STM32 continua escravo Modbus no enlace com a Delta. A IHM precisa
ler a sessao concluida e confirmar a gravacao por meio de sua aplicacao.
O STM32 não acessa o armazenamento interno da Delta por um offset Modbus.

O firmware disponibiliza uma cópia imutável do TSP concluído até receber
confirmação da Delta. O fluxo e os endereços adicionais estão no
[contrato de arquivamento](ARQUIVAMENTO_DELTA.md). Até confirmar a
gravação, o F767 bloqueia um novo TSP com falha 24. A cópia pendente
fica em RAM e se perde caso o F767 reinicie antes da confirmação.

O Analyzer já solicita listagem e recuperação pelo protocolo Modbus
documentado. Falta a Delta responder a essas consultas no DOPSoft. Com a Delta como unico armazenamento, os
arquivos dependem da Delta acessivel. A consulta pelo Analyzer pode
continuar independente da tela aberta na IHM. Consulta com a IHM
desligada requer uma copia em outro meio.
