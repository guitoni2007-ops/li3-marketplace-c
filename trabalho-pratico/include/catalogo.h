#ifndef CATALOGO_H
#define CATALOGO_H

#include "carregador_csv.h"
#include "cliente.h"
#include "encomenda.h"
#include "estruturas.h"
#include "linha_encomenda.h"
#include "produto.h"
#include "vendedor.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Tipo opaco que representa o catálogo principal do marketplace.
 */
typedef struct catalogo *Catalogo;

/**
 * @brief Cria uma nova instância do catálogo.
 * @return Nova instância ou NULL em caso de erro.
 */
Catalogo catalogo_criar(void);

/**
 * @brief Destrói o catálogo e todas as entidades e estruturas internas.
 * @param cat Catálogo a destruir.
 */
void catalogo_destruir(Catalogo cat);

/**
 * @brief Obtém o descritor de destino configurado para o carregador CSV.
 * @param cat Catálogo de destino.
 * @return Estrutura CarregadorDestino pronta a passar ao carregador.
 */
CarregadorDestino catalogo_obter_destino(Catalogo cat);

/**
 * @brief Finaliza o carregamento, preparando índices e ordenações para queries.
 * @param cat Catálogo carregado.
 */
void catalogo_preparar_consultas(Catalogo cat);

/**
 * @brief Obtém um cliente pelo seu identificador único.
 * @param cat Catálogo.
 * @param id Identificador do cliente.
 * @return Apontador para o cliente (mantido pelo catálogo) ou NULL.
 */
Cliente catalogo_obter_cliente(Catalogo cat, const char *id);

/**
 * @brief Obtém um vendedor pelo seu identificador único.
 * @param cat Catálogo.
 * @param id Identificador do vendedor.
 * @return Apontador para o vendedor (mantido pelo catálogo) ou NULL.
 */
Vendedor catalogo_obter_vendedor(Catalogo cat, const char *id);

/**
 * @brief Obtém um produto pelo seu identificador único.
 * @param cat Catálogo.
 * @param id Identificador do produto.
 * @return Apontador para o produto (mantido pelo catálogo) ou NULL.
 */
Produto catalogo_obter_produto(Catalogo cat, const char *id);

/**
 * @brief Obtém uma encomenda pelo seu identificador único.
 * @param cat Catálogo.
 * @param id Identificador da encomenda.
 * @return Apontador para a encomenda (mantido pelo catálogo) ou NULL.
 */
Encomenda catalogo_obter_encomenda(Catalogo cat, const char *id);

/**
 * @brief Obtém as métricas agregadas de vendas de um produto.
 * @param cat Catálogo.
 * @param id_produto Identificador do produto.
 * @param unidades Apontador onde escrever as unidades vendidas.
 * @param receita Apontador onde escrever a receita gerada.
 * @return true se o produto existir, false caso contrário.
 */
bool catalogo_obter_metricas_produto(Catalogo cat, const char *id_produto,
                                     unsigned int *unidades, double *receita);

/**
 * @brief Obtém as linhas de uma encomenda ordenadas por id_produto ascendente.
 * @param cat Catálogo.
 * @param id_encomenda Identificador da encomenda.
 * @param linhas Apontador para o array de linhas (mantido pelo catálogo).
 * @param total Apontador onde escrever o valor total da encomenda.
 * @return Número de linhas da encomenda (0 se encomenda não tiver linhas ou não existir).
 */
size_t catalogo_obter_linhas_encomenda(Catalogo cat, const char *id_encomenda,
                                      LinhaEncomenda **linhas, double *total);

/**
 * @brief Obtém a lista de produtos ordenados por vendas decrescentes e id ascendente.
 * @param cat Catálogo.
 * @return Array dinâmico de produtos ordenados.
 */
ArrayDinamico catalogo_obter_produtos_ordenados(Catalogo cat);

/**
 * @brief Obtém o produto ordenado no índice especificado juntamente com as suas métricas.
 * @param cat Catálogo.
 * @param indice Índice na lista ordenada.
 * @param unidades Apontador onde escrever as unidades vendidas (ou NULL).
 * @param receita Apontador onde escrever a receita gerada (ou NULL).
 * @return Apontador para o Produto ou NULL se o índice estiver fora dos limites.
 */
Produto catalogo_obter_produto_ordenado(Catalogo cat, size_t indice,
                                       unsigned int *unidades, double *receita);

/**
 * @brief Devolve o número total de produtos presentes na lista ordenada.
 * @param cat Catálogo.
 * @return Total de produtos ordenados.
 */
size_t catalogo_total_produtos_ordenados(Catalogo cat);

/**
 * @brief Devolve o número total de clientes válidos carregados.
 */
size_t catalogo_total_clientes(Catalogo cat);

/**
 * @brief Devolve o número total de vendedores válidos carregados.
 */
size_t catalogo_total_vendedores(Catalogo cat);

/**
 * @brief Devolve o número total de produtos válidos carregados.
 */
size_t catalogo_total_produtos(Catalogo cat);

/**
 * @brief Devolve o número total de encomendas válidas carregadas.
 */
size_t catalogo_total_encomendas(Catalogo cat);

#endif
