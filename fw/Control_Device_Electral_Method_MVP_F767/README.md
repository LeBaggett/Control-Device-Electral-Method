# THERMA-2 para STM32F767ZIT6U

Execute `python fw/testbench/MVP_F767_Hardware_Bench/tools/build.py --production`
na raiz do repositório. O ELF e o BIN ficam em `Build/` nesta pasta.

A Delta continua mestre Modbus em UART4 e usa o mapa 4 da bancada. O alvo
aplica os comandos de prévia, aceite e descarte de offset a temperaturas reais
dos NOVUS 247, 246 e 245. Os offsets ficam em RAM e são aplicados nas leituras
enviadas à IHM. A falha 19 indica que a leitura necessária está indisponível.
A tela do Analyzer fica na raiz e o catálogo permanece vazio até existir um
histórico de sessões reais.

O alvo mantém a potência bloqueada. TSP e calibração de K exigem a integração
dos atuadores, da captura sincronizada e das proteções. As rotinas da bancada
continuam disponíveis no build padrão.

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
no build padrao. A rotina de ensaio ainda precisa comandar o driver,
validar o DAC e desligar as fontes em caso de falha.
