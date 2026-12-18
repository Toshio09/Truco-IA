#ifndef JOGO_H
#define JOGO_H

#include "tipos.h"

bool jogo_montar_observacao(
    const EstadoJogo *jogo,
    int jogador_id,
    ObservacaoIA *obs
);

void jogo_inicializar(EstadoJogo *jogo);

void jogo_nova_mao(EstadoJogo *jogo);

bool jogo_jogar_carta(
    EstadoJogo *jogo,
    int jogador_id,
    Carta carta
);

bool jogo_processar_acao(
    EstadoJogo *jogo,
    AcaoJogo acao
);

void jogo_processar_aposta(
    EstadoJogo *jogo,
    AcaoJogo acao
);

void jogo_avancar(EstadoJogo *jogo);

void jogo_finalizar_mao(EstadoJogo *jogo);

bool jogo_verificar_vencedor(EstadoJogo *jogo);

#endif