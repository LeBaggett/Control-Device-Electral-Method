# Sensores no testbench F767 | DOPSoft

Compile sem `--production` com `python tools/build.py` nesta pasta.
O script habilita `THERMA_BENCH_IO` e o ADC de corrente por padrão.
A Delta continua mestre no endereço 1, UART4, 9600 baud, 8N1.

| DOPSoft | Tipo | Variável |
| --- | --- | --- |
| W40106 | uint16 | Saída do MAX471 em mV |
| W40107 | uint16 | Corrente arredondada, em mA |
| W40108 | uint16 | Flags de validade |
| W40109 | int16 | Temperatura da estufa em 0,1 °C |
| W40110 | uint16 | Estado da estufa |
| W40111 | uint16 | Alvo informado pela estufa em 0,1 °C |
| W40112–W40113 | uint32 | Corrente em µA, palavra baixa primeiro |

Use um objeto numérico para W40109 e W40111 com uma casa decimal.
A estufa deve responder no endereço 244 na USART2 com 115200 baud,
8N1 e implementar FC03 nos offsets 2–5. Este testbench alterna
consultas da estufa com os NOVUS e apenas lê o controlador.
Os estados são 0 repouso, 1 estabilizando, 2 estável, 3 falha e 4
coleta confirmada.

Em W40108, bit 0 valida a tensão do MAX471, bit 1 valida corrente
calculada, bit 2 valida a resposta da estufa e bit 3 sinaliza
corrente estimada por escala nominal. Exiba indisponível quando o bit
de validade correspondente estiver desligado. Para exibir **A**, use
W40112 como uint32, palavra baixa primeiro, com escala de 0,000001 A
por unidade. O MAX471 é compartilhado entre medição e aquecimento.

A escala nominal é 1 V/A em PA3, com zero nominal de 0 V.
Depois de calibrar, defina `BENCH_CURRENT_UV_PER_A` e
`BENCH_CURRENT_ZERO_UV` no `Application/bench_config.h`.
Quando a sensibilidade medida for diferente de zero, o firmware usa
os dois valores calibrados. O firmware de produção exige calibração.

## Lista de corrente da fonte 1

Use um objeto de seleção por lista que escreva a **corrente em mA**
em **W40068**, endereço do formulário de ensaio. Associe os oito
rótulos 0,25 A a 2,00 A aos valores 250, 500, 750, 1000, 1250,
1500, 1750 e 2000. A lista precisa escrever o valor associado a
cada opção, sem usar o índice de 0 a 7. Para usar o simulador do
testbench, mantenha W40067 em 1 para a fonte 1. Alterar a lista
só atualiza o formulário. As saídas de potência ficam bloqueadas.

Esses endereços novos são exclusivos do testbench. No build
`--production`, W40106 a W40113 pertencem ao arquivamento de ensaios.

## Diagnóstico web

Na página inicial do testbench, o painel de fontes mostra a tensão do
MAX471 e a corrente em amperes, marcada como estimada quando usa a escala nominal. A seção RS485 mostra o PV, o
alvo e o estado da estufa. Para debug em JSON, consulte `/api/current`
e o objeto `oven` em `/api/n1040`.
