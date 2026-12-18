
#include <stdbool.h>
#include <stddef.h>

#include "jogo.h"
#include "baralho.h"
#include "cartas.h"
#include "historico.h"
#ifndef TRUCO_SEM_IA
#include "inteligencia.h"
#endif
#include "pilha.h"
#include "regras.h"

enum { TOTAL_RODADAS_MAO = 3, PONTOS_VITORIA = 12 };

/* =========================================================
   FUNCOES AUXILIARES
   ========================================================= */

/* Verifica se uma carta possui valores validos. */
static bool jogo_carta_valida(Carta carta)
{
    return carta.valida &&
           carta.valor >= QUATRO &&
           carta.valor <= TRES &&
           carta.naipe >= PAUS &&
           carta.naipe <= OUROS;
}

/* Retorna a equipe correspondente ao jogador. */
static EquipeId jogo_identificar_equipe(int jogador_id)
{
    if (jogador_id < 0 || jogador_id >= TOTAL_JOGADORES)
        return EQUIPE_A;

    return (jogador_id % 2 == 0) ? EQUIPE_A : EQUIPE_B;
}

/* Retorna o proximo jogador na ordem da mesa. */
static int jogo_proximo_jogador(int jogador_id)
{
    return (jogador_id + 1) % TOTAL_JOGADORES;
}

/* Inicializa uma rodada vazia. */
static void jogo_preparar_rodada(
    EstadoJogo *jogo,
    int indice,
    int jogador_inicial)
{
    Rodada nova_rodada = {0};

    nova_rodada.jogador_inicial = jogador_inicial;
    nova_rodada.vencedor = -1;

    jogo->rodadas[indice] = nova_rodada;
}

/*
 * Registra o resultado de uma mao e atribui pontos.
 *
 * equipe_vencedora deve ser EQUIPE_A ou EQUIPE_B.
 * Um valor negativo representa uma mao empatada.
 */
static void jogo_registrar_resultado(
    EstadoJogo *jogo,
    int equipe_vencedora)
{
    int pontos;

    if (jogo == NULL || jogo->partida_finalizada || jogo->aposta.encerrada)
        return;

    jogo->aposta.pendente = false;
    jogo->aposta.encerrada = true;

    if (equipe_vencedora >= 0 &&
        equipe_vencedora < TOTAL_EQUIPES)
    {
        pontos = regras_calcular_pontuacao(
            jogo->aposta.valor_atual
        );

        jogo->equipes[equipe_vencedora].pontuacao += pontos;
    }

    jogo->estado = ESTADO_RESULTADO_MAO;

    jogo_verificar_vencedor(jogo);
}

/*
 * Solicita um aumento da aposta.
 *
 * A equipe solicitante passa a ser a equipe do jogador
 * que realizou a solicitacao.
 *
 * O proximo jogador sera responsavel por responder.
 */
/* A vez de jogar pode ser recuperada da rodada, sem alterar EstadoJogo. */
static int jogo_vez_da_rodada(const EstadoJogo *jogo)
{
    if (jogo->rodada_atual < 0 || jogo->rodada_atual >= TOTAL_RODADAS_MAO)
        return -1;
    const Rodada *r = &jogo->rodadas[jogo->rodada_atual];
    if (r->finalizada || r->quantidade_jogadas < 0 ||
        r->quantidade_jogadas >= TOTAL_JOGADORES ||
        r->jogador_inicial < 0 || r->jogador_inicial >= TOTAL_JOGADORES)
        return -1;
    return (r->jogador_inicial + r->quantidade_jogadas) % TOTAL_JOGADORES;
}

/* Mesmas condições utilizadas pela IA e pelo executor das ações. */
static bool jogo_pode_solicitar_truco(const EstadoJogo *jogo, int jogador_id)
{
    if (jogo == NULL || jogador_id < 0 || jogador_id >= TOTAL_JOGADORES ||
        jogo->partida_finalizada || jogo->aposta.pendente ||
        jogo->aposta.encerrada || jogo->estado != ESTADO_JOGANDO ||
        jogador_id != jogo->current_player || jogador_id != jogo_vez_da_rodada(jogo))
        return false;

    int anterior = jogo->aposta.valor_atual;
    int proximo = regras_proximo_valor_aposta(anterior);
    EquipeId equipe = jogo_identificar_equipe(jogador_id);
    return regras_calcular_pontuacao(anterior) > 0 && proximo > anterior &&
        (anterior == 1 || equipe != jogo->aposta.equipe_solicitante);
}

static bool jogo_pode_responder_aposta(const EstadoJogo *jogo, int jogador_id)
{
    if (jogo == NULL || jogador_id < 0 || jogador_id >= TOTAL_JOGADORES ||
        jogo->partida_finalizada || jogo->aposta.encerrada ||
        !jogo->aposta.pendente || jogo->estado != ESTADO_APOSTA_PENDENTE ||
        jogo->current_player != jogador_id || jogo_vez_da_rodada(jogo) < 0)
        return false;
    EquipeId equipe = jogo_identificar_equipe(jogador_id);
    return equipe == jogo->aposta.equipe_responsavel &&
        equipe != jogo->aposta.equipe_solicitante &&
        jogo->aposta.valor_atual > jogo->aposta.valor_anterior &&
        regras_proximo_valor_aposta(jogo->aposta.valor_anterior) ==
            jogo->aposta.valor_atual;
}

bool jogo_montar_observacao(const EstadoJogo *jogo, int jogador_id, ObservacaoIA *obs)
{
    if (obs == NULL) return false;
    *obs = (ObservacaoIA){0};
    if (jogo == NULL || jogador_id < 0 || jogador_id >= TOTAL_JOGADORES ||
        jogo->rodada_atual < 0 || jogo->rodada_atual >= TOTAL_RODADAS_MAO ||
        jogo->historico.quantidade < 0 || jogo->historico.quantidade > MAX_HISTORICO)
        return false;
    const Jogador *proprio = &jogo->jogadores[jogador_id];
    if (proprio->quantidade_cartas < 0 || proprio->quantidade_cartas > MAX_CARTAS_MAO)
        return false;
    EquipeId equipe = jogo_identificar_equipe(jogador_id);
    EquipeId adversaria = equipe == EQUIPE_A ? EQUIPE_B : EQUIPE_A;
    obs->quantidade_cartas = proprio->quantidade_cartas;
    for (int i = 0; i < proprio->quantidade_cartas; i++)
        obs->cartas_proprias[i] = proprio->cartas[i];

    obs->vira = jogo->vira;
    obs->historico.quantidade = jogo->historico.quantidade;
    for (int i = 0; i < obs->historico.quantidade; i++)
        obs->historico.registros[i] = jogo->historico.registros[i];

    obs->placar_proprio = jogo->equipes[equipe].pontuacao;
    obs->placar_adversario = jogo->equipes[adversaria].pontuacao;
    obs->valor_aposta = jogo->aposta.valor_atual;
    obs->valor_aposta_anterior = jogo->aposta.valor_anterior;
    obs->rodada_atual = jogo->rodada_atual;
    obs->jogador_atual = jogador_id;
    obs->numero_mao = jogo->numero_mao;
    obs->aposta_pendente = jogo->aposta.pendente;
    obs->pode_aumentar = jogo->aposta.pendente
        ? jogo_pode_responder_aposta(jogo, jogador_id) &&
          regras_proximo_valor_aposta(jogo->aposta.valor_atual) > jogo->aposta.valor_atual
        : jogo_pode_solicitar_truco(jogo, jogador_id);
    return true;
}

static bool jogo_solicitar_truco(EstadoJogo *jogo, int jogador_id)
{
    if (!jogo_pode_solicitar_truco(jogo, jogador_id))
        return false;
    int anterior = jogo->aposta.valor_atual;
    int proximo = regras_proximo_valor_aposta(anterior);
    EquipeId equipe = jogo_identificar_equipe(jogador_id);

    jogo->aposta.valor_anterior = anterior;
    jogo->aposta.valor_atual = proximo;
    jogo->aposta.equipe_solicitante = equipe;
    jogo->aposta.equipe_responsavel = equipe == EQUIPE_A ? EQUIPE_B : EQUIPE_A;
    jogo->aposta.pendente = true;
    jogo->current_player = jogo_proximo_jogador(jogador_id);
    jogo->estado = ESTADO_APOSTA_PENDENTE;
    return true;
}

/* =========================================================
   1. INICIALIZACAO
   ========================================================= */

void jogo_inicializar(EstadoJogo *jogo)
{
    if (jogo == NULL)
        return;

    *jogo = (EstadoJogo){0};

    /* Configura os jogadores e suas equipes. */
    for (int i = 0; i < TOTAL_JOGADORES; i++)
    {
        jogo->jogadores[i].id = i;

        jogo->jogadores[i].equipe =
            jogo_identificar_equipe(i);

        jogo->jogadores[i].quantidade_cartas = 0;
        jogo->jogadores[i].ativo = true;
    }

    /* Define os perfis dos jogadores. */
    jogo->jogadores[0].tipo = JOGADOR_HUMANO;
    jogo->jogadores[1].tipo = BOT_CONSERVADOR;
    jogo->jogadores[2].tipo = BOT_ESTRATEGICO;
    jogo->jogadores[3].tipo = BOT_AGRESSIVO;

    /* Inicializa as equipes. */
    jogo->equipes[EQUIPE_A].id = EQUIPE_A;
    jogo->equipes[EQUIPE_A].pontuacao = 0;
    jogo->equipes[EQUIPE_A].vitorias_rodadas = 0;

    jogo->equipes[EQUIPE_B].id = EQUIPE_B;
    jogo->equipes[EQUIPE_B].pontuacao = 0;
    jogo->equipes[EQUIPE_B].vitorias_rodadas = 0;

    /* Inicializa estruturas auxiliares. */
    pilha_inicializar(&jogo->monte);
    historico_inicializar(&jogo->historico);

    /*
     * O dealer sera avancado em jogo_nova_mao.
     * Na primeira mao, dealer 3 e iniciador 0.
     */
    jogo->dealer_id = TOTAL_JOGADORES - 2;

    jogo->numero_mao = 0;
    jogo->partida_finalizada = false;

    jogo_nova_mao(jogo);
}

/* =========================================================
   2. NOVA MAO
   ========================================================= */

void jogo_nova_mao(EstadoJogo *jogo)
{
    Baralho baralho;

    if (jogo == NULL || jogo->partida_finalizada ||
        (jogo->estado != TELA_INICIO && jogo->estado != ESTADO_RESULTADO_MAO))
        return;

    /*
     * Remove do historico os registros da mao anterior.
     * O historico da mao atual permanecera disponivel
     * para os bots durante toda a disputa.
     */
    historico_limpar_mao(&jogo->historico);

    jogo->numero_mao++;

    /* Avanca o dealer. */
    jogo->dealer_id =
        (jogo->dealer_id + 1) % TOTAL_JOGADORES;

    /* O primeiro jogador e o seguinte ao dealer. */
    jogo->round_starter =
        jogo_proximo_jogador(jogo->dealer_id);

    jogo->current_player = jogo->round_starter;

    /* Reinicia as cartas dos jogadores. */
    for (int i = 0; i < TOTAL_JOGADORES; i++)
    {
        jogo->jogadores[i].quantidade_cartas = 0;

        for (int j = 0; j < MAX_CARTAS_MAO; j++)
            jogo->jogadores[i].cartas[j] = (Carta){0};
    }

    /* Reinicia as rodadas e as vitorias da mao (nao o placar). */
    for (int e = 0; e < TOTAL_EQUIPES; e++)
        jogo->equipes[e].vitorias_rodadas = 0;
    for (int i = 0; i < TOTAL_RODADAS_MAO; i++)
        jogo_preparar_rodada(jogo, i, jogo->round_starter);

    jogo->rodada_atual = 0;
    jogo->quantidade_rodadas = 0;

    /* Reinicia a aposta. */
    jogo->aposta = (ApostaTruco){0};

    jogo->aposta.valor_atual = 1;
    jogo->aposta.valor_anterior = 1;

    jogo->aposta.equipe_solicitante = EQUIPE_A;
    jogo->aposta.equipe_responsavel = EQUIPE_B;

    jogo->aposta.pendente = false;
    jogo->aposta.encerrada = false;

    /* Reinicia a vira e o valor da manilha. */
    jogo->vira = (Carta){0};
    jogo->valor_manilha = QUATRO;

    /* Prepara o baralho. */
    baralho_inicializar(&baralho);

    if (baralho.quantidade != TOTAL_CARTAS)
    {
        jogo->estado = TELA_INICIO;
        return;
    }

    baralho_embaralhar(&baralho);

    if (!baralho_carregar_monte(&baralho, &jogo->monte))
    {
        jogo->estado = TELA_INICIO;
        return;
    }

    /* Distribui as cartas aos quatro jogadores. */
    if (!baralho_distribuir(&jogo->monte, jogo->jogadores))
    {
        jogo->estado = TELA_INICIO;
        return;
    }

    /* Revela a vira. */
    if (!baralho_revelar_vira(&jogo->monte, &jogo->vira))
    {
        jogo->estado = TELA_INICIO;
        return;
    }

    /* Identifica o valor das manilhas. */
    jogo->valor_manilha =
        regras_identificar_manilha(jogo->vira);

    jogo->estado = ESTADO_JOGANDO;
}

/* =========================================================
   3. JOGAR CARTA
   ========================================================= */

/*
 * Procura uma carta na mao do jogador.
 *
 * Retorna o indice da carta ou -1 se ela nao estiver na mao.
 */
static int jogo_localizar_carta(
    const Jogador *jogador,
    Carta carta)
{
    if (jogador == NULL || !jogo_carta_valida(carta))
        return -1;

    for (int i = 0; i < jogador->quantidade_cartas; i++)
    {
        if (carta_igual(jogador->cartas[i], carta))
            return i;
    }

    return -1;
}

/*
 * Remove uma carta da mao, deslocando as seguintes.
 */
static void jogo_remover_carta(
    Jogador *jogador,
    int indice)
{
    if (jogador == NULL ||
        indice < 0 ||
        indice >= jogador->quantidade_cartas)
    {
        return;
    }

    for (int i = indice; i < jogador->quantidade_cartas - 1; i++)
        jogador->cartas[i] = jogador->cartas[i + 1];

    jogador->quantidade_cartas--;

    jogador->cartas[jogador->quantidade_cartas] = (Carta){0};
}

bool jogo_jogar_carta(
    EstadoJogo *jogo,
    int jogador_id,
    Carta carta)
{
    Jogador *jogador;
    Rodada *rodada;
    int indice_carta;
    int vencedor;

    if (jogo == NULL || jogo->partida_finalizada || !jogo_carta_valida(carta))
        return false;

    if (jogo->estado != ESTADO_JOGANDO)
        return false;

    if (jogo->aposta.pendente || jogo->aposta.encerrada)
        return false;

    if (jogador_id < 0 || jogador_id >= TOTAL_JOGADORES)
        return false;

    /* Verifica se e a vez do jogador. */
    if (jogador_id != jogo->current_player || jogador_id != jogo_vez_da_rodada(jogo))
        return false;

    jogador = &jogo->jogadores[jogador_id];

    if (!jogador->ativo)
        return false;

    if (jogador->quantidade_cartas <= 0 ||
        jogador->quantidade_cartas > MAX_CARTAS_MAO)
    {
        return false;
    }

    /* Verifica se a carta pertence ao jogador. */
    indice_carta = jogo_localizar_carta(jogador, carta);

    if (indice_carta < 0)
        return false;

    rodada = &jogo->rodadas[jogo->rodada_atual];

    if (rodada->finalizada ||
        rodada->quantidade_jogadas >= TOTAL_JOGADORES)
    {
        return false;
    }

    for (int i = 0; i < rodada->quantidade_jogadas; i++)
        if (rodada->jogadores[i] == jogador_id ||
            carta_igual(rodada->cartas_jogadas[i], carta))
            return false;

    /*
     * Registra a jogada antes de modificar a mao.
     * Se o historico estiver cheio, a jogada nao acontece.
     */
    if (!historico_registrar(
            &jogo->historico,
            carta,
            jogador_id,
            jogo->numero_mao,
            jogo->rodada_atual))
    {
        return false;
    }

    /* Armazena a carta na ordem em que foi jogada. */
    int posicao = rodada->quantidade_jogadas;

    rodada->cartas_jogadas[posicao] = carta;
    rodada->jogadores[posicao] = jogador_id;

    rodada->quantidade_jogadas++;

    /* Remove a carta da mao do jogador. */
    jogo_remover_carta(jogador, indice_carta);

    /*
     * Se os quatro jogadores ja jogaram,
     * resolve a rodada.
     */
    if (rodada->quantidade_jogadas == TOTAL_JOGADORES)
    {
        vencedor = regras_resolver_rodada(
            rodada,
            jogo->valor_manilha
        );

        rodada->vencedor = vencedor;
        rodada->empate = (vencedor == -1);
        rodada->finalizada = true;

        if (vencedor >= 0)
        {
            EquipeId equipe = jogo_identificar_equipe(vencedor);

            jogo->equipes[equipe].vitorias_rodadas++;
        }

        jogo->quantidade_rodadas = jogo->rodada_atual + 1;

        jogo->estado = ESTADO_RESULTADO_RODADA;

        return true;
    }

    /* A rodada continua: passa a vez ao proximo jogador. */
    jogo->current_player =
        jogo_proximo_jogador(jogador_id);

    return true;
}

/* =========================================================
   4. PROCESSAMENTO DE APOSTAS
   ========================================================= */

/* Implementacao unica, com retorno de sucesso para a interface humana. */
static bool jogo_aplicar_aposta(EstadoJogo *jogo, AcaoJogo acao)
{
    if (jogo == NULL || jogo->partida_finalizada || jogo->aposta.encerrada ||
        jogo->current_player < 0 || jogo->current_player >= TOTAL_JOGADORES)
        return false;

    if (!jogo->aposta.pendente)
        return acao == ACAO_AUMENTAR &&
            jogo_solicitar_truco(jogo, jogo->current_player);

    if (!jogo_pode_responder_aposta(jogo, jogo->current_player))
        return false;
    int vez_interrompida = jogo_vez_da_rodada(jogo);
    EquipeId equipe = jogo_identificar_equipe(jogo->current_player);

    switch (acao)
    {
        case ACAO_ACEITAR:
            jogo->aposta.pendente = false;
            jogo->current_player = vez_interrompida;
            jogo->estado = ESTADO_JOGANDO;
            return true;
        case ACAO_RECUSAR:
            jogo->aposta.valor_atual = jogo->aposta.valor_anterior;
            jogo_registrar_resultado(jogo, jogo->aposta.equipe_solicitante);
            return true;
        case ACAO_AUMENTAR:
        {
            int novo = regras_proximo_valor_aposta(jogo->aposta.valor_atual);
            if (novo <= jogo->aposta.valor_atual)
                return false;
            jogo->aposta.valor_anterior = jogo->aposta.valor_atual;
            jogo->aposta.valor_atual = novo;
            jogo->aposta.equipe_solicitante = equipe;
            jogo->aposta.equipe_responsavel = equipe == EQUIPE_A ? EQUIPE_B : EQUIPE_A;
            jogo->current_player = jogo_proximo_jogador(jogo->current_player);
            return true;
        }
        default:
            return false;
    }
}

void jogo_processar_aposta(EstadoJogo *jogo, AcaoJogo acao)
{
    (void)jogo_aplicar_aposta(jogo, acao);
}

/*
 * Processa uma acao recebida do jogador humano.
 *
 * ACAO_AUMENTAR:
 * - Em jogo, solicita truco.
 * - Com aposta pendente, aumenta a aposta.
 *
 * ACAO_NENHUMA:
 * - Na tela de resultado da mao, inicia a proxima mao.
 */
bool jogo_processar_acao(
    EstadoJogo *jogo,
    AcaoJogo acao)
{
    if (jogo == NULL)
        return false;

    /* Confirma a tela de resultado e inicia outra mao. */
    if (jogo->estado == ESTADO_RESULTADO_MAO)
    {
        if (acao != ACAO_NENHUMA)
            return false;

        if (jogo->partida_finalizada)
            return false;

        jogo_nova_mao(jogo);
        return jogo->estado == ESTADO_JOGANDO;
    }

    /* O jogador humano possui ID 0. */
    if (jogo->current_player != 0)
        return false;

    if (jogo->estado == ESTADO_APOSTA_PENDENTE)
    {
        if (acao != ACAO_ACEITAR &&
            acao != ACAO_RECUSAR &&
            acao != ACAO_AUMENTAR)
        {
            return false;
        }

        return jogo_aplicar_aposta(jogo, acao);
    }

    if (jogo->estado == ESTADO_JOGANDO &&
        acao == ACAO_AUMENTAR)
    {
        return jogo_aplicar_aposta(jogo, acao);
    }

    return false;
}

/* =========================================================
   5. FINALIZACAO DA MAO
   ========================================================= */

void jogo_finalizar_mao(EstadoJogo *jogo)
{
    int equipe_vencedora;

    if (jogo == NULL || jogo->partida_finalizada || jogo->aposta.encerrada ||
        jogo->aposta.pendente || jogo->estado != ESTADO_RESULTADO_RODADA)
    {
        return;
    }

    if (jogo->quantidade_rodadas < 2 ||
        jogo->quantidade_rodadas > TOTAL_RODADAS_MAO)
    {
        return;
    }

    equipe_vencedora = regras_resolver_mao(
        jogo->rodadas,
        jogo->quantidade_rodadas
    );

    for (int i = 0; i < jogo->quantidade_rodadas; i++)
        if (!jogo->rodadas[i].finalizada)
            return;
    if (equipe_vencedora < 0 && jogo->quantidade_rodadas < TOTAL_RODADAS_MAO)
        return;

    /*
     * Se equipe_vencedora for -1, a mao terminou empatada.
     * Nesse caso, nenhuma equipe recebe pontos.
     */
    jogo_registrar_resultado(jogo, equipe_vencedora);
}

/* =========================================================
   6. VERIFICACAO DO VENCEDOR DA PARTIDA
   ========================================================= */

bool jogo_verificar_vencedor(EstadoJogo *jogo)
{
    if (jogo == NULL)
        return false;

    if (jogo->equipes[EQUIPE_A].pontuacao >= PONTOS_VITORIA)
    {
        jogo->vencedor_partida = EQUIPE_A;
        jogo->partida_finalizada = true;
        jogo->estado = ESTADO_FIM_PARTIDA;

        return true;
    }

    if (jogo->equipes[EQUIPE_B].pontuacao >= PONTOS_VITORIA)
    {
        jogo->vencedor_partida = EQUIPE_B;
        jogo->partida_finalizada = true;
        jogo->estado = ESTADO_FIM_PARTIDA;

        return true;
    }

    return false;
}

/* =========================================================
   7. PROCESSAMENTO DOS BOTS
   ========================================================= */

/*
 * Executa uma acao de um bot.
 *
 * Se houver aposta pendente, o bot responde.
 * Caso contrario, pode solicitar truco ou jogar uma carta.
 */
#ifndef TRUCO_SEM_IA
static void jogo_processar_bot(EstadoJogo *jogo)
{
    int jogador_id;
    TipoJogador perfil;
    ObservacaoIA obs;
    Carta carta;

    if (jogo == NULL)
        return;

    jogador_id = jogo->current_player;

    if (jogador_id < 0 || jogador_id >= TOTAL_JOGADORES)
        return;

    perfil = jogo->jogadores[jogador_id].tipo;

    if (perfil == JOGADOR_HUMANO)
        return;

    if (!jogo_montar_observacao(jogo, jogador_id, &obs))
        return;

    /*
     * CASO 1: existe uma aposta pendente.
     */
    if (jogo->estado == ESTADO_APOSTA_PENDENTE)
    {
        int resposta = ia_responder_truco(&obs, perfil);

        if (resposta == 0)
        {
            jogo_processar_aposta(jogo, ACAO_RECUSAR);
            return;
        }

        if (resposta == 2 && jogo_aplicar_aposta(jogo, ACAO_AUMENTAR))
            return;

        /* A aceitacao devolve a vez original: aguardar nova atualizacao. */
        jogo_processar_aposta(jogo, ACAO_ACEITAR);
        return;
    }

    /*
     * CASO 2: o bot esta jogando normalmente.
     *
     * Primeiro, verifica se deseja solicitar truco.
     */
    if (ia_decidir_truco(&obs, perfil) == 1)
    {
        jogo_processar_aposta(jogo, ACAO_AUMENTAR);

        if (jogo->estado == ESTADO_APOSTA_PENDENTE)
            return;
    }

    /*
     * Se nao solicitou truco, escolhe uma carta.
     */
    carta = ia_escolher_carta(&obs, perfil);

    if (jogo_carta_valida(carta))
        jogo_jogar_carta(jogo, jogador_id, carta);
}
#endif

/* =========================================================
   8. AVANCAR O JOGO
   ========================================================= */

void jogo_avancar(EstadoJogo *jogo)
{
    int equipe_vencedora;
    int proximo_iniciador;

    if (jogo == NULL || jogo->partida_finalizada)
        return;

    /*
     * CASO 1:
     * A rodada acabou e precisa ser resolvida.
     */
    if (jogo->estado == ESTADO_RESULTADO_RODADA)
    {
        if (jogo->quantidade_rodadas < 1 || jogo->quantidade_rodadas > TOTAL_RODADAS_MAO ||
            jogo->rodada_atual != jogo->quantidade_rodadas - 1 ||
            !jogo->rodadas[jogo->rodada_atual].finalizada)
            return;
        equipe_vencedora = regras_resolver_mao(
            jogo->rodadas,
            jogo->quantidade_rodadas
        );

        /*
         * Se ja existe uma equipe vencedora,
         * ou se as tres rodadas foram concluidas,
         * a mao termina.
         */
        if (equipe_vencedora >= 0 ||
            jogo->quantidade_rodadas >= TOTAL_RODADAS_MAO)
        {
            jogo_finalizar_mao(jogo);
            return;
        }

        /*
         * Ainda sera necessaria outra rodada.
         *
         * Se a rodada anterior teve vencedor,
         * ele inicia a proxima.
         *
         * Se houve empate, o iniciador anterior
         * continua iniciando.
         */
        Rodada *rodada_anterior =
            &jogo->rodadas[jogo->rodada_atual];

        if (rodada_anterior->vencedor >= 0)
        {
            proximo_iniciador = rodada_anterior->vencedor;
        }
        else
        {
            proximo_iniciador =
                rodada_anterior->jogador_inicial;
        }

        jogo->rodada_atual++;

        jogo_preparar_rodada(
            jogo,
            jogo->rodada_atual,
            proximo_iniciador
        );

        jogo->round_starter = proximo_iniciador;
        jogo->current_player = proximo_iniciador;

        jogo->estado = ESTADO_JOGANDO;

        return;
    }

    #ifndef TRUCO_SEM_IA
    if (jogo->current_player < 0 || jogo->current_player >= TOTAL_JOGADORES)
        return;
    /*
     * CASO 2:
     * Aposta pendente.
     *
     * Se for a vez de um bot, ele responde.
     * Se for a vez do humano, aguarda a interface.
     */
    if (jogo->estado == ESTADO_APOSTA_PENDENTE)
    {
        if (jogo->jogadores[jogo->current_player].tipo !=
            JOGADOR_HUMANO)
        {
            jogo_processar_bot(jogo);
        }

        return;
    }

    /*
     * CASO 3:
     * Jogo normal.
     *
     * Se for a vez de um bot, ele executa uma acao.
     * Se for a vez do humano, aguarda a interface.
     */
    if (jogo->estado == ESTADO_JOGANDO)
    {
        if (jogo->jogadores[jogo->current_player].tipo !=
            JOGADOR_HUMANO)
        {
            jogo_processar_bot(jogo);
        }

        return;
    }

    #endif

    /*
     * ESTADO_RESULTADO_MAO:
     * Aguarda ACAO_NENHUMA para iniciar a proxima mao.
     *
     * ESTADO_FIM_PARTIDA:
     * Nao realiza mais operacoes.
     */
}
