# Revisão das FSM da bancada — 22/12/2026

O alvo `MVP_F767_Hardware_Bench` executa a sequência de potência simulada. O ADC,
NOVUS, Ethernet e servidor Modbus da IHM são drivers reais. O relé, o MOSFET e o
DAC de potência permanecem bloqueados neste alvo. A leitura de corrente é nominal
até a calibração do MAX471.

## Ensaio TSP

Na bancada, a sequência simulada seleciona a fonte, aguarda a ativação, registra
Vf inicial, aquece, comuta para medição e captura amostras. O comando de parada
e a falha simulada encerram a sequência. A confirmação usa o incremento de
`W40076` após configurar `W40065` e os parâmetros. A sessão continua sem IHM ou
Ethernet enquanto a placa estiver alimentada. Os tempos simulados não comprovam
a captura física em 30 µs.

O MVP de produção tem drivers de saída e captura por timer/ADC, verificação do
termopar de case 247 e qualificação do lote. Os GPIOs e o DAC de potência estão
bloqueados por padrão. A validação elétrica ainda depende da bancada.

## Calibração e estufa

A bancada usa temperaturas e Vf simulados, com início, fim e passo configuráveis.
Ela não reproduz a qualificação de 12 DUTs nem o bloqueio por CV < 3%. Também não
executa o handshake da estufa durante a calibração. A leitura de diagnóstico da
estufa no barramento usa o endereço reservado 244.

No alvo de produção, o plano começa em 30 °C e distribui o maior número inteiro
de intervalos com espaçamento mínimo de 50 °C até o teto cadastrado. A estufa
recebe a solicitação e confirma estabilidade e coleta. A qualificação exige 12
DUTs distintos e CV inferior a 3%. Veja `QUALIFICACAO_DELTA.md` e
`PROTOCOLO_ESTUFA_RS485.md` no diretório do MVP. A proteção de case pertence ao
TSP; a estufa mantém seu próprio controle e proteção.

## Verificação

Os testes de procedimento, ADC, Modbus/IHM, NOVUS, fonte 2 e interface passaram
no computador. O build ARM passou. Após gravação verificada por SWD, a API indicou
boot sem falha e três NOVUS válidos. A IHM ainda não havia feito requisições no
instantâneo consultado e a estufa estava sem leitura válida. Esses pontos exigem
verificação na bancada.
