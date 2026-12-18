#ifndef INTELIGENCIA_H
#define INTELIGENCIA_H

#include "tipos.h"

Carta ia_escolher_carta(
    const ObservacaoIA *obs,
    TipoJogador perfil
);

int ia_avaliar_mao(
    const ObservacaoIA *obs
);

int ia_decidir_truco(
    const ObservacaoIA *obs,
    TipoJogador perfil
);

int ia_responder_truco(
    const ObservacaoIA *obs,
    TipoJogador perfil
);

#endif