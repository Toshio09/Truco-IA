#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "baralho.h"
#include "cartas.h"
#include "historico.h"
#include "jogo.h"
#include "pilha.h"
#include "regras.h"

enum { EMPATE = -1, A = EQUIPE_A, B = EQUIPE_B, RODADAS = 3 };

static void registrar_unica(bool vistas[OUROS + 1][TRES + 1], Carta c)
{
    assert(c.valida);
    assert(carta_criar(c.valor, c.naipe).valida);
    assert(!vistas[c.naipe][c.valor]);
    vistas[c.naipe][c.valor] = true;
}

/* Exercita as 40 cartas e todos os pares sob cada uma das dez manilhas. */
static void testar_cartas(void)
{
    Baralho b;
    baralho_inicializar(&b);
    assert(b.quantidade == TOTAL_CARTAS);
    bool vistas[OUROS + 1][TRES + 1] = {{false}};
    for (int i = 0; i < b.quantidade; i++)
        registrar_unica(vistas, b.cartas[i]);

    for (int n = PAUS; n <= OUROS; n++)
        for (int v = QUATRO; v <= TRES; v++) {
            assert(vistas[n][v]);
            assert(regras_identificar_manilha(carta_criar((ValorCarta)v, (Naipe)n))
                   == (ValorCarta)(v == TRES ? QUATRO : v + 1));
        }

    for (int m = QUATRO; m <= TRES; m++)
        for (int i = 0; i < TOTAL_CARTAS; i++)
            for (int j = 0; j < TOTAL_CARTAS; j++) {
                Carta c = b.cartas[i], d = b.cartas[j];
                /* Oraculo independente: enum cresce na forca comum;
                   manilhas acima das comuns, paus mais forte que ouros. */
                int fc = c.valor == (ValorCarta)m ? 10 + OUROS - (int)c.naipe : (int)c.valor;
                int fd = d.valor == (ValorCarta)m ? 10 + OUROS - (int)d.naipe : (int)d.valor;
                int esperado = (fc > fd) - (fc < fd);
                assert(regras_comparar_cartas(c, d, (ValorCarta)m) == esperado);
            }

    Carta invalida = {.valor=(ValorCarta)99, .naipe=PAUS, .valida=true};
    assert(!carta_igual(invalida, invalida));
    assert(regras_comparar_cartas(invalida, b.cartas[0], SETE) == 0);
    puts("OK cartas e manilhas: 40 combinacoes, 40 viras, 16000 comparacoes");
}

static void testar_baralho(void)
{
    Baralho b;
    baralho_inicializar(&b);
    bool mudou = false;
    Baralho original = b;
    baralho_embaralhar(&b);
    for (int i = 0; i < TOTAL_CARTAS; i++)
        if (!carta_igual(b.cartas[i], original.cartas[i]))
            mudou = true;
    assert(mudou);

    Pilha p = {0};
    pilha_inicializar(&p);
    assert(baralho_carregar_monte(&b, &p));
    Carta topo;
    assert(pilha_top(&p, &topo));
    assert(carta_igual(topo, b.cartas[TOTAL_CARTAS - 1]));
    assert(pilha_tamanho(&p) == TOTAL_CARTAS);
    Baralho duplicado = b;
    duplicado.cartas[0] = duplicado.cartas[1];
    assert(!baralho_carregar_monte(&duplicado, &p));
    assert(pilha_tamanho(&p) == TOTAL_CARTAS);
    duplicado = b;
    duplicado.cartas[0].valor = (ValorCarta)99;
    assert(!baralho_carregar_monte(&duplicado, &p));

    Jogador jogadores[TOTAL_JOGADORES] = {0};
    assert(baralho_distribuir(&p, jogadores));
    assert(pilha_tamanho(&p) == 28);
    assert(!baralho_distribuir(&p, jogadores));
    bool vistas[OUROS + 1][TRES + 1] = {{false}};
    for (int j = 0; j < TOTAL_JOGADORES; j++) {
        assert(jogadores[j].quantidade_cartas == MAX_CARTAS_MAO);
        for (int i = 0; i < MAX_CARTAS_MAO; i++)
            registrar_unica(vistas, jogadores[j].cartas[i]);
    }
    Carta vira;
    assert(baralho_revelar_vira(&p, &vira));
    registrar_unica(vistas, vira);
    assert(pilha_tamanho(&p) == 27);
    Carta c;
    while (pilha_pop(&p, &c))
        registrar_unica(vistas, c);
    assert(pilha_vazia(&p));
    assert(!baralho_revelar_vira(&p, &vira));
    assert(!pilha_top(&p, &topo));

    pilha_inicializar(&p);
    for (int i = 0; i < 12; i++)
        assert(pilha_push(&p, original.cartas[0]));
    Jogador vazios[TOTAL_JOGADORES] = {0};
    assert(!baralho_distribuir(&p, vazios));
    assert(pilha_tamanho(&p) == 12);
    for (int j = 0; j < TOTAL_JOGADORES; j++)
        assert(vazios[j].quantidade_cartas == 0);
    pilha_destruir(&p);
    assert(pilha_vazia(&p));
    puts("OK baralho: embaralhamento, 40 cartas unicas, pilha e falhas atomicas");
}

/* Monta um baralho de teste de ordem conhecida, com todas as 40 cartas.
   Cada jogador tem um naipe distinto. Os resultados nao dependem de rand(). */
static void preparar_mao(EstadoJogo *j, const int resultados[RODADAS])
{
    jogo_inicializar(j);
    assert(j->current_player == 0);
    const ValorCarta fortes[RODADAS] = {TRES, AS, VALETE};
    const ValorCarta fracas[RODADAS] = {DOIS, REI, DAMA};
    Carta maos[TOTAL_JOGADORES][MAX_CARTAS_MAO];
    bool usadas[OUROS + 1][TRES + 1] = {{false}};
    for (int p = 0; p < TOTAL_JOGADORES; p++)
        for (int r = 0; r < RODADAS; r++) {
            ValorCarta valor = resultados[r] == EMPATE || resultados[r] == p % 2
                ? fortes[r] : fracas[r];
            maos[p][r] = carta_criar(valor, (Naipe)p);
            registrar_unica(usadas, maos[p][r]);
        }
    Carta vira = carta_criar(QUATRO, PAUS);
    registrar_unica(usadas, vira);

    Baralho b = {0};
    for (int n = PAUS; n <= OUROS; n++)
        for (int v = QUATRO; v <= TRES; v++)
            if (!usadas[n][v])
                b.cartas[b.quantidade++] = carta_criar((ValorCarta)v, (Naipe)n);
    b.cartas[b.quantidade++] = vira;
    for (int p = TOTAL_JOGADORES - 1; p >= 0; p--)
        for (int r = MAX_CARTAS_MAO - 1; r >= 0; r--)
            b.cartas[b.quantidade++] = maos[p][r];
    assert(b.quantidade == TOTAL_CARTAS);
    assert(baralho_carregar_monte(&b, &j->monte));
    for (int p = 0; p < TOTAL_JOGADORES; p++)
        j->jogadores[p].quantidade_cartas = 0;
    assert(baralho_distribuir(&j->monte, j->jogadores));
    assert(baralho_revelar_vira(&j->monte, &j->vira));
    j->valor_manilha = regras_identificar_manilha(j->vira);
    assert(j->valor_manilha == CINCO);
}

static void jogar_primeira(EstadoJogo *j)
{
    int p = j->current_player;
    assert(j->estado == ESTADO_JOGANDO);
    assert(p >= 0 && p < TOTAL_JOGADORES);
    Carta c = j->jogadores[p].cartas[0];
    int qtd = j->jogadores[p].quantidade_cartas;
    int hist = j->historico.quantidade;
    assert(!jogo_jogar_carta(j, (p + 1) % TOTAL_JOGADORES, c));
    assert(jogo_jogar_carta(j, p, c));
    assert(j->jogadores[p].quantidade_cartas == qtd - 1);
    assert(j->historico.quantidade == hist + 1);
    RegistroCarta reg;
    assert(historico_consultar(&j->historico, hist, &reg));
    assert(reg.jogador_id == p && reg.numero_mao == j->numero_mao);
    assert(reg.numero_rodada == j->rodada_atual);
    assert(carta_igual(c, reg.carta));
}

static void resolver_rodada(EstadoJogo *j)
{
    for (int k = 0; k < TOTAL_JOGADORES; k++)
        jogar_primeira(j);
    assert(j->estado == ESTADO_RESULTADO_RODADA);
}

static void testar_maos(void)
{
    /* 27 sequencias controladas: A/B/empate para cada rodada,
       inclusive as que devem encerrar antes da terceira. */
    for (int a = EMPATE; a <= B; a++)
        for (int b = EMPATE; b <= B; b++)
            for (int c = EMPATE; c <= B; c++) {
                int resultados[RODADAS] = {a, b, c};
                int fim = 2;
                int vencedor;
                if (a == EMPATE && b == EMPATE) {
                    fim = 3; vencedor = c;
                } else if (a == EMPATE || b == EMPATE || a == b) {
                    vencedor = a == EMPATE ? b : a;
                } else {
                    fim = 3; vencedor = c == EMPATE ? a : c;
                }

                EstadoJogo j;
                preparar_mao(&j, resultados);
                jogo_nova_mao(&j);
                assert(j.numero_mao == 1);
                for (int r = 0; r < fim; r++) {
                    int iniciador = j.current_player;
                    jogo_finalizar_mao(&j);
                    assert(j.estado == ESTADO_JOGANDO);
                    resolver_rodada(&j);
                    Rodada rd = j.rodadas[r];
                    assert(rd.finalizada);
                    assert(rd.empate == (resultados[r] == EMPATE));
                    assert(rd.vencedor == EMPATE ? resultados[r] == EMPATE :
                           rd.vencedor % 2 == resultados[r]);
                    if (r + 1 < fim) {
                        jogo_finalizar_mao(&j);
                        assert(j.estado == ESTADO_RESULTADO_RODADA);
                        assert(j.equipes[A].pontuacao == 0 && j.equipes[B].pontuacao == 0);
                    }
                    jogo_avancar(&j);
                    if (r + 1 < fim)
                        assert(j.estado == ESTADO_JOGANDO &&
                               j.current_player == (rd.empate ? iniciador : rd.vencedor));
                }
                assert(j.estado == ESTADO_RESULTADO_MAO);
                assert(j.quantidade_rodadas == fim);
                assert(j.historico.quantidade == fim * TOTAL_JOGADORES);
                assert(j.equipes[A].pontuacao == (vencedor == A));
                assert(j.equipes[B].pontuacao == (vencedor == B));
                jogo_finalizar_mao(&j);
                jogo_avancar(&j);
                assert(j.equipes[A].pontuacao == (vencedor == A));
                assert(j.equipes[B].pontuacao == (vencedor == B));
                assert(jogo_processar_acao(&j, ACAO_NENHUMA));
                assert(j.numero_mao == 2 && j.historico.quantidade == 0);
                assert(j.dealer_id == 0 && j.current_player == 1);
                assert(j.equipes[A].vitorias_rodadas == 0 && j.equipes[B].vitorias_rodadas == 0);
            }
    puts("OK rodadas e maos: 27 sequencias controladas; empate triplo, ordem e placar");
}

static void testar_apostas(void)
{
    const int resultados[RODADAS] = {A, A, A};
    const int valores[] = {1, 3, 6, 9, 12};

    /* Aceitacoes separadas: testa retorno de vez e todas as pontuacoes. */
    for (int nivel = 1; nivel <= 4; nivel++) {
        EstadoJogo j;
        preparar_mao(&j, resultados);
        assert(!jogo_processar_acao(&j, ACAO_ACEITAR));
        assert(!jogo_processar_acao(&j, ACAO_RECUSAR));
        for (int i = 0; i < nivel; i++) {
            int vez = j.current_player;
            jogo_processar_aposta(&j, ACAO_AUMENTAR);
            assert(j.estado == ESTADO_APOSTA_PENDENTE);
            assert(j.aposta.valor_anterior == valores[i]);
            assert(j.aposta.valor_atual == valores[i+1]);
            assert(!jogo_jogar_carta(&j, vez, j.jogadores[vez].cartas[0]));
            if (i == 3) {
                assert(j.current_player == 0);
                assert(!jogo_processar_acao(&j, ACAO_AUMENTAR));
                assert(j.aposta.valor_atual == 12 && j.aposta.pendente);
            }
            jogo_processar_aposta(&j, ACAO_ACEITAR);
            assert(j.estado == ESTADO_JOGANDO && j.current_player == vez);
            /* A dupla que pediu nao pode subir novamente. */
            jogo_processar_aposta(&j, ACAO_AUMENTAR);
            assert(j.estado == ESTADO_JOGANDO && j.aposta.valor_atual == valores[i+1]);
            jogar_primeira(&j);
        }
        while (j.estado == ESTADO_JOGANDO || j.estado == ESTADO_RESULTADO_RODADA) {
            if (j.estado == ESTADO_JOGANDO)
                jogar_primeira(&j);
            else
                jogo_avancar(&j);
        }
        assert(j.equipes[A].pontuacao == valores[nivel] && j.equipes[B].pontuacao == 0);
        assert(j.partida_finalizada == (nivel == 4));
        jogo_finalizar_mao(&j);
        jogo_processar_aposta(&j, ACAO_RECUSAR);
        assert(j.equipes[A].pontuacao == valores[nivel]);
        if (nivel == 4) {
            assert(j.vencedor_partida == EQUIPE_A && j.estado == ESTADO_FIM_PARTIDA);
            assert(!jogo_processar_acao(&j, ACAO_NENHUMA));
            jogo_nova_mao(&j);
            assert(j.numero_mao == 1);
            assert(!jogo_jogar_carta(&j, 0, j.jogadores[0].cartas[0]));
        }
    }

    /* Contrapropostas e recusas em cada nivel, antes de jogar uma carta. */
    for (int nivel = 1; nivel <= 4; nivel++) {
        EstadoJogo j;
        preparar_mao(&j, resultados);
        for (int i = 0; i < nivel; i++) {
            jogo_processar_aposta(&j, ACAO_AUMENTAR);
            assert(j.aposta.pendente && j.aposta.valor_atual == valores[i+1]);
            assert(j.aposta.valor_anterior == valores[i]);
            assert(j.aposta.equipe_solicitante == (EquipeId)(i%2));
        }
        EquipeId vencedora = j.aposta.equipe_solicitante;
        jogo_processar_aposta(&j, ACAO_RECUSAR);
        assert(j.estado == ESTADO_RESULTADO_MAO);
        assert(j.equipes[vencedora].pontuacao == valores[nivel-1]);
        assert(j.equipes[1-vencedora].pontuacao == 0);
        jogo_processar_aposta(&j, ACAO_RECUSAR);
        assert(j.equipes[vencedora].pontuacao == valores[nivel-1]);
    }

    EstadoJogo j;
    preparar_mao(&j, resultados);
    jogar_primeira(&j);
    int vez = j.current_player;
    jogo_processar_aposta(&j, ACAO_AUMENTAR);
    jogo_processar_aposta(&j, ACAO_AUMENTAR);
    jogo_processar_aposta(&j, ACAO_AUMENTAR);
    jogo_processar_aposta(&j, ACAO_ACEITAR);
    assert(j.current_player == vez && j.aposta.valor_atual == 9);
    while (j.estado == ESTADO_JOGANDO || j.estado == ESTADO_RESULTADO_RODADA) {
        if (j.estado == ESTADO_JOGANDO)
            jogar_primeira(&j);
        else
            jogo_avancar(&j);
    }
    assert(j.equipes[A].pontuacao == 9);
    /* Atingir ou ultrapassar 12 encerra a partida. */
    preparar_mao(&j, resultados);
    j.equipes[A].pontuacao = 11;
    jogo_processar_aposta(&j, ACAO_AUMENTAR);
    assert(!jogo_processar_acao(&j, ACAO_ACEITAR)); /* Humano nao responde ao proprio pedido. */
    jogo_processar_aposta(&j, ACAO_ACEITAR);
    while (j.estado == ESTADO_JOGANDO || j.estado == ESTADO_RESULTADO_RODADA) {
        if (j.estado == ESTADO_JOGANDO)
            jogar_primeira(&j);
        else
            jogo_avancar(&j);
    }
    assert(j.estado == ESTADO_FIM_PARTIDA && j.vencedor_partida == EQUIPE_A);
    assert(j.equipes[A].pontuacao == 14);
    puts("OK apostas: aceitacoes, contrapropostas, recusas, vez e encerramento");
}

static void testar_partidas(void)
{
    for (int n = 0; n < 100; n++) {
        EstadoJogo j;
        jogo_inicializar(&j);
        int guard = 0;
        while (!j.partida_finalizada) {
            assert(++guard < 2000);
            if (j.estado == ESTADO_JOGANDO)
                jogar_primeira(&j);
            else if (j.estado == ESTADO_RESULTADO_RODADA)
                jogo_avancar(&j);
            else if (j.estado == ESTADO_RESULTADO_MAO)
                assert(jogo_processar_acao(&j, ACAO_NENHUMA));
            else
                assert(!"estado inesperado");
            assert(pilha_tamanho(&j.monte) == 27);
            int restantes = 0;
            for (int p = 0; p < TOTAL_JOGADORES; p++)
                restantes += j.jogadores[p].quantidade_cartas;
            assert(restantes + j.historico.quantidade == 12);
        }
        assert(j.estado == ESTADO_FIM_PARTIDA);
        assert(j.equipes[j.vencedor_partida].pontuacao == 12);
        assert(j.equipes[1-j.vencedor_partida].pontuacao < 12);
    }
    puts("OK integracao: 100 partidas completas, sem raylib e sem IA");
}

int main(void)
{
    srand(2026); /* Reproducibilidade dos testes, nao semente da aplicacao. */
    testar_cartas();
    testar_baralho();
    testar_maos();
    testar_apostas();
    testar_partidas();
    puts("TODOS OS TESTES DO NUCLEO PASSARAM.");
    return EXIT_SUCCESS;
}
