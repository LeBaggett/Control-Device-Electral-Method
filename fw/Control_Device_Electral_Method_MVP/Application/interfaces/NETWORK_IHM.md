# Configuração Ethernet pela IHM

A Delta guarda a configuração escolhida pelo operador e é a mestre Modbus.
O STM32 mantém o endereço efetivamente aplicado à Ethernet. A página do
Thermal Analyzer é servida pelo STM32 no endereço ativo. A configuração
inicial para bancada é 192.168.7.2/24, gateway 0.0.0.0.

A IHM lê a sequência, escreve os 12 octetos no formulário e incrementa a
sequência de confirmação ao final. O STM32 valida e congela o formulário.
O serviço de UART deve notificar o envio completo da resposta Modbus.
A aplicação chama `network_config_after_reply` no superloop para aplicar
IP, máscara e gateway juntos no adaptador LwIP. O próximo GET do Analyzer
usa o novo endereço. Em acesso por SSH, ajuste o destino remoto do túnel.

| Offset | DOPSoft | Acesso | Campo |
|---|---|---|---|
| 105–108 | W40106–W40109 | RW | IPv4 desejado, um octeto por palavra |
| 109–112 | W40110–W40113 | RW | Máscara desejada, um octeto por palavra |
| 113–116 | W40114–W40117 | RW | Gateway desejado, um octeto por palavra |
| 117 | W40118 | RW | Sequência de aplicação, incrementada módulo 65536 |
| 118 | W40119 | R | 0 repouso, 1 pendente, 2 aplicado, 3 inválido, 4 ocupado, 5 erro de aplicação |
| 119–122 | W40120–W40123 | R | IPv4 ativo |
| 123–126 | W40124–W40127 | R | Máscara ativa |
| 127–130 | W40128–W40131 | R | Gateway ativo |

Os endereços acima são reservados no contrato do **firmware principal**.
A bancada F767 usa o mapa publicado até o offset 104. A integração H753
deve expor os offsets 105–130, aguardar o término físico da transmissão da
resposta UART antes de chamar a aplicação de rede e publicar a versão
atualizada do mapa. O serviço recebe o estado de repouso do supervisor e
revalida esse estado ao aplicar. A IHM salva os valores confirmados e
reenvia a configuração na inicialização, antes de liberar a operação.
Se a IHM demorar a conectar, o STM32 inicia com o endereço de bancada.

A máscara aceita prefixos contíguos de /1 a /30. Gateway 0.0.0.0 é válido
em ligação direta. Quando informado, o gateway deve ser um endereço de
host da mesma sub-rede. Um comando repetido com a mesma sequência não
reaplica a configuração. A alteração não interfere em sessões ativas.
