# Gravação remota da bancada ADC — 2026-12-04

Operação autorizada pelo usuário no PC Windows do laboratório, via SSH. Não houve alteração do circuito físico nem aplicação de tensão de referência conhecida à entrada ADC.

## Firmware e gravação

- Projeto: `fw/testbench/MVP_H753_Hardware_Bench`, branch `mvp-stm32h753`, fontes do commit ADC `868b16d` (branch remota também contém a organização DOPSoft `fff0568`).
- Versão executada anteriormente: `0.2.8-hmi-9600`.
- Versão gravada: **0.3.0-adc-dma**.
- Binário recompilado a partir dos fontes do repositório; tamanho: 89.140 bytes. Compilação ARM sem erros; permaneceu o aviso existente de parâmetro não usado no BSP LAN8742.
- SHA-256 do binário: `2dc664f1ed6f3eac60240b350671150b2be513261367a42b90c49b9a17cfe94f`.
- STM32CubeProgrammer 2.20.0, SWD, NUCLEO-H753ZI reconhecida, revisão V, flash de 2 MB.
- Programação em 0x08000000, verificação de leitura concluída com sucesso e reset da MCU.

O repositório do laboratório foi selecionado para a branch MVP após verificar ausência de alterações locais. O arquivo binário e as ferramentas auxiliares ficaram fora do Git, em `C:\Users\CAIS\AppData\Local\CAIS-Remote\adc-20261204`.

## Backup anterior à gravação

Flash completa de 2.097.152 bytes, lida antes de programar, em:

`C:\Users\CAIS\AppData\Local\CAIS-Remote\adc-20261204\before-adc-flash-2MB.bin`

SHA-256: `5f779278b1ebb839d93cae8bd0a3a4350f123ed073ed3f85eb0d4ad83054fca3`.

O backup permite preparar um retorno à imagem anterior, caso necessário; ele não foi restaurado durante esta operação.

## Diagnósticos observados após o reset

| Serviço | Resultado do snapshot remoto |
|---|---|
| `/api/status` | Versão 0.3.0, link ativo, fatal_code=0, eth_error=0, dma_error=0, power_enabled=false |
| `/api/adc` | PA6, 16 bits, 1.000 amostras/s, phase=7, init_status=0, error=0, valid=1 |
| Fluxo ADC | 274 blocos publicados em aproximadamente 8,8 s; skipped_blocks=0 |
| NOVUS | Três nós 247/246/245 válidos e online, sem CRC/timeouts no snapshot |
| IHM | UART4 9600/8N1, mapa 2 inicializado; nenhum pedido recebido desde o reset no snapshot |

A leitura nominal de entrada apareceu em torno de 80 mV nesse instante. Como não foi confirmada uma tensão aplicada a PA6, esse valor não comprova Vf nem precisão. `valid=1` confirma dados recentes sem falha de aquisição; não confirma DUT conectado.

A evidência acima confirma gravação, retorno Ethernet e execução do ADC/DMA e dos serviços NOVUS. Não confirma calibração elétrica, estabilidade prolongada ou validação dos novos registradores na IHM. A IHM não fez consultas no intervalo observado.
