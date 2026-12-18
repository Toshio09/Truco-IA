
#include <stdlib.h>

#include "baralho.h"
#include "pilha.h"
#include "cartas.h"

/* Verifica integridade sem alterar a colecao original. */
static bool baralho_registrar_carta(Carta carta,
                                  bool vistas[OUROS + 1][TRES + 1])
{
    if (!carta.valida || !carta_criar(carta.valor, carta.naipe).valida)
        return false;
    if (vistas[carta.naipe][carta.valor])
        return false;
    vistas[carta.naipe][carta.valor] = true;
    return true;
}

static bool baralho_monte_valido(const Pilha *monte)
{
    bool vistas[OUROS + 1][TRES + 1] = {{false}};
    if (monte == NULL || (!pilha_vazia(monte) && pilha_tamanho(monte) == 0))
        return false;
    Pilha copia = *monte;
    Carta carta;
    while (pilha_pop(&copia, &carta))
        if (!baralho_registrar_carta(carta, vistas))
            return false;
    return pilha_vazia(&copia);
}

/*
 * Cria um baralho espanhol com exatamente 40 cartas.
 *
 * Cada um dos quatro naipes possui dez valores:
 * Quatro, Cinco, Seis, Sete, Dama, Valete, Rei,
 * As, Dois e Tres.
 */
void baralho_inicializar(Baralho *b)
{
    if (b == NULL) {
        return;
    }

    const Naipe naipes[] = {
        PAUS, COPAS, ESPADAS, OUROS
    };

    const ValorCarta valores[] = {
        QUATRO, CINCO, SEIS, SETE, DAMA,
        VALETE, REI, AS, DOIS, TRES
    };

    b->quantidade = 0;

    for (int i = 0; i < (int)(sizeof naipes / sizeof naipes[0]); i++) {
        for (int j = 0; j < (int)(sizeof valores / sizeof valores[0]); j++) {

            Carta carta = carta_criar(valores[j], naipes[i]);

            if (!carta.valida) {
                b->quantidade = 0;
                return;
            }

            b->cartas[b->quantidade] = carta;
            b->quantidade++;
        }
    }
}

/*
 * Embaralha as cartas utilizando o algoritmo Fisher-Yates.
 *
 * A funcao rand() gera os indices pseudoaleatorios.
 * A semente do gerador deve ser inicializada uma unica vez
 * na funcao main(), utilizando srand().
 */
void baralho_embaralhar(Baralho *b)
{
    if (b == NULL || b->quantidade != TOTAL_CARTAS) {
        return;
    }

    for (int i = b->quantidade - 1; i > 0; i--) {

        /* Amostragem por rejeicao evita vies do operador %. */
        unsigned long faixa = (unsigned long)i + 1UL;
        unsigned long amplitude = (unsigned long)RAND_MAX + 1UL;
        unsigned long limite = amplitude - amplitude % faixa;
        unsigned long sorteio;
        do {
            sorteio = (unsigned long)rand();
        } while (sorteio >= limite);
        int j = (int)(sorteio % faixa);

        Carta temporaria = b->cartas[i];
        b->cartas[i] = b->cartas[j];
        b->cartas[j] = temporaria;
    }
}

/*
 * Transfere as cartas do vetor Baralho para a Pilha.
 *
 * A pilha e inicializada antes da transferencia.
 * As cartas sao inseridas uma a uma utilizando pilha_push().
 *
 * Ao final, a ultima carta do vetor sera a primeira
 * a ser retirada da pilha.
 */
bool baralho_carregar_monte(const Baralho *b, Pilha *monte)
{
    if (b == NULL || monte == NULL) {
        return false;
    }

    if (b->quantidade != TOTAL_CARTAS) {
        return false;
    }

    /* Verifica todas as cartas antes de alterar a pilha. */
    bool vistas[OUROS + 1][TRES + 1] = {{false}};
    for (int i = 0; i < TOTAL_CARTAS; i++) {
        if (!baralho_registrar_carta(b->cartas[i], vistas)) {
            return false;
        }
    }

    pilha_inicializar(monte);

    for (int i = 0; i < TOTAL_CARTAS; i++) {

        if (!pilha_push(monte, b->cartas[i])) {
            pilha_destruir(monte);
            return false;
        }
    }

    return true;
}

/*
 * Distribui tres cartas para cada um dos quatro jogadores.
 *
 * A funcao utiliza uma copia temporaria da pilha e dos
 * jogadores. Assim, uma falha durante a distribuicao
 * nao altera os dados originais.
 */
bool baralho_distribuir(
    Pilha *monte,
    Jogador jogadores[TOTAL_JOGADORES]
)
{
    if (monte == NULL || jogadores == NULL) {
        return false;
    }

    /* Sao necessarias pelo menos 12 cartas. */
    if (!baralho_monte_valido(monte) ||
        pilha_tamanho(monte) < TOTAL_JOGADORES * MAX_CARTAS_MAO) {
        return false;
    }

    /*
     * Neste projeto, a distribuicao pressupoe que os jogadores
     * ainda nao possuem cartas na mao.
     */
    for (int i = 0; i < TOTAL_JOGADORES; i++) {

        if (jogadores[i].quantidade_cartas != 0) {
            return false;
        }
    }

    /*
     * Copias temporarias: as operacoes sao realizadas nelas.
     * Os dados originais so sao atualizados ao final.
     */
    Pilha monte_temporario = *monte;

    Jogador jogadores_temporarios[TOTAL_JOGADORES];

    for (int i = 0; i < TOTAL_JOGADORES; i++) {
        jogadores_temporarios[i] = jogadores[i];
    }

    /* Distribui tres cartas para cada jogador. */
    for (int i = 0; i < TOTAL_JOGADORES; i++) {

        for (int j = 0; j < MAX_CARTAS_MAO; j++) {

            Carta carta;

            if (!pilha_pop(&monte_temporario, &carta)) {
                return false;
            }

            jogadores_temporarios[i].cartas[j] = carta;
            jogadores_temporarios[i].quantidade_cartas++;
        }
    }

    /*
     * Todas as 12 cartas foram retiradas com sucesso.
     * Agora atualizamos os dados originais.
     */
    *monte = monte_temporario;

    for (int i = 0; i < TOTAL_JOGADORES; i++) {
        jogadores[i] = jogadores_temporarios[i];
    }

    return true;
}

/*
 * Retira a proxima carta do monte para utiliza-la como vira.
 */
bool baralho_revelar_vira(Pilha *monte, Carta *vira)
{
    if (monte == NULL || vira == NULL) {
        return false;
    }

    Carta topo;
    if (!pilha_top(monte, &topo) || !topo.valida ||
        !carta_criar(topo.valor, topo.naipe).valida) {
        return false;
    }

    return pilha_pop(monte, vira);
}

