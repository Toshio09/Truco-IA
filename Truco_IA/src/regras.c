

#include <stdbool.h>

#include "regras.h"
#include "cartas.h"

/*
 * Retorna a posição de força de uma carta comum.
 *
 * Quanto menor o número retornado, mais forte é a carta.
 * As manilhas são tratadas separadamente.
 *
 * Ordem:
 * 3, 2, AS, REI, VALETE, DAMA, 7, 6, 5, 4.
 */
static int regras_forca_carta(ValorCarta valor)
{
    switch (valor)
    {
        case TRES:    return 0;
        case DOIS:    return 1;
        case AS:      return 2;
        case REI:     return 3;
        case VALETE:  return 4;
        case DAMA:    return 5;
        case SETE:    return 6;
        case SEIS:    return 7;
        case CINCO:   return 8;
        case QUATRO:  return 9;

        default:
            return -1;
    }
}

/*
 * Retorna a força do naipe de uma manilha.
 *
 * Paus > Copas > Espadas > Ouros.
 * Quanto menor o número, mais forte o naipe.
 */
static int regras_forca_naipe(Naipe naipe)
{
    switch (naipe)
    {
        case PAUS:    return 0;
        case COPAS:   return 1;
        case ESPADAS: return 2;
        case OUROS:   return 3;

        default:
            return -1;
    }
}

/*
 * Converte o ID de um jogador para sua equipe.
 *
 * Equipe A: jogadores 0 e 2.
 * Equipe B: jogadores 1 e 3.
 *
 * Retorna -1 se o ID for inválido.
 */
static int regras_identificar_equipe(int jogador_id)
{
    if (jogador_id < 0 || jogador_id >= TOTAL_JOGADORES)
    {
        return -1;
    }

    if (jogador_id % 2 == 0)
    {
        return EQUIPE_A;
    }

    return EQUIPE_B;
}

/*
 * Identifica o valor das manilhas a partir da vira.
 *
 * A manilha é sempre o valor seguinte ao da vira.
 * Depois do TRES, a sequência volta ao QUATRO.
 */
ValorCarta regras_identificar_manilha(Carta vira)
{
    if (!vira.valida || !carta_criar(vira.valor, vira.naipe).valida)
    {
        return QUATRO;
    }

    if (vira.valor < QUATRO || vira.valor > TRES)
    {
        return QUATRO;
    }

    if (vira.valor == TRES)
    {
        return QUATRO;
    }

    return (ValorCarta)(vira.valor + 1);
}

/*
 * Compara duas cartas.
 *
 * Retornos:
 *  1: carta a é mais forte.
 * -1: carta b é mais forte.
 *  0: empate ou alguma carta inválida.
 */
int regras_comparar_cartas(
    Carta a,
    Carta b,
    ValorCarta manilha
)
{
    int forca_a;
    int forca_b;

    int naipe_a;
    int naipe_b;

    if (!a.valida || !b.valida)
    {
        return 0;
    }

    if (a.valor < QUATRO || a.valor > TRES ||
        b.valor < QUATRO || b.valor > TRES)
    {
        return 0;
    }

    if (a.naipe < PAUS || a.naipe > OUROS ||
        b.naipe < PAUS || b.naipe > OUROS)
    {
        return 0;
    }

    if (manilha < QUATRO || manilha > TRES)
    {
        return 0;
    }

    /*
     * Caso 1: as duas cartas são manilhas.
     * O naipe determina a vencedora.
     */
    if (a.valor == manilha && b.valor == manilha)
    {
        naipe_a = regras_forca_naipe(a.naipe);
        naipe_b = regras_forca_naipe(b.naipe);

        if (naipe_a < naipe_b)
        {
            return 1;
        }

        if (naipe_b < naipe_a)
        {
            return -1;
        }

        return 0;
    }

    /*
     * Caso 2: somente a carta A é manilha.
     */
    if (a.valor == manilha)
    {
        return 1;
    }

    /*
     * Caso 3: somente a carta B é manilha.
     */
    if (b.valor == manilha)
    {
        return -1;
    }

    /*
     * Caso 4: nenhuma carta é manilha.
     * Comparamos a força comum dos valores.
     */
    forca_a = regras_forca_carta(a.valor);
    forca_b = regras_forca_carta(b.valor);

    if (forca_a < 0 || forca_b < 0)
    {
        return 0;
    }

    if (forca_a < forca_b)
    {
        return 1;
    }

    if (forca_b < forca_a)
    {
        return -1;
    }

    return 0;
}

/*
 * Resolve uma rodada completa.
 *
 * Considera que:
 * - quantidade_jogadas deve ser 4;
 * - cartas_jogadas[i] pertence a jogadores[i];
 * - os IDs dos jogadores devem ser válidos.
 *
 * Se os jogadores das duas equipes empatarem na maior força,
 * a rodada termina empatada.
 *
 * Se os dois parceiros tiverem a maior força, a equipe vence.
 * Nesse caso, retorna o ID do parceiro que jogou primeiro.
 *
 * Retorna:
 * - ID do jogador representante da equipe vencedora;
 * - -1 em caso de empate ou dados inválidos.
 */


int regras_resolver_rodada(const Rodada *rodada, ValorCarta manilha)
{
    if (rodada == NULL || rodada->quantidade_jogadas != TOTAL_JOGADORES ||
        manilha < QUATRO || manilha > TRES)
        return -1;

    bool jogadores_encontrados[TOTAL_JOGADORES] = {false};
    bool equipes_maximas[TOTAL_EQUIPES] = {false};
    Carta maxima = {0};
    int representante = -1;

    for (int i = 0; i < TOTAL_JOGADORES; i++)
    {
        Carta carta = rodada->cartas_jogadas[i];
        int id = rodada->jogadores[i];
        int equipe = regras_identificar_equipe(id);
        if (equipe < 0 || jogadores_encontrados[id] ||
            !carta.valida || !carta_criar(carta.valor, carta.naipe).valida)
            return -1;
        jogadores_encontrados[id] = true;
        for (int j = 0; j < i; j++)
            if (carta_igual(carta, rodada->cartas_jogadas[j]))
                return -1;

        int comparacao = representante < 0 ? 1 :
            regras_comparar_cartas(carta, maxima, manilha);
        if (comparacao > 0)
        {
            maxima = carta;
            representante = id;
            equipes_maximas[EQUIPE_A] = false;
            equipes_maximas[EQUIPE_B] = false;
            equipes_maximas[equipe] = true;
        }
        else if (comparacao == 0)
        {
            equipes_maximas[equipe] = true;
        }
    }
    return equipes_maximas[EQUIPE_A] && equipes_maximas[EQUIPE_B] ?
        -1 : representante;
}

int regras_resolver_mao(
    const Rodada rodadas[3],
    int quantidade_rodadas
)
{
    int equipe[3];
    int i;

    if (rodadas == NULL)
    {
        return -1;
    }

    if (quantidade_rodadas < 1 || quantidade_rodadas > 3)
    {
        return -1;
    }

    /*
     * Identifica a equipe vencedora de cada rodada.
     */
    for (i = 0; i < quantidade_rodadas; i++)
{
    if (!rodadas[i].finalizada)
    {
        return -1;
    }

    if (rodadas[i].vencedor == -1)
    {
        equipe[i] = -1;
    }
    else
    {
        equipe[i] = regras_identificar_equipe(
            rodadas[i].vencedor
        );

        if (equipe[i] == -1)
        {
            return -1;
        }
    }
}

    /*
     * Apenas uma rodada foi concluída:
     * ainda não é possível determinar a mão.
     */
    if (quantidade_rodadas == 1)
    {
        return -1;
    }

    /*
     * Duas rodadas foram concluídas.
     */
    if (quantidade_rodadas == 2)
    {
        /*
         * Primeira e segunda rodadas empatadas:
         * a terceira rodada será decisiva.
         */
        if (equipe[0] == -1 && equipe[1] == -1)
        {
            return -1;
        }

        /*
         * Se uma rodada foi vencida e a outra empatou,
         * vence a equipe que ganhou a rodada.
         */
        if (equipe[0] == -1)
        {
            return equipe[1];
        }

        if (equipe[1] == -1)
        {
            return equipe[0];
        }

        /*
         * A mesma equipe venceu as duas rodadas.
         */
        if (equipe[0] == equipe[1])
        {
            return equipe[0];
        }

        /*
         * Cada equipe venceu uma rodada.
         * A terceira será necessária.
         */
        return -1;
    }

    /*
     * Três rodadas foram concluídas.
     */

    /*
     * Primeira rodada empatada:
     * quem vencer a segunda leva a mão.
     * Se a segunda também empatar, a terceira decide.
     */
    if (equipe[0] == -1)
    {
        if (equipe[1] != -1)
        {
            return equipe[1];
        }

        return equipe[2];
    }

    /*
     * Primeira rodada teve vencedora.
     * Se a segunda empatou, vence a primeira.
     */
    if (equipe[1] == -1)
    {
        return equipe[0];
    }

    /*
     * A mesma equipe venceu as duas primeiras rodadas.
     */
    if (equipe[0] == equipe[1])
    {
        return equipe[0];
    }

    /*
     * Cada equipe venceu uma das duas primeiras rodadas.
     * Se a terceira empatar, vence quem ganhou a primeira.
     */
    if (equipe[2] == -1)
    {
        return equipe[0];
    }

    /*
     * Se a terceira teve vencedora, ela decide a mão.
     */
    return equipe[2];
}

/*
 * Retorna a pontuação correspondente a uma aposta válida.
 *
 * Valores permitidos: 1, 3, 6, 9 e 12.
 * Retorna 0 para valores inválidos.
 */
int regras_calcular_pontuacao(int valor_aposta)
{
    switch (valor_aposta)
    {
        case 1:
        case 3:
        case 6:
        case 9:
        case 12:
            return valor_aposta;

        default:
            return 0;
    }
}

/*
 * Retorna o próximo valor da sequência de apostas.
 *
 * Sequência: 1 -> 3 -> 6 -> 9 -> 12.
 *
 * Quando a aposta já vale 12, permanece em 12.
 * Retorna 0 para valores inválidos.
 */
int regras_proximo_valor_aposta(int valor_atual)
{
    switch (valor_atual)
    {
        case 1:  return 3;
        case 3:  return 6;
        case 6:  return 9;
        case 9:  return 12;
        case 12: return 12;

        default:
            return 0;
    }
}

