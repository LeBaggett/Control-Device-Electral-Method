# Bancada temporária THERMA-2 — NUCLEO-F767ZI

- [MAX471, estufa e lista de corrente no DOPSoft](TESTBENCH_DOPSOFT_SENSORES.md)

> Este diretório contém o testbench e os drivers compartilhados com o alvo
> [MVP F767](../../Control_Device_Electral_Method_MVP_F767/README.md).
> Os exemplos e planilhas antigas abaixo descrevem revisões de bancada.
> Para a shield e o DOPSoft atuais, use as planilhas no diretório do MVP.

Port do testbench H753 para STM32F767ZIT6U, placa MB1137. O hardware de destino do
firmware principal continua sendo a NUCLEO-H753ZI. Esta bancada mantém Ethernet,
NOVUS, IHM e ADC/DMA. Relés e aquecedor permanecem fora do teste. O DAC da fonte 2
fica bloqueado na compilação e PA4 permanece sem configuração de saída.

A versão 0.5.2 integra supervisor, ensaio TSP, calibração K e offset
em modo simulado. Edite a pinagem, as opções de hardware e os parâmetros
de bancada em [bench_config.h](Application/bench_config.h).
O [contrato IHM](Application/CONTRATO_IHM.md) descreve sequência, registradores,
estado, falhas e exportação da sessão por Ethernet.
O painel web Fontes de corrente mostra o pedido da sessão, o seletor, o
estado comandado do relé e do MOSFET e a leitura do MAX471. A operação
segue pela IHM. Consulte a [documentação do painel](Application/ui/README.md).

Planilhas de integração: [Pinout da shield F767/H753](PINOUT_SHIELD_F767_H753.xlsx) e
[Endereços da IHM](ENDERECOS_IHM_MAPA4.xlsx).

A sessão recebe da IHM o teto do DUT em W40103 antes da confirmação por
sequência. O valor ativo fica congelado até o fim da sessão. Na sequência
simulada, o relé de ativação fica aberto durante a seleção da fonte.
O MOSFET começa em medição, passa para aquecimento após o Vf inicial
e volta para medição antes da captura TSP. Parada, falha e fim retiram
o comando de potência.

Os tempos iniciais no header são 100 ms para abertura do relé de
ativação, 100 ms após selecionar a fonte e 100 ms após ativá-la.
O alvo inicial entre a comutação do MOSFET e a primeira captura é 30 µs,
herdado da POC. O simulador arredonda essa espera ao tick de 1 ms.
A captura física em microssegundos requer disparo de ADC por timer e
verificação no circuito.

## Ligações

| Função | Pino do STM32 | Conector na F767ZI |
|---|---|---|
| NOVUS TX do STM32 | PD5, USART2 AF7 | CN9 pino 6 |
| NOVUS RX do STM32 | PD6, USART2 AF7 | CN9 pino 4 |
| IHM TX do STM32 | PD1, UART4 AF8 | CN9 pino 27 |
| IHM RX do STM32 | PD0, UART4 AF8 | CN9 pino 25 |
| Vf | PA6, ADC1 canal 6 | CN7 pino 12 (D12) |
| DAC da fonte 2, reservado | PA4, DAC canal 1 | CN7 pino 17 (D24) |
| DAC da estufa, reservado | PA5, DAC canal 2 | CN7 pino 10 (D13) |
| Seleção de resistores da fonte 1, bits 0 a 2 | PD11, PD12, PD13 | CN10 pinos 23, 21, 19 |
| Comutação medição/aquecimento | PD14 | CN7 pino 16 (D10) |
| Habilitação de corrente do DUT | PD15 | CN7 pino 18 (D9) |
| Seleção da fonte 1/2 | PD10 | CN12 pino 65 (ST Morpho) |
| GND dos conversores | GND | CN9 pino 12 |
| Retorno analógico | AGND | CN10 pino 3 |
| Ethernet | PHY integrado LAN8742A | RJ45 CN14 |
| Gravação SWD | ST-LINK integrado | USB ST-LINK |

TX e RX na tabela são vistos pelo STM32. Use os conversores de direção automática
e confira os níveis no lado TTL. PD4 fica sem conexão no modo automático.
Os LEDs são LD1 verde PB0, LD2 azul PB7 para link e LD3 vermelho PB14.

PD10–PD15 são reservas de pinagem do estágio de potência. Os níveis ativos,
a combinação de resistores para cada passo e a escala analógica da
estufa serão definidos pelo circuito. A estufa recebe comando analógico
sem retorno dedicado. O controle deve usar a temperatura do termopar de
referência. As reservas permanecem sem acionamento nesta bancada.

O RMII usa PA1, PA2, PA7, PC1, PC4, PC5, PG11, PG13 e PB13. Deixe JP6 e JP7
na posição de Ethernet e mantenha PA7/PB13 livres de outras funções.
O ST-LINK apresenta a COM20 como VCP, ligada por padrão à USART3 (PD8/PD9).
O firmware usa USART2 e UART4 para Modbus. A gravação usa a interface SWD do
mesmo ST-LINK.

## Compare as placas

| Característica | NUCLEO-H753ZI | NUCLEO-F767ZI |
|---|---|---|
| Família | STM32H7 | STM32F7 |
| Núcleo | Cortex-M7, até 480 MHz | Cortex-M7, até 216 MHz |
| Clock usado pelo testbench | 400 MHz | 168 MHz |
| Flash | 2 MB | 2 MB |
| RAM de dados | Até 1 MB | 512 KB |
| ADC Vf | 16 bits, canal 3, TIM6 | 12 bits, canal 6, TIM2 |
| DMA | DMAMUX, SRAM AXI/D2 conforme periférico | Canais fixos, buffers em SRAM1 |
| DAC | 12 bits | 12 bits |
| D-cache | Desligado no testbench | Desligado no testbench |

Na F767, ADC1 usa DMA2 Stream0 canal 0, USART2 RX usa DMA1 Stream5 canal 4 e
UART4 RX usa DMA1 Stream2 canal 4. A taxa de ADC continua em 1 kS/s. Os registradores
Modbus preservam o mesmo endereço para Vf em mV e os registros brutos passam
a representar a escala 0–4095.

## Compilar

Na pasta deste README, com Python, Git e ARM GCC instalados:

```powershell
python tools/fetch_dependencies.py
python tools/build.py
```

O build usa versões fixas do HAL e CMSIS Device F7, baixadas em Build/vendor.
CMSIS Core, LwIP e o driver LAN8742 são compartilhados com o projeto de bancada H753.
O binário e o ELF são gerados em Build/. Para compilar com dependências já
disponíveis em outro local, passe o diretório com hal/ e device/ a tools/build.py.

## Operação de bancada

- Ethernet do computador em 192.168.7.1/24, sem gateway nessa interface. A página
  está em http://192.168.7.2/ e as rotas de diagnóstico são /api/status, /api/n1040,
  /api/hmi, /api/adc e /api/source2.
- NOVUS em 115200, 8N1, endereços 247, 246 e 245. STM32 é o mestre.
- Delta em 9600, 8N1, estação 1. O STM32 é o escravo e fornece o [mapa 4](Application/CONTRATO_IHM.md), com os 64 primeiros offsets preservados.
  O objeto Vf segue em W40052. O bloqueio da fonte 2 permanece ativo.
- Teste Vf com uma tensão DC conhecida e medida entre PA6 e AGND. A conversão usa
  referência nominal de 3,3 V. Compare a leitura local com multímetro, sobretudo
  com a IHM acesa e apagada. O ADC entrega médias de 32 amostras com mínimos e
  máximos para investigação de interferência.

## Teste opcional de telemetria de corrente

Habilite a aquisição com
`$env:BENCH_CURRENT_ADC_ENABLED='1'` antes de executar o build. O padrão
preserva a aquisição de Vf com um canal. Com a opção ativa, cada disparo
do TIM2 adquire Vf em PA6 e o OUT do MAX471 em PA3 (CN9 pino 1). O MAX471
fica no caminho comum às correntes comutadas de medição e aquecimento.
Confira a tensão e o retorno antes de ligar o OUT à entrada analógica.

A rota `/api/current` informa média bruta, mV e corrente em µA do sensor comum.
A fase fica nula na bancada, que apenas observa o sinal. Configure
`BENCH_CURRENT_UV_PER_A` e `BENCH_CURRENT_ZERO_UV` em
`bench_config.h` a partir da sensibilidade e do offset aferidos. O
campo `ua` fica nulo se a escala ainda estiver zerada, a aquisição
estiver inválida ou houver amostra no topo da escala. `samples_valid`
refere-se à aquisição ADC. A detecção de sensor desconectado exige
verificação específica do hardware.

Consulte as [notas sobre o MAX471](../../../docs/mvp/TELEMETRIA_MAX471.md).

## Thermal Analyzer com ensaio de demonstração

Em 0.5.3, a rota `/analyzer` apresenta o catálogo do Thermal Analyzer.
O ensaio simulado **900001** (lote DEMO-01) vem gravado no firmware.
Ele permanece disponível após reset e está separado das sessões que
o FSM executa em RAM. Abra a rota, selecione o ensaio, confira as curvas
e use **Gerar relatório / PDF**. O diagnóstico de bancada continua em /.

O catálogo `/api/reports` e o detalhe `/api/reports/900001` usam os mesmos
campos previstos para o Analyzer principal. A bancada só publica a
amostra fictícia concluída, sem comandos de potência ou acesso à IHM.
Para atualizar os recursos embarcados, execute `python tools/embed_web.py`
antes de compilar. A página de demonstração é uma cópia do Analyzer
principal para este teste.

## Verificação nesta placa

O binário 0.4.4-f767-bench foi gravado e verificado via ST-LINK. Após o reset,
o SWD mostrou o laço principal ativo a 168 MHz, sem falha fatal, e contadores
de ADC/DMA avançando sem erro. A página e as cinco rotas de diagnóstico
responderam na ligação Ethernet direta. Sessões repetidas de leitura HTTP
do ADC retornaram amostras válidas no formato de 12 bits.

A comparação da tensão com uma referência conhecida e os testes de comunicação
com os três NOVUS e a IHM ainda precisam ser feitos com esses sinais ligados.
Durante a verificação, os NOVUS não responderam às consultas e a IHM não
enviou requisições válidas. O DAC permaneceu bloqueado.

## Referências

- [UM1974 — Nucleo-144 MB1137](https://www.st.com/resource/en/user_manual/dm00244518-stm32-nucleo-144-boards-mb1137-stmicroelectronics.pdf)
- [STM32F767ZI](https://www.st.com/en/microcontrollers-microprocessors/stm32f767zi.html)
- [STM32H753ZI](https://www.st.com/en/microcontrollers-microprocessors/stm32h753zi.html)
