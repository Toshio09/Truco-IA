#ifndef BARALHO_H
#define BARALHO_H

#include "tipos.h"
#include "pilha.h"

void baralho_inicializar(Baralho *b);

void baralho_embaralhar(Baralho *b);

bool baralho_distribuir(
    Pilha *monte,
    Jogador jogadores[TOTAL_JOGADORES]
);

bool baralho_revelar_vira(
    Pilha *monte,
    Carta *vira
);

bool baralho_carregar_monte(
    const Baralho *b,
    Pilha *monte
);

#endif