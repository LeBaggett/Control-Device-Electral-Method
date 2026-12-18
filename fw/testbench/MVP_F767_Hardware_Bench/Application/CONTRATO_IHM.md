# Contrato IHM — bancada F767, mapa 4

> O mapa 4 também é a base do MVP. Os endereços 0–104 foram
> preservados. Para as extensões atuais e as restrições de escrita
> em produção, use o [mapa DOPSoft e o contrato de arquivamento](../../../Control_Device_Electral_Method_MVP_F767/README.md).
> Os trechos sobre simulação e injeção de falha referem-se ao testbench.

A Delta é mestre Modbus RTU na UART4, estação 1, 9600, 8N1.
O STM32 executa a sessão no superloop. A perda da IHM, da Ethernet ou de
ambas preserva a sessão. Na reconexão, leia o estado e a última sequência
antes de liberar os comandos. Uma aprovação que dependa do operador
aguarda no estado Revisão.

A versão 0.5.1 executa o FSM com sinais e saídas simulados. O estágio
de potência está bloqueado. Adquirir ADC, termopares e corrente reais
pelas rotas de diagnóstico é independente do simulador. Parâmetros de
temperatura, tempos e corrente desta configuração são parâmetros de teste.

## Escrita e confirmação

Use o endereço DOPSoft W40001 + offset. Os offsets 0 a 63 preservam o layout
do mapa anterior. O offset 1 anuncia mapa 4. O offset 2 reporta a versão
do firmware (0x0502 para 0.5.2).
A leitura aceita FC03/FC04 com até 64 palavras por requisição. A escrita
aceita FC06 ou FC16 de uma única palavra nos offsets autorizados.

1. Leia 75–87 para sincronizar o formulário e o estado.
2. Configure os parâmetros e o código nos offsets 64–74. Para ensaio ou
   calibração K, escreva o teto do lote no offset 102 (W40103) antes de
   confirmar. Exemplo de escala: 85 °C corresponde a 850.
3. Escreva o próximo número em 75 por último (sequência atual + 1, módulo 65536).
4. Leia 75–79. A sequência reconhecida e o retorno indicam que o pedido foi
   processado. A conclusão do procedimento é indicada pelo resultado.
5. Em caso de resposta perdida, repita o mesmo número. A repetição retorna
   o resultado anterior sem repetir o comando.

A bancada usa um único mestre para o formulário. Na parada, escreva STOP em
64 e confirme com a próxima sequência. A calibração em revisão ocupa a sessão
até aprovação, descarte ou parada.

| Offset | Acesso | Campo ou unidade |
|---|---|---|
| 64 | RW | Código do comando |
| 65 | RW | ID numérico do lote, maior que zero |
| 66 | RW | Fonte 1 ou 2 |
| 67 | RW | Corrente declarada em mA |
| 68 | RW | Duração de aquecimento em segundos |
| 69 | RW | K manual assinado em °C/V. Zero usa o K aceito para o lote |
| 70–72 | RW | Temperatura inicial, final e passo em décimos de °C (passo positivo) |
| 73–74 | RW | Canal de termopar 1–3 e referência assinada em décimos de °C |
| 75 | RW | Sequência de confirmação e última sequência processada |
| 76 | R | Retorno: 0 sem pedido, 1 aceito, 2 estado incompatível, 3 parâmetros inválidos |
| 77 | R | Estado da sessão |
| 78 | R | Operação: 0 nenhuma, 1 TSP, 2 fator K, 3 offset de sensor |
| 79 | R | Resultado: 0 vazio, 1 andamento, 2 completo, 3 cancelado, 4 falhou, 5 aplicado em RAM, 6 descartado |
| 80 | R | Código de falha |
| 81–83 | R | ID da sessão, número de amostras, pontos de calibração coletados |
| 84 | R | Proposta assinada. °C/V para K ou décimos de °C para offset |
| 85 | R | Simulação ativa (1) |
| 86–87 | R | Último lote aceito e K assinado em °C/V |
| 88–89 | R | Timestamp de amostra relativo à sessão em ms, palavra baixa primeiro |
| 90–91 | R | Vf em mV e temperatura assinada em décimos de °C |
| 92–93 | R | Corrente em µA, palavra baixa primeiro |
| 94–95 | R | Fase da amostra (1 medição, 2 aquecimento) e validade da seleção |
| 96 | RW | Índice de amostra a consultar, começando em 0 |
| 97 | RW | Injeção de falha da simulação: 0 limpar, 1 termopar, 2 estufa, 3 ADC, 4 DAC |
| 98–99 | R | R² × 10000 e maior resíduo absoluto em µV |
| 100–101 | R | Tempo da comutação relativo à sessão em ms, palavra baixa primeiro |
| 102 | RW | Teto do lote cadastrado, em décimos de °C |
| 103 | R | Teto aplicado, congelado no início da sessão |
| 104 | R | Comandos simulados. Bit 0 relé de ativação, bit 1 MOSFET em aquecimento, bits 2–3 fonte |

Comandos: 1 START_TSP, 2 STOP, 3 START_K, 4 ACCEPT_K, 5 DISCARD_K,
6 PREVIEW_SENSOR_OFFSET, 7 ACCEPT_SENSOR_OFFSET, 8 ACK_FAULT,
9 DISCARD_SENSOR_OFFSET.

Estados: 0 repouso, 1 preparar, 2 Vf inicial, 3 aquecer, 4 comutar,
5 capturar, 6 estabilizar, 7 medir ponto, 8 revisar, 9 falha,
10 selecionar fonte, 11 aguardar acomodação do relé.
Falhas do FSM: 16 armazenamento da sessão esgotado, 17 ajuste inválido,
18 teto do DUT atingido.
Falhas injetadas usam os códigos 1–4. Para reconhecer a falha, limpe a injeção
e envie ACK_FAULT. Um novo início exige novo comando.

## Ethernet e retenção

GET /api/session devolve o estado atual em JSON. GET /api/session.csv exporta
as amostras da sessão em RAM, com timestamps e fase. Cada linha indica
simulação. A sessão sobrevive à desconexão enquanto a placa permanecer
alimentada e é substituída ao iniciar uma nova sessão. O K aceito fica
associado a um lote em RAM e o offset aceito fica em RAM por canal. A
IHM mantém os usuários e lotes salvos. Para persistir o K por lote, a
IHM salva o valor aceito junto ao cadastro e reenvia o valor com o lote
quando iniciar uma sessão posterior. O STM32 mantém uma cópia ativa
durante toda a sessão, inclusive durante desconexões.

A versão de potência requer o circuito de acionamento e seus retornos, o
perfil de captura TSP, limites por fase, intertravamentos e armazenamento
definidos e validados. O teste de bancada permite exercitar o protocolo
e a sequência sem essas dependências.
