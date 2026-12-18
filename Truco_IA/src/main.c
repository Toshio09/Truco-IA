#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "raylib.h"
#include "jogo.h"
#include "interface.h"

/* Apenas coordenacao e tempo visual. Regras e IA pertencem a jogo.c. */
static const double TEMPO_BOT = 0.85;
static const double TEMPO_RESULTADO_RODADA = 1.65;

static bool main_processar_evento(EstadoJogo *jogo, int evento, Carta carta)
{
    switch (evento) {
        case EVENTO_INICIAR:
            if (jogo->estado != TELA_INICIO) return false;
            jogo_inicializar(jogo);
            return true;
        case EVENTO_NOVA_PARTIDA:
            if (jogo->estado != ESTADO_FIM_PARTIDA) return false;
            jogo_inicializar(jogo);
            return true;
        case EVENTO_JOGAR_CARTA:
            return jogo_jogar_carta(jogo, 0, carta);
        case EVENTO_PEDIR_TRUCO:
        case EVENTO_AUMENTAR_APOSTA:
            return jogo_processar_acao(jogo, ACAO_AUMENTAR);
        case EVENTO_ACEITAR_TRUCO:
            return jogo_processar_acao(jogo, ACAO_ACEITAR);
        case EVENTO_RECUSAR_TRUCO:
            return jogo_processar_acao(jogo, ACAO_RECUSAR);
        case EVENTO_CONTINUAR:
            return jogo_processar_acao(jogo, ACAO_NENHUMA);
        default:
            return false;
    }
}

static double main_proximo_horario(const EstadoJogo *jogo, double agora)
{
    return agora + (jogo->estado == ESTADO_RESULTADO_RODADA
                     ? TEMPO_RESULTADO_RODADA : TEMPO_BOT);
}

static bool main_acao_automatica(const EstadoJogo *jogo)
{
    if (jogo->estado == ESTADO_RESULTADO_RODADA) return true;
    return (jogo->estado == ESTADO_JOGANDO || jogo->estado == ESTADO_APOSTA_PENDENTE)
        && jogo->current_player > 0 && jogo->current_player < TOTAL_JOGADORES;
}

static void main_atualizar(EstadoJogo *jogo, double agora, double *proxima_acao)
{
    if (main_acao_automatica(jogo) && agora >= *proxima_acao) {
        jogo_avancar(jogo);
        *proxima_acao = main_proximo_horario(jogo, agora);
    }
}

int main(void)
{
    EstadoJogo jogo = {0};
    jogo.estado = TELA_INICIO;
    srand((unsigned int)time(NULL));

    interface_inicializar();
    if (!IsWindowReady()) {
        fprintf(stderr, "Erro: nao foi possivel abrir a janela.\n");
        return EXIT_FAILURE;
    }

    double proxima_acao = GetTime();
    while (!WindowShouldClose()) {
        Carta carta = {0};
        int evento = interface_processar_eventos(&jogo, &carta);
        if (evento == EVENTO_SAIR) break;

        double agora = GetTime();
        /* No maximo uma transicao de jogo por quadro; nunca bloquear a janela. */
        if (main_processar_evento(&jogo, evento, carta))
            proxima_acao = main_proximo_horario(&jogo, agora);
        else if (evento == EVENTO_NENHUM)
            main_atualizar(&jogo, agora, &proxima_acao);

        interface_desenhar(&jogo); /* BeginDrawing/EndDrawing ficam no modulo. */
    }
    interface_encerrar();
    return EXIT_SUCCESS;
}
