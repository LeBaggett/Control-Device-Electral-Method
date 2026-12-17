# Histórico da IHM e geração de relatórios

1. Na Delta, o operador abre **Histórico** e seleciona um ensaio pelo ID.
2. A IHM mostra a prévia já guardada no histórico: lote, data, resultado,
   duração e os valores resumidos que estavam disponíveis ao finalizar.
3. **Gerar relatório** envia ao STM32 o ID do ensaio com uma confirmação
   de pedido. O STM32 procura as amostras pelo ID.
4. O Thermal Analyzer, aberto no IP ativo do equipamento, consulta o
   pedido. Ao receber o relatório, exibe as curvas e a opção
   **Imprimir / PDF**. O operador não precisa transferir CSV.

## Propriedade dos dados

A Delta mantém o índice e o resumo do histórico. Um relatório com curvas
precisa também das amostras completas. O serviço do STM32 deve oferecer
uma leitura por ID de ensaio. O contrato aceita qualquer armazenamento
que preserve as amostras e a identificação do mesmo ensaio. Ainda é
preciso decidir onde persistir essas amostras e implementar a retenção.
O buffer em RAM da bancada guarda somente a sessão mais recente e perde
seu conteúdo no reset. Se o ID continuar na IHM mas as amostras não
estiverem disponíveis, o Analyzer deve informar isso. Não usar os dados
da sessão atual no lugar de um ensaio antigo.

## Contrato para a IHM

| Offset | DOPSoft | Acesso | Campo |
|---|---|---|---|
| 131–132 | W40132–W40133 | RW | ID de ensaio de 32 bits, palavra baixa primeiro |
| 133 | W40134 | RW | Sequência do pedido, escrita por último |
| 134 | W40135 | R | Última sequência processada |
| 135 | W40136 | R | 0 aguardando, 1 preparando, 2 disponível, 3 dados indisponíveis |

Esses endereços são reservados para o firmware principal. A IHM só pede o
relatório após a seleção e permite repetir a mesma sequência quando a
resposta é perdida. Um pedido de relatório é leitura de histórico e
não inicia nem interfere no ensaio.

## Contrato HTTP

GET / serve o Analyzer. GET /api/report devolve estado do último pedido.
O status pode ser `idle`, `pending`, `unavailable` ou `ready`.
Em `ready`, devolver um snapshot do mesmo ensaio com:

- `request_id`, `session_id`, `lot_id`, `mode` e `simulated`.
- `k_c_per_v` assinado em °C/V ou nulo.
- `samples` ordenadas por `elapsed_ms`, com `phase` (1 medição, 2 aquecimento),
  `vf_mv`, `temp_tenths` e `current_ua`. Grandezas ausentes são nulas.

O navegador consulta a rota pela mesma origem da página. O H753 e o
DOPSoft ainda precisam integrar o protocolo. A prévia local do Analyzer
usa um pedido demonstrativo com dados identificados como simulados.
