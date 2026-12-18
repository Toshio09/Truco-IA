# Validação manual obrigatória — Windows

Preencha data, versão de GCC/raylib, arquitetura do compilador e nome do
responsável. Marque PASSOU, FALHOU ou NÃO TESTADO, com evidência (captura,
log ou descrição/reprodução). Os itens seguintes ainda não foram testados
na máquina do grupo.

| Nº | Ação de teste manual | Resultado esperado |
|---:|---|---|
| 1 | Compilar com GCC e raylib real | Sem erros nem avisos; bin/truco.exe novo |
| 2 | Abrir jogo a partir da raiz | Janela 1280x720, logo, mesa, menu |
| 3 | Clicar JOGAR | 0 x 0, quatro jogadores, três cartas por jogador e vira |
| 4 | Examinar cartas ocultas | Nenhum valor/naipe dos bots ou parceiro exposto |
| 5 | Selecionar uma carta, clicar novamente na borda inferior original | Uma carta exatamente jogada; histórico e mão atualizados |
| 6 | Selecionar e clicar JOGAR CARTA; clicar fora da vez | Só jogadas válidas; sem ação duplicada |
| 7 | Clicar e arrastar fora de um botão antes de soltar | Nenhuma ação disparada |
| 8 | Acompanhar três perfis e encerrar rodadas | Intervalo visual, janela responsiva, cartas visíveis e placar correto |
| 9 | Solicitar TRUCO, aceitar e fugir, testar aumentos até 12 | Valor anterior concedido em fuga; sem aumento acima de 12 |
| 10 | Ocorrer aposta de 12 com resposta humana | Mensagem Aceite ou fuja; aumento desabilitado |
| 11 | Encerrar mão nas 2 primeiras rodadas ou após empate | Resultado correto; nenhuma promessa de terceira rodada |
| 12 | Clicar CONTINUAR | Nova mão, vira, 3 cartas, rodada 1; placar preservado |
| 13 | Completar partida até alcançar/superar 12 | Vitória/derrota, placar final, jogo bloqueado |
| 14 | Clicar NOVA PARTIDA, repetir pelo menos 3 partidas | 0 x 0, mão 1, histórico e mensagens reiniciados |
| 15 | Fechar com SAIR e X/ESC | Fechamento normal, sem congelamento |
| 16 | Abrir menu sem imagens em cópia isolada | Fundo/texto alternativo, sem falha |
| 17 | Observar tamanho de janela, textos e botões em resolução real | Sem cortes, sobreposição inadequada ou elementos fora da tela |
| 18 | Executar dist/TrucoIA/jogar.bat em Windows compatível | Jogo abre sem erro de DLL; imagens carregam |
| 19 | Testar sanidade de memória no ambiente, se disponível | Registrar ASan/UBSan ou ferramenta disponível; não presumir ausência de vazamentos |

Prioridade para apresentação: itens 1–15 e 18. Havendo alguma falha,
registre a sequência de cliques, mensagem, placar, rodada, valor de
aposta e erro do terminal; reexecute os testes após corrigir.
