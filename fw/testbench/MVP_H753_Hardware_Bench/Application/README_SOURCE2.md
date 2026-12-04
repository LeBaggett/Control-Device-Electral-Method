# Fonte 2 LT3083/OPA197 — controle manual DAC

Versão dos fontes **0.4.3-web-voltage**, mapa HMI **3**. Implementado para preparar a integração; o mapa foi gravado com DAC bloqueado, sem teste elétrico da fonte 2. O ADC1/DMA e os três NOVUS permanecem serviços independentes.

## Arquivos

| Arquivo | Responsabilidade |
|---|---|
| `source2.h/.c` | Estado, setpoint em mA, cálculo inteiro do DAC, teto de 2 V nominais, bloqueio, timeout e JSON |
| `source2_port.h/.c` | Único ponto de acesso HAL ao DAC1 canal 1; PA4 só é configurado no build explicitamente liberado |
| `board/pinout.h` | Porta, pino, canal e nome do DAC centralizados |
| `bench_config.h` | Liberação do driver, referência nominal, limites e timeout |
| `modbus_slave.c/.h` | Leitura anterior e novo tratamento de escritas FC06/FC16 de uma palavra com whitelist |
| `hmi_service.c` | Snapshot mapa 3; offsets 58/59 graváveis; somente transações aceitas renovam o link da fonte |
| `hmi_uart.c` | Descarta eco local de resposta numa janela limitada, necessário porque resposta FC06 é idêntica ao pedido |
| `tests/run_source2_tests.py` | Driver simulado e política/codec reais nas configurações bloqueada e liberada |

`g_source2_debug` é observável em Live Expressions; `/api/source2` expõe o mesmo diagnóstico. A página HTTP permanece somente leitura. `power_enabled` no JSON geral reflete habilitação lógica do comando DAC; não confirma tensão/corrente real nem posição de relé. Bit 8 de W40005 agora indica driver DAC bloqueado; bit 9 fica zero porque há escritas limitadas.

## Estado inicial e liberação de bancada

O padrão é **`BENCH_SOURCE2_DAC_UNLOCKED=0`**. O setpoint pode ser editado na IHM, mas habilitar retorna exceção 04. PA4 não é inicializado pelo driver nessa configuração; não assumir que um pino não configurado mantém uma fonte externa desligada.

Para uma validação deliberada, sem DUT e com isolamento externo:

1. Verificar a fonte, terra comum e entrada de comando; confirmar que PA4 vai ao nó VDAC, não a uma alimentação de 12 V. Conferir o retorno dessa rede e comportamento quando o STM32 estiver desligado.
2. Ajustar `BENCH_SOURCE2_REFERENCE_MV` ao valor de referência medido. A referência é VDDA; não passa a 2 V por limitar o comando a 2 V.
3. Alterar `BENCH_SOURCE2_DAC_UNLOCKED` para 1 e recompilar/gravar apenas na etapa de teste autorizada.
4. O driver configura PA4 analógico, inicializa DAC1, carrega código zero antes de habilitar o canal e inicia com solicitação zero, comando desabilitado. Nada é restaurado de flash.
5. Verificar tensão com multímetro antes de conectar ao estágio de potência. A saída bufferizada do DAC tem limitações junto aos trilhos; código zero não equivale a zero físico exato.
6. Verificar a corrente real com carga de teste, dissipação, acomodação e desligamento. Não usar esse controle como corrente de medição de 2 mA sem revisar resolução/offsets.

O esquema requer análise térmica: com 12 V, carga de 1 ohm e 1,75 A, a dissipação aproximada no LT3083 é 17,6 W. O teto nominal de 2 V do DAC não valida a capacidade térmica, estabilidade ou corrente máxima do conjunto.

## Política manual

- Pedido: inteiro 0…1818 mA; convertido com `Vdac[uV] = I[mA] × 1100`.
- Escrita de setpoint diferente solicita zero e desabilita antes de aceitar o novo pedido. Mesmo pedido repetido não desabilita.
- Habilitação é uma escrita explícita separada e exige pedido não zero, driver liberado e ausência de falha.
- Desabilitação solicita código zero. Nenhum GPIO de relé, SELECT ou seleção de fonte foi adicionado.
- Perda de transações HMI válidas por 5000 ms solicita código zero, mantém o pedido e exige nova habilitação. Retorno de comunicação não reinicia o comando.
- Falha HAL deixa estado FAULT retido até reinicialização; software não garante saída física zero quando o hardware falha.
- Não há persistência, malha PID, ajuste automático, telemetria de corrente ou comando pela web.

Os estados, erros e configuração dos objetos da IHM estão em [FONTE_2_CORRENTE.md](../../../../hmi/mvp/dopsoft/FONTE_2_CORRENTE.md). O mapa foi estendido de forma aditiva; as telas antigas de leitura não precisam mudar seus endereços.

## Validação de software

Os testes host verificam escala monotônica e teto para toda a faixa de mA, quadros CRC válidos/inválidos, whitelist, recusa de broadcast, FC16 sem efeitos parciais, falhas do DAC simulado, reset, repetição, timeout e wrap do contador. Os builds ARM bloqueado e liberado devem passar; apenas o bloqueado é o padrão. Essas verificações não demonstram precisão, desligamento físico ou estabilidade do circuito real.
