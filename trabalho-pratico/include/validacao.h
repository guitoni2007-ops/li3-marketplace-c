#ifndef VALIDACAO_H
#define VALIDACAO_H

#include <stdbool.h>

typedef bool (*ValidacaoExisteId)(void *contexto, const char *id);

bool validar_id(const char *texto, char prefixo);
bool validar_data(const char *texto);
bool validar_preco(const char *texto, double *preco);
bool validar_quantidade(const char *texto, unsigned int *quantidade);
bool validar_nome(const char *texto);
bool validar_token(const char *texto);

bool validar_cliente_csv(const char *const campos[4]);
bool validar_vendedor_csv(const char *const campos[4]);
bool validar_produto_csv(const char *const campos[6], ValidacaoExisteId vendedor_existe,
                         void *contexto);
bool validar_encomenda_csv(const char *const campos[4], ValidacaoExisteId cliente_existe,
                           void *contexto);
bool validar_linha_encomenda_csv(const char *const campos[4],
                                 ValidacaoExisteId encomenda_existe,
                                 ValidacaoExisteId produto_existe, void *contexto);

#endif
