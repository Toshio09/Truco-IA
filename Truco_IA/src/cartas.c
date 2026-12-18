

#include <stdio.h>
#include "cartas.h"
#include <stdbool.h>

/*
 * Cria uma carta com o valor e o naipe informados.
 */
Carta carta_criar(ValorCarta valor, Naipe naipe)
{
    Carta carta;

    carta.valor = valor;
    carta.naipe = naipe;

    /* Verifica se os valores recebidos pertencem aos enums. */
    carta.valida = (valor >= QUATRO && valor <= TRES) &&
                   (naipe >= PAUS && naipe <= OUROS);

    return carta;
}

/*
 * Verifica se duas cartas possuem o mesmo valor e naipe.
 */
bool carta_igual(Carta a, Carta b)
{
    if (!a.valida || !b.valida ||
        !carta_criar(a.valor, a.naipe).valida ||
        !carta_criar(b.valor, b.naipe).valida) {
        return false;
    }

    return (a.valor == b.valor) && (a.naipe == b.naipe);
}

/*
 * Retorna o nome textual de um valor de carta.
 */
const char* carta_valor_texto(ValorCarta valor)
{
    switch (valor) {
        case QUATRO:  return "Quatro";
        case CINCO:   return "Cinco";
        case SEIS:    return "Seis";
        case SETE:    return "Sete";
        case DAMA:    return "Dama";
        case VALETE:  return "Valete";
        case REI:     return "Rei";
        case AS:      return "As";
        case DOIS:    return "Dois";
        case TRES:    return "Tres";

        default:      return "Valor invalido";
    }
}

/*
 * Retorna o nome completo da carta, incluindo seu naipe.
 */
const char* carta_nome(Carta carta)
{
    static char nome[50];

    if (!carta.valida || !carta_criar(carta.valor, carta.naipe).valida) {
        return "Carta invalida";
    }

    const char* valor = carta_valor_texto(carta.valor);
    const char* naipe;

    switch (carta.naipe) {
        case PAUS:     naipe = "Paus";     break;
        case COPAS:    naipe = "Copas";    break;
        case ESPADAS:  naipe = "Espadas";  break;
        case OUROS:    naipe = "Ouros";    break;

        default:
            return "Carta invalida";
    }

    snprintf(nome, sizeof(nome), "%s de %s", valor, naipe);

    return nome;
}
