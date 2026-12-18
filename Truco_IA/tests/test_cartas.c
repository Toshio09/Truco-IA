
#include <stdio.h>
#include <assert.h>

#include "cartas.h"

int main(void)
{
    printf("Iniciando testes de cartas...\n\n");

    // TESTE 1: criar o quatro de paus
    Carta c1 = carta_criar(QUATRO, PAUS);

    assert(c1.valida == true);
    assert(c1.valor == QUATRO);
    assert(c1.naipe == PAUS);

    printf("Teste 1 aprovado: quatro de paus criado.\n");

    // TESTE 2: criar o três de copas
    Carta c2 = carta_criar(TRES, COPAS);

    assert(c2.valida == true);
    assert(c2.valor == TRES);
    assert(c2.naipe == COPAS);

    printf("Teste 2 aprovado: tres de copas criado.\n");

    // TESTE 3: cartas iguais
    Carta c3 = carta_criar(QUATRO, PAUS);

    assert(carta_igual(c1, c3));

    printf("Teste 3 aprovado: cartas iguais identificadas.\n");

    // TESTE 4: cartas diferentes
    assert(!carta_igual(c1, c2));

    Carta c4 = carta_criar(QUATRO, COPAS);

    assert(!carta_igual(c1, c4));

    printf("Teste 4 aprovado: cartas diferentes identificadas.\n");

    // TESTE 5: representação textual
    assert(carta_valor_texto(TRES) != NULL);
    assert(carta_nome(c1) != NULL);

    printf("Teste 5 aprovado: nomes das cartas retornados.\n");

    // TESTE 6: valores inválidos
    Carta invalida = carta_criar((ValorCarta) 100, PAUS);

    assert(invalida.valida == false);

    printf("Teste 6 aprovado: valor invalido tratado.\n");

    printf("\nTodos os testes de cartas passaram!\n");

    return 0;
}
