
#include <stdio.h>
#include <assert.h>

#include "baralho.h"
#include "cartas.h"

int main(void)
{
    printf("Iniciando testes de baralho...\n\n");

    Baralho baralho;

    // TESTE 1: inicialização
    baralho_inicializar(&baralho);

    assert(baralho.quantidade == TOTAL_CARTAS);

    printf("Teste 1 aprovado: baralho possui 40 cartas.\n");

    // TESTE 2: verificar se todas as cartas são válidas
    for (int i = 0; i < TOTAL_CARTAS; i++) {
        assert(baralho.cartas[i].valida);
    }

    printf("Teste 2 aprovado: todas as cartas sao validas.\n");

    // TESTE 3: verificar se cada combinação aparece uma única vez
    for (int i = 0; i < TOTAL_CARTAS; i++) {
        for (int j = i + 1; j < TOTAL_CARTAS; j++) {
            assert(!carta_igual(baralho.cartas[i], baralho.cartas[j]));
        }
    }

    printf("Teste 3 aprovado: nao existem cartas duplicadas.\n");

    // TESTE 4: embaralhamento
    baralho_embaralhar(&baralho);

    assert(baralho.quantidade == TOTAL_CARTAS);

    for (int i = 0; i < TOTAL_CARTAS; i++) {
        assert(baralho.cartas[i].valida);
    }

    printf("Teste 4 aprovado: embaralhamento preservou as cartas.\n");

    // TESTE 5: carregar o monte
    Pilha monte;
    pilha_inicializar(&monte);

    assert(baralho_carregar_monte(&baralho, &monte));
    assert(pilha_tamanho(&monte) == TOTAL_CARTAS);

    printf("Teste 5 aprovado: monte carregado com 40 cartas.\n");

    // TESTE 6: distribuir as cartas
    Jogador jogadores[TOTAL_JOGADORES] = {0};

    for (int i = 0; i < TOTAL_JOGADORES; i++) {
        jogadores[i].quantidade_cartas = 0;
    }

    assert(baralho_distribuir(&monte, jogadores));

    for (int i = 0; i < TOTAL_JOGADORES; i++) {
        assert(jogadores[i].quantidade_cartas == MAX_CARTAS_MAO);
    }

    assert(pilha_tamanho(&monte) == 28);

    printf("Teste 6 aprovado: tres cartas distribuidas para cada jogador.\n");

    // TESTE 7: revelar a vira
    Carta vira;

    assert(baralho_revelar_vira(&monte, &vira));
    assert(vira.valida);
    assert(pilha_tamanho(&monte) == 27);

    printf("Teste 7 aprovado: vira revelada e retirada do monte.\n");

    // TESTE 8: distribuição sem cartas suficientes
    Pilha monte_pequeno;
    pilha_inicializar(&monte_pequeno);

    Jogador jogadores_teste[TOTAL_JOGADORES] = {0};

    // Coloca apenas duas cartas no monte.
    Carta carta = carta_criar(QUATRO, PAUS);
    assert(pilha_push(&monte_pequeno, carta));
    assert(pilha_push(&monte_pequeno, carta_criar(CINCO, PAUS)));

    assert(!baralho_distribuir(&monte_pequeno, jogadores_teste));

    assert(pilha_tamanho(&monte_pequeno) == 2);

    printf("Teste 8 aprovado: distribuicao insuficiente recusada.\n");

    pilha_destruir(&monte);
    pilha_destruir(&monte_pequeno);

    printf("\nTodos os testes de baralho passaram!\n");

    return 0;
}
