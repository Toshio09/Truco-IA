
#include <stdio.h>
#include <assert.h>

#include "regras.h"
#include "cartas.h"

int main(void)
{
    printf("Iniciando testes de regras...\n\n");

    // TESTE 1: identificar a manilha
    Carta vira = carta_criar(SEIS, COPAS);

    ValorCarta manilha = regras_identificar_manilha(vira);

    assert(manilha == SETE);

    printf("Teste 1 aprovado: vira seis gera manilha sete.\n");

    // TESTE 2: tres vence dois
    Carta tres = carta_criar(TRES, OUROS);
    Carta dois = carta_criar(DOIS, PAUS);

    assert(regras_comparar_cartas(tres, dois, SETE) > 0);

    printf("Teste 2 aprovado: tres vence dois.\n");

    // TESTE 3: hierarquia dos naipes das manilhas
    Carta sete_paus = carta_criar(SETE, PAUS);
    Carta sete_copas = carta_criar(SETE, COPAS);
    Carta sete_espadas = carta_criar(SETE, ESPADAS);
    Carta sete_ouros = carta_criar(SETE, OUROS);

    assert(regras_comparar_cartas(sete_paus, sete_copas, SETE) > 0);
    assert(regras_comparar_cartas(sete_copas, sete_espadas, SETE) > 0);
    assert(regras_comparar_cartas(sete_espadas, sete_ouros, SETE) > 0);

    printf("Teste 3 aprovado: hierarquia dos naipes correta.\n");

    // TESTE 4: manilha vence carta comum
    Carta quatro = carta_criar(QUATRO, PAUS);

    assert(regras_comparar_cartas(sete_ouros, quatro, SETE) > 0);

    printf("Teste 4 aprovado: manilha vence carta comum.\n");

    // TESTE 5: cartas iguais empatam
    Carta tres_copas = carta_criar(TRES, COPAS);
    Carta outro_tres_copas = carta_criar(TRES, COPAS);

    assert(regras_comparar_cartas(tres_copas, outro_tres_copas, SETE) == 0);

    printf("Teste 5 aprovado: cartas de mesma forca empatam.\n");

    // TESTE 6: resolver uma rodada
    Rodada rodada = {0};

    rodada.quantidade_jogadas = 4;
    rodada.jogadores[0] = 0;
    rodada.jogadores[1] = 1;
    rodada.jogadores[2] = 2;
    rodada.jogadores[3] = 3;

    rodada.cartas_jogadas[0] = carta_criar(TRES, OUROS);
    rodada.cartas_jogadas[1] = carta_criar(DOIS, PAUS);
    rodada.cartas_jogadas[2] = carta_criar(AS, COPAS);
    rodada.cartas_jogadas[3] = carta_criar(REI, ESPADAS);

    int vencedor = regras_resolver_rodada(&rodada, SETE);

    assert(vencedor == 0);

    printf("Teste 6 aprovado: vencedor da rodada identificado.\n");

    // TESTE 7: resolver uma mao
    Rodada rodadas[3] = {0};

    // Equipe A vence a primeira rodada.
    rodadas[0].vencedor = 0;
    rodadas[0].finalizada = true;

    // Equipe B vence a segunda rodada.
    rodadas[1].vencedor = 1;
    rodadas[1].finalizada = true;

    // Equipe A vence a terceira rodada.
    rodadas[2].vencedor = 2;
    rodadas[2].finalizada = true;

    int equipe_vencedora = regras_resolver_mao(rodadas, 3);

    assert(equipe_vencedora == EQUIPE_A);

    printf("Teste 7 aprovado: equipe vencedora da mao identificada.\n");

    // TESTE 8: pontuacao de uma mao normal
    assert(regras_calcular_pontuacao(1) == 1);

    printf("Teste 8 aprovado: pontuacao normal correta.\n");

    // TESTE 9: progressao do truco
    assert(regras_proximo_valor_aposta(1) == 3);
    assert(regras_proximo_valor_aposta(3) == 6);
    assert(regras_proximo_valor_aposta(6) == 9);
    assert(regras_proximo_valor_aposta(9) == 12);

    printf("Teste 9 aprovado: progressao do truco correta.\n");

    printf("\nTodos os testes de regras passaram!\n");

    return 0;
}
