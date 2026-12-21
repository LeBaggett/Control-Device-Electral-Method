# Contratos entre sistemas

| Interface atual do MVP F767 | Referência |
| --- | --- |
| Delta mestre Modbus RTU pela UART4 | [Mapa DOPSoft](../../../fw/Control_Device_Electral_Method_MVP_F767/MAPA_DOPSOFT_F767_MVP_W40221.xlsx) |
| Arquivamento e resposta ao Analyzer | [Protocolo Delta](../../../fw/Control_Device_Electral_Method_MVP_F767/ARQUIVAMENTO_DELTA.md) |
| Shield e RS485 de sensores | [Pinagem F767](../../../fw/Control_Device_Electral_Method_MVP_F767/PINOUT_SHIELD_F767_MVP.xlsx) |

O Analyzer usa `/api/reports` para o último ensaio em RAM e
`/api/history` para consultar o histórico na Delta. Adicione o ID à rota
para buscar o detalhe. A consulta persistente depende da resposta do
projeto DOPSoft.
