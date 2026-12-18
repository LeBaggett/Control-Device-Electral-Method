# Hardware do MVP

> A shield do alvo em uso é a NUCLEO-F767ZI. Veja as planilhas e a lista de verificações no [MVP F767](../../fw/Control_Device_Electral_Method_MVP_F767/README.md).

Dimensionamento do shield/placa de interface e fixture para a NUCLEO-H753ZI.

Estado: estrutura inicial criada em 26/10/2026.

Não há esquema ou PCB prontos. Três termopares, MAX485, nova fonte de corrente e aquecedor exigem dimensionamento. O N1040i tem uma entrada por instrumento; a solução dos três canais ainda precisa ser fechada.

## Subpastas

- [communication](communication/README.md)
- [fixture](fixture/README.md)
- [heater](heater/README.md)
- [power](power/README.md)
- [temperature](temperature/README.md)

## Manutenção

Implementações futuras devem manter as responsabilidades desta camada e atualizar este README com os arquivos efetivamente criados. Arquivos de outras gerações não devem ser copiados sem revisão de interfaces e premissas.
