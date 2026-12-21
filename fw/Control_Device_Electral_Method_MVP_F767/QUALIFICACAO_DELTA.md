# Qualificação de lote | Banco de dados da Delta

O firmware assume que o banco da Delta guarda o cadastro e os resultados
individuais de K. Use a chave **lote + ID do part number + temperatura
máxima**. Cada registro filho contém o ID da peça e o K assinado.
A Delta é mestre Modbus da UART4. O F767 mantém em RAM a chave ativa.

## Carregar ao selecionar um lote ou após reiniciar

1. Com o equipamento em repouso, escreva lote em W40066, máxima em
   W40103 e ID do part number em W40173.
2. Leia os resultados aceitos desse cadastro no banco. Envie uma única
   escrita **FC16 a partir de W40182**, com 4 + 3 × quantidade palavras.
   O cabeçalho contém lote, part number, máxima em décimos de °C e
   quantidade de peças. Para cadastro novo, a quantidade é zero.
3. Cada peça ocupa três palavras. Envie ID da peça e K × 1000 como
   inteiro assinado de 32 bits, palavra baixa seguida da alta.
4. Após o eco FC16, consulte W40175–W40178 para contagem, dispersão,
   aptidão e K médio. O banco não escreve a aptidão diretamente.

O F767 rejeita chave diferente do cadastro, carga durante sessão,
resultados inválidos e peças duplicadas. A operação é atômica.
Para a mesma chave, uma resposta antiga não remove nem altera
resultados já aceitos pelo F767.

## Ler para gravar no banco

| DOPSoft | Dados |
| --- | --- |
| W40182–W40185 | Lote, ID do part number, máxima em 0,1 °C e quantidade |
| W40186–W40221 | Até 12 trios, ID da peça e duas palavras de K × 1000 |

Após aceitar uma calibração, leia o cabeçalho e os resultados em uma
única consulta FC03 e grave no banco pela chave e pelo ID da peça. Faça
essa gravação antes de trocar de cadastro ou desligar. O quadro completo
tem 40 palavras e o F767 aceita registros parciais e completos.
Não existe uma segunda cópia persistente no F767. A integração do banco
e a lógica de leitura e reenvio ainda precisam ser validadas na Delta.
