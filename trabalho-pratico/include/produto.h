#ifndef PRODUTO_H
#define PRODUTO_H

/** @brief Tipo opaco que representa um produto. */
typedef struct produto *Produto;

Produto produto_criar(const char *id, const char *nome, const char *categoria, double preco_atual,
                      const char *id_vendedor, const char *estado);
Produto produto_copiar(Produto produto);
void produto_destruir(Produto produto);

const char *produto_get_id(Produto produto);
const char *produto_get_nome(Produto produto);
const char *produto_get_categoria(Produto produto);
double produto_get_preco_atual(Produto produto);
const char *produto_get_id_vendedor(Produto produto);
const char *produto_get_estado(Produto produto);

#endif
