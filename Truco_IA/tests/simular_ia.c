#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "cartas.h"
#include "jogo.h"
#include "inteligencia.h"
#include "regras.h"

enum { PARTIDAS = 300 };

typedef struct {
    int maos;
    int maos_vencidas;
    int turnos_elegiveis;
    int pedidos;
    int contrapropostas;
    int aceites;
    int recusas;
    int cartas;
} Estatisticas;

static void validar_jogada(const EstadoJogo *jogo, ObservacaoIA antes)
{
    const Historico *h = &jogo->historico;
    RegistroCarta ultimo = h->registros[h->quantidade-1];
    bool possuia = false;
    for (int i=0;i<antes.quantidade_cartas;i++)
        if (carta_igual(antes.cartas_proprias[i],ultimo.carta)) possuia=true;
    assert(possuia && ultimo.jogador_id==antes.jogador_atual);
    for(int i=0;i<h->quantidade-1;i++)
        if(h->registros[i].numero_mao==ultimo.numero_mao)
            assert(!carta_igual(h->registros[i].carta,ultimo.carta));
    assert(jogo->jogadores[antes.jogador_atual].quantidade_cartas==antes.quantidade_cartas-1);
}

int main(void)
{
    Estatisticas stats[BOT_AGRESSIVO+1] = {{0}};
    const TipoJogador perfis[] = {BOT_CONSERVADOR,BOT_ESTRATEGICO,BOT_AGRESSIVO};
    const char *nomes[] = {"Humano simulado","Conservador","Estrategico","Agressivo"};
    int maos=0, empates=0, passos_total=0;
    srand(2026);
    for (int partida=0;partida<PARTIDAS;partida++) {
        EstadoJogo jogo;
        jogo_inicializar(&jogo);
        /* Rodizio das tres personalidades nos tres assentos dos bots. */
        for (int i=1;i<TOTAL_JOGADORES;i++)
            jogo.jogadores[i].tipo=perfis[(i-1+partida)%3];

        int passos=0;
        while(!jogo.partida_finalizada) {
            assert(++passos<2500);
            EstadoPartida estado=jogo.estado;
            if (estado==ESTADO_RESULTADO_MAO) {
                assert(jogo_processar_acao(&jogo,ACAO_NENHUMA));
                continue;
            }
            int pontos_a=jogo.equipes[EQUIPE_A].pontuacao;
            int pontos_b=jogo.equipes[EQUIPE_B].pontuacao;
            if (estado==ESTADO_RESULTADO_RODADA) {
                jogo_avancar(&jogo);
                assert(jogo.estado!=estado);
            } else {
                assert(estado==ESTADO_JOGANDO || estado==ESTADO_APOSTA_PENDENTE);
                int id=jogo.current_player;
                TipoJogador perfil=jogo.jogadores[id].tipo;
                ObservacaoIA antes;
                assert(jogo_montar_observacao(&jogo,id,&antes));
                if (estado==ESTADO_JOGANDO && antes.pode_aumentar) stats[perfil].turnos_elegiveis++;
                if (perfil==JOGADOR_HUMANO) {
                    /* Política de teste fixa, nao estimativa de um humano real. */
                    if (estado==ESTADO_APOSTA_PENDENTE)
                        assert(jogo_processar_acao(&jogo,ACAO_ACEITAR));
                    else
                        assert(jogo_jogar_carta(&jogo,id,antes.cartas_proprias[0]));
                } else {
                    jogo_avancar(&jogo);
                }

                if (estado==ESTADO_JOGANDO) {
                    if (jogo.estado==ESTADO_APOSTA_PENDENTE) {
                        assert(antes.pode_aumentar);
                        assert(jogo.aposta.valor_atual==regras_proximo_valor_aposta(antes.valor_aposta));
                        assert(jogo.aposta.valor_atual>antes.valor_aposta);
                        stats[perfil].pedidos++;
                    } else {
                        assert(jogo.historico.quantidade==antes.historico.quantidade+1);
                        validar_jogada(&jogo,antes);
                        stats[perfil].cartas++;
                    }
                } else {
                    if (jogo.estado==ESTADO_APOSTA_PENDENTE) {
                        assert(antes.pode_aumentar);
                        assert(jogo.aposta.valor_atual==regras_proximo_valor_aposta(antes.valor_aposta));
                        assert(jogo.aposta.valor_atual>antes.valor_aposta);
                        stats[perfil].contrapropostas++;
                    } else if (jogo.estado==ESTADO_JOGANDO) {
                        assert(jogo.aposta.valor_atual==antes.valor_aposta);
                        stats[perfil].aceites++;
                    } else {
                        if (jogo.estado!=ESTADO_RESULTADO_MAO && jogo.estado!=ESTADO_FIM_PARTIDA)
                            assert(0);
                        assert(jogo.equipes[EQUIPE_A].pontuacao-pontos_a+
                               jogo.equipes[EQUIPE_B].pontuacao-pontos_b==antes.valor_aposta_anterior);
                        stats[perfil].recusas++;
                    }
                }
            }
            if(jogo.estado==ESTADO_RESULTADO_MAO || jogo.estado==ESTADO_FIM_PARTIDA) {
                int vencedor=-1;
                if(jogo.equipes[EQUIPE_A].pontuacao>pontos_a) vencedor=EQUIPE_A;
                if(jogo.equipes[EQUIPE_B].pontuacao>pontos_b) {
                    assert(vencedor==-1);
                    vencedor=EQUIPE_B;
                }
                if(vencedor<0) empates++;
                maos++;
                for(int i=0;i<TOTAL_JOGADORES;i++) {
                    Estatisticas *s=&stats[jogo.jogadores[i].tipo];
                    s->maos++;
                    if(i%2==vencedor) s->maos_vencidas++;
                }
            }
        }
        passos_total+=passos;
        assert(jogo.equipes[jogo.vencedor_partida].pontuacao>=12);
    }
    puts("Perfil,Maos,Maos_vencidas,Turnos_elegiveis,Pedidos,Contrapropostas,Aceites,Recusas,Cartas");
    for(int i=0;i<=BOT_AGRESSIVO;i++) {
        Estatisticas s=stats[i];
        printf("%s,%d,%d,%d,%d,%d,%d,%d,%d\n",nomes[i],s.maos,s.maos_vencidas,
               s.turnos_elegiveis,s.pedidos,s.contrapropostas,s.aceites,s.recusas,s.cartas);
        assert(s.maos==maos && s.cartas>0);
    }
    /* Diferencas reais de frequencia de pedidos, normalizadas por oportunidade. */
    Estatisticas a=stats[BOT_AGRESSIVO], e=stats[BOT_ESTRATEGICO], c=stats[BOT_CONSERVADOR];
    assert(a.pedidos*(long)e.turnos_elegiveis>e.pedidos*(long)a.turnos_elegiveis);
    assert(e.pedidos*(long)c.turnos_elegiveis>c.pedidos*(long)e.turnos_elegiveis);
    assert(a.aceites>0 && a.recusas>0 && e.aceites>0 && e.recusas>0 && c.aceites>0 && c.recusas>0);
    printf("Simulacao: %d partidas, %d maos, %d maos empatadas, %d passos.\n",PARTIDAS,maos,empates,passos_total);
    puts("TODAS AS PARTIDAS SIMULADAS TERMINARAM.");
}
