# Firmware oficial do MVP - STM32H753

O build usa a plataforma NUCLEO-H753ZI do testbench como base compartilhada
para startup, linker, HAL, Ethernet, Modbus e ADC. O alvo do MVP incorpora
o Thermal Analyzer na raiz HTTP e mantém as saídas de potência bloqueadas.

Execute `python fw/Control_Device_Electral_Method_MVP/build.py` a partir da
raiz do repositório. O ELF e o BIN são gerados na pasta `Build/` deste alvo.
O projeto de bancada continua com seu próprio build e sua página de diagnóstico.

O catálogo de produção responde vazio até a integração do armazenamento.
A rotina real de calibração/TSP, o acionamento e a proteção dos atuadores,
a troca de IP pela IHM em execução e o histórico persistente continuam
pendentes no alvo H753. A prévia local do Analyzer fornece dados simulados.

## Subpastas

- [Application](Application/README.md)
- [Core](Core/README.md)
- [Drivers](Drivers/README.md)
- [LWIP](LWIP/README.md)
- [Middlewares](Middlewares/README.md)

## Manutenção

Implementações futuras devem manter as responsabilidades desta camada e atualizar este README com os arquivos efetivamente criados. Arquivos de outras gerações não devem ser copiados sem revisão de interfaces e premissas.
