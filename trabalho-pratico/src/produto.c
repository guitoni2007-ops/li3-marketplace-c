#include "produto.h"

#include <stdlib.h>
#include <string.h>

struct produto {
    double preco_atual;
    char *id;
    char *nome;
    char *categoria;
    char *id_vendedor;
    char *estado;
};

Produto produto_criar(const char *id, const char *nome, const char *categoria, double preco_atual,
                      const char *id_vendedor, const char *estado) {
    if (id == NULL || nome == NULL || categoria == NULL || id_vendedor == NULL || estado == NULL)
        return NULL;

    size_t len_id = strlen(id) + 1;
    size_t len_nome = strlen(nome) + 1;
    size_t len_cat = strlen(categoria) + 1;
    size_t len_vend = strlen(id_vendedor) + 1;
    size_t len_est = strlen(estado) + 1;
    size_t total = sizeof(struct produto) + len_id + len_nome + len_cat + len_vend + len_est;

    Produto produto = malloc(total);
    if (produto == NULL) return NULL;

    produto->preco_atual = preco_atual;
    char *p = (char *)(produto + 1);
    produto->id = p; memcpy(p, id, len_id); p += len_id;
    produto->nome = p; memcpy(p, nome, len_nome); p += len_nome;
    produto->categoria = p; memcpy(p, categoria, len_cat); p += len_cat;
    produto->id_vendedor = p; memcpy(p, id_vendedor, len_vend); p += len_vend;
    produto->estado = p; memcpy(p, estado, len_est);

    return produto;
}

Produto produto_copiar(Produto produto) {
    if (produto == NULL) return NULL;
    return produto_criar(produto->id, produto->nome, produto->categoria, produto->preco_atual,
                         produto->id_vendedor, produto->estado);
}

void produto_destruir(Produto produto) {
    free(produto);
}

const char *produto_get_id(Produto produto) { return produto == NULL ? NULL : produto->id; }
const char *produto_get_nome(Produto produto) { return produto == NULL ? NULL : produto->nome; }
const char *produto_get_categoria(Produto produto) { return produto == NULL ? NULL : produto->categoria; }
double produto_get_preco_atual(Produto produto) { return produto == NULL ? 0.0 : produto->preco_atual; }
const char *produto_get_id_vendedor(Produto produto) { return produto == NULL ? NULL : produto->id_vendedor; }
const char *produto_get_estado(Produto produto) { return produto == NULL ? NULL : produto->estado; }
