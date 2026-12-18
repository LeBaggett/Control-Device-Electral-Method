# Histórico independente do Thermal Analyzer

O Analyzer consulta o catálogo de ensaios concluídos e a pessoa escolhe
o ensaio no navegador. A seleção é local a cada página. O mesmo
histórico da Delta pode continuar atendendo à operação local.

O fluxo web é **Selecionar ensaio → visualizar curvas e resumo →
Gerar relatório / PDF**. A prévia usa a impressão do navegador.

## Publicação de ensaios

O serviço de armazenamento publica o ensaio como `completed` depois
que a rotina terminou com sucesso e metadados e amostras completos
foram gravados. A publicação deve ser atômica em relação ao registro.
Um ensaio em andamento, falho, cancelado ou incompleto fica fora do
catálogo e também deve ser rejeitado na consulta direta por ID.

Usuários e lotes continuam sob responsabilidade da IHM. Ao iniciar um
ensaio, o STM32 captura a identificação do lote. O registro de relatório
leva essa identificação junto com o ID da sessão e seus dados.

O armazenamento precisa reter as amostras históricas após reinicialização.
O buffer da bancada guarda somente a sessão mais recente em RAM. A prévia
local usa SQLite e registros simulados. A integração com o H753 ainda
precisa definir e implementar o armazenamento persistente de produção.

## Contrato HTTP

- GET / serve o Analyzer.
- GET /api/reports devolve `{"reports":[...]}` apenas com registros
  `completed`. Cada item inclui `session_id`, `lot_id`,
  `completed_at`, `status` e `simulated`.
- GET /api/reports/{session_id} devolve o relatório do ID solicitado
  somente se estiver completo. Para ID inexistente ou não concluído,
  responde 404. O conteúdo inclui os dados de catálogo, `mode`,
  `k_c_per_v` assinado ou nulo e `samples` em ordem temporal.
  Cada amostra tem `elapsed_ms`, `phase` (1 medição, 2 aquecimento),
  `vf_mv`, `temp_tenths` e `current_ua`. Grandezas ausentes são nulas.

Os pedidos usam a origem do Analyzer, no IP configurado no equipamento.
Nenhum comando Modbus de seleção de relatório é necessário para o fluxo web.

## Metadados do relatório TSP

O objeto opcional `conditions` aceita os campos:

| Campo | Significado |
| --- | --- |
| `measurement_set_ua`, `heating_set_ua` | Correntes ajustadas em µA |
| `intercept_c` | Intercepto da reta de calibração em °C |
| `baseline_tj_c` | Tj inicial em °C se a reta só tiver K |
| `heating_voltage_mv` | Tensão no DUT durante aquecimento em mV |
| `ambient_c` | Temperatura ambiente registrada independentemente, em °C |
| `steady_state` | Declaração de regime permanente |
| `heat_requested_ms`, `heat_actual_ms`, `delay_first_us` | Durações solicitada e observada e atraso após o corte |

Marque a leitura de Vf após o corte com `point: "HOT"` na fase de medição.
Registre em `temp_tenths` a temperatura da caixa no corte. As amostras de
`current_ua` usadas nas médias por fase devem excluir os transientes de
comutação e usar `null` quando indisponíveis ou sem calibração.

A potência usa a tensão durante o aquecimento multiplicada pela corrente
média medida nessa fase. Se a média estiver ausente, o relatório identifica
explicitamente o uso da corrente ajustada. Com regime declarado, o Analyzer
divide a diferença entre Tj quente e a temperatura da caixa ou do ambiente
pela potência. A razão com a caixa descreve o arranjo medido.
