#ifndef TIPOS_H
#define TIPOS_H

#include <stdbool.h>
#include <stddef.h>

#define TOTAL_JOGADORES 4
#define TOTAL_EQUIPES 2
#define TOTAL_CARTAS 40
#define MAX_CARTAS_MAO 3
#define MAX_HISTORICO 48

/* ENUMS */

typedef enum {
    PAUS, COPAS, ESPADAS, OUROS
} Naipe;

typedef enum {
    QUATRO, CINCO, SEIS, SETE,
    DAMA, VALETE, REI, AS, DOIS, TRES
} ValorCarta;

typedef enum {
    EQUIPE_A, EQUIPE_B
} EquipeId;

typedef enum {
    JOGADOR_HUMANO,
    BOT_CONSERVADOR,
    BOT_ESTRATEGICO,
    BOT_AGRESSIVO
} TipoJogador;

typedef enum {
    TELA_INICIO,
    ESTADO_DISTRIBUICAO,
    ESTADO_JOGANDO,
    ESTADO_APOSTA_PENDENTE,
    ESTADO_RESULTADO_RODADA,
    ESTADO_RESULTADO_MAO,
    ESTADO_FIM_PARTIDA
} EstadoPartida;

/* ESTRUTURAS */

typedef struct {
    ValorCarta valor;
    Naipe naipe;
    bool valida;
} Carta;

typedef struct {
    int id;
    TipoJogador tipo;
    EquipeId equipe;
    Carta cartas[MAX_CARTAS_MAO];
    int quantidade_cartas;
    bool ativo;
} Jogador;

typedef struct {
    Carta cartas[TOTAL_CARTAS];
    int quantidade;
} Baralho;

typedef struct {
    EquipeId id;
    int pontuacao;
    int vitorias_rodadas;
} Equipe;

typedef struct {
    Carta cartas_jogadas[TOTAL_JOGADORES];
    int jogadores[TOTAL_JOGADORES];
    int quantidade_jogadas;
    int jogador_inicial;
    int vencedor;
    bool empate;
    bool finalizada;
} Rodada;

typedef struct {
    int valor_atual;
    int valor_anterior;
    EquipeId equipe_solicitante;
    EquipeId equipe_responsavel;
    bool pendente;
    bool encerrada;
} ApostaTruco;

typedef struct {
    Carta dados[TOTAL_CARTAS];
    int topo;
} Pilha;

typedef struct {
    Carta carta;
    int jogador_id;
    int numero_mao;
    int numero_rodada;
} RegistroCarta;

typedef struct {
    RegistroCarta registros[MAX_HISTORICO];
    int quantidade;
} Historico;

typedef struct {
    Jogador jogadores[TOTAL_JOGADORES];
    Equipe equipes[TOTAL_EQUIPES];
    Rodada rodadas[3];
    ApostaTruco aposta;
    Carta vira;
    ValorCarta valor_manilha;
    int dealer_id;
    int current_player;
    int round_starter;
    int rodada_atual;
    int quantidade_rodadas;
    EstadoPartida estado;
    EquipeId vencedor_partida;
    bool partida_finalizada;
    Pilha monte;
    Historico historico;
    int numero_mao;
} EstadoJogo;

typedef struct {
    Carta cartas_proprias[MAX_CARTAS_MAO];
    int quantidade_cartas;
    Carta vira;
    Historico historico;
    int placar_proprio;
    int placar_adversario;
    int valor_aposta;
    int rodada_atual;
    int jogador_atual;
    int numero_mao;
    bool aposta_pendente;
    bool pode_aumentar;
    int valor_aposta_anterior;
} ObservacaoIA;

typedef enum {
    ACAO_NENHUMA,
    ACAO_ACEITAR,
    ACAO_RECUSAR,
    ACAO_AUMENTAR
} AcaoJogo;

#endif