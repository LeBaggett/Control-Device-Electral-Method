# Página embarcada

- `index.html`: interface e JavaScript, incluindo Ethernet e N1040i com explicações de falhas observadas. O navegador executa o JavaScript; não depende de CDN/internet.
- `index_html.h`: resposta HTTP em bytes gerada por `tools/embed_web.py`. Atualizar pelo script e recompilar após alterar HTML.
- `web_files.c`: integra a página, os diagnósticos e a exportação CSV ao HTTPD LwIP. Cada resposta de API tem um buffer próprio, liberado no fechamento da conexão.

Dados inválidos/antigos não são apresentados como temperatura atual. Perda de comunicação com a placa limpa os cartões de medição e sinaliza indisponibilidade. A API e a página são somente leitura.

O painel Fontes de corrente lê `/api/session`, `/api/source2` e
`/api/current`. Exibe a fonte solicitada, a posição do seletor, o teto
ativo, o estágio do ensaio e o estado comandado de relé e MOSFET. O
indicador simulado vem do firmware. A leitura do MAX471 é independente
do simulador e aparece em mA somente se a escala estiver configurada e
o bloco for válido e não saturado. Sem escala, é exibida a tensão em PA3.
Sem aquisição habilitada, o cartão informa isso em vez de exibir zero.
Uma falha de rede limpa os dados da rota afetada.

A IHM envia comandos pelo Modbus. A página consulta e exporta amostras
da sessão por `/api/session.csv`.

## Tensão Vf no painel

O cartão usa formato pt-BR com três casas decimais em volts, com dimensão semelhante aos cartões de temperatura. Mínimo, máximo e JSON ficam recolhidos em detalhes. A sinalização principal de proximidade do limite considera a média (99% da escala); amostras individuais nos extremos são informadas separadamente nos detalhes. Falha de comunicação ou dado antigo limpa o número apresentado. Não foi alterado o cálculo do ADC nem adicionado filtro para ocultar amostras extremas.

`tests/run_voltage_ui_tests.py` executa o JavaScript real com DOM/rede simulados e verifica escala, falha, recuperação, desatualização e a diferença entre média de 1,6 V e pico no limite. O usuário confirmou aproximadamente 1,6 V com multímetro; a legenda da página foi simplificada sem afirmar calibração de toda a faixa.
