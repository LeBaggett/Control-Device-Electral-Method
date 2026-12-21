# IHM Delta DOP-107BV | MVP F767

A Delta é mestre Modbus RTU no COM1. O F767 responde no endereço 1
pela UART4, com PD1/TX, PD0/RX e 9600 baud em 8N1.

| Material | Uso |
| --- | --- |
| [Mockup v0.5](screens/THERMA-2_IHM_metodo_eletrico_previa_v0.5.html) | Referência visual do projeto nativo |
| [Mapa do DOPSoft](../../fw/Control_Device_Electral_Method_MVP_F767/MAPA_DOPSOFT_F767_MVP_W40221.xlsx) | Endereços, tipos, permissões e comandos |
| [Arquivamento e consulta](../../fw/Control_Device_Electral_Method_MVP_F767/ARQUIVAMENTO_DELTA.md) | Como gravar e responder às consultas do Analyzer |
| [Contrato de sessões](../../fw/testbench/MVP_F767_Hardware_Bench/Application/CONTRATO_IHM.md) | Comandos, estados e resultados |
| [Projeto e tela de bancada](dopsoft/README.md) | Materiais anteriores de diagnóstico |

O parceiro responsável pelo DOPSoft implementa as telas e a rotina de
gravação e recuperação do histórico. O Analyzer acessa o F767 pela rede.
O F767 posta os pedidos no Modbus e a Delta responde como mestre,
independentemente da tela aberta. A cópia em RAM do último TSP pode ser
consultada sem a rotina de histórico da Delta.

O mockup é uma referência HTML. A revisão e a transferência do projeto
nativo do DOPSoft ficam com o parceiro.
