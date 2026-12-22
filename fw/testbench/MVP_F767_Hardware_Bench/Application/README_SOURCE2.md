# Fonte 2 no testbench F767

O DAC de potência e os GPIOs permanecem bloqueados neste alvo. A página mostra
o diagnóstico e permite ajustar em RAM um offset do **comando** da fonte 2.
O ajuste não calibra o MAX471 e não habilita nenhuma saída.

## Ajuste pelo navegador

Abra a página da bancada e expanda **Fontes de corrente → Calibração do comando
da fonte 2**. Digite o offset em mA e clique em **Aplicar offset**. A faixa
inicial é ±10 mA, definida por `BENCH_SOURCE2_MAX_OFFSET_UA` em `bench_config.h`.
O valor é perdido ao reiniciar. A fonte deve estar desligada durante o ajuste.

Use um amperímetro em série com o DUT como referência. Para um erro aproximadamente
constante, calcule `offset = corrente desejada - corrente real`. Se o alvo for
1,0 mA e o amperímetro indicar 1,5 mA, experimente `-0,5 mA` e confira novamente.
A correção é somada ao comando antes da conversão para o DAC. Um único offset
pode não corrigir toda a faixa. O passo do DAC e a resolução da fonte limitam
o ajuste, especialmente próximo de 1 mA.

O MAX471 em escala nominal de 1 V/A produz cerca de 1 mV em 1 mA. A leitura
do ADC é insuficiente para usar esse ponto como referência precisa. O sensor
antes das fontes mede a corrente de entrada, que pode incluir consumo auxiliar.

## Interface e limites

`POST /api/source2/calibration` recebe um inteiro decimal assinado em µA no corpo
e o cabeçalho `X-CAIS-Calibration: 1`. A resposta é o diagnóstico de `GET
/api/source2`, incluindo `offset_ua` e `max_offset_ua`. O endpoint só existe
no testbench. O ajuste é rejeitado enquanto a saída estiver habilitada. A
conversão respeita o limite nominal do DAC. A aplicação física exige um alvo
com saídas habilitadas e validação elétrica. O firmware de produção mantém
seu cálculo original.

Teste de host com `python Application/tests/run_source2_trim_tests.py` a partir
da pasta do testbench. A validação elétrica permanece pendente.
