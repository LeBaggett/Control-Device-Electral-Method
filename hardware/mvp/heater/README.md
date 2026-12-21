# Aquecedor externo

> A estufa é escrava 244 na USART2/RS485. O F767 solicita patamares e confirma a coleta. A estufa controla o aquecimento. Veja o [contrato do retrofit](../../../fw/Control_Device_Electral_Method_MVP_F767/PROTOCOLO_ESTUFA_RS485.md).

Requisitos e interface de potência do aquecedor comandado pelo STM32.

Estado: estrutura inicial criada em 26/10/2026.

Modelo, tensão, potência, faixa e necessidade de resfriamento ainda em aberto. Não definir atuador antes desses requisitos.

## Manutenção

Implementações futuras devem manter as responsabilidades desta camada e atualizar este README com os arquivos efetivamente criados. Arquivos de outras gerações não devem ser copiados sem revisão de interfaces e premissas.
