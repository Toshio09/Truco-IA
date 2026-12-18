#ifndef HISTORICO_H
#define HISTORICO_H

#include "tipos.h"

void historico_inicializar(Historico *h);

bool historico_registrar(
    Historico *h,
    Carta carta,
    int jogador_id,
    int numero_mao,
    int numero_rodada
);

bool historico_consultar(
    const Historico *h,
    int indice,
    RegistroCarta *registro
);

void historico_limpar_mao(Historico *h);

#endif