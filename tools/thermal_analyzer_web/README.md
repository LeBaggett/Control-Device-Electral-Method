# Thermal Analyzer Web

Nova interface acessada por Ethernet no navegador, mantendo as funções analíticas da aplicação Python como referência.

O ponto de entrada é `public/index.html`. Abra o HTML no navegador para
carregar um CSV de sessão local, ou sirva-o no próprio equipamento para
ler uma sessão por Ethernet. A página funciona sem CDN.

Esta primeira versão lê o CSV nativo de sessão do MVP e mostra Vf,
temperatura, corrente e ΔT quando há K e Vf inicial válidos. Permite
baixar o CSV e imprimir a análise ou salvar em PDF pelo navegador.
Dados simulados são identificados. Os formatos legados, a regressão
completa e os cálculos de resistência térmica do Analyzer Python
ainda precisam de integração.

## Organização

`src/domain` contém cálculos puros; `src/services` recebe dados do dispositivo; `src/state` mantém a sessão; `src/pages` e `src/components` apresentam telas e gráficos; `public` reúne recursos estáticos locais.

O Analyzer Python da POC permanece em `../thermal_analyzer`. A página
do firmware principal será servida em GET / e consulta GET /api/session
e GET /api/session.csv na mesma origem. O endpoint JSON informa a sessão,
o indicador `simulated` e o resultado `outcome`. O CSV fornece as
colunas `session,lot,mode,simulated,k_c_per_v,elapsed_ms,phase,vf_mv,temp_tenths,current_ua`.
Fases 1 e 2 são medição e aquecimento. O firmware H753 ainda deve ligar
essas rotas ao LwIP e à sua sessão.

O IP do equipamento é configurado na IHM. O navegador abre o Analyzer no
endereço ativo do STM32 e usa rotas relativas. Consulte o
[contrato Ethernet da IHM](../../fw/Control_Device_Electral_Method_MVP/Application/interfaces/NETWORK_IHM.md).

Não depender de CDN para a operação básica. Testar equivalência numérica entre os cálculos portados e os exemplos do Analyzer. Nenhum estado do navegador deve comandar diretamente o instante de captura do ADC.

## Subpastas

- [docs](docs/README.md)
- [public](public/README.md)
- [src](src/README.md)
- [tests](tests/README.md)

## Manutenção

Implementações futuras devem manter as responsabilidades desta camada e atualizar este README com os arquivos efetivamente criados. Arquivos de outras gerações não devem ser copiados sem revisão de interfaces e premissas.
