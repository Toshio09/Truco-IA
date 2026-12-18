
#include "historico.h"

/*
 * Inicializa o histórico.
 *
 * Define a quantidade de registros como zero,
 * indicando que ainda não existem cartas registradas.
 */
void historico_inicializar(Historico *h)
{
    if (h == NULL)
    {
        return;
    }

    h->quantidade = 0;
}

/*
 * Registra uma carta jogada no histórico.
 *
 * Armazena:
 * - A carta;
 * - O ID do jogador;
 * - O número da mão;
 * - O número da rodada.
 *
 * Retorna true se o registro foi realizado.
 * Retorna false se algum dado for inválido
 * ou se o histórico estiver cheio.
 */
bool historico_registrar(
    Historico *h,
    Carta carta,
    int jogador_id,
    int numero_mao,
    int numero_rodada
)
{
    RegistroCarta novo_registro;

    if (h == NULL)
    {
        return false;
    }

    /*
     * Verifica se a quantidade atual é válida.
     */
    if (h->quantidade < 0 || h->quantidade > MAX_HISTORICO)
    {
        return false;
    }

    /*
     * Verifica se ainda existe espaço no vetor.
     */
    if (h->quantidade >= MAX_HISTORICO)
    {
        return false;
    }

    /*
     * Valida a carta.
     */
    if (!carta.valida)
    {
        return false;
    }

    if (carta.valor < QUATRO || carta.valor > TRES ||
        carta.naipe < PAUS || carta.naipe > OUROS)
    {
        return false;
    }

    /*
     * Verifica se o ID do jogador é válido.
     */
    if (jogador_id < 0 || jogador_id >= TOTAL_JOGADORES)
    {
        return false;
    }

    /*
     * Não permite números negativos para mão e rodada.
     */
    if (numero_mao < 0 || numero_rodada < 0)
    {
        return false;
    }

    /*
     * Preenche a estrutura do novo registro.
     */
    novo_registro.carta = carta;
    novo_registro.jogador_id = jogador_id;
    novo_registro.numero_mao = numero_mao;
    novo_registro.numero_rodada = numero_rodada;

    /*
     * Insere o registro na próxima posição disponível.
     */
    h->registros[h->quantidade] = novo_registro;

    /*
     * Atualiza a quantidade de registros.
     */
    h->quantidade++;

    return true;
}

/*
 * Consulta um registro pelo índice.
 *
 * Copia os dados encontrados para a variável
 * apontada por registro.
 *
 * Retorna true se a consulta foi realizada.
 * Retorna false se os ponteiros ou índice forem inválidos.
 */
bool historico_consultar(
    const Historico *h,
    int indice,
    RegistroCarta *registro
)
{
    if (h == NULL || registro == NULL)
    {
        return false;
    }

    /*
     * Verifica se a quantidade de registros é válida.
     */
    if (h->quantidade < 0 || h->quantidade > MAX_HISTORICO)
    {
        return false;
    }

    /*
     * Verifica se o índice solicitado existe.
     */
    if (indice < 0 || indice >= h->quantidade)
    {
        return false;
    }

    /*
     * Copia o registro solicitado para a variável
     * fornecida pelo chamador.
     */
    *registro = h->registros[indice];

    return true;
}

/*
 * Remove os registros da mão mais recente.
 *
 * Preserva os registros das mãos anteriores.
 *
 * Como os registros são armazenados cronologicamente,
 * a mão mais recente é identificada pelo numero_mao
 * do último registro.
 *
 * Os registros restantes são reorganizados no início
 * do vetor para manter a ordem cronológica.
 */
void historico_limpar_mao(Historico *h)
{
    int mao_atual;
    int i;
    int destino = 0;

    if (h == NULL)
    {
        return;
    }

    /*
     * Verifica se a quantidade de registros é válida.
     */
    if (h->quantidade < 0 || h->quantidade > MAX_HISTORICO)
    {
        return;
    }

    /*
     * Se o histórico estiver vazio, não há nada a remover.
     */
    if (h->quantidade == 0)
    {
        return;
    }

    /*
     * Identifica a mão do registro mais recente.
     */
    mao_atual = h->registros[h->quantidade - 1].numero_mao;

    /*
     * Percorre todos os registros.
     *
     * Os registros pertencentes à mão atual são ignorados.
     * Os registros das mãos anteriores são preservados.
     */
    for (i = 0; i < h->quantidade; i++)
    {
        if (h->registros[i].numero_mao != mao_atual)
        {
            h->registros[destino] = h->registros[i];
            destino++;
        }
    }

    /*
     * Atualiza a quantidade de registros restantes.
     */
    h->quantidade = destino;

    /*
     * Zera as posições que deixaram de ser utilizadas.
     */
    for (i = destino; i < MAX_HISTORICO; i++)
    {
        h->registros[i] = (RegistroCarta){0};
    }
}
