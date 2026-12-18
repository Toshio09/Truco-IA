
#include <stdio.h>
#include <assert.h>

#include "pilha.h"
#include "cartas.h"

int main(void)
{
    Pilha p;
    Carta carta;

    // TESTE 1: inicializar a pilha
    pilha_inicializar(&p);

    assert(pilha_vazia(&p));
    assert(pilha_tamanho(&p) == 0);

    printf("Teste 1 aprovado: pilha vazia.\n");

    // TESTE 2: inserir cartas
    Carta c1 = {QUATRO, PAUS, true};
    Carta c2 = {CINCO, COPAS, true};
    Carta c3 = {SEIS, ESPADAS, true};

    assert(pilha_push(&p, c1));
    assert(pilha_push(&p, c2));
    assert(pilha_push(&p, c3));

    assert(pilha_tamanho(&p) == 3);

    printf("Teste 2 aprovado: insercao.\n");

    // TESTE 3: verificar o topo
    assert(pilha_top(&p, &carta));
    assert(carta_igual(carta, c3));

    printf("Teste 3 aprovado: topo correto.\n");

    // TESTE 4: remover cartas
    assert(pilha_pop(&p, &carta));
    assert(carta_igual(carta, c3));

    assert(pilha_pop(&p, &carta));
    assert(carta_igual(carta, c2));

    assert(pilha_pop(&p, &carta));
    assert(carta_igual(carta, c1));

    assert(pilha_vazia(&p));

    printf("Teste 4 aprovado: remocao na ordem correta.\n");

    // TESTE 5: tentar remover de uma pilha vazia
    assert(!pilha_pop(&p, &carta));

    printf("Teste 5 aprovado: remocao de pilha vazia.\n");

    pilha_destruir(&p);

    printf("\nTodos os testes da pilha passaram!\n");

    return 0;
}
