# Estufa | Contrato Modbus do retrofit

A estufa é escrava **244** no mesmo barramento dos três NOVUS.
O F767 é mestre e usa **115200 baud, 8N1**. A própria estufa mantém
o controle de temperatura e suas proteções. Os endereços abaixo são
offsets de holding registers, a partir de zero.

| Offset | Operação | Conteúdo |
| --- | --- | --- |
| 0–1 | FC16, escrever 2 palavras juntas | Alvo em décimos de °C e token de patamar não nulo |
| 2–5 | FC03, ler 4 palavras juntas | Estado, PV em décimos de °C (int16), token aceito, alvo aceito |
| 6 | FC06 | Token da coleta confirmada pelo F767 |
| 7 | FC06 | Token do patamar cancelado pelo F767 |

Estados: **1** aceito e estabilizando, **2** estável e liberado para
coleta, **3** falha, **4** coleta confirmada. Sem comando ativo, use 0. Ao receber FC16 válido,
registre alvo e token, envie a resposta Modbus e passe a indicar 1,
mesmo que o patamar anterior estivesse estável. A leitura de estado
deve devolver um conjunto coerente de estado, PV, token e alvo.
Somente sinalize 2 quando o próprio controlador considerar o novo
patamar estável. Se a condição cair, volte a indicar 1 ou sinalize
falha. O F767 exige também PV dentro de ±0,5 °C do alvo antes da coleta,
por configuração inicial.

Após a coleta, o F767 corta a corrente de medição e envia FC06 ao 6
com o token. A estufa confirma com o eco padrão do FC06 e publica
estado 4 para o mesmo token até aceitar um novo alvo. Depois de ler
o estado 4 via FC03, o F767 solicita o próximo ponto. A escrita de confirmação repetida precisa ser
idempotente. A confirmação não comanda o próximo alvo.

Em cancelamento ou falha, o F767 corta as fontes e tenta escrever o
token no 7. A estufa deve encerrar o patamar conforme sua política
local e responder ao cancelamento de forma idempotente. O corte e a
proteção física da estufa precisam funcionar localmente, inclusive
quando o barramento é desconectado.

O F767 tem timeout inicial de 10 min por patamar. Perda de resposta,
CRC inválido, falha reportada ou timeout encerram a calibração. O
timeout da estufa é independente do limite de aquecimento do TSP.
