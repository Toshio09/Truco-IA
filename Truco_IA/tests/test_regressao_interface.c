/* Regressao da Etapa 6: interface verdadeira com raylib simulada. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "cartas.h"
#include "jogo.h"
#include "pilha.h"
#include "regras.h"
#include "interface.h"
#include "raylib_fake/controle.h"
#define main truco_main
#include "../src/main.c"
#undef main

static int press(EstadoJogo *j,Carta *c,int x,int y)
{
    fake_mouse(x,y,true,false,true);
    return interface_processar_eventos(j,c);
}
static int soltar(EstadoJogo *j,Carta *c,int x,int y)
{
    fake_mouse(x,y,false,true,false);
    return interface_processar_eventos(j,c);
}
static void inicializar(EstadoJogo *j)
{
    jogo_inicializar(j);
    assert(j->current_player==0 && j->estado==ESTADO_JOGANDO);
    interface_desenhar(j);
}
static void testar_borda(void)
{
    EstadoJogo j; Carta c={0};
    inicializar(&j);
    /* 3 cartas: primeira tem x=483..572, y=552..676.
       Selecionar desloca-a 8 px para cima. Mesmo ponto confirma. */
    Carta esperada=j.jogadores[0].cartas[0];
    assert(press(&j,&c,528,674)==EVENTO_NENHUM);
    assert(soltar(&j,&c,528,674)==EVENTO_NENHUM);
    int e=press(&j,&c,528,674);
    assert(e==EVENTO_JOGAR_CARTA && carta_igual(c,esperada));
    assert(jogo_jogar_carta(&j,0,c));
    assert(soltar(&j,&c,528,674)==EVENTO_NENHUM);
    assert(j.historico.quantidade==1);
    puts("OK segundo clique na borda inferior confirma exatamente uma carta.");
}
static void testar_limite(void)
{
    EstadoJogo j; Carta c={0};
    inicializar(&j);
    for(int i=0;i<4;i++) jogo_processar_aposta(&j,ACAO_AUMENTAR);
    assert(j.aposta.valor_atual==12 && j.current_player==0);
    interface_desenhar(&j);
    assert(fake_texto("LIMITE 12"));
    assert(!fake_texto("Aceite, fuja ou aumente.") && fake_texto("Aceite ou fuja."));
    assert(press(&j,&c,1190,603)==EVENTO_NENHUM);
    assert(soltar(&j,&c,1190,603)==EVENTO_NENHUM);
    assert(press(&j,&c,949,603)==EVENTO_NENHUM);
    assert(soltar(&j,&c,949,603)==EVENTO_ACEITAR_TRUCO);
    puts("OK limite da aposta: mensagem e botoes compativeis.");
}
static void testar_resultado(void)
{
    EstadoJogo j; inicializar(&j);
    /* Distribuicao controlada: A vence as duas primeiras; a terceira
       obrigatoriamente nao acontecera. Reconstituir o monte sem repeticoes. */
    const ValorCarta valores[4][3]={
        {TRES,DOIS,AS},{QUATRO,SEIS,SETE},{REI,VALETE,DAMA},{QUATRO,SEIS,SETE}
    };
    for(int i=0;i<4;i++)
        for(int k=0;k<3;k++)
            j.jogadores[i].cartas[k]=carta_criar(valores[i][k],(Naipe)i);
    j.vira=carta_criar(QUATRO,ESPADAS);
    j.valor_manilha=regras_identificar_manilha(j.vira);
    pilha_inicializar(&j.monte);
    for(int n=PAUS;n<=OUROS;n++) for(int v=QUATRO;v<=TRES;v++){
        Carta c=carta_criar((ValorCarta)v,(Naipe)n);
        bool conhecida=carta_igual(c,j.vira);
        for(int i=0;i<4;i++) for(int k=0;k<3;k++)
            if(carta_igual(c,j.jogadores[i].cartas[k])) conhecida=true;
        if(!conhecida) assert(pilha_push(&j.monte,c));
    }
    assert(pilha_tamanho(&j.monte)==27);
    for(int i=0;i<4;i++) assert(jogo_jogar_carta(&j,i,j.jogadores[i].cartas[0]));
    assert(j.estado==ESTADO_RESULTADO_RODADA);
    jogo_avancar(&j);
    /* segunda rodada concluida; o resultado da mao sera A. */
    for(int i=0;i<4;i++){
        int id=j.current_player;
        assert(jogo_jogar_carta(&j,id,j.jogadores[id].cartas[0]));
    }
    assert(j.estado==ESTADO_RESULTADO_RODADA);
    assert(regras_resolver_mao(j.rodadas,j.quantidade_rodadas)==EQUIPE_A);
    interface_desenhar(&j);
    assert(!fake_texto("Proxima rodada em instantes.") && fake_texto("Aguarde a continuacao da partida."));
    puts("OK feedback da rodada nao promete rodada seguinte indevidamente.");
}
static int click(EstadoJogo *j,Carta *c,int x,int y)
{
    int e=press(j,c,x,y);
    if(e!=EVENTO_NENHUM){
        Carta escolhida=*c;
        assert(soltar(j,c,x,y)==EVENTO_NENHUM);
        *c=escolhida;
        return e;
    }
    return soltar(j,c,x,y);
}

static void partidas_mesma_janela(void)
{
    EstadoJogo j={0}; Carta c={0};
    int vitorias=0, derrotas=0;
    interface_desenhar(&j);
    int e=click(&j,&c,640,370);
    assert(e==EVENTO_INICIAR && main_processar_evento(&j,e,c));
    for(int p=0;p<100;p++){
        interface_desenhar(&j);
        assert(fake_texto("Cartas distribuidas. Boa partida!") && !fake_texto("PLACAR FINAL"));
        assert(j.numero_mao==1 && j.historico.quantidade==0 && j.equipes[0].pontuacao==0 && j.equipes[1].pontuacao==0);
        for(int i=0;i<4;i++) assert(j.jogadores[i].quantidade_cartas==3);
        int passos=0;
        double proxima=0;
        while(!j.partida_finalizada){
            assert(++passos<3000);
            if(j.estado==ESTADO_RESULTADO_MAO) {
                e=click(&j,&c,1060,620);
            } else if(j.estado==ESTADO_APOSTA_PENDENTE && j.current_player==0) {
                ObservacaoIA obs;
                assert(jogo_montar_observacao(&j,0,&obs));
                int x=p%4==1?1070:p%4==2&&obs.pode_aumentar?1190:949;
                e=click(&j,&c,x,603);
            } else if(j.estado==ESTADO_JOGANDO && j.current_player==0) {
                ObservacaoIA obs;
                assert(jogo_montar_observacao(&j,0,&obs));
                if(p%4==2 && obs.pode_aumentar) e=click(&j,&c,1160,603);
                else {
                    int q=j.jogadores[0].quantidade_cartas;
                    assert(q>=1 && q<=3);
                    int x=(1280-(q*90+(q-1)*22))/2+45;
                    assert(click(&j,&c,x,674)==EVENTO_NENHUM);
                    e=click(&j,&c,x,674);
                    assert(e==EVENTO_JOGAR_CARTA);
                }
            } else {
                assert(main_acao_automatica(&j));
                main_atualizar(&j,proxima,&proxima);
                interface_desenhar(&j);
                continue;
            }
            assert(e!=EVENTO_NENHUM && main_processar_evento(&j,e,c));
            interface_desenhar(&j);
        }
        assert(fake_texto("PLACAR FINAL") && fake_texto("NOVA PARTIDA"));
        if(j.vencedor_partida==EQUIPE_A){vitorias++;assert(fake_texto("VITORIA!"));}
        else {derrotas++;assert(fake_texto("DERROTA"));}
        e=click(&j,&c,640,473);
        assert(e==EVENTO_NOVA_PARTIDA && main_processar_evento(&j,e,c));
        assert(fake_texturas_carregadas()==2 && fake_texturas_liberadas()==0);
    }
    assert(vitorias>0 && derrotas>0 && vitorias+derrotas==100);
    printf("OK 100 partidas na mesma janela simulada: %d vitorias, %d derrotas; 100 reinicios.\n",vitorias,derrotas);
}

int main(int argc,char **argv)
{
    srand(2026);
    interface_inicializar();
    if(argc==1 || argv[1][0]=='1') testar_borda();
    if(argc==1 || argv[1][0]=='2') testar_limite();
    if(argc==1 || argv[1][0]=='3') testar_resultado();
    interface_encerrar();
    assert(fake_texturas_liberadas()==2);
    if(argc==1 || argv[1][0]=='4'){
        interface_inicializar();
        partidas_mesma_janela();
        interface_encerrar();
        assert(fake_texturas_liberadas()==2 && !IsWindowReady());
    }
    return 0;
}
