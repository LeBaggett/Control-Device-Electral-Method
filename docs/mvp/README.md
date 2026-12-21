# MVP THERMA-2 | Arquitetura e estado atual

O alvo em uso é a NUCLEO-F767ZI. O STM32 roda em superloop, com
aquisição e comunicação atendidas por timers, DMA e interrupções.
A Delta é mestre Modbus da UART4. O STM32 é mestre da USART2 no
barramento dos NOVUS e serve o Thermal Analyzer por Ethernet.

| Frente | Implementação e pendência |
| --- | --- |
| NOVUS | 247 (case do DUT), 246 e 245 consultados em sequência. A validade de cada canal é publicada separadamente. |
| TSP | DUT na still air. O NOVUS 247 protege pelo teto enviado pela Delta, com tolerância inicial de +1,0 °C limitada pelo teto absoluto. |
| Vf e comutação | PD14 em HIGH para medição e LOW para aquecimento. TIM2 aciona ADC1/DMA, com 30 µs nominais até a primeira conversão e 32 amostras na janela. Medir os tempos reais em bancada. |
| Fonte 1 | Banco de oito relés, 250 a 2000 mA em passos de 250 mA. Relés ativos em HIGH; selecionar a fonte antes de alimentar. |
| Fonte 2 | LT3083, comando nominal por DAC PA4. Limites de firmware de 2 V e 1818 mA. Conferir a escala elétrica. |
| Corrente | MAX471 compartilhado em PA3. Registra blocos estabilizados de medição e aquecimento. Sensibilidade e zero ainda precisam de calibração. |
| Calibração K | Executada na estufa. O F767 solicita cada alvo ao escravo 244, aguarda a indicação de equilíbrio, coleta Vf e confirma a coleta. Falta validar com o retrofit. |
| Analyzer | Interface do F767 com último ensaio em RAM e consultas ao histórico da Delta. Gravação e resposta do histórico dependem do DOPSoft. |
| Perda de comunicação | A rotina de ensaio é local ao STM32. A perda da Delta e da Ethernet não é comando de parada. Falhas críticas e parada explícita cortam as fontes. |

## Validação pendente

1. Conferir pinagem, níveis e sequência dos MOSFETs e relés com a potência bloqueada.
2. Verificar as oito faixas da fonte 1 e a escala da fonte 2 com carga de teste.
3. Calibrar o MAX471 e medir a acomodação de Vf e a borda de disparo do ADC.
4. Rodar TSP completo na still air e verificar atuação por limite, perda de sensor e parada.
5. Validar o contrato Modbus da estufa com o retrofit e qualificar um lote de 12 DUTs.
6. Gravar ensaio pela Delta, reiniciar o F767 e recuperar o resultado no Analyzer.

## Referências

- [Firmware, build e planilhas](../../fw/Control_Device_Electral_Method_MVP_F767/README.md)
- [Integração com a Delta](../../hmi/mvp/README.md)
- [Histórico da Delta](../../fw/Control_Device_Electral_Method_MVP_F767/ARQUIVAMENTO_DELTA.md)
- [MAX471](TELEMETRIA_MAX471.md) e [fonte 2](FONTE_2_LT3083.md)
- [Planejamento inicial do H753](PLANEJAMENTO_INICIAL_H753.md)
