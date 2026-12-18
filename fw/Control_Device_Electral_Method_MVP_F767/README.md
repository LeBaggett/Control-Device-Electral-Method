# THERMA-2 para STM32F767ZIT6U

Execute `python fw/testbench/MVP_F767_Hardware_Bench/tools/build.py --production`
na raiz do repositório. O ELF e o BIN ficam em `Build/` nesta pasta.

A Delta continua mestre Modbus em UART4 e usa o mapa 4 da bancada. O alvo
aplica os comandos de prévia, aceite e descarte de offset a temperaturas reais
dos NOVUS 247, 246 e 245. Os offsets ficam em RAM e são aplicados nas leituras
enviadas à IHM. A falha 19 indica que a leitura necessária está indisponível.
A tela do Analyzer fica na raiz e o catálogo permanece vazio até existir um
histórico de sessões reais.

O alvo mantém a potência bloqueada. A rotina TSP das duas fontes está ligada
aos drivers e rejeita partida enquanto as saídas estiverem bloqueadas.
A calibração de K coleta Vf e temperatura reais em patamares manuais. As rotinas da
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
disparo, incluindo a pequena latencia da escrita de GPIO ate o inicio
do timer. Ele deve ser conferido no osciloscopio. O FSM do TSP registra a janela em RAM.

A interface `mvp_tsp_switch` liga a comutacao ao ADC. Ela exige a fonte
pronta antes de selecionar aquecimento e corta as fontes se falhar ao
armar a captura. A parada tambem cancela a janela e tenta restaurar a
aquisicao continua. O PD14 seleciona medicao em HIGH e aquecimento em LOW.
O GPIO permanece desabilitado no build padrao.

O NOVUS 247 mede a case do DUT. O intertravamento usa o teto em decimos
de grau Celsius, rejeita leitura vencida ou invalida (falha 19) e sinaliza
teto atingido (falha 18). A tolerancia inicial e +1,0 °C sobre o valor da
IHM, sem ultrapassar o limite absoluto do firmware. Tanto a leitura bruta quanto a corrigida pelo
offset podem disparar a protecao. O FSM do TSP chama a checagem antes de habilitar a fonte e durante
o ensaio.

O mapa 4 publica os dados da sessao em RAM. Falha 20 corresponde a ADC
ou captura e falha 21 a acionamento bloqueado ou indisponivel. Falha 22 sinaliza falha
no DAC da fonte 2 e permanece travada ate reiniciar o controlador. A corrente de medicao no baseline e a corrente de aquecimento no fim
da fase sao obtidas de blocos estabilizados do MAX471. As amostras logo
apos a comutacao ficam sem corrente, pois a resposta do sensor ainda
precisa ser caracterizada. Configure a sensibilidade em
`BENCH_CURRENT_UV_PER_A` e o zero em `BENCH_CURRENT_ZERO_UV`. Com
sensibilidade zero, a corrente fica indisponivel e o mapa legado
exibe zero. A sessao preserva internamente a validade de cada amostra. O catalogo web ainda depende do historico persistente.

## Calibracao K com estufa em modo manual

O firmware reserva o endereco Modbus 244 para a estufa no barramento
dos NOVUS. A reserva nao adiciona consultas e o DAC da estufa fica
desligado. No modo atual, o operador regula a estufa externamente.

A Delta usa o comando de iniciar K e a faixa/intervalo ja previstos no
mapa 4. A case no NOVUS 247 deve permanecer por 10 s dentro de ±0,5 °C
do patamar. O passo precisa ser maior que 1,0 °C para evitar faixas
sobrepostas. O firmware coleta Vf em modo medicao, com a fonte 1
selecionada. Apos o ultimo ponto, corta as fontes e publica o K para
revisao. Falha 23 significa que um patamar excedeu o prazo de 10 min.
Os parametros ficam no header unificado.

## Historico na Delta

A memoria persistente da IHM e o destino escolhido para os ensaios.
O STM32 continua escravo Modbus no enlace com a Delta. A IHM precisa
ler a sessao concluida e confirmar a gravacao por meio de sua aplicacao.
O MPU nao acessa o armazenamento interno da Delta por um offset Modbus.

Para o primeiro prototipo de exportacao, a aplicacao da Delta pode ler
estado, ID e contagem nos offsets 77 a 83, escrever cada indice no
offset 96 e ler os dados nos offsets 88 a 95. Compare o ID e o resultado
antes e depois da leitura para detectar a substituicao da sessao. O mapa
atual mantem apenas a sessao mais recente em RAM. Arquivar de forma
confiavel apos reconectar exige uma fila ou um protocolo de confirmacao.

O Analyzer precisa de uma interface adicional para listar e recuperar
os arquivos persistentes. Com a Delta como unico armazenamento, os
arquivos dependem da Delta acessivel. A consulta pelo Analyzer pode
continuar independente da tela aberta na IHM. Consulta com a IHM
desligada requer uma copia em outro meio.
