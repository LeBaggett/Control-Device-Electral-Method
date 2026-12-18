# Protocolo da IHM

> Referência da bancada original. Para o firmware e o mapa em uso, consulte a [integração atual da Delta](../README.md).

> **Revisão 0.4.0 / mapa 3:** a descrição anterior de somente leitura foi estendida para aceitar comandos somente em W40059/W40060. Os demais dados permanecem somente leitura. Consultar [guia da fonte 2](../dopsoft/FONTE_2_CORRENTE.md) para objetos, escala, bloqueio inicial e limitações. Este documento preserva o histórico da primeira tela.

IHM mestre Modbus RTU, STM32 escravo 1, UART4 PD1/PD0 a 9600/8N1 com conversor automático. Canal independente dos NOVUS. A implementação da bancada é somente leitura FC03/FC04, sem comandos de potência.

Mapa canônico: [holding-registers.csv](../screens/bench/holding-registers.csv). Objetos e convenção de endereços: [tela de bancada](../screens/bench/README.md). Código em Application/hmi_service.c, modbus_slave.c e hmi_uart.c da MVP_H753_Hardware_Bench. Modificações no mapa exigem versionamento e atualização conjunta da tela.

## Para o responsável pelas telas

Começar pelo [Guia de telas DOPSoft](GUIA_TELAS_DOPSOFT.md). Ele publica o contrato de leitura e os exemplos necessários para acrescentar páginas sem acessar ou alterar o firmware. Usar junto do CSV de registradores referenciado no guia.
