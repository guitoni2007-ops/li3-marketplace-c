#include "encomenda.h"

#include <stdlib.h>
#include <string.h>

struct encomenda {
    char *id;
    char *id_cliente;
    char *data;
    char *estado;
};

Encomenda encomenda_criar(const char *id, const char *id_cliente, const char *data, const char *estado) {
    if (id == NULL || id_cliente == NULL || data == NULL || estado == NULL) return NULL;

    size_t len_id = strlen(id) + 1;
    size_t len_cli = strlen(id_cliente) + 1;
    size_t len_data = strlen(data) + 1;
    size_t len_est = strlen(estado) + 1;
    size_t total = sizeof(struct encomenda) + len_id + len_cli + len_data + len_est;

    Encomenda encomenda = malloc(total);
    if (encomenda == NULL) return NULL;

    char *p = (char *)(encomenda + 1);
    encomenda->id = p; memcpy(p, id, len_id); p += len_id;
    encomenda->id_cliente = p; memcpy(p, id_cliente, len_cli); p += len_cli;
    encomenda->data = p; memcpy(p, data, len_data); p += len_data;
    encomenda->estado = p; memcpy(p, estado, len_est);

    return encomenda;
}

Encomenda encomenda_copiar(Encomenda encomenda) {
    if (encomenda == NULL) return NULL;
    return encomenda_criar(encomenda->id, encomenda->id_cliente, encomenda->data, encomenda->estado);
}

void encomenda_destruir(Encomenda encomenda) {
    free(encomenda);
}

const char *encomenda_get_id(Encomenda encomenda) { return encomenda == NULL ? NULL : encomenda->id; }
const char *encomenda_get_id_cliente(Encomenda encomenda) { return encomenda == NULL ? NULL : encomenda->id_cliente; }
const char *encomenda_get_data(Encomenda encomenda) { return encomenda == NULL ? NULL : encomenda->data; }
const char *encomenda_get_estado(Encomenda encomenda) { return encomenda == NULL ? NULL : encomenda->estado; }
