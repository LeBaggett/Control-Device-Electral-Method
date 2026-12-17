# ADC da bancada F767

ADC1 canal 6 em PA6, 12 bits, 480 ciclos de amostragem e referência nominal
de 3,3 V. O TIM2 gera TRGO a 1 kHz após armar o ADC e o DMA circular.
O DMA2 Stream0 canal 0 usa duas metades de 32 amostras em SRAM1. As interrupções
publicam a metade concluída e o laço principal calcula média, mínimos, máximos e
tensão. A escala bruta é 0–4095, e cada bloco cobre 32 ms.

A rota /api/adc e g_adc_debug expõem dados e saúde da aquisição. Na IHM,
W40048 indica validade, W40049–W40051 mostram média/mínimo/máximo brutos, e
W40052 fornece a tensão em mV. O procedimento de validação fica no README da bancada.
