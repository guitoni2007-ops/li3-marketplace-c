#include "linha_encomenda.h"

#include <stdlib.h>
#include <string.h>

struct linha_encomenda {
    double preco_unitario;
    unsigned int quantidade;
    char *id_encomenda;
    char *id_produto;
};

LinhaEncomenda linha_encomenda_criar(const char *id_encomenda, const char *id_produto,
                                     unsigned int quantidade, double preco_unitario) {
    if (id_encomenda == NULL || id_produto == NULL) return NULL;

    size_t len_enc = strlen(id_encomenda) + 1;
    size_t len_prod = strlen(id_produto) + 1;
    size_t total = sizeof(struct linha_encomenda) + len_enc + len_prod;

    LinhaEncomenda linha = malloc(total);
    if (linha == NULL) return NULL;

    linha->preco_unitario = preco_unitario;
    linha->quantidade = quantidade;
    char *p = (char *)(linha + 1);
    linha->id_encomenda = p; memcpy(p, id_encomenda, len_enc); p += len_enc;
    linha->id_produto = p; memcpy(p, id_produto, len_prod);

    return linha;
}

LinhaEncomenda linha_encomenda_copiar(LinhaEncomenda linha) {
    if (linha == NULL) return NULL;
    return linha_encomenda_criar(linha->id_encomenda, linha->id_produto,
                                 linha->quantidade, linha->preco_unitario);
}

void linha_encomenda_destruir(LinhaEncomenda linha) {
    free(linha);
}

const char *linha_encomenda_get_id_encomenda(LinhaEncomenda linha) { return linha == NULL ? NULL : linha->id_encomenda; }
const char *linha_encomenda_get_id_produto(LinhaEncomenda linha) { return linha == NULL ? NULL : linha->id_produto; }
unsigned int linha_encomenda_get_quantidade(LinhaEncomenda linha) { return linha == NULL ? 0U : linha->quantidade; }
double linha_encomenda_get_preco_unitario(LinhaEncomenda linha) { return linha == NULL ? 0.0 : linha->preco_unitario; }
