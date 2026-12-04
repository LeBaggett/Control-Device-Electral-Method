# Fonte 2 controlada por DAC — atualização de escopo

Para as equações gerais e proposta para corrente próxima de 3 A, consultar [DIMENSIONAMENTO_FONTE_2.md](DIMENSIONAMENTO_FONTE_2.md). A escala implementada inicialmente continua sendo a do esquema 110k/10k/0,1 ohm, até confirmar os resistores que serão montados.

Registro: 2026-12-04. Componente informado pela equipe: **LT3083ET#PBF**. A segunda fonte passa a ter ajuste de corrente comandado pelo STM32 por **um canal DAC**. Isso amplia a decisão anterior de utilizar somente correntes fixas; não implica acrescentar telemetria de corrente nesta etapa.

## Interface prevista

- Canal planejado: **PA4 / DAC1_OUT1**, resolução de 12 bits, conforme o planejamento inicial da NUCLEO-H753ZI. Reserva de interface; o firmware 0.3.0 não inicializa nem habilita esse DAC.
- O STM32 fornecerá uma tensão de comando à eletrônica da fonte. O circuito determina a relação entre essa tensão e a corrente no DUT.
- Seleção da fonte e habilitação de potência continuam decisões separadas do valor solicitado ao DAC.
- As sete correntes discutidas para seleção por resistores/relés (0,25 a 1,75 A, passos de 0,25 A) não definem automaticamente a faixa da nova fonte controlada por DAC.
- Os controles locais da IHM ainda não são comandos operacionais: o mapa Modbus atual é somente leitura.

## Leitura do datasheet fornecido

Referência: [Fonte LT3083.pdf](datasheets/Fonte%20LT3083.pdf), documento 3083fa, 28 páginas. SHA-256: `6303d96f39437bded46272c3bc7bfa17bea50e4f98f8e8762f620ccfb9ff7f53`.

O LT3083 é um regulador linear ajustável. A página 18 inclui exemplos intitulados “DAC-Controlled Regulator” e “Low Dropout Voltage LED Driver”; a página 22 inclui “2 Terminal Current Source”. São topologias diferentes. O exemplo de DAC não estabelece, sozinho, uma relação direta universal entre tensão de comando e corrente do DUT.

Um único canal DAC atende à quantidade de sinais de comando solicitada, desde que o circuito da fonte implemente a regulação de corrente e aceite a faixa elétrica escolhida. Não foi definida ligação direta entre PA4 e SET, nem uma fórmula corrente/código DAC.

## Definições necessárias antes do driver operacional

1. Esquema da fonte, ponto de entrada do comando e valor do resistor de ajuste/sensoriamento.
2. Correntes mínima/máxima e faixa de tensão de comando correspondente.
3. Alimentações, referência/terra do comando e eventual estágio de adaptação.
4. Forma de desligamento físico e estado esperado quando o STM32 estiver em reset ou sem alimentação.
5. Tempo de acomodação e procedimento para verificar a corrente real em bancada.

Depois dessas definições, implementar conversão de corrente solicitada para código DAC, limites, inicialização segura e retorno do estado dos comandos à IHM. Não presumir que DAC=0 assegure corrente zero sem conferir a topologia.

## Estado atual

O firmware gravado em 2026-12-04 adiciona apenas aquisição ADC1/DMA aos serviços existentes. Nenhuma saída DAC, relé, seletor ou fonte de corrente foi habilitada nesta atualização. O escopo acima está registrado para a próxima etapa; não é uma validação do circuito LT3083.

## Esquema recebido e implementação inicial

O [esquema da equipe](datasheets/esquema-fonte-controlada.jpeg) usa OPA197, R1/R3=110 kohm, R2/R4=10 kohm e resistor série de 0,1 ohm. A análise ideal resulta em `VSET=VLOAD+VDAC/11`, portanto `I≈VDAC/1,1`. O limite de comando 2 V corresponde a aproximadamente 1,818 A. Isso define a escala nominal, mas não valida dissipação, estabilidade, offset e desligamento.

Firmware 0.4.0 preparado com PA4/DAC1_OUT1, edição por IHM em mA, habilitação separada e bloqueio inicial. Não foi gravado nesta etapa; a bancada permanece no ADC 0.3.0. [Implementação](../../fw/testbench/MVP_H753_Hardware_Bench/Application/README_SOURCE2.md) e [objetos DOPSoft](../../hmi/mvp/dopsoft/FONTE_2_CORRENTE.md).
