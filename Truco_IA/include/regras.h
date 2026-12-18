#ifndef REGRAS_H
#define REGRAS_H

#include "tipos.h"

ValorCarta regras_identificar_manilha(Carta vira);

int regras_comparar_cartas(
    Carta a,
    Carta b,
    ValorCarta manilha
);

int regras_resolver_rodada(
    const Rodada *rodada,
    ValorCarta manilha
);

int regras_resolver_mao(
    const Rodada rodadas[3],
    int quantidade_rodadas
);

int regras_calcular_pontuacao(
    int valor_aposta
);

int regras_proximo_valor_aposta(
    int valor_atual
);

#endif