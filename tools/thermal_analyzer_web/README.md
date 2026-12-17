# Thermal Analyzer web

Interface do firmware principal THERMA-2. Abra o catálogo no navegador,
selecione um ensaio concluído, confira as curvas e use **Gerar relatório /
PDF**. A consulta usa o banco de ensaios e é independente da IHM.

Para testar sem placa, execute na raiz do repositório:

```powershell
python tools/thermal_analyzer_web/tests/preview.py
```

Abra http://127.0.0.1:8090/. A prévia consulta um banco SQLite temporário
com dados simulados. O ponto de entrada é `public/index.html`.

O firmware principal precisa expor GET /api/reports e
GET /api/reports/{session_id} no IP do equipamento. Consulte o
[contrato de histórico](docs/HISTORICO_RELATORIOS.md) e o
[contrato de rede](../../fw/Control_Device_Electral_Method_MVP/Application/interfaces/NETWORK_IHM.md).
O Analyzer Python da POC permanece em `../thermal_analyzer`.
