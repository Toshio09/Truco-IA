
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "jogo.h"
#include "cartas.h"

int main(void)
{
    srand(2026); /* Semente fixa para teste reproduzivel. */
    printf("Iniciando testes do jogo...\n\n");

    EstadoJogo jogo = {0};

    // TESTE 1: inicializar partida
    jogo_inicializar(&jogo);

    printf("Teste 1 aprovado: inicializacao executada.\n");

    // TESTE 2: verificar os quatro jogadores
    for (int i = 0; i < TOTAL_JOGADORES; i++) {
        assert(jogo.jogadores[i].id == i);
    }

    printf("Teste 2 aprovado: quatro jogadores identificados.\n");

    // TESTE 3: verificar as equipes
    assert(jogo.jogadores[0].equipe == EQUIPE_A);
    assert(jogo.jogadores[2].equipe == EQUIPE_A);
    assert(jogo.jogadores[1].equipe == EQUIPE_B);
    assert(jogo.jogadores[3].equipe == EQUIPE_B);

    printf("Teste 3 aprovado: jogadores distribuidos nas equipes corretas.\n");

    // TESTE 4: verificar a distribuicao das cartas
    for (int i = 0; i < TOTAL_JOGADORES; i++) {
        assert(jogo.jogadores[i].quantidade_cartas == MAX_CARTAS_MAO);

        for (int j = 0; j < MAX_CARTAS_MAO; j++) {
            assert(jogo.jogadores[i].cartas[j].valida);
        }
    }

    printf("Teste 4 aprovado: cada jogador recebeu tres cartas.\n");

    // TESTE 5: verificar se o jogador atual e valido
    assert(jogo.current_player >= 0);
    assert(jogo.current_player < TOTAL_JOGADORES);

    printf("Teste 5 aprovado: jogador atual valido.\n");

    // TESTE 6: tentar jogar uma carta que o jogador nao possui
    int jogador_atual = jogo.current_player;

    Carta carta_inexistente = carta_criar(
        (ValorCarta) 100,
        (Naipe) 100
    );

    assert(!jogo_jogar_carta(
        &jogo,
        jogador_atual,
        carta_inexistente
    ));

    printf("Teste 6 aprovado: carta invalida recusada.\n");

    // TESTE 7: jogar uma carta que o jogador possui
    Carta carta_escolhida = jogo.jogadores[jogador_atual].cartas[0];

    int quantidade_antes =
        jogo.jogadores[jogador_atual].quantidade_cartas;

    assert(carta_escolhida.valida);

    assert(jogo_jogar_carta(
        &jogo,
        jogador_atual,
        carta_escolhida
    ));

    assert(
        jogo.jogadores[jogador_atual].quantidade_cartas
        == quantidade_antes - 1
    );

    printf("Teste 7 aprovado: carta valida jogada.\n");

    // TESTE 8: verificar se o estado continua consistente
    assert(jogo.current_player >= 0);
    assert(jogo.current_player < TOTAL_JOGADORES);

    printf("Teste 8 aprovado: estado da partida continua consistente.\n");

    // TESTE 9: verificar pontuacao inicial
    assert(jogo.equipes[EQUIPE_A].pontuacao == 0);
    assert(jogo.equipes[EQUIPE_B].pontuacao == 0);

    printf("Teste 9 aprovado: pontuacao inicial correta.\n");

    printf("\nTodos os testes basicos do jogo passaram!\n");

    return 0;
}
