/* Testa o verdadeiro coordenador e a interface com entrada/desenho simulados.
   Compilar com tests/raylib_fake ANTES de qualquer include de raylib real. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "cartas.h"
#include "raylib_fake/controle.h"

/* Permite exercitar os mesmos auxiliares privados do main real sem duplicá-los. */
#define main truco_main
#include "../src/main.c"
#undef main

static int evento(EstadoJogo *j,Carta *c,float x,float y,bool p,bool s,bool d)
{
    fake_mouse(x,y,p,s,d);
    return interface_processar_eventos(j,c);
}

static int clicar(EstadoJogo *j,Carta *c,int x,int y)
{
    int e=evento(j,c,x,y,true,false,true);
    if(e!=EVENTO_NENHUM) {
        /* Segunda selecao joga imediatamente no press; copia a carta antes
           de processar a soltura, pois o buffer e zerado por chamada. */
        Carta jogada=*c;
        assert(evento(j,c,x,y,false,true,false)==EVENTO_NENHUM);
        *c=jogada;
        return e;
    }
    assert(evento(j,c,x,y,false,false,true)==EVENTO_NENHUM);
    return evento(j,c,x,y,false,true,false);
}

static void captura(EstadoJogo *j,const char *f)
{
    fake_mouse(0,0,false,false,false);
    fake_capturar(f);
    interface_desenhar(j);
    fake_encerrar_captura();
}

static void iniciar(EstadoJogo *j)
{
    Carta c={0};
    *j=(EstadoJogo){0};
    assert(clicar(j,&c,640,370)==EVENTO_INICIAR);
    assert(main_processar_evento(j,EVENTO_INICIAR,c));
    for(int i=0;i<TOTAL_JOGADORES;i++) assert(j->jogadores[i].quantidade_cartas==3);
    assert(j->vira.valida && j->estado==ESTADO_JOGANDO && j->current_player==0);
}

static void jogar_ui(EstadoJogo *j,bool duplo_clique)
{
    Carta c={0};
    int q=j->jogadores[0].quantidade_cartas;
    int x=(1280-(q*90+(q-1)*22))/2+45;
    Carta esperada=j->jogadores[0].cartas[0];
    assert(clicar(j,&c,x,590)==EVENTO_NENHUM);
    int e=duplo_clique?clicar(j,&c,x,590):clicar(j,&c,972,603);
    assert(e==EVENTO_JOGAR_CARTA && carta_igual(c,esperada));
    assert(main_processar_evento(j,e,c));
    assert(j->jogadores[0].quantidade_cartas==q-1);
}

static void aposta_humana(EstadoJogo *j)
{
    Carta c={0};
    iniciar(j);
    assert(clicar(j,&c,1160,603)==EVENTO_PEDIR_TRUCO);
    assert(main_processar_evento(j,EVENTO_PEDIR_TRUCO,c));
    assert(j->estado==ESTADO_APOSTA_PENDENTE && j->current_player==1);
    assert(clicar(j,&c,949,603)==EVENTO_NENHUM); /* nao e a vez do humano */
    jogo_processar_aposta(j,ACAO_ACEITAR); /* fixture controlada */
    assert(j->current_player==0);
    assert(clicar(j,&c,1160,603)==EVENTO_NENHUM); /* mesma dupla nao aumenta */
}

static void aposta_bot(EstadoJogo *j)
{
    iniciar(j);
    for(int i=0;i<3;i++) assert(jogo_jogar_carta(j,i,j->jogadores[i].cartas[0]));
    assert(j->current_player==3);
    jogo_processar_aposta(j,ACAO_AUMENTAR);
    assert(j->current_player==0 && j->estado==ESTADO_APOSTA_PENDENTE);
}

static void testar_entrada(void)
{
    EstadoJogo j={0}; Carta c={0};
    interface_inicializar();
    assert(IsWindowReady() && fake_largura()==1280 && fake_altura()==720 && fake_fps()==60);
    assert(fake_texturas_carregadas()==2);
    captura(&j,"build/preview_menu.tsv");
    assert(fake_texto("JOGAR") && fake_texto("SAIR"));
    assert(evento(&j,&c,640,370,true,false,true)==EVENTO_NENHUM);
    assert(evento(&j,&c,900,500,false,true,false)==EVENTO_NENHUM);
    assert(clicar(&j,&c,640,442)==EVENTO_SAIR);
    iniciar(&j);
    captura(&j,"build/preview_partida.tsv");
    assert(fake_texto("SUA VEZ DE JOGAR") && fake_texto("SUAS CARTAS"));

    uint64_t antes=fake_hash_desenho();
    EstadoJogo alterado=j;
    Carta tmp=alterado.jogadores[1].cartas[0];
    alterado.jogadores[1].cartas[0]=alterado.jogadores[2].cartas[0];
    alterado.jogadores[2].cartas[0]=tmp;
    interface_desenhar(&alterado);
    assert(antes==fake_hash_desenho()); /* nenhum desenho depende de cartas ocultas */

    assert(clicar(&j,&c,972,603)==EVENTO_NENHUM); /* sem selecao */
    assert(clicar(&j,&c,528,590)==EVENTO_NENHUM);
    captura(&j,"build/preview_selecao.tsv");
    /* Clique fora desmarca, deixando o teste do botao independente. */
    assert(clicar(&j,&c,860,490)==EVENTO_NENHUM);
    jogar_ui(&j,false);
    assert(j.current_player==1 && j.historico.quantidade==1);
    assert(clicar(&j,&c,595,590)==EVENTO_NENHUM); /* fora da vez */
    assert(clicar(&j,&c,1160,603)==EVENTO_NENHUM);
    double proxima=10.0;
    main_atualizar(&j,9.99,&proxima);
    assert(j.historico.quantidade==1 && j.current_player==1);
    main_atualizar(&j,10.0,&proxima);
    assert(proxima>10.0 && (j.historico.quantidade==2 || j.estado==ESTADO_APOSTA_PENDENTE));
    int hist=j.historico.quantidade;
    EstadoPartida estado=j.estado;
    main_atualizar(&j,10.01,&proxima);
    assert(j.historico.quantidade==hist && j.estado==estado);

    aposta_humana(&j);
    jogar_ui(&j,true);
    aposta_bot(&j);
    captura(&j,"build/preview_aposta.tsv");
    assert(fake_texto("RESPONDA A APOSTA") && fake_texto("FUGIR"));
    assert(clicar(&j,&c,949,603)==EVENTO_ACEITAR_TRUCO);
    assert(main_processar_evento(&j,EVENTO_ACEITAR_TRUCO,c));
    assert(j.current_player==3 && j.aposta.valor_atual==3);

    aposta_bot(&j);
    assert(clicar(&j,&c,1070,603)==EVENTO_RECUSAR_TRUCO);
    assert(main_processar_evento(&j,EVENTO_RECUSAR_TRUCO,c));
    assert(j.estado==ESTADO_RESULTADO_MAO && j.equipes[EQUIPE_B].pontuacao==1);
    assert(clicar(&j,&c,1060,620)==EVENTO_CONTINUAR);
    assert(main_processar_evento(&j,EVENTO_CONTINUAR,c));

    aposta_bot(&j);
    assert(clicar(&j,&c,1190,603)==EVENTO_AUMENTAR_APOSTA);
    assert(main_processar_evento(&j,EVENTO_AUMENTAR_APOSTA,c));
    assert(j.aposta.valor_atual==6);

    iniciar(&j);
    jogo_processar_aposta(&j,ACAO_AUMENTAR);
    jogo_processar_aposta(&j,ACAO_AUMENTAR);
    jogo_processar_aposta(&j,ACAO_AUMENTAR);
    jogo_processar_aposta(&j,ACAO_AUMENTAR);
    assert(j.aposta.valor_atual==12 && j.current_player==0);
    assert(clicar(&j,&c,1190,603)==EVENTO_NENHUM);
    assert(clicar(&j,&c,949,603)==EVENTO_ACEITAR_TRUCO);

    iniciar(&j);
    for(int i=0;i<4;i++) assert(jogo_jogar_carta(&j,i,j.jogadores[i].cartas[0]));
    assert(j.estado==ESTADO_RESULTADO_RODADA);
    proxima=main_proximo_horario(&j,20.0);
    main_atualizar(&j,20.9,&proxima);
    assert(j.estado==ESTADO_RESULTADO_RODADA && j.rodadas[0].quantidade_jogadas==4);
    captura(&j,"build/preview_rodada.tsv");
    main_atualizar(&j,22.0,&proxima);
    assert(j.estado==ESTADO_JOGANDO && j.rodada_atual==1);
    interface_encerrar();
    assert(!IsWindowReady() && fake_texturas_liberadas()==2);
    puts("OK janela simulada, menu, cartas, privacidade, apostas, cliques e tempo.");
}

static void partidas(void)
{
    interface_inicializar();
    for(int p=0;p<30;p++) {
        EstadoJogo j; Carta c={0};
        iniciar(&j);
        interface_desenhar(&j);
        int passos=0;
        double proxima=0;
        while(!j.partida_finalizada) {
            assert(++passos<3000);
            interface_desenhar(&j);
            int e=EVENTO_NENHUM;
            if(j.estado==ESTADO_RESULTADO_MAO)
                e=clicar(&j,&c,1060,620);
            else if(j.estado==ESTADO_APOSTA_PENDENTE && j.current_player==0)
                e=clicar(&j,&c,(passos%4==0)?1070:949,603);
            else if(j.estado==ESTADO_JOGANDO && j.current_player==0) {
                jogar_ui(&j,passos%2==0);
                continue;
            } else {
                assert(main_acao_automatica(&j));
                main_atualizar(&j,proxima,&proxima);
                continue;
            }
            assert(e!=EVENTO_NENHUM && main_processar_evento(&j,e,c));
        }
        assert(j.equipes[j.vencedor_partida].pontuacao>=12);
        interface_desenhar(&j);
        assert(fake_texto("PLACAR FINAL") && fake_texto("NOVA PARTIDA"));
        if(p==0) captura(&j,"build/preview_final.tsv");
        assert(clicar(&j,&c,640,473)==EVENTO_NOVA_PARTIDA);
        assert(main_processar_evento(&j,EVENTO_NOVA_PARTIDA,c));
        assert(j.equipes[0].pontuacao==0 && j.equipes[1].pontuacao==0 &&
               j.numero_mao==1 && j.jogadores[0].quantidade_cartas==3);
    }
    interface_encerrar();
    puts("OK 30 partidas completas por eventos da interface, com reinicio.");
}

int main(void)
{
    srand(2026);
    testar_entrada();
    partidas();
    fake_sem_texturas(true);
    interface_inicializar();
    EstadoJogo j={0};
    interface_desenhar(&j);
    assert(fake_texto("TRUCO IA") && fake_texto("JOGAR"));
    interface_encerrar();
    assert(fake_texturas_liberadas()==0);
    fake_sem_texturas(false);
    fake_limite_quadros(3);
    fake_mouse(0,0,false,false,false);
    assert(truco_main()==EXIT_SUCCESS && fake_quadros()==3 && !IsWindowReady());
    puts("OK fallback sem imagens e ciclo real de main com janela simulada.");
    puts("TODOS OS TESTES HEADLESS DA INTERFACE PASSARAM.");
    return 0;
}
