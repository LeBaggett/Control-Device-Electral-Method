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
