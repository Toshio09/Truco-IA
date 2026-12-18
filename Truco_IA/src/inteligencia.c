#include "inteligencia.h"
#include "regras.h"
#include "cartas.h"

#include <stdlib.h>

/* A IA nao recebe EstadoJogo nem utiliza raylib. */
enum { MAX_FORCA = TOTAL_CARTAS - 1, RODADAS_MAO = 3, PONTOS_META = 12 };

typedef struct {
    int pedir;
    int aceitar;
    int aumentar;
    int variacao;
} PerfilHeuristico;

typedef struct {
    Carta lider;
    unsigned equipes_lideres;
    int jogadas;
    int vitorias_proprias;
    int vitorias_adversarias;
    bool precisa_vencer;
    bool empate_favoravel;
    bool vitoria_decide;
    Rodada rodadas[RODADAS_MAO];
} ContextoIA;

static bool ia_perfil_valido(TipoJogador perfil)
{
    return perfil == BOT_CONSERVADOR || perfil == BOT_ESTRATEGICO ||
           perfil == BOT_AGRESSIVO;
}

static PerfilHeuristico ia_configurar(TipoJogador perfil)
{
    switch (perfil) {
        case BOT_CONSERVADOR: return (PerfilHeuristico){76, 62, 91, 2};
        case BOT_ESTRATEGICO: return (PerfilHeuristico){62, 48, 80, 3};
        case BOT_AGRESSIVO:   return (PerfilHeuristico){48, 38, 66, 3};
        default:             return (PerfilHeuristico){101, 101, 101, 0};
    }
}

static bool ia_carta_valida(Carta c)
{
    return c.valida && carta_criar(c.valor, c.naipe).valida;
}

static bool ia_registro_atual(const ObservacaoIA *obs, RegistroCarta r)
{
    return r.numero_mao == obs->numero_mao;
}

static bool ia_observacao_valida(const ObservacaoIA *obs)
{
    if (!obs || !ia_carta_valida(obs->vira) ||
        obs->quantidade_cartas < 0 || obs->quantidade_cartas > MAX_CARTAS_MAO ||
        obs->historico.quantidade < 0 || obs->historico.quantidade > MAX_HISTORICO ||
        obs->rodada_atual < 0 || obs->rodada_atual >= RODADAS_MAO ||
        obs->jogador_atual < 0 || obs->jogador_atual >= TOTAL_JOGADORES ||
        obs->placar_proprio < 0 || obs->placar_adversario < 0 ||
        obs->placar_proprio >= PONTOS_META || obs->placar_adversario >= PONTOS_META ||
        regras_calcular_pontuacao(obs->valor_aposta) == 0)
        return false;

    bool vistas[TRES + 1][OUROS + 1] = {{false}};
    bool jogou[RODADAS_MAO][TOTAL_JOGADORES] = {{false}};
    vistas[obs->vira.valor][obs->vira.naipe] = true;
    for (int i = 0; i < obs->quantidade_cartas; i++) {
        Carta c = obs->cartas_proprias[i];
        if (!ia_carta_valida(c) || vistas[c.valor][c.naipe]) return false;
        vistas[c.valor][c.naipe] = true;
    }
    for (int i = 0; i < obs->historico.quantidade; i++) {
        RegistroCarta r = obs->historico.registros[i];
        if (!ia_registro_atual(obs, r)) continue;
        Carta c = r.carta;
        if (!ia_carta_valida(c) || r.jogador_id < 0 || r.jogador_id >= TOTAL_JOGADORES ||
            r.numero_rodada < 0 || r.numero_rodada > obs->rodada_atual ||
            vistas[c.valor][c.naipe] || jogou[r.numero_rodada][r.jogador_id])
            return false;
        vistas[c.valor][c.naipe] = true;
        jogou[r.numero_rodada][r.jogador_id] = true;
    }
    if (!obs->aposta_pendente && jogou[obs->rodada_atual][obs->jogador_atual])
        return false;
    if (obs->aposta_pendente &&
        (regras_calcular_pontuacao(obs->valor_aposta_anterior) == 0 ||
         obs->valor_aposta <= obs->valor_aposta_anterior ||
         regras_proximo_valor_aposta(obs->valor_aposta_anterior) != obs->valor_aposta))
        return false;
    return true;
}

/* Forca 0..39 = numero de cartas que a carta supera segundo regras.c. */
static int ia_forca_carta(Carta carta, ValorCarta manilha)
{
    int forca = 0;
    for (int v = QUATRO; v <= TRES; v++)
        for (int n = PAUS; n <= OUROS; n++)
            if (regras_comparar_cartas(carta, carta_criar((ValorCarta)v, (Naipe)n), manilha) > 0)
                forca++;
    return forca;
}

static unsigned ia_mascara_equipe(int jogador_id)
{
    return 1u << (jogador_id % TOTAL_EQUIPES);
}

/* Uma equipe compoe a mascara se possui uma carta de forca maxima. */
static unsigned ia_incluir_lider(Carta c, int jogador_id, ValorCarta manilha,
                                Carta *lider, unsigned mascara)
{
    int comparacao = mascara ? regras_comparar_cartas(c, *lider, manilha) : 1;
    unsigned equipe = ia_mascara_equipe(jogador_id);
    if (comparacao > 0) { *lider = c; return equipe; }
    if (comparacao == 0) return mascara | equipe;
    return mascara;
}

/* Pergunta ao proprio nucleo qual seria o resultado da mao se a rodada acabasse
   com o vencedor indicado. -1 representa empate ou mao ainda nao concluida. */
static int ia_resultado_hipotetico(const ObservacaoIA *obs, ContextoIA ctx, int vencedor)
{
    Rodada *atual = &ctx.rodadas[obs->rodada_atual];
    atual->finalizada = true;
    atual->vencedor = vencedor;
    atual->empate = vencedor == -1;
    return regras_resolver_mao(ctx.rodadas, obs->rodada_atual + 1);
}

static ContextoIA ia_contexto(const ObservacaoIA *obs, ValorCarta manilha)
{
    ContextoIA ctx = {0};
    int equipe = obs->jogador_atual % TOTAL_EQUIPES;
    int rival = 1 - equipe;
    for (int i = 0; i < obs->historico.quantidade; i++) {
        RegistroCarta reg = obs->historico.registros[i];
        if (!ia_registro_atual(obs, reg)) continue;
        Rodada *r = &ctx.rodadas[reg.numero_rodada];
        int n = r->quantidade_jogadas++;
        r->cartas_jogadas[n] = reg.carta;
        r->jogadores[n] = reg.jogador_id;
        if (reg.numero_rodada == obs->rodada_atual) {
            ctx.jogadas++;
            ctx.equipes_lideres = ia_incluir_lider(reg.carta, reg.jogador_id,
                manilha, &ctx.lider, ctx.equipes_lideres);
        }
    }
    for (int i = 0; i < obs->rodada_atual; i++) {
        Rodada *r = &ctx.rodadas[i];
        if (r->quantidade_jogadas != TOTAL_JOGADORES) continue;
        r->finalizada = true;
        r->vencedor = regras_resolver_rodada(r, manilha);
        r->empate = r->vencedor < 0;
        if (r->vencedor >= 0) {
            if (r->vencedor % TOTAL_EQUIPES == equipe) ctx.vitorias_proprias++;
            else ctx.vitorias_adversarias++;
        }
    }
    ctx.precisa_vencer = ia_resultado_hipotetico(obs, ctx, rival) == rival;
    ctx.vitoria_decide = ia_resultado_hipotetico(obs, ctx, equipe) == equipe;
    ctx.empate_favoravel = ia_resultado_hipotetico(obs, ctx, -1) != rival;
    return ctx;
}

/* Cartas desconhecidas sao possibilidades, nao cartas reveladas do monte. */
static bool ia_conhecida(const ObservacaoIA *obs, Carta c)
{
    if (carta_igual(c, obs->vira)) return true;
    for (int i = 0; i < obs->quantidade_cartas; i++)
        if (carta_igual(c, obs->cartas_proprias[i])) return true;
    for (int i = 0; i < obs->historico.quantidade; i++)
        if (ia_registro_atual(obs, obs->historico.registros[i]) &&
            carta_igual(c, obs->historico.registros[i].carta)) return true;
    return false;
}

static int ia_ameacas_desconhecidas(const ObservacaoIA *obs, Carta c, ValorCarta m)
{
    int ameacas = 0;
    for (int v = QUATRO; v <= TRES; v++)
        for (int n = PAUS; n <= OUROS; n++) {
            Carta outra = carta_criar((ValorCarta)v, (Naipe)n);
            if (!ia_conhecida(obs, outra) && regras_comparar_cartas(outra, c, m) > 0)
                ameacas++;
        }
    return ameacas;
}

static int ia_limitar(int valor)
{
    return valor < 0 ? 0 : valor > 100 ? 100 : valor;
}

int ia_avaliar_mao(const ObservacaoIA *obs)
{
    if (!ia_observacao_valida(obs)) return 0;
    ValorCarta m = regras_identificar_manilha(obs->vira);
    ContextoIA ctx = ia_contexto(obs, m);
    int soma = 0, melhor = 0, manilhas = 0, bonus = 0;
    for (int i = 0; i < obs->quantidade_cartas; i++) {
        Carta c = obs->cartas_proprias[i];
        int f = ia_forca_carta(c, m);
        soma += f;
        if (f > melhor) melhor = f;
        if (c.valor == m) manilhas++;
    }
    /* Respondente sem cartas pode ainda ter parceiro em jogo. */
    int score = obs->quantidade_cartas == 0 ? 30 :
        (55 * soma + 45 * melhor * obs->quantidade_cartas) /
        (MAX_FORCA * obs->quantidade_cartas);
    for (int i = 0; i < obs->historico.quantidade; i++) {
        RegistroCarta r = obs->historico.registros[i];
        if (ia_registro_atual(obs, r) && r.numero_rodada < obs->rodada_atual &&
            ia_forca_carta(r.carta, m) > melhor) bonus++;
    }
    score += 2 * manilhas + (bonus > 5 ? 5 : bonus);
    score += 10 * (ctx.vitorias_proprias - ctx.vitorias_adversarias);
    unsigned equipe = ia_mascara_equipe(obs->jogador_atual);
    if (ctx.equipes_lideres == equipe) score += 5;
    else if (ctx.equipes_lideres && !(ctx.equipes_lideres & equipe)) score -= 5;
    return ia_limitar(score);
}

Carta ia_escolher_carta(const ObservacaoIA *obs, TipoJogador perfil)
{
    if (!ia_observacao_valida(obs) || !ia_perfil_valido(perfil) ||
        obs->aposta_pendente || !obs->quantidade_cartas)
        return (Carta){0};
    ValorCarta m = regras_identificar_manilha(obs->vira);
    ContextoIA ctx = ia_contexto(obs, m);
    unsigned equipe = ia_mascara_equipe(obs->jogador_atual);
    int fraca = 0, forte = 0, forcas[MAX_CARTAS_MAO];
    for (int i = 0; i < obs->quantidade_cartas; i++) {
        forcas[i] = ia_forca_carta(obs->cartas_proprias[i], m);
        if (forcas[i] < forcas[fraca]) fraca = i;
        if (forcas[i] > forcas[forte]) forte = i;
    }
    if (obs->quantidade_cartas == 1) return obs->cartas_proprias[0];
    int rivais_restantes = 0;
    for (int k = 1; k < TOTAL_JOGADORES - ctx.jogadas; k++)
        if (ia_mascara_equipe((obs->jogador_atual + k) % TOTAL_JOGADORES) != equipe)
            rivais_restantes++;

    if (!ctx.jogadas) {
        if (perfil == BOT_AGRESSIVO || ctx.precisa_vencer)
            return obs->cartas_proprias[forte];
        if (perfil == BOT_ESTRATEGICO && ctx.vitoria_decide)
            return obs->cartas_proprias[forte];
        if (perfil == BOT_ESTRATEGICO && obs->quantidade_cartas == MAX_CARTAS_MAO) {
            int mediana = 3 - fraca - forte;
            if (fraca != forte) return obs->cartas_proprias[mediana];
        }
        return obs->cartas_proprias[fraca];
    }

    int menor_vencedora = -1, maior_vencedora = -1, menor_empate = -1;
    for (int i = 0; i < obs->quantidade_cartas; i++) {
        Carta lider = ctx.lider;
        unsigned resultado = ia_incluir_lider(obs->cartas_proprias[i], obs->jogador_atual,
                                              m, &lider, ctx.equipes_lideres);
        if (resultado == equipe) {
            if (menor_vencedora < 0 || forcas[i] < forcas[menor_vencedora]) menor_vencedora = i;
            if (maior_vencedora < 0 || forcas[i] > forcas[maior_vencedora]) maior_vencedora = i;
        } else if (resultado == 3u &&
                   (menor_empate < 0 || forcas[i] < forcas[menor_empate])) {
            menor_empate = i;
        }
    }

    if (ctx.equipes_lideres == equipe) {
        if (rivais_restantes && maior_vencedora >= 0 &&
            (perfil == BOT_AGRESSIVO ||
             (perfil == BOT_ESTRATEGICO && (ctx.precisa_vencer || ctx.vitoria_decide)))) {
            int antes = ia_ameacas_desconhecidas(obs, ctx.lider, m);
            int depois = ia_ameacas_desconhecidas(obs, obs->cartas_proprias[maior_vencedora], m);
            if (antes >= 3 && antes - depois >= 3 &&
                regras_comparar_cartas(obs->cartas_proprias[maior_vencedora], ctx.lider, m) > 0)
                return obs->cartas_proprias[maior_vencedora];
        }
        return obs->cartas_proprias[fraca];
    }

    if (menor_vencedora >= 0) {
        if (rivais_restantes &&
            (perfil == BOT_AGRESSIVO || (perfil == BOT_ESTRATEGICO && ctx.precisa_vencer)))
            return obs->cartas_proprias[maior_vencedora];
        return obs->cartas_proprias[menor_vencedora];
    }
    if (menor_empate >= 0 && ctx.empate_favoravel && !(ctx.equipes_lideres & equipe))
        return obs->cartas_proprias[menor_empate];
    /* Nao desperdiçar a carta mais forte numa rodada que nao pode vencer. */
    return obs->cartas_proprias[fraca];
}

static int ia_limite_risco(const ObservacaoIA *obs, int limite, int proposta)
{
    if (proposta >= 6) limite += 5;
    if (proposta >= 9) limite += 6;
    if (proposta >= 12) limite += 6;
    if (obs->placar_adversario + proposta >= PONTOS_META) limite += 7;
    if (obs->placar_proprio >= 10) limite += 4;
    if (obs->placar_proprio + proposta >= PONTOS_META &&
        obs->placar_proprio < obs->placar_adversario) limite -= 4;
    return ia_limitar(limite);
}

/* Sorteio apenas em uma faixa estreita ao redor do limite. */
static bool ia_supera_limite(int score, int limite, int variacao)
{
    if (score >= limite + variacao) return true;
    if (score < limite - variacao) return false;
    return score + (rand() % (2 * variacao + 1) - variacao) >= limite;
}

int ia_decidir_truco(const ObservacaoIA *obs, TipoJogador perfil)
{
    if (!ia_observacao_valida(obs) || !ia_perfil_valido(perfil) ||
        obs->aposta_pendente || !obs->pode_aumentar || !obs->quantidade_cartas)
        return 0;
    int proposta = regras_proximo_valor_aposta(obs->valor_aposta);
    if (proposta <= obs->valor_aposta) return 0;
    PerfilHeuristico p = ia_configurar(perfil);
    int limite = ia_limite_risco(obs, p.pedir, proposta);
    return ia_supera_limite(ia_avaliar_mao(obs), limite, p.variacao) ? 1 : 0;
}

int ia_responder_truco(const ObservacaoIA *obs, TipoJogador perfil)
{
    if (!ia_observacao_valida(obs) || !ia_perfil_valido(perfil) ||
        !obs->aposta_pendente) return 0;
    PerfilHeuristico p = ia_configurar(perfil);
    int score = ia_avaliar_mao(obs);

    /* Correr daria a partida ao rival: aceitar preserva alguma chance. */
    if (obs->placar_adversario + obs->valor_aposta_anterior >= PONTOS_META)
        return 1;
    if (!ia_supera_limite(score, ia_limite_risco(obs, p.aceitar, obs->valor_aposta),
                          p.variacao))
        return 0;
    int proposta = regras_proximo_valor_aposta(obs->valor_aposta);
    if (obs->pode_aumentar && proposta > obs->valor_aposta &&
        ia_supera_limite(score, ia_limite_risco(obs, p.aumentar, proposta), p.variacao))
        return 2;
    return 1;
}
