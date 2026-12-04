# Dimensionamento da fonte 2 — comando DAC de 0 a 2 V

Análise nominal do [esquema fornecido](datasheets/esquema-fonte-controlada.jpeg). Os cálculos pressupõem amplificador e regulador em regime linear, resistores ideais e corrente da rede de realimentação desprezível frente à corrente de carga. Não constituem validação física.

## Equação geral

Chamar de `Rs` o resistor série R5 de 0,1 ohm. As razões precisam ser casadas:

`k = R2/R1 = R4/R3`.

Uma escolha direta é `R1=R3` e `R2=R4`. A tensão na entrada não inversora é:

`V+ = (k*Vdac + Vload)/(1+k)`.

O ganho não inversor é `1 + R4/R3 = 1+k`. Logo:

`Vset = Vload + k*Vdac`.

Como o LT3083 segue aproximadamente a tensão de SET:

**`I ≈ (Vout - Vload)/Rs = k*Vdac/Rs`.**

Portanto, para corrente máxima `Imax` no comando máximo `Vdac_max`:

**`k = Imax*Rs/Vdac_max`.**

**`R1/R2 = R3/R4 = Vdac_max/(Imax*Rs)`.**

A conversão inversa usada pelo firmware é:

**`Vdac = I*Rs*(R1/R2)`.**

Essa equação vem da rede OPA197 do esquema; o ganho não é uma constante universal do LT3083.

## Circuito original

Com R1=R3=110 kohm, R2=R4=10 kohm e Rs=0,1 ohm:

`I = Vdac/1,1`; com Vdac=2 V, `Imax≈1,818 A`.

O firmware 0.4.0 preparado utiliza essa escala original e pedido máximo 1818 mA. Alterar resistores exige atualizar a escala e os limites do firmware; não basta aumentar o máximo do teclado da IHM.

## Aproximação de 3 A mantendo Rs=0,1 ohm

Para 3 A em 2 V:

`k = 3*0,1/2 = 0,15`, então `R1/R2 = 6,6666667`.

Mantendo R2=R4=10 kohm, o valor ideal é R1=R3=66,6667 kohm.

| R1 e R3 | R2 e R4 | Rs | Corrente ideal em 2 V | Conversão inversa |
|---|---|---|---|---|
| 110 kohm, original | 10 kohm | 0,1 ohm | 1,818 A | Vdac=1,1*I |
| 68 kohm | 10 kohm | 0,1 ohm | 2,941 A | Vdac=0,68*I |
| 66,5 kohm | 10 kohm | 0,1 ohm | 3,008 A | Vdac=0,665*I |
| 66,6667 kohm, ideal | 10 kohm | 0,1 ohm | 3,000 A | Vdac≈0,666667*I |

**68 kohm nos dois lugares é uma opção nominal simples para chegar perto de 3 A sem projetar acima de 3 A em 2 V.** Isso ainda depende de tolerâncias, capacidade térmica e área segura do LT3083. A alternativa 66,5 kohm ultrapassa ligeiramente 3 A no cálculo ideal e não deve ser tratada como margem gratuita.

Outra possibilidade é manter a rede 110k/10k e reduzir Rs para aproximadamente 0,060606 ohm. Isso também muda a escala, a sensibilidade a offsets e o dimensionamento do resistor; não foi adotado no firmware.

## Resistores, carga e dissipação

- As razões das duas redes precisam acompanhar-se. Preferir resistores de precisão com baixo coeficiente térmico e bom casamento; 0,1% ou uma rede casada é um ponto inicial de seleção, não garantia da precisão final.
- Em Rs=0,1 ohm a 3 A: queda de 0,3 V e dissipação `I²*Rs=0,9 W`. Selecionar potência com margem e derating para a temperatura real (por exemplo, avaliar 2 W ou mais), TCR e conexão de medição próxima aos terminais do resistor.
- O resistor R6=1 ohm desenhado como carga dissipa 9 W a 3 A; não confundir essa carga com Rs.
- Com IN=12 V, carga de 1 ohm e 3 A, `Vout_LT≈3,3 V` e a dissipação aproximada do regulador seria `(12-3,3)*3=26,1 W`. Com DUT de menor tensão, pode ser ainda maior.

O LT3083 tem proteção por área segura, limitação de corrente com foldback e limitação térmica. O datasheet informa redução do limite de corrente quando cresce a diferença entre entrada e saída. Portanto, dimensionar para 3 A pela rede de resistores não garante entregar 3 A com IN=12 V e carga de baixa tensão. Avaliar pré-regulação/redução de IN, tensão de VCONTROL, dissipador e condições reais de operação.

Referências: [datasheet fornecido](datasheets/Fonte%20LT3083.pdf), especialmente curvas de Current Limit e seções térmicas; [publicação oficial Analog Devices](https://www.analog.com/media/en/technical-documentation/data-sheets/3083fa.pdf).

## Estado da decisão

A necessidade de chegar próximo de 3 A foi registrada. Os valores 68k/10k/0,1 ohm são uma proposta de dimensionamento nominal; ainda não se alterou a escala do firmware nem se habilitou o DAC com base nessa proposta. Confirmar os valores que serão efetivamente montados antes da atualização do software.
