# MAX471 — telemetria de corrente do MVP

- [Datasheet MAX471/MAX472, Maxim Integrated, Rev. 2, 12/1996](datasheets/MAX471-MAX472.pdf)
- [Página oficial da Analog Devices](https://www.analog.com/en/products/max471.html)

O MAX471 mede corrente no lado positivo da alimentação. A saída OUT fornece
a magnitude da corrente com escala nominal de 500 µA/A. Com um resistor
de 2 kΩ entre OUT e GND, a escala nominal é 1 V/A. A saída SIGN é separada.
A faixa de alimentação especificada é de 3 a 36 V e a faixa de medição chega
a ±3 A. Projete a faixa de OUT considerando a alimentação do sensor, a
margem de saída do MAX471 e a faixa do ADC.

A escala de 1 V/A produz 0,758 V para 758 mA e apenas 2 mV para 2 mA.
Com referência nominal de 3,3 V, a resolução do ADC de 12 bits da F767 é
cerca de 0,806 mV por código. O segundo sinal ocuparia cerca de dois a
três códigos. Esses valores são exemplos, pois a corrente e o circuito
de cada faixa no MVP ainda precisam ser confirmados.

O MVP usa um MAX471 no caminho comum. A corrente de medição e a de
aquecimento são comutadas. A aplicação identifica a fase pela comutação
e registra a corrente com o timestamp. Blocos que atravessam a comutação
ou o tempo de acomodação ficam fora das médias de cada fase. A avaliação em baixa
corrente deve medir ruído, offset e repetibilidade antes de usar a leitura
no cálculo do ensaio. O projeto prevê registrar corrente medida junto à
corrente de comando, com unidade, validade e identificação da fase.
