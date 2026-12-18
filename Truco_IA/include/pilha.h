#ifndef PILHA_H
#define PILHA_H

#include "tipos.h"

void pilha_inicializar(Pilha *p);

bool pilha_push(Pilha *p, Carta carta);

bool pilha_pop(Pilha *p, Carta *carta);

bool pilha_top(const Pilha *p, Carta *carta);

bool pilha_vazia(const Pilha *p);

int pilha_tamanho(const Pilha *p);

void pilha_destruir(Pilha *p);

#endif