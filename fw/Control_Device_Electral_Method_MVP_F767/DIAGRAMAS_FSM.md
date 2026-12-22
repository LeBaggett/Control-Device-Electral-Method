# Máquinas de estado — firmware F767

Os diagramas descrevem as transições principais de `procedure.c` com
`THERMA_PRODUCTION`. Os nomes em português correspondem aos estados do enum
do código. Os drivers têm estados internos próprios. Os GPIOs e o DAC de
potência permanecem bloqueados por padrão.

## Supervisor

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> PREPARE: comando aceito
    PREPARE --> IDLE: parada
    PREPARE --> FAULT: falha
    FAULT --> IDLE: reconhecimento permitido
```

O comando é confirmado pela sequência `W40076`. A operação seleciona o fluxo
de calibração, TSP ou offset. Parada, falha e conclusão encerram a operação e
retiram os comandos de potência. A sessão continua se a IHM ou a rede cair.

## Calibração de K

```mermaid
stateDiagram-v2
    PREPARE --> SELECT_SOURCE: estufa estável e na faixa
    SELECT_SOURCE --> BASELINE: fonte pronta
    BASELINE --> MEASURE_POINT: Vf adquirido
    MEASURE_POINT --> PREPARE: estabilidade perdida
    MEASURE_POINT --> CAPTURE: confirmação enviada
    CAPTURE --> PREPARE: próximo patamar confirmado
    CAPTURE --> REVIEW: último patamar confirmado e ajuste de K
    REVIEW --> IDLE: aceitar ou descartar
```

O retorno da estufa usa o endereço 244. Cada peça tem um ID único. O plano
começa em 30 °C e termina no teto cadastrado, com intervalos de pelo menos
50 °C. O lote precisa de 12 peças e CV inferior a 3% para liberar o TSP.
Falhas de comunicação, timeout ou aquisição levam a `FAULT`.

## Ensaio TSP

```mermaid
stateDiagram-v2
    PREPARE --> SELECT_SOURCE: iniciar seleção
    SELECT_SOURCE --> BASELINE: fonte pronta e relé ativado
    BASELINE --> HEAT: Vf inicial adquirido
    HEAT --> CAPTURE: comutar para medição
    CAPTURE --> IDLE: janela ADC concluída
```

O início exige lote qualificado e saídas habilitadas. A temperatura da case
usa o NOVUS 247. Leitura inválida, teto atingido ou falha de aquisição encerram
o ensaio em `FAULT`. A janela é comandada pelo timer e ADC/DMA, com primeiro
disparo nominal de 30 µs. A latência física precisa ser medida.

## Estufa

```mermaid
stateDiagram-v2
    OVEN_IDLE --> OVEN_WAIT: solicitar alvo e token
    OVEN_WAIT --> OVEN_STABLE: resposta estável
    OVEN_STABLE --> OVEN_CONFIRMING: coleta realizada
    OVEN_CONFIRMING --> OVEN_CONFIRMED: confirmação do escravo
    OVEN_CONFIRMED --> OVEN_WAIT: próximo alvo
    OVEN_WAIT --> OVEN_ERROR: erro de transporte ou protocolo
    OVEN_STABLE --> OVEN_ERROR: erro de transporte ou protocolo
    OVEN_CONFIRMING --> OVEN_ERROR: erro de transporte ou protocolo
    OVEN_WAIT --> OVEN_IDLE: cancelar
    OVEN_STABLE --> OVEN_IDLE: cancelar
```

O protocolo completo está em [PROTOCOLO_ESTUFA_RS485.md](PROTOCOLO_ESTUFA_RS485.md).
O retrofit do escravo precisa ser validado em bancada.

## Diferenças do testbench

O build padrão simula a sequência de potência e os pontos de calibração.
Não executa a qualificação de 12 peças nem o handshake da estufa durante a
calibração. Na sequência TSP simulada aparecem também `SWITCH` e `WAIT_RELAY`.
O offset de sensor usa `PREPARE` e `REVIEW`, com aceite ou descarte.
Veja [REVISAO_FSM.md](../testbench/MVP_F767_Hardware_Bench/REVISAO_FSM.md).
