
#include <stdio.h>
#include <assert.h>

#include "historico.h"
#include "cartas.h"

int main(void)
{
    printf("Iniciando testes de historico...\n\n");

    Historico historico;

    // TESTE 1: inicializar historico
    historico_inicializar(&historico);

    assert(historico.quantidade == 0);

    printf("Teste 1 aprovado: historico inicializado vazio.\n");

    // TESTE 2: registrar uma carta
    Carta carta1 = carta_criar(QUATRO, PAUS);

    assert(historico_registrar(&historico, carta1, 0, 1, 1));
    assert(historico.quantidade == 1);

    printf("Teste 2 aprovado: carta registrada.\n");

    // TESTE 3: consultar o registro
    RegistroCarta registro;

    assert(historico_consultar(&historico, 0, &registro));

    assert(carta_igual(registro.carta, carta1));
    assert(registro.jogador_id == 0);
    assert(registro.numero_mao == 1);
    assert(registro.numero_rodada == 1);

    printf("Teste 3 aprovado: registro consultado corretamente.\n");

    // TESTE 4: registrar varias cartas
    Carta carta2 = carta_criar(CINCO, COPAS);
    Carta carta3 = carta_criar(SEIS, ESPADAS);

    assert(historico_registrar(&historico, carta2, 1, 1, 1));
    assert(historico_registrar(&historico, carta3, 2, 1, 1));

    assert(historico.quantidade == 3);

    printf("Teste 4 aprovado: varias cartas registradas.\n");

    // TESTE 5: consultar posicao inexistente
    assert(!historico_consultar(&historico, 10, &registro));
    assert(!historico_consultar(&historico, -1, &registro));

    printf("Teste 5 aprovado: consulta invalida recusada.\n");

    // TESTE 6: preencher ate o limite
    for (int i = historico.quantidade; i < MAX_HISTORICO; i++) {
        Carta carta = carta_criar(QUATRO, OUROS);

        assert(historico_registrar(
            &historico,
            carta,
            i % TOTAL_JOGADORES,
            2,
            (i % 3) + 1
        ));
    }

    assert(historico.quantidade == MAX_HISTORICO);

    printf("Teste 6 aprovado: limite de registros atingido.\n");

    // TESTE 7: tentar ultrapassar o limite
    assert(!historico_registrar(
        &historico,
        carta1,
        0,
        3,
        1
    ));

    assert(historico.quantidade == MAX_HISTORICO);

    printf("Teste 7 aprovado: limite de 48 registros respeitado.\n");

    // TESTE 8: limpar historico da mao atual
historico_limpar_mao(&historico);

// Os registros da mao 1 devem permanecer.
// Os registros da mao 2 devem ser removidos.
assert(historico.quantidade == 3);

// Verifica se os registros restantes pertencem a mao 1.
for (int i = 0; i < historico.quantidade; i++) {
    RegistroCarta registro;

    assert(historico_consultar(&historico, i, &registro));
    assert(registro.numero_mao == 1);
}

printf("Teste 8 aprovado: registros da mao atual removidos.\n");
}
