/* Etapa 6: invariantes de integridade em todas as transicoes,
   partidas repetidas no mesmo objeto e politicas humanas variadas. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "jogo.h"
#include "cartas.h"
#include "pilha.h"
#include "regras.h"

enum { PARTIDAS = 1000 };
typedef struct {
    int vitorias[2], maos[2], empates, pedidos, aumentos, aceites, recusas;
    int cartas, passos, max_passos;
} Dados;

static void unica(bool vistas[4][10],Carta c)
{
    assert(carta_criar(c.valor,c.naipe).valida && c.valida);
    assert(!vistas[c.naipe][c.valor]);
    vistas[c.naipe][c.valor]=true;
}

static void verificar(const EstadoJogo *j)
{
    bool vistas[4][10]={{false}};
    int usadas[4]={0};
    assert(j->numero_mao>=1 && j->round_starter>=0 && j->round_starter<4);
    assert(j->rodada_atual>=0 && j->rodada_atual<3);
    assert(j->quantidade_rodadas>=0 && j->quantidade_rodadas<=3);
    assert(j->historico.quantidade>=0 && j->historico.quantidade<=12);
    assert(pilha_tamanho(&j->monte)==27);
    assert(j->valor_manilha==regras_identificar_manilha(j->vira));
    assert(regras_calcular_pontuacao(j->aposta.valor_atual)>0);
    assert(j->equipes[0].pontuacao>=0 && j->equipes[1].pontuacao>=0);
    unica(vistas,j->vira);
    Pilha monte=j->monte;
    Carta c;
    while(pilha_pop(&monte,&c)) unica(vistas,c);
    int registros=0, concluidas=0, vitorias[2]={0};
    for(int r=0;r<3;r++) {
        const Rodada *rod=&j->rodadas[r];
        assert(rod->quantidade_jogadas>=0 && rod->quantidade_jogadas<=4);
        if(r>j->rodada_atual) assert(!rod->finalizada && !rod->quantidade_jogadas);
        assert(rod->finalizada==(rod->quantidade_jogadas==4));
        if(rod->finalizada){
            concluidas++;
            assert(rod->vencedor==regras_resolver_rodada(rod,j->valor_manilha));
            assert(rod->empate==(rod->vencedor==-1));
            if(rod->vencedor>=0) vitorias[rod->vencedor%2]++;
        }
        for(int i=0;i<rod->quantidade_jogadas;i++){
            assert(registros<j->historico.quantidade);
            RegistroCarta h=j->historico.registros[registros++];
            assert(h.numero_mao==j->numero_mao && h.numero_rodada==r);
            assert(h.jogador_id>=0 && h.jogador_id<4);
            assert(h.jogador_id==(rod->jogador_inicial+i)%4);
            assert(h.jogador_id==rod->jogadores[i]);
            assert(carta_igual(h.carta,rod->cartas_jogadas[i]));
            usadas[h.jogador_id]++;
            unica(vistas,h.carta);
        }
    }
    assert(registros==j->historico.quantidade && concluidas==j->quantidade_rodadas);
    for(int i=0;i<2;i++) assert(j->equipes[i].vitorias_rodadas==vitorias[i]);
    const TipoJogador perfis[4]={JOGADOR_HUMANO,BOT_CONSERVADOR,BOT_ESTRATEGICO,BOT_AGRESSIVO};
    for(int i=0;i<4;i++){
        const Jogador *p=&j->jogadores[i];
        assert(p->id==i && p->equipe==(EquipeId)(i%2) && p->ativo && p->tipo==perfis[i]);
        assert(p->quantidade_cartas>=0 && p->quantidade_cartas<=3);
        assert(p->quantidade_cartas+usadas[i]==3);
        for(int k=0;k<p->quantidade_cartas;k++) unica(vistas,p->cartas[k]);
        for(int k=p->quantidade_cartas;k<3;k++) assert(!p->cartas[k].valida);
    }
    for(int n=0;n<4;n++) for(int v=0;v<10;v++) assert(vistas[n][v]);
    assert(j->current_player>=0 && j->current_player<4);
    assert(j->aposta.pendente==(j->estado==ESTADO_APOSTA_PENDENTE));
    assert(j->aposta.encerrada==(j->estado==ESTADO_RESULTADO_MAO || j->estado==ESTADO_FIM_PARTIDA));
    assert(j->partida_finalizada==(j->estado==ESTADO_FIM_PARTIDA));
    if(j->estado==ESTADO_JOGANDO) {
        const Rodada *r=&j->rodadas[j->rodada_atual];
        assert(j->current_player==(r->jogador_inicial+r->quantidade_jogadas)%4);
    }
    if(j->aposta.pendente) {
        assert(j->current_player%2==(int)j->aposta.equipe_responsavel);
        assert(j->aposta.equipe_responsavel!=j->aposta.equipe_solicitante);
        assert(j->aposta.valor_atual>j->aposta.valor_anterior);
        assert(regras_proximo_valor_aposta(j->aposta.valor_anterior)==j->aposta.valor_atual);
    }
    if(j->partida_finalizada){
        assert(j->vencedor_partida==EQUIPE_A || j->vencedor_partida==EQUIPE_B);
        assert(j->equipes[j->vencedor_partida].pontuacao>=12);
        assert(j->equipes[1-j->vencedor_partida].pontuacao<12);
    }else assert(j->equipes[0].pontuacao<12 && j->equipes[1].pontuacao<12);
}

int main(void)
{
    EstadoJogo j={0};
    Dados d={0};
    srand(6026);
    for(int partida=0;partida<PARTIDAS;partida++){
        jogo_inicializar(&j); /* o mesmo objeto, nao uma nova janela */
        verificar(&j);
        assert(j.numero_mao==1 && j.historico.quantidade==0 &&
            j.equipes[0].pontuacao==0 && j.equipes[1].pontuacao==0 &&
            j.aposta.valor_atual==1);
        int passos=0;
        while(!j.partida_finalizada){
            assert(++passos<3000);
            EstadoJogo antes=j;
            if(j.estado==ESTADO_RESULTADO_MAO) {
                assert(jogo_processar_acao(&j,ACAO_NENHUMA));
                assert(j.numero_mao==antes.numero_mao+1 && !j.historico.quantidade &&
                    j.dealer_id==(antes.dealer_id+1)%4 && j.aposta.valor_atual==1);
            } else if(j.estado==ESTADO_RESULTADO_RODADA || j.current_player!=0) {
                jogo_avancar(&j);
            } else if(j.aposta.pendente) {
                ObservacaoIA obs;
                assert(jogo_montar_observacao(&j,0,&obs));
                AcaoJogo acao=ACAO_ACEITAR;
                if(partida%4==1) acao=ACAO_RECUSAR;
                if(partida%4==2 && obs.pode_aumentar) acao=ACAO_AUMENTAR;
                if(partida%4==3 && rand()%3==0) acao=ACAO_RECUSAR;
                assert(jogo_processar_acao(&j,acao));
            } else {
                ObservacaoIA obs;
                assert(jogo_montar_observacao(&j,0,&obs));
                if(obs.pode_aumentar && (partida%4==2 ||
                    (partida%4==3 && rand()%4==0))) {
                    assert(jogo_processar_acao(&j,ACAO_AUMENTAR));
                } else {
                    int k=partida%4==0?0:rand()%j.jogadores[0].quantidade_cartas;
                    assert(jogo_jogar_carta(&j,0,j.jogadores[0].cartas[k]));
                }
            }
            verificar(&j);
            int a=j.equipes[0].pontuacao-antes.equipes[0].pontuacao;
            int b=j.equipes[1].pontuacao-antes.equipes[1].pontuacao;
            assert(a>=0 && b>=0 && !(a && b));
            bool mudou=antes.estado!=j.estado || antes.current_player!=j.current_player ||
                antes.aposta.valor_atual!=j.aposta.valor_atual ||
                antes.historico.quantidade!=j.historico.quantidade ||
                antes.rodada_atual!=j.rodada_atual || antes.numero_mao!=j.numero_mao;
            assert(mudou);
            if(antes.estado==ESTADO_JOGANDO && j.aposta.pendente) d.pedidos++;
            if(antes.aposta.pendente){
                if(j.aposta.pendente) {
                    assert(j.aposta.valor_atual>antes.aposta.valor_atual);
                    d.aumentos++;
                } else if(j.estado==ESTADO_JOGANDO) {
                    d.aceites++;
                    const Rodada *r=&j.rodadas[j.rodada_atual];
                    assert(j.current_player==(r->jogador_inicial+r->quantidade_jogadas)%4);
                } else {
                    d.recusas++;
                    assert(a+b==antes.aposta.valor_anterior);
                    assert((a>0?EQUIPE_A:EQUIPE_B)==antes.aposta.equipe_solicitante);
                }
            }
            if(j.historico.quantidade>antes.historico.quantidade) d.cartas++;
            if(j.aposta.encerrada && !antes.aposta.encerrada) {
                if(!antes.aposta.pendente){
                    int equipe=regras_resolver_mao(j.rodadas,j.quantidade_rodadas);
                    assert(a+b==(equipe<0?0:j.aposta.valor_atual));
                    if(equipe>=0) assert((a>0?EQUIPE_A:EQUIPE_B)==(EquipeId)equipe);
                }
                if(a) d.maos[0]++; else if(b) d.maos[1]++; else d.empates++;
                /* Chamadas repetidas nao podem pontuar duas vezes. */
                int pa=j.equipes[0].pontuacao,pb=j.equipes[1].pontuacao;
                jogo_finalizar_mao(&j);
                jogo_processar_aposta(&j,ACAO_ACEITAR);
                jogo_processar_aposta(&j,ACAO_RECUSAR);
                jogo_avancar(&j);
                assert(j.equipes[0].pontuacao==pa && j.equipes[1].pontuacao==pb);
            } else assert(a+b==0);
        }
        d.vitorias[j.vencedor_partida]++;
        int pa=j.equipes[0].pontuacao,pb=j.equipes[1].pontuacao;
        assert(!jogo_processar_acao(&j,ACAO_NENHUMA));
        jogo_nova_mao(&j);
        verificar(&j);
        assert(j.equipes[0].pontuacao==pa && j.equipes[1].pontuacao==pb);
        d.passos+=passos;
        if(passos>d.max_passos) d.max_passos=passos;
    }
    assert(d.vitorias[0]+d.vitorias[1]==PARTIDAS && d.vitorias[0] && d.vitorias[1]);
    assert(d.pedidos && d.aumentos && d.aceites && d.recusas);
    printf("Partidas: %d; vitorias A: %d; vitorias B: %d\n",PARTIDAS,d.vitorias[0],d.vitorias[1]);
    printf("Maos A: %d; maos B: %d; empatadas: %d\n",d.maos[0],d.maos[1],d.empates);
    printf("Pedidos: %d; aumentos: %d; aceites: %d; recusas: %d\n",d.pedidos,d.aumentos,d.aceites,d.recusas);
    printf("Cartas jogadas: %d; transicoes: %d; maximo por partida: %d\n",d.cartas,d.passos,d.max_passos);
    puts("OK conservacao das 40 cartas, estado, pontuacao, reinicios e terminacao.");
    return 0;
}
