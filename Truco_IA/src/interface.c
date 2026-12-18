#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "raylib.h"
#include "interface.h"
#include "cartas.h"
#include "jogo.h"
#include "regras.h"

#define LARGURA_TELA 1280
#define ALTURA_TELA 720
#define LARGURA_CARTA 90
#define ALTURA_CARTA 125
#define ESPACO_CARTAS 22

static const Color FELTRO = {33,107,69,255};
static const Color PAINEL = {10,43,32,235};
static const Color BORDA = {180,145,85,255};
static const Color DOURADO = {212,175,55,255};
static const Color MARFIM = {255,253,245,255};
static const Color TINTA = {36,40,36,255};
static const Color MUTED = {182,204,189,255};
static const Color VERSO = {36,71,98,255};
static const Color VERMELHO = {184,58,58,255};
static const Color VERDE = {40,125,83,255};
static const Color DESATIVADO = {54,75,63,255};

typedef struct {
    Rectangle area;
    const char *texto;
    EventoInterface evento;
    bool habilitado;
    Color cor;
} Botao;

/* Snapshot EXCLUSIVAMENTE publico, usado para saneamento dos cliques
   e mensagens de transicao, nao como fonte do estado do jogo. */
typedef struct {
    EstadoPartida estado;
    int mao, rodada, jogador, jogadas, valor, pontos_a, pontos_b;
    bool pendente;
} QuadroPublico;

typedef struct {
    Texture2D mesa, logo;
    int selecionada;
    EventoInterface armado;
    QuadroPublico anterior;
    QuadroPublico entrada;
    bool possui_anterior, possui_entrada;
    char mensagem[160];
    char resultado_mao[96];
} InterfaceVisual;

static InterfaceVisual ui;

static const char *nome_jogador(int id)
{
    static const char *nomes[] = {"Voce", "Conservador", "Parceiro", "Agressivo"};
    return id >= 0 && id < TOTAL_JOGADORES ? nomes[id] : "Jogador";
}

static const char *nome_perfil(TipoJogador tipo)
{
    switch (tipo) {
        case BOT_CONSERVADOR: return "Conservador";
        case BOT_ESTRATEGICO: return "Estrategico";
        case BOT_AGRESSIVO: return "Agressivo";
        default: return "Humano";
    }
}

static const char *nome_naipe(Naipe n)
{
    switch (n) {
        case PAUS: return "PAUS";
        case COPAS: return "COPAS";
        case ESPADAS: return "ESPADAS";
        case OUROS: return "OUROS";
        default: return "?";
    }
}

/* Conversao visual da Etapa 2: nao modifica a hierarquia do enum. */
static const char *valor_visual(ValorCarta v)
{
    switch (v) {
        case AS: return "1"; case DOIS: return "2"; case TRES: return "3";
        case QUATRO: return "4"; case CINCO: return "5"; case SEIS: return "6";
        case SETE: return "7"; case DAMA: return "10";
        case VALETE: return "11"; case REI: return "12";
        default: return "?";
    }
}

static const char *nome_aposta(int v)
{
    switch (v) {
        case 3: return "TRUCO";
        case 6: return "SEIS";
        case 9: return "NOVE";
        case 12: return "DOZE";
        default: return "MAO";
    }
}

static bool carta_valida(Carta c)
{
    return c.valida && carta_criar(c.valor,c.naipe).valida;
}

static int quantidade_visivel(int q)
{
    return q < 0 ? 0 : q > MAX_CARTAS_MAO ? MAX_CARTAS_MAO : q;
}

static Color clarear(Color c, int d)
{
    int r=c.r+d,g=c.g+d,b=c.b+d;
    return (Color){(unsigned char)(r>255?255:r<0?0:r),
                   (unsigned char)(g>255?255:g<0?0:g),
                   (unsigned char)(b>255?255:b<0?0:b),c.a};
}

static void texto_centro(const char *texto, int x, int y, int tamanho, Color cor)
{
    DrawText(texto,x-MeasureText(texto,tamanho)/2,y,tamanho,cor);
}

/* Reduz a fonte apenas quando necessário para manter o texto na sua caixa. */
static void texto_ajustado(const char *texto, Rectangle r, int tamanho, Color cor)
{
    while (tamanho > 10 && MeasureText(texto,tamanho) > (int)r.width-8) tamanho--;
    texto_centro(texto,(int)(r.x+r.width/2),(int)(r.y+(r.height-tamanho)/2),tamanho,cor);
}

static void painel(Rectangle r, Color c, Color borda)
{
    DrawRectangleRounded(r,0.15f,10,c);
    DrawRectangleLinesEx((Rectangle){r.x+1,r.y+1,r.width-2,r.height-2},1,borda);
}

static bool textura_valida(Texture2D t)
{
    return t.id != 0 && t.width > 0 && t.height > 0;
}

static void textura_em(Texture2D t, Rectangle r, bool manter_proporcao)
{
    if (!textura_valida(t)) return;
    if (manter_proporcao) {
        float fator=r.width/t.width;
        if (t.height*fator > r.height) fator=r.height/t.height;
        float w=t.width*fator,h=t.height*fator;
        r=(Rectangle){r.x+(r.width-w)/2,r.y+(r.height-h)/2,w,h};
    }
    DrawTexturePro(t,(Rectangle){0,0,(float)t.width,(float)t.height},
                   r,(Vector2){0,0},0,WHITE);
}

static void fundo(void)
{
    ClearBackground(FELTRO);
    if (textura_valida(ui.mesa))
        textura_em(ui.mesa,(Rectangle){0,0,LARGURA_TELA,ALTURA_TELA},false);
    else {
        DrawRectangleLinesEx((Rectangle){8,8,1264,704},8,BORDA);
        DrawRectangleLinesEx((Rectangle){23,23,1234,674},2,DOURADO);
    }
}

static void logo(Rectangle r)
{
    if (textura_valida(ui.logo)) textura_em(ui.logo,r,true);
    else texto_ajustado("TRUCO IA",r,44,DOURADO);
}

/* Quatro formas espanholas, escalaveis e independentes de fontes especiais. */
static Color cor_naipe(Naipe n)
{
    switch (n) {
        case PAUS: return (Color){107,78,35,255};
        case COPAS: return VERMELHO;
        case ESPADAS: return (Color){55,66,72,255};
        case OUROS: return (Color){173,119,19,255};
        default: return TINTA;
    }
}

static void desenhar_naipe(Naipe n, float x, float y, float s)
{
    Color c=cor_naipe(n);
    if (n == PAUS) {
        DrawLineEx((Vector2){x-s*.24f,y+s*.42f},(Vector2){x+s*.25f,y-s*.42f},s*.20f,c);
        DrawCircleV((Vector2){x+s*.25f,y-s*.42f},s*.105f,c);
        DrawLineEx((Vector2){x-s*.08f,y+s*.14f},(Vector2){x-s*.25f,y+s*.02f},s*.09f,c);
        DrawLineEx((Vector2){x+s*.05f,y-s*.06f},(Vector2){x+s*.24f,y+s*.04f},s*.08f,c);
    } else if (n == COPAS) {
        DrawRectangleRec((Rectangle){x-s*.35f,y-s*.34f,s*.70f,s*.12f},c);
        DrawTriangle((Vector2){x-s*.33f,y-s*.22f},(Vector2){x,y+s*.06f},(Vector2){x+s*.33f,y-s*.22f},c);
        DrawRectangleRec((Rectangle){x-s*.045f,y+s*.03f,s*.09f,s*.28f},c);
        DrawRectangleRec((Rectangle){x-s*.22f,y+s*.30f,s*.44f,s*.09f},c);
    } else if (n == ESPADAS) {
        /* Lamina, guarda e punho. */
        DrawTriangle((Vector2){x,y-s*.45f},(Vector2){x-s*.12f,y+s*.15f},(Vector2){x+s*.12f,y+s*.15f},c);
        DrawRectangleRec((Rectangle){x-s*.22f,y+s*.14f,s*.44f,s*.08f},c);
        DrawRectangleRec((Rectangle){x-s*.05f,y+s*.22f,s*.10f,s*.19f},c);
        DrawCircleV((Vector2){x,y+s*.41f},s*.07f,c);
    } else if (n == OUROS) {
        DrawCircleV((Vector2){x,y},s*.36f,c);
        DrawCircleV((Vector2){x,y},s*.28f,(Color){238,194,81,255});
        DrawCircleLines((int)x,(int)y,s*.20f,c);
        DrawLineEx((Vector2){x-s*.11f,y},(Vector2){x+s*.11f,y},s*.055f,c);
    }
}

static void desenhar_carta(Carta c, Rectangle r, bool selecionada)
{
    if (!carta_valida(c)) return;
    Color cor=cor_naipe(c.naipe);
    if (selecionada)
        DrawRectangleRounded((Rectangle){r.x-4,r.y-4,r.width+8,r.height+8},.14f,8,DOURADO);
    DrawRectangleRounded((Rectangle){r.x+3,r.y+4,r.width,r.height},.10f,8,(Color){0,0,0,85});
    DrawRectangleRounded(r,.10f,8,MARFIM);
    DrawRectangleLinesEx((Rectangle){r.x+1,r.y+1,r.width-2,r.height-2},1.5f,selecionada?DOURADO:BORDA);
    int fonte=(int)(r.width*.25f);
    DrawText(valor_visual(c.valor),(int)r.x+6,(int)r.y+5,fonte,cor);
    desenhar_naipe(c.naipe,r.x+r.width/2,r.y+r.height*.49f,r.width*.64f);
    texto_ajustado(nome_naipe(c.naipe),(Rectangle){r.x+1,r.y+r.height*.70f,r.width-2,r.height*.16f},(int)(r.width*.14f),cor);
    const char *v=valor_visual(c.valor);
    DrawText(v,(int)(r.x+r.width)-MeasureText(v,fonte-3)-5,(int)(r.y+r.height)-fonte+2,fonte-3,cor);
}

static void desenhar_verso(Rectangle r)
{
    DrawRectangleRounded((Rectangle){r.x+2,r.y+3,r.width,r.height},.10f,8,(Color){0,0,0,80});
    DrawRectangleRounded(r,.10f,8,VERSO);
    DrawRectangleLinesEx((Rectangle){r.x+2,r.y+2,r.width-4,r.height-4},2,DOURADO);
    DrawRectangleLinesEx((Rectangle){r.x+7,r.y+7,r.width-14,r.height-14},1,BORDA);
    float x=r.x+r.width/2,y=r.y+r.height/2,s=r.width*.27f;
    DrawLineEx((Vector2){x,y-s},(Vector2){x+s,y},2,DOURADO);
    DrawLineEx((Vector2){x+s,y},(Vector2){x,y+s},2,DOURADO);
    DrawLineEx((Vector2){x,y+s},(Vector2){x-s,y},2,DOURADO);
    DrawLineEx((Vector2){x-s,y},(Vector2){x,y-s},2,DOURADO);
    DrawCircleV((Vector2){x,y},3,DOURADO);
}

static void cartas_ocultas(int q, int centro_x, int y)
{
    q=quantidade_visivel(q);
    if (!q) return;
    int w=58, h=78, passo=22, inicio=centro_x-(w+(q-1)*passo)/2;
    for (int i=0;i<q;i++)
        desenhar_verso((Rectangle){(float)(inicio+i*passo),(float)y,(float)w,(float)h});
}

static Rectangle area_carta_humana(int i,int q,bool selecionada)
{
    int total=q*LARGURA_CARTA+(q-1)*ESPACO_CARTAS;
    return (Rectangle){(float)((LARGURA_TELA-total)/2+i*(LARGURA_CARTA+ESPACO_CARTAS)),
                       selecionada?544:552,LARGURA_CARTA,ALTURA_CARTA};
}

static QuadroPublico quadro(const EstadoJogo *j)
{
    return (QuadroPublico){j->estado,j->numero_mao,j->rodada_atual,j->current_player,
        j->historico.quantidade,j->aposta.valor_atual,j->equipes[EQUIPE_A].pontuacao,
        j->equipes[EQUIPE_B].pontuacao,j->aposta.pendente};
}

static bool mesmo_quadro(QuadroPublico a, QuadroPublico b)
{
    return a.estado==b.estado && a.mao==b.mao && a.rodada==b.rodada &&
           a.jogador==b.jogador && a.jogadas==b.jogadas && a.valor==b.valor &&
           a.pontos_a==b.pontos_a && a.pontos_b==b.pontos_b && a.pendente==b.pendente;
}

static bool turno_humano(const EstadoJogo *j)
{
    return j->estado==ESTADO_JOGANDO && j->current_player==0 && !j->aposta.pendente &&
        !j->partida_finalizada && !j->aposta.encerrada;
}

static bool resposta_humana(const EstadoJogo *j)
{
    return j->estado==ESTADO_APOSTA_PENDENTE && j->current_player==0 &&
        j->aposta.pendente && !j->aposta.encerrada && !j->partida_finalizada &&
        j->aposta.equipe_responsavel==EQUIPE_A;
}

static bool pode_aumentar(const EstadoJogo *j)
{
    ObservacaoIA obs;
    return jogo_montar_observacao(j,0,&obs) && obs.pode_aumentar;
}

/* Um unico conjunto de botoes define desenho, areas e elegibilidade. */
static int botoes(const EstadoJogo *j, Botao lista[4])
{
    if (j->estado==TELA_INICIO) {
        lista[0]=(Botao){{480,345,320,58},"JOGAR",EVENTO_INICIAR,true,DOURADO};
        lista[1]=(Botao){{480,419,320,46},"SAIR",EVENTO_SAIR,true,PAINEL};
        return 2;
    }
    if (j->estado==ESTADO_FIM_PARTIDA) {
        lista[0]=(Botao){{463,445,354,56},"NOVA PARTIDA",EVENTO_NOVA_PARTIDA,true,DOURADO};
        lista[1]=(Botao){{463,515,354,44},"SAIR",EVENTO_SAIR,true,PAINEL};
        return 2;
    }
    if (j->estado==ESTADO_RESULTADO_MAO) {
        lista[0]=(Botao){{908,594,320,53},"CONTINUAR",EVENTO_CONTINUAR,true,DOURADO};
        return 1;
    }
    if (j->estado==ESTADO_APOSTA_PENDENTE) {
        bool responde=resposta_humana(j);
        int prox=regras_proximo_valor_aposta(j->aposta.valor_atual);
        lista[0]=(Botao){{894,579,110,48},"ACEITAR",EVENTO_ACEITAR_TRUCO,responde,VERDE};
        lista[1]=(Botao){{1015,579,110,48},"FUGIR",EVENTO_RECUSAR_TRUCO,responde,VERMELHO};
        lista[2]=(Botao){{1136,579,110,48},prox>j->aposta.valor_atual?nome_aposta(prox):"LIMITE 12",EVENTO_AUMENTAR_APOSTA,responde&&pode_aumentar(j),DOURADO};
        return 3;
    }
    if (j->estado==ESTADO_JOGANDO || j->estado==ESTADO_RESULTADO_RODADA) {
        int q=quantidade_visivel(j->jogadores[0].quantidade_cartas);
        bool turno=turno_humano(j);
        int prox=regras_proximo_valor_aposta(j->aposta.valor_atual);
        lista[0]=(Botao){{894,579,170,48},"JOGAR CARTA",EVENTO_JOGAR_CARTA,
            turno&&ui.selecionada>=0&&ui.selecionada<q,DOURADO};
        lista[1]=(Botao){{1076,579,170,48},prox>j->aposta.valor_atual?nome_aposta(prox):"LIMITE 12",
            EVENTO_PEDIR_TRUCO,turno&&pode_aumentar(j),DOURADO};
        return 2;
    }
    return 0;
}

static void desenhar_botao(Botao b)
{
    bool hover=b.habilitado && CheckCollisionPointRec(GetMousePosition(),b.area);
    bool pressionado=hover && ui.armado==b.evento && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color cor=!b.habilitado?DESATIVADO:pressionado?clarear(b.cor,-28):hover?clarear(b.cor,25):b.cor;
    painel(b.area,cor,b.habilitado?BORDA:(Color){88,104,93,255});
    bool ouro=b.evento==EVENTO_INICIAR||b.evento==EVENTO_NOVA_PARTIDA||
        b.evento==EVENTO_JOGAR_CARTA||b.evento==EVENTO_PEDIR_TRUCO||
        b.evento==EVENTO_AUMENTAR_APOSTA||b.evento==EVENTO_CONTINUAR;
    texto_ajustado(b.texto,b.area,18,!b.habilitado?MUTED:ouro?TINTA:MARFIM);
}

static void desenhar_botoes(const EstadoJogo *j)
{
    Botao lista[4];
    int n=botoes(j,lista);
    for (int i=0;i<n;i++) desenhar_botao(lista[i]);
}

static void placar(const EstadoJogo *j)
{
    painel((Rectangle){25,24,300,108},PAINEL,BORDA);
    DrawText("PLACAR",40,34,15,DOURADO);
    DrawText("Sua dupla",42,59,15,MARFIM);
    DrawText("Adversarios",182,59,15,MARFIM);
    char pontos[16];
    snprintf(pontos,sizeof pontos,"%d",j->equipes[EQUIPE_A].pontuacao);
    texto_centro(pontos,93,79,34,DOURADO);
    snprintf(pontos,sizeof pontos,"%d",j->equipes[EQUIPE_B].pontuacao);
    texto_centro(pontos,235,79,34,MARFIM);
    DrawLine(162,58,162,119,BORDA);
    logo((Rectangle){469,20,342,83});

    painel((Rectangle){955,24,300,108},PAINEL,BORDA);
    char linha[96];
    snprintf(linha,sizeof linha,"MAO %d   |   RODADA %d/3",j->numero_mao,j->rodada_atual+1);
    DrawText(linha,970,35,17,MARFIM);
    snprintf(linha,sizeof linha,"Vale %d%s",j->aposta.valor_atual,j->aposta.pendente?" (proposta)":" ponto(s)");
    DrawText(linha,970,62,21,DOURADO);
    if (j->rodada_atual>0&&j->rodada_atual<3) {
        const Rodada *r=&j->rodadas[j->rodada_atual-1];
        if (r->finalizada) {
            const char *res=r->empate?"Empate":r->vencedor%2==0?"Sua dupla":"Adversarios";
            snprintf(linha,sizeof linha,"Anterior: %s",res);
        } else snprintf(linha,sizeof linha,"Anterior: -");
    } else snprintf(linha,sizeof linha,"Meta: 12 pontos");
    DrawText(linha,970,96,15,MUTED);

    /* Três marcadores de rodada sem recalcular o resultado. */
    for (int i=0;i<3;i++) {
        const Rodada *r=&j->rodadas[i];
        Color c=r->finalizada?(r->empate?BORDA:r->vencedor%2==0?VERDE:VERMELHO):DESATIVADO;
        DrawCircle(1168+26*i,107,7,c);
    }
}

static void jogador_oculto(const EstadoJogo *j,int id,Rectangle r,int cartas_y)
{
    const Jogador *p=&j->jogadores[id];
    bool vez=(j->estado==ESTADO_JOGANDO||j->estado==ESTADO_APOSTA_PENDENTE)&&j->current_player==id;
    painel(r,PAINEL,vez?DOURADO:BORDA);
    char texto[80];
    snprintf(texto,sizeof texto,"%s  |  %s",id==2?"PARCEIRO":"ADVERSARIO",vez?"VEZ":"");
    if (!vez) snprintf(texto,sizeof texto,"%s",id==2?"PARCEIRO":"ADVERSARIO");
    texto_ajustado(texto,(Rectangle){r.x+4,r.y+4,r.width-8,21},15,vez?DOURADO:MUTED);
    snprintf(texto,sizeof texto,"%s - %d carta(s)",nome_perfil(p->tipo),quantidade_visivel(p->quantidade_cartas));
    texto_ajustado(texto,(Rectangle){r.x+5,r.y+26,r.width-10,24},18,MARFIM);
    cartas_ocultas(p->quantidade_cartas,(int)(r.x+r.width/2),cartas_y);
}

static void vira(const EstadoJogo *j)
{
    Rectangle p={301,290,137,181};
    painel(p,PAINEL,BORDA);
    texto_centro("VIRA",369,298,15,DOURADO);
    desenhar_carta(j->vira,(Rectangle){325,321,90,125},false);
    char linha[40];
    snprintf(linha,sizeof linha,"Manilha: %s",valor_visual(j->valor_manilha));
    texto_ajustado(linha,(Rectangle){304,449,131,18},13,MARFIM);
}

static Rectangle area_jogada(int id)
{
    static const Rectangle areas[TOTAL_JOGADORES]={{607,415,66,90},{474,338,66,90},{607,248,66,90},{740,338,66,90}};
    return areas[id];
}

static void jogadas(const EstadoJogo *j)
{
    if (j->rodada_atual<0 || j->rodada_atual>=3) return;
    const Rodada *r=&j->rodadas[j->rodada_atual];
    for (int id=0;id<TOTAL_JOGADORES;id++) {
        Rectangle a=area_jogada(id);
        DrawRectangleRounded(a,.12f,8,(Color){0,0,0,55});
        DrawRectangleLinesEx(a,1,(Color){200,203,163,100});
        texto_centro(nome_jogador(id),(int)(a.x+a.width/2),(int)(a.y+a.height+5),13,MARFIM);
    }
    int q=r->quantidade_jogadas;
    if (q<0||q>TOTAL_JOGADORES) return;
    for (int i=0;i<q;i++) {
        int id=r->jogadores[i];
        if (id<0||id>=TOTAL_JOGADORES) continue;
        desenhar_carta(r->cartas_jogadas[i],area_jogada(id),r->finalizada&&!r->empate&&r->vencedor==id);
    }
    /* Texto central fora das quatro areas de cartas. */
    if (r->finalizada) {
        const char *res=r->empate?"EMPATE":r->vencedor%2==0?"SUA DUPLA VENCEU":"ADVERSARIOS VENCERAM";
        painel((Rectangle){549,355,182,35},PAINEL,BORDA);
        texto_ajustado(res,(Rectangle){551,356,178,33},14,DOURADO);
    } else {
        texto_centro("RODADA",640,362,14,MUTED);
    }
}

static void mao_humana(const EstadoJogo *j)
{
    int q=quantidade_visivel(j->jogadores[0].quantidade_cartas);
    const Jogador *humano=&j->jogadores[0];
    texto_centro("SUAS CARTAS",640,525,14,turno_humano(j)?DOURADO:MUTED);
    for (int i=0;i<q;i++) {
        bool selecionada=turno_humano(j)&&ui.selecionada==i;
        Rectangle r=area_carta_humana(i,q,selecionada);
        if (turno_humano(j)&&CheckCollisionPointRec(GetMousePosition(),r)&&!selecionada)
            DrawRectangleRounded((Rectangle){r.x-3,r.y-3,r.width+6,r.height+6},.12f,8,BORDA);
        desenhar_carta(humano->cartas[i],r,selecionada);
    }
    if (!q) texto_centro("Sem cartas restantes",640,600,20,MARFIM);
}

static void atualizar_mensagens(const EstadoJogo *j)
{
    QuadroPublico atual=quadro(j);
    QuadroPublico antes=ui.anterior;
    if (!ui.possui_anterior || antes.estado==TELA_INICIO || antes.mao!=atual.mao ||
        (antes.estado==ESTADO_FIM_PARTIDA && atual.estado==ESTADO_JOGANDO)) {
        snprintf(ui.mensagem,sizeof ui.mensagem,"Cartas distribuidas. Boa partida!");
        ui.resultado_mao[0]='\0';
    } else if (!mesmo_quadro(antes,atual)) {
        if (atual.pendente && (!antes.pendente || atual.valor!=antes.valor)) {
            snprintf(ui.mensagem,sizeof ui.mensagem,"%s pediu %s!",nome_jogador(antes.jogador),nome_aposta(atual.valor));
        } else if (antes.pendente&&!atual.pendente) {
            snprintf(ui.mensagem,sizeof ui.mensagem,"%s %s!",nome_jogador(antes.jogador),
                atual.estado==ESTADO_RESULTADO_MAO||atual.estado==ESTADO_FIM_PARTIDA?"fugiu":"aceitou");
        } else if (atual.jogadas>antes.jogadas && j->historico.quantidade>0 && j->historico.quantidade<=MAX_HISTORICO) {
            const RegistroCarta *r=&j->historico.registros[j->historico.quantidade-1];
            snprintf(ui.mensagem,sizeof ui.mensagem,"%s jogou %s de %s.",nome_jogador(r->jogador_id),
                     valor_visual(r->carta.valor),nome_naipe(r->carta.naipe));
        } else if (atual.rodada!=antes.rodada) {
            snprintf(ui.mensagem,sizeof ui.mensagem,"Nova rodada.");
        }
        if (atual.estado==ESTADO_RESULTADO_MAO||atual.estado==ESTADO_FIM_PARTIDA) {
            int a=atual.pontos_a-antes.pontos_a,b=atual.pontos_b-antes.pontos_b;
            if (a>0) snprintf(ui.resultado_mao,sizeof ui.resultado_mao,"Sua dupla venceu a mao (+%d).",a);
            else if (b>0) snprintf(ui.resultado_mao,sizeof ui.resultado_mao,"Adversarios venceram a mao (+%d).",b);
            else snprintf(ui.resultado_mao,sizeof ui.resultado_mao,"Mao empatada. Sem pontos.");
        }
    }
    ui.anterior=atual;
    ui.possui_anterior=true;
}

static void quadro_mensagens(const EstadoJogo *j)
{
    Rectangle p={25,519,390,163};
    painel(p,PAINEL,BORDA);
    char titulo[96];
    switch (j->estado) {
        case ESTADO_JOGANDO:
            if (turno_humano(j)) snprintf(titulo,sizeof titulo,"SUA VEZ DE JOGAR");
            else snprintf(titulo,sizeof titulo,"VEZ: %s",nome_jogador(j->current_player));
            break;
        case ESTADO_APOSTA_PENDENTE:
            if (resposta_humana(j)) snprintf(titulo,sizeof titulo,"RESPONDA A APOSTA");
            else snprintf(titulo,sizeof titulo,"%s esta decidindo",nome_jogador(j->current_player));
            break;
        case ESTADO_RESULTADO_RODADA: snprintf(titulo,sizeof titulo,"RODADA ENCERRADA"); break;
        case ESTADO_RESULTADO_MAO: snprintf(titulo,sizeof titulo,"MAO ENCERRADA"); break;
        default: snprintf(titulo,sizeof titulo,"PARTIDA ENCERRADA"); break;
    }
    texto_ajustado(titulo,(Rectangle){36,530,368,35},21,DOURADO);
    DrawLine(42,570,398,570,BORDA);
    texto_ajustado(ui.mensagem,(Rectangle){36,577,368,29},17,MARFIM);
    if (j->estado==ESTADO_RESULTADO_MAO||j->estado==ESTADO_FIM_PARTIDA)
        texto_ajustado(ui.resultado_mao,(Rectangle){36,618,368,36},17,MARFIM);
    else if (resposta_humana(j)) {
        char buf[80];
        snprintf(buf,sizeof buf,"Aceitar: %d  |  Fugir: %d ao rival",j->aposta.valor_atual,j->aposta.valor_anterior);
        texto_ajustado(buf,(Rectangle){36,614,368,36},16,MUTED);
    } else if (turno_humano(j))
        texto_ajustado("Clique em uma carta para selecionar.",(Rectangle){36,614,368,36},16,MUTED);
    else texto_ajustado("Acompanhe a jogada.",(Rectangle){36,614,368,36},16,MUTED);
}

static void controles(const EstadoJogo *j)
{
    painel((Rectangle){884,519,374,163},PAINEL,BORDA);
    texto_centro("ACOES",(884+1258)/2,532,15,DOURADO);
    if (j->estado==ESTADO_APOSTA_PENDENTE) {
        const char *instrucao = !resposta_humana(j) ? "Aguarde a resposta." :
            pode_aumentar(j) ? "Aceite, fuja ou aumente." : "Aceite ou fuja.";
        texto_ajustado(instrucao,(Rectangle){891,636,360,30},15,MUTED);
    }
    else if (turno_humano(j))
        texto_ajustado("Confirme em JOGAR CARTA ou clique novamente.",(Rectangle){891,636,360,30},14,MUTED);
    else if (j->estado==ESTADO_RESULTADO_RODADA)
        texto_ajustado("Aguarde a continuacao da partida.",(Rectangle){891,636,360,30},16,MUTED);
    if (j->estado!=ESTADO_FIM_PARTIDA) desenhar_botoes(j);
}

static void menu(const EstadoJogo *j)
{
    painel((Rectangle){388,105,504,510},(Color){10,43,32,244},BORDA);
    logo((Rectangle){439,127,402,146});
    texto_centro("Truco Paulista",640,278,22,MARFIM);
    texto_centro("1 humano  |  3 bots  |  12 pontos",640,310,15,MUTED);
    desenhar_botoes(j);
    DrawLine(445,492,835,492,BORDA);
    texto_centro("Conservador  |  Estrategico  |  Agressivo",640,518,16,MARFIM);
    texto_centro("Jogue em dupla com seu parceiro.",640,553,15,MUTED);
}

static void resultado_final(const EstadoJogo *j)
{
    DrawRectangle(0,0,LARGURA_TELA,ALTURA_TELA,(Color){0,0,0,170});
    painel((Rectangle){390,141,500,455},PAINEL,BORDA);
    bool venceu=j->vencedor_partida==EQUIPE_A;
    texto_centro(venceu?"VITORIA!":"DERROTA",640,183,46,venceu?DOURADO:MARFIM);
    texto_centro(venceu?"Sua dupla venceu a partida.":"A dupla adversaria venceu.",640,247,19,MARFIM);
    char buf[64];
    snprintf(buf,sizeof buf,"%d  x  %d",j->equipes[EQUIPE_A].pontuacao,j->equipes[EQUIPE_B].pontuacao);
    texto_centro("PLACAR FINAL",640,303,15,MUTED);
    texto_centro(buf,640,329,56,DOURADO);
    texto_ajustado(ui.resultado_mao,(Rectangle){414,400,452,28},16,MARFIM);
    desenhar_botoes(j);
}

void interface_inicializar(void)
{
    ui=(InterfaceVisual){0};
    ui.selecionada=-1;
    InitWindow(LARGURA_TELA,ALTURA_TELA,"Truco IA");
    if (!IsWindowReady()) return;
    SetTargetFPS(60);
    ui.mesa=LoadTexture("assets/images/mesa.png");
    ui.logo=LoadTexture("assets/images/logotipo.png");
    if (textura_valida(ui.mesa)) SetTextureFilter(ui.mesa,TEXTURE_FILTER_BILINEAR);
    if (textura_valida(ui.logo)) SetTextureFilter(ui.logo,TEXTURE_FILTER_BILINEAR);
}

void interface_desenhar(const EstadoJogo *j)
{
    if (!j) return;
    atualizar_mensagens(j);
    BeginDrawing();
    fundo();
    if (j->estado==TELA_INICIO) menu(j);
    else {
        placar(j);
        jogador_oculto(j,2,(Rectangle){523,111,234,133},164);
        jogador_oculto(j,1,(Rectangle){25,252,230,144},309);
        jogador_oculto(j,3,(Rectangle){1025,252,230,144},309);
        vira(j);
        jogadas(j);
        mao_humana(j);
        quadro_mensagens(j);
        controles(j);
        if (j->estado==ESTADO_FIM_PARTIDA) resultado_final(j);
    }
    EndDrawing();
}

static int jogar_selecionada(const EstadoJogo *j,Carta *carta)
{
    int q=quantidade_visivel(j->jogadores[0].quantidade_cartas);
    if (!turno_humano(j)||ui.selecionada<0||ui.selecionada>=q) return EVENTO_NENHUM;
    Carta c=j->jogadores[0].cartas[ui.selecionada];
    if (!carta_valida(c)) return EVENTO_NENHUM;
    *carta=c;
    ui.selecionada=-1;
    return EVENTO_JOGAR_CARTA;
}

int interface_processar_eventos(const EstadoJogo *j,Carta *carta)
{
    if (!j||!carta) return EVENTO_NENHUM;
    *carta=(Carta){0};
    QuadroPublico atual=quadro(j);
    if (!ui.possui_entrada||!mesmo_quadro(ui.entrada,atual)) {
        ui.armado=EVENTO_NENHUM;
        ui.selecionada=-1;
        ui.entrada=atual;
        ui.possui_entrada=true;
    }
    int q=quantidade_visivel(j->jogadores[0].quantidade_cartas);
    if (ui.selecionada>=q) ui.selecionada=-1;
    Vector2 mouse=GetMousePosition();
    Botao lista[4];
    int n=botoes(j,lista);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ui.armado=EVENTO_NENHUM;
        for (int i=0;i<n;i++) {
            if (lista[i].habilitado&&CheckCollisionPointRec(mouse,lista[i].area)) {
                ui.armado=lista[i].evento;
                return EVENTO_NENHUM;
            }
        }
        if (turno_humano(j)) {
            for (int i=0;i<q;i++) {
                Rectangle r=area_carta_humana(i,q,ui.selecionada==i);
                /* A selecao eleva a carta em 8 px. Preservar a area
                   original evita perder o segundo clique na borda inferior. */
                bool atingiu=CheckCollisionPointRec(mouse,r);
                if (ui.selecionada==i)
                    atingiu=atingiu || CheckCollisionPointRec(mouse,area_carta_humana(i,q,false));
                if (!atingiu) continue;
                if (ui.selecionada==i) return jogar_selecionada(j,carta);
                ui.selecionada=i;
                return EVENTO_NENHUM;
            }
            ui.selecionada=-1;
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        EventoInterface armado=ui.armado;
        ui.armado=EVENTO_NENHUM;
        for (int i=0;i<n;i++) {
            if (armado!=EVENTO_NENHUM&&lista[i].evento==armado&&lista[i].habilitado&&
                CheckCollisionPointRec(mouse,lista[i].area)) {
                if (armado==EVENTO_JOGAR_CARTA) return jogar_selecionada(j,carta);
                return armado;
            }
        }
    }
    return EVENTO_NENHUM;
}

void interface_encerrar(void)
{
    if (textura_valida(ui.mesa)) UnloadTexture(ui.mesa);
    if (textura_valida(ui.logo)) UnloadTexture(ui.logo);
    ui.mesa=(Texture2D){0};
    ui.logo=(Texture2D){0};
    if (IsWindowReady()) CloseWindow();
}
