
#include "pilha.h"
#include <stddef.h>

/*
 * Inicializa a pilha.
 * Uma pilha vazia possui topo igual a -1.
 */
void pilha_inicializar(Pilha *p)
{
    if (p == NULL) {
        return;
    }

    p->topo = -1;
}

/*
 * Insere uma carta no topo da pilha.
 * Retorna false se a pilha estiver cheia ou o ponteiro for inválido.
 */
bool pilha_push(Pilha *p, Carta carta)
{
    if (p == NULL) {
        return false;
    }

    /* Verifica se o topo está dentro dos limites esperados. */
    if (p->topo < -1 || p->topo >= TOTAL_CARTAS - 1) {
        return false;
    }

    /* Avança o topo e armazena a carta. */
    p->topo++;
    p->dados[p->topo] = carta;

    return true;
}

/*
 * Remove a carta do topo e a retorna pelo ponteiro carta.
 * Retorna false se a pilha estiver vazia ou algum ponteiro for inválido.
 */
bool pilha_pop(Pilha *p, Carta *carta)
{
    if (p == NULL || carta == NULL) {
        return false;
    }

    /* Verifica se existe uma carta no topo. */
    if (p->topo < 0 || p->topo >= TOTAL_CARTAS) {
        return false;
    }

    /* Retorna a carta que estava no topo. */
    *carta = p->dados[p->topo];

    /* Remove logicamente a carta, recuando o topo. */
    p->topo--;

    return true;
}

/*
 * Consulta a carta do topo sem removê-la.
 */
bool pilha_top(const Pilha *p, Carta *carta)
{
    if (p == NULL || carta == NULL) {
        return false;
    }

    if (p->topo < 0 || p->topo >= TOTAL_CARTAS) {
        return false;
    }

    *carta = p->dados[p->topo];

    return true;
}

/*
 * Verifica se a pilha está vazia.
 */
bool pilha_vazia(const Pilha *p)
{
    if (p == NULL) {
        return true;
    }

    return p->topo == -1;
}

/*
 * Retorna a quantidade de cartas armazenadas na pilha.
 */
int pilha_tamanho(const Pilha *p)
{
    if (p == NULL || p->topo < 0 ||
        p->topo >= TOTAL_CARTAS) {
        return 0;
    }

    return p->topo + 1;
}

/*
 * Deixa a pilha em estado vazio.
 * Não utiliza free, pois não existe alocação dinâmica.
 */
void pilha_destruir(Pilha *p)
{
    if (p == NULL) {
        return;
    }

    p->topo = -1;
}
