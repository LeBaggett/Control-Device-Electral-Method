# Arquivamento de TSP na Delta

A extensão está disponível no alvo MVP F767. Os endereços legados do
mapa 4 continuam válidos. Os valores de 32 bits vêm com a palavra baixa
primeiro. Temperatura e K são assinados.

| DOPSoft | Acesso | Dado |
| --- | --- | --- |
| W40106 | R | 1 se existe ensaio concluído aguardando gravação |
| W40107–W40114 | R | ID da sessão, lote, fonte, corrente ajustada em mA, duração solicitada em s, K em °C/V, teto em décimos de °C, quantidade de amostras |
| W40115 | RW | Índice da amostra, de zero até quantidade menos um |
| W40116–W40117 | R | Tempo relativo em ms |
| W40118–W40119 | R | Tensão no DUT em mV e temperatura da estufa em décimos de °C |
| W40120–W40121 | R | Corrente medida em µA |
| W40122 | R | Fase, 1 medição ou 2 aquecimento |
| W40123 | R | Bits 0 amostra válida, 1 corrente disponível, 2 ponto HOT |
| W40124 | RW | Confirmação do ID gravado |
| W40125–W40126 | R | Atraso nominal da primeira captura e intervalo entre conversões em µs |

1. Quando W40106 indicar 1, leia os metadados e a quantidade.
2. Para cada índice, escreva W40115 e aguarde a confirmação Modbus.
   Leia W40115 a W40123 juntos e verifique o índice e o bit 0.
   Quando o bit 1 estiver zerado, armazene corrente como ausente.
3. Grave o registro completo na memória persistente da Delta e confirme
   que a gravação terminou. Em caso de falha ou perda de comunicação,
   retome a leitura sem confirmar o registro incompleto.
4. Confirme que W40106 segue em 1 e que W40107 segue com o mesmo ID.
   Escreva esse ID em W40124. A confirmação libera o próximo TSP.
   Evite reenviar confirmações antigas após reiniciar o F767. O ID
   da sessão é local ao boot e pode ser reutilizado após um reset.

O Analyzer do F767 lista a última sessão concluída por HTTP enquanto
ela está em RAM, inclusive após a confirmação. Após reiniciar, o
catálogo volta a ficar vazio. A
aplicação da Delta ainda precisa gravar os dados e disponibilizar uma
interface para o Analyzer listar e buscar os registros armazenados.
A temperatura registrada é da estufa. Ela não deve ser tratada como
temperatura da case para calcular Rθj-c.
