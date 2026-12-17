# Máquinas de estados do firmware principal THERMA-2

Proposta para a NUCLEO-H753ZI, baseada nas telas Testes e Calibração do mockup
THERMA-2 V0.1. A Delta é a mestre Modbus RTU e inicia as trocas. O STM32 é o
escravo nesse barramento e publica o estado real do equipamento. No outro
barramento, o STM32 continua sendo o mestre dos três NOVUS.

A branch `bench-nucleo-f767zi` integra a versão de bancada do supervisor,
TSP, calibração do fator K e offset de sensor. O contrato de registradores
está em `fw/testbench/MVP_F767_Hardware_Bench/Application/CONTRATO_IHM.md`
nessa branch. A versão de bancada usa sinais simulados, registra a sessão
em RAM e mantém a potência bloqueada. A integração do hardware de potência
e da aquisição temporal definitiva é a etapa seguinte para o H753.

A IHM controla navegação, formulários e popups. A confirmação de um popup envia
um comando ao STM32. O STM32 decide se pode executar, controla a rotina e
mantém os intertravamentos. Trocar de tela não altera uma sessão em execução.

## Supervisor do equipamento

```mermaid
stateDiagram-v2
    [*] --> Boot
    Boot --> Repouso: inicialização concluída
    Boot --> Falha: falha crítica
    Repouso --> EmSessao: início aceito
    EmSessao --> Parando: término ou parada solicitada
    EmSessao --> Falha: falha crítica
    EmSessao --> EmSessao: queda ou retorno da IHM ou Ethernet
    Parando --> Repouso: saídas seguras e resultado publicado
    Parando --> Falha: falha crítica na finalização
    Falha --> Repouso: reconhecer e causa resolvida

    state "Em sessão" as EmSessao
    state "Falha travada / saídas seguras" as Falha
    state "Finalizar / colocar saídas em estado seguro" as Parando
```

Uma sessão por vez. O firmware congela lote, parâmetros e calibração ao aceitar
o início. Uma inicialização rejeitada devolve um motivo e preserva o estado.
Uma falha durante a operação interrompe o processo, solicita estado seguro e
registra o motivo. O reconhecimento de falha volta ao repouso quando a causa
está resolvida. Um novo início sempre exige novo comando.

## Operação durante perda de comunicação

Um ensaio ou uma calibração já iniciados continuam localmente mesmo que
a IHM e a Ethernet sejam desconectadas ao mesmo tempo. O STM32 registra
a perda e o retorno das interfaces, mantém os parâmetros da sessão
e publica o estado atual ao reconectar. Se a calibração chegar à revisão,
o resultado aguarda a confirmação do operador com as saídas em estado seguro.

Os intertravamentos são supervisionados conforme a fase ativa. Limite
por fase é uma condição que precisa ser verdadeira naquela etapa.
O operador cadastra na IHM o teto de temperatura do DUT. A IHM o envia
junto ao lote e o STM32 congela o valor ao aceitar a sessão. Durante
aquecimento, atingir o teto causa falha. Durante medição, o ADC precisa
entregar um Vf válido em tempo hábil.

| Recurso crítico | Condição de falha durante a fase que depende dele |
|---|---|
| Termopares | Leitura inválida ou vencida de um canal obrigatório, incluindo perda de comunicação com seu NOVUS |
| Estufa | Sobretemperatura ou patamar fora dos limites e prazos configurados, observados pelo termopar de referência |
| ADCs | Erro de aquisição, amostra inválida ou ausência de dado válido no prazo exigido |
| DACs | Erro na atualização da saída ou divergência detectável no circuito comandado |

Uma falha crítica leva ao estado Falha e desabilita o aquecimento e a
corrente aplicada ao DUT. A supervisão roda no STM32. A capacidade de
detectar falhas físicas da estufa e dos DACs depende dos retornos
disponíveis no hardware. A estufa inicialmente recebe comando analógico
sem retorno próprio. O termopar de referência permite observar
a resposta térmica e detectar que o patamar não foi atingido no prazo.
O registro da sessão deve ser dimensionado para
funcionar durante a desconexão e permitir a recuperação dos dados depois.

## Ensaio TSP

```mermaid
stateDiagram-v2
    [*] --> Preparar
    Preparar --> Referencia: circuito pronto
    Referencia --> Aquecer: Vf inicial válido
    Aquecer --> Comutar: condição de fim de aquecimento
    Comutar --> Capturar: atraso definido pelo procedimento
    Capturar --> Registrar: aquisição concluída
    Registrar --> Capturar: próxima captura prevista
    Registrar --> Finalizar: sequência encerrada
    Finalizar --> [*]: disponibilizar dados
```

Em Preparar, validar lote, calibração por lote ou fator manual autorizado,
fonte, corrente declarada, duração e disponibilidade das medições. Em Comutar,
o STM32 define o instante zero do transiente. A captura usa timer/ADC/DMA e
registra o tempo real de cada amostra. A IHM consulta fase, progresso, Vf e
temperaturas. A supervisão de parada e falha se aplica a todas as fases.

Temporização TSP é o intervalo entre a comutação para a corrente de
medição e a primeira captura válida de Vf. A POC usa 30 µs como valor
de referência para a espera após SELECT. No MVP, o valor e a cadência
das capturas seguintes serão verificados no circuito real. O ADC de
monitoramento da bancada usa 1 kS/s, ou 1 ms entre disparos. A captura
transitória precisa de seu próprio disparo por hardware para medir nas
primeiras dezenas de microssegundos.

A sequência preserva a comutação da POC e acrescenta o relé seletor da
fonte. Abra o relé de ativação, aguarde, selecione a fonte 1 ou 2, aguarde
a acomodação, mantenha o MOSFET em medição e só então ative a fonte.
A fonte 1 seleciona resistores e a fonte 2 recebe comando analógico.
Após acomodar a ativação, capture Vf inicial e comute o MOSFET para
aquecimento. Ao medir, retorne o MOSFET à posição de medição e capture
o Vf com a temporização local. Os tempos da bancada F767 ficam em
`Application/bench_config.h` e são configuráveis.

Um MAX471 no caminho comum mede a corrente que estiver selecionada. A FSM
registra o instante da comutação e associa cada janela de leitura à fase de
medição ou aquecimento. Durante a transição e o tempo de acomodação, as
amostras de corrente ficam fora das médias de ambas as fases.

## Calibração elétrica do fator K

```mermaid
stateDiagram-v2
    [*] --> Preparar
    Preparar --> AjustarPatamar: parâmetros válidos
    AjustarPatamar --> Estabilizar: alvo atingido
    Estabilizar --> MedirVf: estabilidade mantida
    Estabilizar --> AjustarPatamar: saiu da faixa
    MedirVf --> RegistrarPonto: leitura válida
    RegistrarPonto --> AjustarPatamar: próximo ponto
    RegistrarPonto --> AjustarReta: último ponto
    AjustarReta --> Revisar: ajuste válido e saídas seguras
    AjustarReta --> Encerrar: ajuste inválido
    Revisar --> Salvar: aceitar resultado
    Revisar --> Encerrar: descartar resultado
    Salvar --> Encerrar: gravação confirmada
    Salvar --> Revisar: falha de gravação
    Encerrar --> [*]
```

O aquecedor externo estabelece os patamares. O par registrado contém a
temperatura válida e o Vf medido sob a condição elétrica definida para
calibração. A revisão apresenta pontos, inclinação, R² e resíduo. O resultado
só entra em vigor após confirmação de gravação. Uma parada durante a revisão
descarta a proposta. Tempos, tolerâncias, limites e persistência devem ser
definidos antes de habilitar a rotina com potência.

O mockup exibe **dVf/dT em mV/°C**, enquanto o ensaio usa **dT/dVf em °C/V**.
Se o ajuste for Vf em mV contra temperatura em °C, publicar a inclinação
ajustada com sua unidade e obter o coeficiente do ensaio por
`dT/dVf [°C/V] = 1000 / (dVf/dT [mV/°C])`. Exemplo: −2,148 mV/°C equivale a
aproximadamente −465,55 °C/V. Validar o ajuste antes da inversão.
A configuração manual precisa indicar explicitamente a unidade.

## Calibração de sensor por offset

```mermaid
stateDiagram-v2
    [*] --> CapturarLeitura
    CapturarLeitura --> RevisarOffset: canal e leitura válidos
    RevisarOffset --> Aplicar: aceitar
    RevisarOffset --> [*]: descartar
    Aplicar --> [*]: ajuste salvo
    Aplicar --> RevisarOffset: falha de gravação
```

A IHM informa canal e referência. O STM32 calcula o novo offset como referência
menos a leitura sem o offset anterior. O operador confere e confirma. A
calibração de sensor fica disponível em repouso, com potência desabilitada,
e não modifica o fator K de um lote.

## Contrato IHM → firmware

| Ação na IHM | Comando proposto | Retorno que a IHM consulta |
|---|---|---|
| Testes → Iniciar → confirmar | START_TSP | Aceito/rejeitado, estado, fase, progresso |
| Testes → Interromper → confirmar | STOP | Parada em andamento, motivo e resultado |
| Fator K → Iniciar calibração | START_K_CAL | Ponto, alvo, temperatura, Vf e fase |
| Fator K → Aceitar e salvar no lote | ACCEPT_K | Resultado aceito e gravação confirmada |
| Fator K → Descartar | DISCARD_K | Revisão encerrada |
| Sensor → calcular/confirmar ajuste | PREVIEW_SENSOR_OFFSET / ACCEPT_SENSOR_OFFSET | Offset proposto ou confirmação |
| Reconhecer falha | ACK_FAULT | Motivo vigente e condição de retorno |

A IHM escreve os parâmetros no formulário Modbus e publica o comando por
último com um identificador de sequência. O STM32 captura e valida o conjunto,
publica o identificador processado e o resultado do comando. Repetir a mesma
sequência devolve o resultado anterior. Uma confirmação de recebimento é
distinta da conclusão do ensaio. A parada tem prioridade sobre pedidos de
início. Ao reconectar, a IHM lê o estado e o último comando processado
antes de habilitar novos comandos.

Usuários e lotes salvos persistem na IHM. No início, o STM32 recebe o
lote, os parâmetros e a calibração selecionada, congela uma cópia em RAM
e a usa durante a sessão. A retenção de resultados após perda de energia
é uma decisão separada do cadastro da IHM.

O mapa 4 da bancada atribui endereços ao contrato lógico e preserva os
endpoints de leitura dos periféricos. Os testes de host exercitam início,
parada, repetição de comando, execução sem interfaces e recuperação de
falha. Para fechar a integração de potência, faltam o mapa dos atuadores,
polaridades, limites por fase, temporização de captura e persistência.
