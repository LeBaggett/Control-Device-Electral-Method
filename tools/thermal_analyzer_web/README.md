# Thermal Analyzer web

Interface do firmware principal THERMA-2. O operador seleciona um ensaio
no histórico da Delta, confere o resumo e toca em **Gerar relatório**. O
Analyzer pede ao STM32 os dados do ensaio selecionado por Ethernet e
desenha as curvas. A opção **Imprimir / PDF** usa a função de impressão
do navegador. O fluxo não exige importar arquivos.

Para testar a apresentação sem placa, execute na raiz do repositório:

```powershell
python tools/thermal_analyzer_web/tests/preview.py
```

Abra http://127.0.0.1:8090/. Os dados demonstrativos são identificados
como simulados. O ponto de entrada da aplicação é `public/index.html`.

A integração do H753 deve servir o HTML e GET /api/report na mesma
origem. A configuração do IP vem da Delta. Veja o
[contrato de histórico e relatório](docs/HISTORICO_RELATORIOS.md) e o
[contrato de rede](../../fw/Control_Device_Electral_Method_MVP/Application/interfaces/NETWORK_IHM.md).
O Analyzer Python da POC permanece em `../thermal_analyzer`.
