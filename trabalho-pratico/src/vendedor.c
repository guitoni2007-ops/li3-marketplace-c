#include "vendedor.h"

#include <stdlib.h>
#include <string.h>

struct vendedor {
    char *id;
    char *nome;
    char *categoria_negocio;
    char *data_adesao;
};

Vendedor vendedor_criar(const char *id, const char *nome, const char *categoria_negocio,
                        const char *data_adesao) {
    if (id == NULL || nome == NULL || categoria_negocio == NULL || data_adesao == NULL) return NULL;

    size_t len_id = strlen(id) + 1;
    size_t len_nome = strlen(nome) + 1;
    size_t len_cat = strlen(categoria_negocio) + 1;
    size_t len_data = strlen(data_adesao) + 1;
    size_t total = sizeof(struct vendedor) + len_id + len_nome + len_cat + len_data;

    Vendedor vendedor = malloc(total);
    if (vendedor == NULL) return NULL;

    char *p = (char *)(vendedor + 1);
    vendedor->id = p; memcpy(p, id, len_id); p += len_id;
    vendedor->nome = p; memcpy(p, nome, len_nome); p += len_nome;
    vendedor->categoria_negocio = p; memcpy(p, categoria_negocio, len_cat); p += len_cat;
    vendedor->data_adesao = p; memcpy(p, data_adesao, len_data);

    return vendedor;
}

Vendedor vendedor_copiar(Vendedor vendedor) {
    if (vendedor == NULL) return NULL;
    return vendedor_criar(vendedor->id, vendedor->nome, vendedor->categoria_negocio, vendedor->data_adesao);
}

void vendedor_destruir(Vendedor vendedor) {
    free(vendedor);
}

const char *vendedor_get_id(Vendedor vendedor) { return vendedor == NULL ? NULL : vendedor->id; }
const char *vendedor_get_nome(Vendedor vendedor) { return vendedor == NULL ? NULL : vendedor->nome; }
const char *vendedor_get_categoria_negocio(Vendedor vendedor) { return vendedor == NULL ? NULL : vendedor->categoria_negocio; }
const char *vendedor_get_data_adesao(Vendedor vendedor) { return vendedor == NULL ? NULL : vendedor->data_adesao; }
