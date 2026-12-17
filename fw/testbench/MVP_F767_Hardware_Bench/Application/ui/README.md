# Página embarcada

- `index.html`: interface e JavaScript, incluindo Ethernet e N1040i com explicações de falhas observadas. O navegador executa o JavaScript; não depende de CDN/internet.
- `index_html.h`: resposta HTTP em bytes gerada por `tools/embed_web.py`. Atualizar pelo script e recompilar após alterar HTML.
- `web_files.c`: integra `/`, `/index.html`, `/api/status` e `/api/n1040`, além de `/api/hmi` ao HTTPD LwIP. Cada resposta JSON recebe um snapshot próprio, liberado no fechamento da conexão.

Dados inválidos/antigos não são apresentados como temperatura atual. Perda de comunicação com a placa limpa os cartões de medição e sinaliza indisponibilidade. A API e a página são somente leitura.

`/api/source2` e o painel da fonte 2 exibem comandos calculados e bloqueios. A API HTTP permanece somente leitura, embora o canal Modbus aceite escritas autorizadas de bancada e da sessão simulada.

## Tensão Vf no painel

O cartão usa formato pt-BR com três casas decimais em volts, com dimensão semelhante aos cartões de temperatura. Mínimo, máximo e JSON ficam recolhidos em detalhes. A sinalização principal de proximidade do limite considera a média (99% da escala); amostras individuais nos extremos são informadas separadamente nos detalhes. Falha de comunicação ou dado antigo limpa o número apresentado. Não foi alterado o cálculo do ADC nem adicionado filtro para ocultar amostras extremas.

`tests/run_voltage_ui_tests.py` executa o JavaScript real com DOM/rede simulados e verifica escala, falha, recuperação, desatualização e a diferença entre média de 1,6 V e pico no limite. O usuário confirmou aproximadamente 1,6 V com multímetro; a legenda da página foi simplificada sem afirmar calibração de toda a faixa.
