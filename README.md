# THERMA-2 | Control Device

A branch `bench-nucleo-f767zi` concentra o MVP em desenvolvimento para
NUCLEO-F767ZI (STM32F767ZIT6U). A POC STM32F407 permanece na
[tag v1.0.0-poc](https://github.com/LeBaggett/Control-Device-Electral-Method/releases/tag/v1.0.0-poc).
O desenvolvimento H753 tem sua própria branch.

| Referência | Conteúdo |
| --- | --- |
| [MVP F767](fw/Control_Device_Electral_Method_MVP_F767/README.md) | Build do firmware, TSP, dados e pendências |
| [Pinagem da shield](fw/Control_Device_Electral_Method_MVP_F767/PINOUT_SHIELD_F767_MVP.xlsx) | Conectores ST Morpho e máscaras dos relés |
| [Mapa DOPSoft](fw/Control_Device_Electral_Method_MVP_F767/MAPA_DOPSOFT_F767_MVP_W40221.xlsx) | Registradores do produto F767 |
| [IHM Delta](hmi/mvp/README.md) | Mockup, parâmetros seriais e integração do parceiro |
| [Bancada F767](fw/testbench/MVP_F767_Hardware_Bench/README.md) | Diagnóstico, simulação e base de drivers |
| [Escopo e validação](docs/mvp/README.md) | Arquitetura atual e critérios de aceite |

O alvo MVP compila com a potência bloqueada. O TSP na still air, o ADC/DMA
e a interface web estão implementados no firmware. Calibração de K depende
do retrofit implementar o contrato RS485 da estufa. O histórico persistente aguarda o projeto
DOPSoft gravar e responder às consultas. O conjunto ainda precisa de
validação elétrica e funcional em bancada.
