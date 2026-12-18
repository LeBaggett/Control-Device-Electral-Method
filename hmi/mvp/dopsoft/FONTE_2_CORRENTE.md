# Fonte 2: corrente digitada na IHM e comando DAC

> Referência da bancada original. Para o firmware e o mapa em uso, consulte a [integração atual da Delta](../README.md).

Firmware preparado: **0.4.3-web-voltage**, mapa **3**. Esta extensão preserva os endereços anteriores e usa as seis palavras que estavam reservadas. O projeto DPA não foi modificado automaticamente.

## Estado desta entrega

O código foi implementado, compilado e testado com transporte/DAC simulados. O mapa 3 foi gravado junto da atualização web com **DAC bloqueado**; sua liberação e validação elétrica continuam pendentes. Os controles precisam ser acrescentados ao DOPSoft conforme descrito abaixo.

`BENCH_SOURCE2_DAC_UNLOCKED=0` é o padrão. Nessa configuração a IHM pode editar/ler a corrente solicitada, mas o firmware recusa habilitação com exceção Modbus 04, mantém estado BLOQUEADO e não configura PA4 como DAC. O bloqueio de software não garante desligamento elétrico do circuito externo.

Não foi implementada seleção física Fonte 1/2 nem acionamento dos relés. Os controles locais `$100/$101/$102` anteriormente sugeridos na IHM não comandam este DAC e não foram ligados a GPIOs. Validar a fonte separadamente, sem DUT, antes de integrar a seleção física.

## Comunicação

Mesmo **Link1, estação 1, COM1 RS485, 9600/8N1, Modbus 984 RTU Master**. Leituras continuam por FC03/FC04. Escritas são aceitas apenas por **FC06** ou **FC16 com uma única palavra**, somente nos offsets 58 e 59. Deixar Optimize desmarcado: escritas agrupadas de várias palavras são rejeitadas integralmente, sem alteração parcial.

| Endereço DOPSoft | Offset | Acesso | Conteúdo |
|---|---:|---|---|
| W40059 | 58 | Leitura/escrita | Corrente solicitada, inteiro unsigned em mA, 0…1818 |
| W40060 | 59 | Leitura/escrita | Habilitação do **comando DAC**: 0 desabilitar; 1 habilitar |
| W40061 | 60 | Somente leitura | Último código enviado ao DAC, 0…2481 com referência nominal 3,3 V |
| W40062 | 61 | Somente leitura | Tensão de comando calculada em mV, não medida |
| W40063 | 62 | Somente leitura | Estado: 0 bloqueado; 1 desabilitado; 2 habilitado; 3 falha |
| W40064 | 63 | Somente leitura | Último erro da fonte, tabela abaixo |

W40002 deve indicar **3**; W40003 deve indicar **0x0403**. Não usar esses controles com mapa anterior. Todos os objetos acima são Word, não bobinas, Float ou Double Word.

## Objeto para digitar a corrente

Criar **Numeric Input**, com leitura e escrita em **Link1 / estação 1 / W40059**:

| Configuração | Valor |
|---|---|
| Data Type | Word |
| Data Format | Unsigned Decimal |
| Integer Digits | 1 |
| Fractional | 3 |
| Gain / Offset | 1 / 0 |
| Texto de unidade | A |
| Faixa permitida | Equivalente a 0…1818 mA, apresentado como 0,000…1,818 A |

Conferir a escala no editor: ao digitar **1,250 A**, a palavra enviada precisa ser **1250**. O JSON `/api/source2` e `g_source2_debug.requested_ma` devem mostrar 1250. Não enviar o float 1,25 nem multiplicar a escala duas vezes. Se houver dúvida sobre o teclado/limites do editor, configurar temporariamente o objeto em mA com zero casas e faixa 0…1818 para a primeira conferência.

A corrente digitada é uma **solicitação**, não telemetria da corrente real. Colocar esse nome no campo ou em uma legenda.

## Botão para habilitar o comando

Usar um controle de palavra que escreva **0/1 em W40060**, com retorno visual lido do mesmo endereço ou de W40063. Pode ser um seletor de dois estados, desde que o editor esteja configurado para escrever uma palavra, não um bit. Textos sugeridos: **DESABILITADO / HABILITADO**. Durante o bloqueio inicial, a tentativa de habilitar retorna exceção 04 e não deve ser apresentada como acionamento confirmado.

Não chamar esse objeto de “relé ligado”: ainda não existe comando de GPIO de relé no firmware. Não usar escrita automática de 1 na inicialização, na abertura da tela ou por macro cíclica.

Fluxo quando o driver estiver liberado para a validação elétrica:

1. Digitar a corrente. Isso não habilita o DAC.
2. Conferir o valor solicitado e o estado DESABILITADO.
3. Acionar HABILITAR manualmente.
4. Ler o retorno W40060/W40063 e a tensão de comando W40062.
5. Escrever 0 para desabilitar. O firmware solicita DAC=0; o isolamento elétrico permanece responsabilidade do circuito externo.

Editar para **outro valor** enquanto habilitado primeiro solicita DAC=0 e desabilita o comando. Exige habilitar novamente. Repetir o mesmo setpoint é idempotente para não interromper o comando por uma retransmissão Modbus.

## Estado, erros e perda de comunicação

| W40064 | Significado |
|---:|---|
| 0 | Sem erro reportado |
| 1 | Valor fora da faixa |
| 2 | Driver DAC bloqueado por configuração |
| 3 | Falha HAL DAC; estado de falha retido até reinicialização |
| 4 | Sem consultas/comandos válidos da IHM por 5 s; comando desabilitado |
| 5 | Tentativa de habilitar com corrente solicitada zero |

A IHM deve continuar consultando o STM32 enquanto habilita o comando. Apenas leituras/escritas Modbus aceitas renovam a comunicação; HTTP e comandos inválidos não renovam. Se não houver transação válida por 5 s, o firmware solicita DAC=0 e exige nova habilitação manual após o retorno. Falha do próprio DAC ou do MCU não é coberta por esse mecanismo de software: ainda é necessário desligamento físico.

Exceções Modbus: 02 para endereço não gravável; 03 para valor inválido ou FC16 com várias palavras; 04 para bloqueio/falha do dispositivo. Broadcasts não atuam nem recebem resposta. Uma exceção de comando deve ser mostrada ao operador, não tratada como confirmação.

## Escala do circuito e arredondamento

Com os resistores do [esquema fornecido](../../../docs/mvp/datasheets/esquema-fonte-controlada.jpeg), idealmente `Vdac = 1,1 × I[A]` e `I = Vdac / 1,1`.

Para DAC de 12 bits com referência nominal 3,3 V:

`codigo = min(round(I_mA × 1100 × 4095 / 3300000), floor(2000 × 4095 / 3300))`.

O teto é **2481**, não 2482: 2482 ultrapassaria ligeiramente 2 V nominais. O pedido máximo de 1818 mA é quantizado para aproximadamente 1817,6 mA no modelo ideal. Nenhum valor de corrente real é medido por esse comando.

| Pedido | Código nominal | Tensão ideal solicitada antes da quantização |
|---|---:|---:|
| 0,250 A | 341 | 0,275 V |
| 1,000 A | 1365 | 1,100 V |
| 1,750 A | 2389 | 1,925 V |
| 1,818 A | 2481, limitado | 1,9998 V |

A tensão real depende de VDDA, offset/ganho do DAC, OPA197, LT3083, resistores e carga. DAC=0 não garante corrente zero. Antes de liberar a saída, seguir [README_SOURCE2.md](../../../fw/testbench/MVP_H753_Hardware_Bench/Application/README_SOURCE2.md).
