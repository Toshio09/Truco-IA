#ifndef CARTAS_H
#define CARTAS_H

#include "tipos.h"

Carta carta_criar(ValorCarta valor, Naipe naipe);

bool carta_igual(Carta a, Carta b);

const char* carta_nome(Carta carta);

const char* carta_valor_texto(ValorCarta valor);

#endif