#ifndef VENDEDOR_H
#define VENDEDOR_H

/** @brief Tipo opaco que representa um vendedor. */
typedef struct vendedor *Vendedor;

Vendedor vendedor_criar(const char *id, const char *nome, const char *categoria_negocio,
                        const char *data_adesao);
Vendedor vendedor_copiar(Vendedor vendedor);
void vendedor_destruir(Vendedor vendedor);

const char *vendedor_get_id(Vendedor vendedor);
const char *vendedor_get_nome(Vendedor vendedor);
const char *vendedor_get_categoria_negocio(Vendedor vendedor);
const char *vendedor_get_data_adesao(Vendedor vendedor);

#endif
