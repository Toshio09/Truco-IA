#ifndef INTERFACE_H
#define INTERFACE_H

#include "tipos.h"

void interface_inicializar(void);

void interface_desenhar(
    const EstadoJogo *jogo
);

int interface_processar_eventos(
    const EstadoJogo *jogo,
    Carta *carta_selecionada
);

void interface_encerrar(void);

typedef enum {
    EVENTO_NENHUM,
    EVENTO_JOGAR_CARTA,
    EVENTO_PEDIR_TRUCO,
    EVENTO_ACEITAR_TRUCO,
    EVENTO_RECUSAR_TRUCO,
    EVENTO_AUMENTAR_APOSTA,
    EVENTO_CONTINUAR,
    EVENTO_INICIAR,
    EVENTO_NOVA_PARTIDA,
    EVENTO_SAIR
} EventoInterface;

#endif