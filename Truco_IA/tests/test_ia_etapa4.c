#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "cartas.h"
#include "inteligencia.h"
#include "jogo.h"
#include "regras.h"

static ObservacaoIA exemplo(void)
{
    ObservacaoIA o = {0};
    o.vira = carta_criar(SEIS, OUROS); /* manilhas: sete */
    o.cartas_proprias[0] = carta_criar(QUATRO, COPAS);
    o.cartas_proprias[1] = carta_criar(REI, ESPADAS);
    o.cartas_proprias[2] = carta_criar(SETE, PAUS);
    o.quantidade_cartas = 3;
    o.jogador_atual = 2;
    o.numero_mao = 1;
    o.valor_aposta = 1;
    o.valor_aposta_anterior = 1;
    o.pode_aumentar = true;
    return o;
}

static void registrar(ObservacaoIA *o, int jogador, int rodada, ValorCarta v, Naipe n)
{
    o->historico.registros[o->historico.quantidade++] =
        (RegistroCarta){carta_criar(v,n), jogador, o->numero_mao, rodada};
}

static void cartas(void)
{
    ObservacaoIA o = exemplo();
    assert(carta_igual(ia_escolher_carta(&o, BOT_CONSERVADOR), o.cartas_proprias[0]));
    assert(carta_igual(ia_escolher_carta(&o, BOT_ESTRATEGICO), o.cartas_proprias[1]));
    assert(carta_igual(ia_escolher_carta(&o, BOT_AGRESSIVO), o.cartas_proprias[2]));

    registrar(&o,0,0,SETE,COPAS);
    registrar(&o,1,0,DOIS,PAUS);
    assert(carta_igual(ia_escolher_carta(&o,BOT_CONSERVADOR),o.cartas_proprias[0]));

    /* Dois lideres de equipes diferentes: o empate parcial nao e vitoria. */
    o = exemplo();
    registrar(&o,0,0,TRES,PAUS);
    registrar(&o,1,0,TRES,COPAS);
    assert(carta_igual(ia_escolher_carta(&o,BOT_ESTRATEGICO),o.cartas_proprias[2]));

    /* O menor Rei supera a Dama, e o bot preserva o Zap. */
    o = exemplo();
    registrar(&o,1,0,DAMA,OUROS);
    assert(carta_igual(ia_escolher_carta(&o,BOT_CONSERVADOR),o.cartas_proprias[1]));

    /* Nenhuma carta supera o Zap adversario; ate o agressivo economiza. */
    o = exemplo();
    o.cartas_proprias[2] = carta_criar(SETE,COPAS);
    registrar(&o,1,0,SETE,PAUS);
    assert(carta_igual(ia_escolher_carta(&o,BOT_AGRESSIVO),o.cartas_proprias[0]));

    /* Pode empatar uma rodada de forma util; nao descartar o unico empate. */
    o = exemplo();
    o.cartas_proprias[2] = carta_criar(TRES,COPAS);
    registrar(&o,1,0,TRES,PAUS);
    assert(carta_igual(ia_escolher_carta(&o,BOT_ESTRATEGICO),o.cartas_proprias[2]));

    /* Perdeu a primeira; precisa usar a forca na segunda. */
    o = exemplo();
    o.quantidade_cartas = 2;
    o.rodada_atual = 1;
    o.cartas_proprias[0] = carta_criar(QUATRO,COPAS);
    o.cartas_proprias[1] = carta_criar(SETE,PAUS);
    registrar(&o,3,0,TRES,OUROS);
    registrar(&o,0,0,CINCO,PAUS);
    registrar(&o,1,0,DOIS,COPAS);
    registrar(&o,2,0,DAMA,ESPADAS);
    assert(carta_igual(ia_escolher_carta(&o,BOT_ESTRATEGICO),o.cartas_proprias[1]));
    assert(ia_avaliar_mao(&o) >= 0 && ia_avaliar_mao(&o) <= 100);

    /* Impressao de vantagem da propria equipe e da rival com a mesma mao. */
    ObservacaoIA ganhou = o;
    ganhou.historico.registros[0].carta = carta_criar(QUATRO,OUROS);
    ganhou.historico.registros[1].carta = carta_criar(TRES,OUROS);
    assert(ia_avaliar_mao(&ganhou) > ia_avaliar_mao(&o));

    /* Observacoes invalidas e carta que ja foi jogada. */
    assert(!ia_escolher_carta(NULL,BOT_AGRESSIVO).valida);
    o = exemplo();
    o.quantidade_cartas = MAX_CARTAS_MAO + 1;
    assert(!ia_escolher_carta(&o,BOT_CONSERVADOR).valida);
    o = exemplo();
    registrar(&o,2,0,QUATRO,COPAS);
    assert(!ia_escolher_carta(&o,BOT_CONSERVADOR).valida);
    puts("OK cartas: tres perfis, empate parcial, economia, urgencia e validacao.");
}

static ObservacaoIA moderada(void)
{
    ObservacaoIA o = exemplo();
    o.cartas_proprias[0] = carta_criar(DAMA,COPAS);
    o.cartas_proprias[1] = carta_criar(REI,ESPADAS);
    o.cartas_proprias[2] = carta_criar(AS,PAUS);
    return o;
}

static void apostas(void)
{
    ObservacaoIA o = moderada();
    int avaliacao = ia_avaliar_mao(&o);
    printf("Exemplo mao moderada: avaliacao=%d de 100.\n", avaliacao);
    srand(2026);
    assert(ia_decidir_truco(&o,BOT_CONSERVADOR) == 0);
    assert(ia_decidir_truco(&o,BOT_AGRESSIVO) == 1);
    o.pode_aumentar = false;
    assert(!ia_decidir_truco(&o,BOT_AGRESSIVO));
    o = exemplo();
    o.cartas_proprias[0] = carta_criar(SETE,COPAS);
    o.cartas_proprias[1] = carta_criar(SETE,ESPADAS);
    assert(ia_decidir_truco(&o,BOT_CONSERVADOR));
    o.valor_aposta = 12;
    assert(!ia_decidir_truco(&o,BOT_AGRESSIVO));

    o = exemplo();
    o.cartas_proprias[0] = carta_criar(QUATRO,COPAS);
    o.cartas_proprias[1] = carta_criar(CINCO,ESPADAS);
    o.cartas_proprias[2] = carta_criar(QUATRO,PAUS);
    o.aposta_pendente = true;
    o.valor_aposta = 3;
    o.valor_aposta_anterior = 1;
    assert(ia_responder_truco(&o,BOT_CONSERVADOR)==0);
    assert(ia_responder_truco(&o,BOT_AGRESSIVO)==0);

    /* A resposta ao 3 deve ser mais positiva para o agressivo. */
    o = moderada();
    o.aposta_pendente = true;
    o.valor_aposta = 3;
    o.valor_aposta_anterior = 1;
    o.pode_aumentar = false;
    assert(ia_responder_truco(&o,BOT_AGRESSIVO)==1);

    o = exemplo();
    o.cartas_proprias[0] = carta_criar(SETE,COPAS);
    o.cartas_proprias[1] = carta_criar(SETE,ESPADAS);
    o.aposta_pendente = true;
    o.valor_aposta = 3;
    o.valor_aposta_anterior = 1;
    o.pode_aumentar = true;
    assert(ia_responder_truco(&o,BOT_AGRESSIVO)==2);
    o.pode_aumentar = false;
    assert(ia_responder_truco(&o,BOT_AGRESSIVO)==1);
    o.valor_aposta = 12;
    o.valor_aposta_anterior = 9;
    o.pode_aumentar = true; /* mesmo se um chamador errado indicar permissao */
    assert(ia_responder_truco(&o,BOT_AGRESSIVO)!=2);
    o.aposta_pendente = false;
    assert(ia_responder_truco(&o,BOT_AGRESSIVO)==0);

    /* Correr perderia a partida imediatamente, inclusive sem cartas. */
    o = exemplo();
    o.quantidade_cartas = 0;
    o.aposta_pendente = true;
    o.valor_aposta = 6;
    o.valor_aposta_anterior = 3;
    o.placar_adversario = 9;
    assert(ia_responder_truco(&o,BOT_CONSERVADOR)==1);

    /* Teste reproduzivel da faixa aleatoria, longe dos extremos. */
    o = moderada();
    int pedidos = 0;
    /* Com mao moderada (score proximo do limite estrategico),
       ajustar pontuacao ou mao para obter uma decisao de fronteira. */
    o.cartas_proprias[0] = carta_criar(DOIS,COPAS);
    o.cartas_proprias[1] = carta_criar(VALETE,ESPADAS);
    int score = ia_avaliar_mao(&o);
    printf("Exemplo variacao: avaliacao=%d, limite estrategico=62.\n",score);
    for (unsigned s=1; s<=100; s++) {
        srand(s);
        int a=ia_decidir_truco(&o,BOT_ESTRATEGICO);
        srand(s);
        assert(a==ia_decidir_truco(&o,BOT_ESTRATEGICO));
        pedidos+=a;
    }
    assert(pedidos > 0 && pedidos < 100);
    printf("Pedidos estrategicos com 100 sementes: %d.\n",pedidos);
    puts("OK apostas: perfis, limites, permissao, recusas e derrota iminente.");
}

static void observacoes_iguais(const ObservacaoIA *a, const ObservacaoIA *b)
{
    assert(a->quantidade_cartas == b->quantidade_cartas);
    for (int i=0;i<a->quantidade_cartas;i++) assert(carta_igual(a->cartas_proprias[i],b->cartas_proprias[i]));
    assert(carta_igual(a->vira,b->vira));
    assert(a->valor_aposta==b->valor_aposta && a->valor_aposta_anterior==b->valor_aposta_anterior);
    assert(a->placar_proprio==b->placar_proprio && a->placar_adversario==b->placar_adversario);
    assert(a->jogador_atual==b->jogador_atual && a->rodada_atual==b->rodada_atual);
    assert(a->numero_mao==b->numero_mao && a->aposta_pendente==b->aposta_pendente);
    assert(a->pode_aumentar==b->pode_aumentar && a->historico.quantidade==b->historico.quantidade);
    for(int i=0;i<a->historico.quantidade;i++) {
        RegistroCarta x=a->historico.registros[i], y=b->historico.registros[i];
        assert(carta_igual(x.carta,y.carta) && x.jogador_id==y.jogador_id &&
               x.numero_mao==y.numero_mao && x.numero_rodada==y.numero_rodada);
    }
}

static void privacidade(void)
{
    EstadoJogo jogo;
    srand(2026);
    jogo_inicializar(&jogo);
    /* Humano joga e passa vez ao bot 1; existe historico publico. */
    assert(jogo_jogar_carta(&jogo,0,jogo.jogadores[0].cartas[0]));
    assert(jogo.current_player==1);
    ObservacaoIA antes, depois;
    assert(jogo_montar_observacao(&jogo,1,&antes));
    assert(antes.historico.quantidade==1 && antes.pode_aumentar);
    EstadoJogo alterado=jogo;
    /* Trocar carta oculta do parceiro 3 pela do humano 0,
       e carta do rival 2 por outra do monte, sem criar duplicatas. */
    Carta tmp=alterado.jogadores[3].cartas[0];
    alterado.jogadores[3].cartas[0]=alterado.jogadores[0].cartas[0];
    alterado.jogadores[0].cartas[0]=tmp;
    tmp=alterado.jogadores[2].cartas[0];
    alterado.jogadores[2].cartas[0]=alterado.monte.dados[0];
    alterado.monte.dados[0]=tmp;
    assert(jogo_montar_observacao(&alterado,1,&depois));
    observacoes_iguais(&antes,&depois);
    for(int perfil=BOT_CONSERVADOR;perfil<=BOT_AGRESSIVO;perfil++) {
        assert(ia_avaliar_mao(&antes)==ia_avaliar_mao(&depois));
        assert(carta_igual(ia_escolher_carta(&antes,(TipoJogador)perfil),
                           ia_escolher_carta(&depois,(TipoJogador)perfil)));
        srand(54);
        int x=ia_decidir_truco(&antes,(TipoJogador)perfil);
        srand(54);
        assert(x==ia_decidir_truco(&depois,(TipoJogador)perfil));
    }

    jogo_processar_aposta(&jogo,ACAO_AUMENTAR);
    jogo_processar_aposta(&alterado,ACAO_AUMENTAR);
    assert(jogo.estado==ESTADO_APOSTA_PENDENTE && jogo.current_player==2);
    /* Para o respondente 2, mudar nova carta alheia (0/3) sem tocar a propria. */
    alterado.jogadores[2].cartas[0]=jogo.jogadores[2].cartas[0];
    alterado.monte.dados[0]=jogo.monte.dados[0];
    assert(jogo_montar_observacao(&jogo,2,&antes));
    assert(jogo_montar_observacao(&alterado,2,&depois));
    observacoes_iguais(&antes,&depois);
    for(int perfil=BOT_CONSERVADOR;perfil<=BOT_AGRESSIVO;perfil++) {
        srand(55);
        int x=ia_responder_truco(&antes,(TipoJogador)perfil);
        srand(55);
        assert(x==ia_responder_truco(&depois,(TipoJogador)perfil));
    }
    jogo_processar_aposta(&jogo,ACAO_ACEITAR);
    assert(jogo.current_player==1);
    assert(jogo_montar_observacao(&jogo,1,&antes));
    assert(!antes.pode_aumentar && !antes.aposta_pendente);
    assert(ia_decidir_truco(&antes,BOT_AGRESSIVO)==0);
    puts("OK informacao imperfeita: cartas alheias e monte trocados, decisoes identicas.");
}

int main(void)
{
    srand(2026);
    cartas();
    apostas();
    privacidade();
    puts("TODOS OS TESTES CONTROLADOS DA ETAPA 4 PASSARAM.");
}
