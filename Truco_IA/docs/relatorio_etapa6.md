# Relatório técnico — Etapa 6
Data: 18/12/2026

## Escopo e diagnóstico inicial
Base auditada: código e recursos da Etapa 5, não uma cópia sincronizada
do projeto Windows do usuário. O documento formal separado da Etapa 1
não foi recebido; preservam-se as decisões documentadas no código e nas
etapas anteriores. A análise inspecionou os nove módulos de produção,
os nove cabeçalhos, recursos gráficos, testes e scripts de compilação.
Os PNGs foram verificados com Pillow: mesa 1280x720 RGB, logotipo
2172x724 RGBA. Não são necessárias fontes externas (fonte da raylib).
Cada cabeçalho compila isoladamente com C11 e flags estritas (cabecalhos.log).
Não foi constatada dependência circular nem símbolo de produção ausente
na linkedição simulada. O arquivo tests/teste_raylib.c tem seu próprio main
e deve ser compilado separadamente. Os arquivos raylib_fake são um dublê
de testes intencional, não uma biblioteca de produção.
A pilha e o histórico usam vetores de capacidade fixa; o único estado
global da interface é privado ao módulo. O buffer estático de carta_nome
é consumido no modelo atual monothread; não há necessidade de refatorá-lo.
Nenhum problema crítico de lógica foi demonstrado nos testes disponíveis.
O executável real não pôde ser gerado: raylib.h ausente e MinGW não instalado.

## Fase A: auditoria e problemas
| ID | Problema observado | Arquivo/função | Gravidade | Situação |
|---|---|---|---|---|
| E6-01 | Segundo clique no mesmo ponto inferior após elevar carta não selecionava a jogada | interface.c/interface_processar_eventos | Média | Corrigido |
| E6-02 | Aposta de 12 desabilitava aumento mas ainda instruía aumentar | interface.c/controles | Baixa | Corrigido |
| E6-03 | Mensagem prometia próxima rodada mesmo quando segunda rodada encerrava a mão | interface.c/controles | Baixa | Corrigido |
| E6-04 | Compilação real bloqueada por ausência de raylib.h neste ambiente | ambiente, não código | Crítica para validação real | Pendente Windows |
| E6-05 | LeakSanitizer não conseguiu iniciar por restrição do ambiente | ambiente | Média para cobertura de QA | Pendente verificação real |

O log antes.log registra a execução dos testes anteriores, antes da correção.
reproducao_antes.log registra as três falhas de asserção com o código da
Etapa 5; cada teste foi executado separadamente. reproducao_depois.log
registra a mesma regressão após a correção. Não foi reescrito o projeto.

## Fases B, C, D e E: testes existentes
A linha de base aprovou os 10 executáveis de núcleo e IA e o teste de
interface headless, incluindo 16.000 comparações de cartas, todas as 40
viras, distribuição, empates e progressão de apostas. A simulação anterior
de 300 partidas com rodízio dos três perfis registrou 2.001 mãos e 23.960
passos. As frequências de pedidos por oportunidade confirmaram a ordenação
agressivo > estratégico > conservador no cenário de teste. O test_ia_etapa4
verifica decisões com sementes controladas, cartas públicas e comparação
após troca de cartas ocultas. Não há motivo demonstrado para alterar a IA.
O dublê de raylib verifica chamadas de desenho, eventos, tempos, recursos
simulados e privacidade; não prova renderização, GPU, áudio ou DLL reais.

## Fase F: correções
E6-01: a carta sobe 8 pixels quando selecionada (y=544 em vez de 552).
O clique na faixa y=669..676 podia deixar de acertá-la. O código testa
a região visual selecionada e a região original apenas para a carta
selecionada, mantendo a jogada única e o bloqueio fora da vez.
E6-02: utilizar a função pode_aumentar(j) existente para condicionar a
mensagem de instrução. Nenhuma alteração da negociação.
E6-03: usar mensagem neutra ("Aguarde a continuacao da partida.") até o
núcleo decidir se haverá nova rodada, resultado da mão ou fim de partida.
A regressão define uma distribuição controlada em que A vence as duas
primeiras rodadas e portanto não haverá terceira rodada.

Arquivos de produção: somente src/interface.c alterado.
Adicionados: tests/test_estabilidade.c, tests/test_regressao_interface.c,
testar_etapa6.ps1/.sh, testar_sanitizadores.sh, preparar_dist.ps1,
README.md e documentação/relatórios. Todos os demais .c, .h e PNG
da produção foram comparados byte a byte com a Etapa 5.
Sem mudanças de assinatura, heurísticas, regras, pontuação, layout ou assets.

## Fase G: estabilização e regressão
| Área | Antes | Depois |
|---|---|---|
| Cartas e manilhas | Passou | Passou |
| Baralho/pilha/distribuição | Passou | Passou |
| Empates/rodadas | Passou | Passou |
| Apostas/pontuação | Passou | Passou |
| Histórico | Passou | Passou |
| IA e informação imperfeita | Passou | Passou |
| interface headless anterior (30 partidas) | Passou | Passou |
| 3 casos de interface novos | Falharam | Passaram |
| Estabilidade 1.000 partidas | Não executado | Passou |
| 100 partidas na mesma janela simulada | Não executado | Passou |
| Compilação/execução raylib real | Bloqueado | Bloqueado |
Os 13 executáveis foram executados com GCC 14.2.0 (Debian) e C11,
-Wall -Wextra -Wpedantic -Werror. Ver regressao_depois.log.

### Simulação adicional de 1.000 partidas
- Semente 6026; posições/perfis iguais aos do jogo real.
- Quatro políticas de humano simulado (aceitar sempre, fugir, aumentar,
  política pseudoaleatória); não mede habilidade de pessoas reais.
- Reutiliza o mesmo EstadoJogo, verifica cada transição, conserva
  as 40 cartas (27 no monte, 1 vira, restantes nas mãos e no histórico).
- Confere histórico/rodadas, ordem de jogadores, pontuação, aumentos legais,
  restauração da vez e bloqueio após encerramento.
- 270 vitórias da dupla humana simulada, 730 adversária.
- 2.548 mãos ganhas por A, 3.742 por B e 2 empates.
- 7.747 pedidos, 1.136 contrapropostas, 4.221 aceitações, 3.526 recusas.
- 34.994 cartas jogadas, 64.507 transições, máximo de 153 por partida.
- Nenhuma partida ultrapassou o limite do teste.
- Os números podem variar no Windows porque rand() não é padronizado
  quanto à sequência entre implementações.
- Teste adicional de interface: 100 partidas consecutivas na mesma
  janela simulada, 24 vitórias e 76 derrotas, 100 reinícios, uma única
  carga de cada textura; duas liberações no fim. Resultado das duas
  equipes e limpeza dos dados foram verificados.

### Memória
GCC -fanalyzer nos 9 arquivos de produção, com cabeçalhos simulados para
os gráficos: sem diagnósticos (analise_estatica.log). Cinco executáveis
(test_nucleo, test_ia_etapa4, test_estabilidade, test_interface_fluxo,
test_regressao_interface) passaram com AddressSanitizer e
UndefinedBehaviorSanitizer. Tentativa com LSan (detect_leaks=1) bloqueada
pelo ambiente, ver limite_leaksanitizer.log. Reexecução
detect_leaks=0:halt_on_error=1, UBSAN_OPTIONS=halt_on_error=1.
Nenhum erro ASan/UBSan observado nesses cenários; isso não garante ausência
de vazamentos. Os recursos gráficos reais não foram medidos; os testes
verificam apenas chamadas simuladas de carregar e liberar texturas.

## Fase H: distribuição e limites
Tentativas reais de compilação antes/depois registradas nos dois logs
compilacao_real_*.log. Não foi possível abrir uma janela real ou gerar
truco.exe neste ambiente Linux. O script compilar_jogo.ps1 da Etapa 5
continua sendo o compilador de produção (não inclui tests).
preparar_dist.ps1 gera dist/TrucoIA após compilação bem sucedida e copia
imagens, executável, iniciar por jogar.bat e instruções. Consulta
importações PE com objdump, se disponível. Não inclui DLLs fictícias:
o grupo deve conferir a lista real, dependências transitivas e licenças
de redistribuição. Os scripts .ps1 não foram executados aqui, pois PowerShell
e MinGW estão ausentes. Completar o checklist Windows antes de apresentar.
