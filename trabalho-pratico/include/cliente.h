#ifndef CLIENTE_H
#define CLIENTE_H

/** @brief Tipo opaco que representa um cliente. */
typedef struct cliente *Cliente;

Cliente cliente_criar(const char *id, const char *nome, const char *regiao, const char *data_registo);
Cliente cliente_copiar(Cliente cliente);
void cliente_destruir(Cliente cliente);

const char *cliente_get_id(Cliente cliente);
const char *cliente_get_nome(Cliente cliente);
const char *cliente_get_regiao(Cliente cliente);
const char *cliente_get_data_registo(Cliente cliente);

#endif
