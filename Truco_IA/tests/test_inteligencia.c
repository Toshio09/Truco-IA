
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "inteligencia.h"
#include "cartas.h"

int main(void)
{
    srand(2026);
    printf("Iniciando testes de inteligencia artificial...\n\n");

    ObservacaoIA obs = {0};

    obs.quantidade_cartas = 3;
    obs.cartas_proprias[0] = carta_criar(QUATRO, PAUS);
    obs.cartas_proprias[1] = carta_criar(SETE, COPAS);
    obs.cartas_proprias[2] = carta_criar(TRES, OUROS);

    obs.vira = carta_criar(SEIS, ESPADAS);
    obs.placar_proprio = 0;
    obs.placar_adversario = 0;
    obs.valor_aposta = 1;
    obs.valor_aposta_anterior = 1;
    obs.pode_aumentar = true;
    obs.rodada_atual = 0;
    obs.jogador_atual = 1;
    obs.numero_mao = 1;

    // TESTE 1: escolher uma carta
    Carta escolhida = ia_escolher_carta(
        &obs,
        BOT_CONSERVADOR
    );

    assert(escolhida.valida);

    printf("Teste 1 aprovado: bot escolheu uma carta valida.\n");

    // TESTE 2: verificar se a carta pertence a mao do bot
    bool pertence = false;

    for (int i = 0; i < obs.quantidade_cartas; i++) {
        if (carta_igual(escolhida, obs.cartas_proprias[i])) {
            pertence = true;
            break;
        }
    }

    assert(pertence);

    printf("Teste 2 aprovado: bot escolheu uma carta propria.\n");

    // TESTE 3: avaliar a mao
    int avaliacao = ia_avaliar_mao(&obs);

    // A avaliacao deve ser um valor inteiro retornado pela funcao.
    // Nao exigimos uma pontuacao especifica, pois isso depende
    // da estrategia implementada.
    (void)avaliacao;

    printf("Teste 3 aprovado: avaliacao da mao executada.\n");

    // TESTE 4: decidir se pede truco
    int decisao = ia_decidir_truco(
        &obs,
        BOT_CONSERVADOR
    );

    assert(decisao == 0 || decisao == 1);

    printf("Teste 4 aprovado: decisao de pedir truco valida.\n");

    // TESTE 5: responder a um pedido de truco
    ObservacaoIA obs_aposta = obs;
    obs_aposta.aposta_pendente = true;
    obs_aposta.valor_aposta = 3;
    int resposta = ia_responder_truco(
        &obs_aposta,
        BOT_CONSERVADOR
    );

    assert(resposta >= 0 && resposta <= 2);

    printf("Teste 5 aprovado: resposta ao truco valida.\n");

    // TESTE 6: testar outro perfil
    Carta escolhida_agressivo = ia_escolher_carta(
        &obs,
        BOT_AGRESSIVO
    );

    assert(escolhida_agressivo.valida);

    pertence = false;

    for (int i = 0; i < obs.quantidade_cartas; i++) {
        if (carta_igual(
            escolhida_agressivo,
            obs.cartas_proprias[i]
        )) {
            pertence = true;
            break;
        }
    }

    assert(pertence);

    printf("Teste 6 aprovado: bot agressivo escolheu carta propria.\n");

    // TESTE 7: testar perfil estrategico
    Carta escolhida_estrategico = ia_escolher_carta(
        &obs,
        BOT_ESTRATEGICO
    );

    assert(escolhida_estrategico.valida);

    pertence = false;

    for (int i = 0; i < obs.quantidade_cartas; i++) {
        if (carta_igual(
            escolhida_estrategico,
            obs.cartas_proprias[i]
        )) {
            pertence = true;
            break;
        }
    }

    assert(pertence);

    printf("Teste 7 aprovado: bot estrategico escolheu carta propria.\n");

    printf("\nTodos os testes de inteligencia passaram!\n");

    return 0;
}
