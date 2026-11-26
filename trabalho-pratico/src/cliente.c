#include "cliente.h"

#include <stdlib.h>
#include <string.h>

struct cliente {
    char *id;
    char *nome;
    char *regiao;
    char *data_registo;
};

Cliente cliente_criar(const char *id, const char *nome, const char *regiao, const char *data_registo) {
    if (id == NULL || nome == NULL || regiao == NULL || data_registo == NULL) return NULL;

    size_t len_id = strlen(id) + 1;
    size_t len_nome = strlen(nome) + 1;
    size_t len_regiao = strlen(regiao) + 1;
    size_t len_data = strlen(data_registo) + 1;
    size_t total = sizeof(struct cliente) + len_id + len_nome + len_regiao + len_data;

    Cliente cliente = malloc(total);
    if (cliente == NULL) return NULL;

    char *p = (char *)(cliente + 1);
    cliente->id = p; memcpy(p, id, len_id); p += len_id;
    cliente->nome = p; memcpy(p, nome, len_nome); p += len_nome;
    cliente->regiao = p; memcpy(p, regiao, len_regiao); p += len_regiao;
    cliente->data_registo = p; memcpy(p, data_registo, len_data);

    return cliente;
}

Cliente cliente_copiar(Cliente cliente) {
    if (cliente == NULL) return NULL;
    return cliente_criar(cliente->id, cliente->nome, cliente->regiao, cliente->data_registo);
}

void cliente_destruir(Cliente cliente) {
    free(cliente);
}

const char *cliente_get_id(Cliente cliente) { return cliente == NULL ? NULL : cliente->id; }
const char *cliente_get_nome(Cliente cliente) { return cliente == NULL ? NULL : cliente->nome; }
const char *cliente_get_regiao(Cliente cliente) { return cliente == NULL ? NULL : cliente->regiao; }
const char *cliente_get_data_registo(Cliente cliente) { return cliente == NULL ? NULL : cliente->data_registo; }
