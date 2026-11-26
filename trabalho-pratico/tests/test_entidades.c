#include "cliente.h"
#include "encomenda.h"
#include "linha_encomenda.h"
#include "produto.h"
#include "vendedor.h"

#include <assert.h>
#include <string.h>

static void testar_cliente(void) {
    char nome[] = "Ana";
    Cliente original = cliente_criar("C0001", nome, "Norte", "2026-01-01");
    assert(original != NULL);
    nome[0] = 'X';
    assert(strcmp(cliente_get_nome(original), "Ana") == 0);

    Cliente copia = cliente_copiar(original);
    assert(copia != NULL);
    cliente_destruir(original);
    assert(strcmp(cliente_get_id(copia), "C0001") == 0);
    assert(strcmp(cliente_get_nome(copia), "Ana") == 0);
    cliente_destruir(copia);
}

static void testar_vendedor(void) {
    Vendedor original = vendedor_criar("V0001", "Loja", "Tecnologia", "2026-01-01");
    assert(original != NULL);
    Vendedor copia = vendedor_copiar(original);
    assert(copia != NULL);
    vendedor_destruir(original);
    assert(strcmp(vendedor_get_categoria_negocio(copia), "Tecnologia") == 0);
    vendedor_destruir(copia);
}

static void testar_produto(void) {
    Produto original = produto_criar("P0001", "Teclado", "Informatica", 29.90, "V0001", "ativo");
    assert(original != NULL);
    Produto copia = produto_copiar(original);
    assert(copia != NULL);
    produto_destruir(original);
    assert(strcmp(produto_get_id_vendedor(copia), "V0001") == 0);
    assert(produto_get_preco_atual(copia) == 29.90);
    produto_destruir(copia);
}

static void testar_encomenda(void) {
    Encomenda original = encomenda_criar("O0001", "C0001", "2026-01-02", "entregue");
    assert(original != NULL);
    Encomenda copia = encomenda_copiar(original);
    assert(copia != NULL);
    encomenda_destruir(original);
    assert(strcmp(encomenda_get_estado(copia), "entregue") == 0);
    encomenda_destruir(copia);
}

static void testar_linha_encomenda(void) {
    LinhaEncomenda original = linha_encomenda_criar("O0001", "P0001", 3U, 12.50);
    assert(original != NULL);
    LinhaEncomenda copia = linha_encomenda_copiar(original);
    assert(copia != NULL);
    linha_encomenda_destruir(original);
    assert(strcmp(linha_encomenda_get_id_produto(copia), "P0001") == 0);
    assert(linha_encomenda_get_quantidade(copia) == 3U);
    assert(linha_encomenda_get_preco_unitario(copia) == 12.50);
    linha_encomenda_destruir(copia);
}

int main(void) {
    testar_cliente();
    testar_vendedor();
    testar_produto();
    testar_encomenda();
    testar_linha_encomenda();
    return 0;
}
