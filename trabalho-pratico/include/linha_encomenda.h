#ifndef LINHA_ENCOMENDA_H
#define LINHA_ENCOMENDA_H

/** @brief Tipo opaco que representa uma linha de encomenda. */
typedef struct linha_encomenda *LinhaEncomenda;

LinhaEncomenda linha_encomenda_criar(const char *id_encomenda, const char *id_produto,
                                     unsigned int quantidade, double preco_unitario);
LinhaEncomenda linha_encomenda_copiar(LinhaEncomenda linha);
void linha_encomenda_destruir(LinhaEncomenda linha);

const char *linha_encomenda_get_id_encomenda(LinhaEncomenda linha);
const char *linha_encomenda_get_id_produto(LinhaEncomenda linha);
unsigned int linha_encomenda_get_quantidade(LinhaEncomenda linha);
double linha_encomenda_get_preco_unitario(LinhaEncomenda linha);

#endif
