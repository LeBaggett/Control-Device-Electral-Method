# Arquivamento de TSP na Delta

A extensão está disponível no alvo MVP F767. Os endereços legados do
mapa 4 continuam válidos. Os valores de 32 bits vêm com a palavra baixa
primeiro. Temperatura e K são assinados.

| DOPSoft | Acesso | Dado |
| --- | --- | --- |
| W40106 | R | 1 se existe ensaio concluído aguardando gravação |
| W40107–W40114 | R | ID da sessão, lote, fonte, corrente ajustada em mA, duração solicitada em s, K em °C/V, teto em décimos de °C, quantidade de amostras |
| W40115 | RW | Índice da amostra, de zero até quantidade menos um |
| W40116–W40117 | R | Tempo relativo em ms |
| W40118–W40119 | R | Tensão no DUT em mV e temperatura da case em décimos de °C |
| W40120–W40121 | R | Corrente medida em µA |
| W40122 | R | Fase, 1 medição ou 2 aquecimento |
| W40123 | R | Bits 0 amostra válida, 1 corrente disponível, 2 ponto HOT |
| W40124 | RW | Confirmação do ID gravado |
| W40125–W40126 | R | Atraso nominal da primeira captura e intervalo entre conversões em µs |
| W40169–W40171 | R | Temperaturas dos NOVUS 247, 246 e 245 em décimos de °C |
| W40172 | R | Bits 0, 1 e 2 validam as três temperaturas na mesma ordem |

1. Quando W40106 indicar 1, leia os metadados e a quantidade.
2. Para cada índice, escreva W40115 e aguarde a confirmação Modbus.
   Leia W40115 a W40123 juntos e verifique o índice e o bit 0. Leia
   W40169 a W40172 para guardar os três canais adicionais.
   Quando o bit 1 estiver zerado, armazene corrente como ausente.
3. Grave o registro completo na memória persistente da Delta e confirme
   que a gravação terminou. Em caso de falha ou perda de comunicação,
   retome a leitura sem confirmar o registro incompleto.
4. Confirme que W40106 segue em 1 e que W40107 segue com o mesmo ID.
   Escreva esse ID em W40124. A confirmação libera o próximo TSP.
   Evite reenviar confirmações antigas após reiniciar o F767. O ID
   da sessão é local ao boot e pode ser reutilizado após um reset.

## Consulta ao histórico pelo Analyzer

Na origem **Histórico na Delta**, o navegador pede a lista ou um ensaio
ao F767. O F767 publica o pedido abaixo. A Delta continua mestre e
consulta W40127 a W40132 periodicamente, em qualquer tela. A opção
**Último ensaio no F767** consulta apenas a cópia em RAM.

| DOPSoft | Acesso | Dado |
| --- | --- | --- |
| W40127 | R | Token não nulo da consulta, gerado pelo F767 |
| W40128 | R | Operação 1 lista ou 2 detalhe |
| W40129–W40130 | R | ID persistente do ensaio, palavra baixa primeiro. Zero para lista. |
| W40131 | R | Total de bytes recebidos para o token |
| W40132 | R | 0 inativo, 1 pendente, 2 pronto, 3 ausente, 4 falha |
| W40133 | FC16 | Início de um bloco de resposta transmitido em uma operação |

A resposta usa **FC16 em W40133**, com quatro palavras de cabeçalho
seguidas de até 32 palavras de dados. O cabeçalho contém token, offset
em bytes, número de bytes válidos e código. O código 1 indica bloco
intermediário, 2 último bloco, 3 registro ausente e 4 falha na leitura.
Os códigos 3 e 4 são enviados com offset e quantidade zero, antes de
enviar dados. Para cada palavra do corpo, coloque o primeiro byte UTF-8
na parte alta. Em bloco ímpar, complete a parte baixa com zero.

Envie blocos em ordem a partir do offset zero. Verifique o token e
W40131 para retomar o envio. O limite total é **8192 bytes** por
resultado. O firmware aceita retransmissão do último bloco idêntico.
Depois de 15 s sem dados, a consulta falha. A aplicação do DOPSoft precisa
encerrar cada consulta com um dos códigos finais.

Para lista, o objeto JSON é `{"reports":[...]}`. Cada item usa
`session_id` como **ID persistente** positivo de 32 bits, `lot_id`,
`status: "completed"` e `simulated: false`. `completed_at` é opcional.
Use lista vazia para histórico vazio. Para detalhe, devolva a sessão
com o mesmo ID, campos de catálogo, `mode: 1`, `k_c_per_v`,
`conditions` e `samples`, no mesmo formato de `/api/reports/{id}`.
Cada amostra tem `elapsed_ms`, `phase`, `vf_mv`, `temp_tenths` e
`current_ua`. Valores indisponíveis usam JSON `null`. Use
`point: "HOT"` na primeira leitura após o corte. Identifique a
temperatura da case com `conditions.temperature_role: "case"`.
O campo opcional `novus_tenths` contém os três canais na ordem
247, 246 e 245. Use `null` por canal se a leitura estiver indisponível.
Registre ambiente em `conditions.ambient_c` somente quando o canal
ambiental estiver identificado.

O ID persistente é atribuído pela Delta na gravação. O identificador
local do F767 se repete entre reinicializações. A parte da Delta,
incluindo a busca na memória, ainda precisa ser implementada no DOPSoft.
