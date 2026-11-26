#ifndef ENCOMENDA_H
#define ENCOMENDA_H

/** @brief Tipo opaco que representa uma encomenda. */
typedef struct encomenda *Encomenda;

Encomenda encomenda_criar(const char *id, const char *id_cliente, const char *data, const char *estado);
Encomenda encomenda_copiar(Encomenda encomenda);
void encomenda_destruir(Encomenda encomenda);

const char *encomenda_get_id(Encomenda encomenda);
const char *encomenda_get_id_cliente(Encomenda encomenda);
const char *encomenda_get_data(Encomenda encomenda);
const char *encomenda_get_estado(Encomenda encomenda);

#endif
