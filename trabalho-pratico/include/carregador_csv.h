#ifndef CARREGADOR_CSV_H
#define CARREGADOR_CSV_H

#include "cliente.h"
#include "encomenda.h"
#include "linha_encomenda.h"
#include "produto.h"
#include "vendedor.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief Tipo opaco que representa o destino de carregamento (callbacks). */
typedef struct carregador_destino *CarregadorDestino;

/** @brief Tipo opaco que representa as estatísticas do carregamento CSV. */
typedef struct carregador_estatisticas *CarregadorEstatisticas;

/** @brief Callback de pesquisa (devolve true apenas para uma entidade válida já carregada). */
typedef bool (*CarregadorExisteFn)(void *contexto, const char *id);

/** @brief Callbacks de inserção (uma inserção bem-sucedida transfere a posse da entidade para o destino). */
typedef bool (*CarregadorAdicionarClienteFn)(void *contexto, Cliente cliente);
typedef bool (*CarregadorAdicionarVendedorFn)(void *contexto, Vendedor vendedor);
typedef bool (*CarregadorAdicionarProdutoFn)(void *contexto, Produto produto);
typedef bool (*CarregadorAdicionarEncomendaFn)(void *contexto, Encomenda encomenda);
typedef bool (*CarregadorAdicionarLinhaFn)(void *contexto, LinhaEncomenda linha);

/**
 * @brief Cria um descritor de destino opaco para o carregador CSV.
 */
CarregadorDestino carregador_destino_criar(
    void *contexto,
    CarregadorExisteFn cliente_existe,
    CarregadorExisteFn vendedor_existe,
    CarregadorExisteFn produto_existe,
    CarregadorExisteFn encomenda_existe,
    CarregadorAdicionarClienteFn adicionar_cliente,
    CarregadorAdicionarVendedorFn adicionar_vendedor,
    CarregadorAdicionarProdutoFn adicionar_produto,
    CarregadorAdicionarEncomendaFn adicionar_encomenda,
    CarregadorAdicionarLinhaFn adicionar_linha_encomenda);

/**
 * @brief Destrói um descritor de destino.
 */
void carregador_destino_destruir(CarregadorDestino destino);

/**
 * @brief Cria uma estrutura opaca de estatísticas inicializada a zero.
 */
CarregadorEstatisticas carregador_estatisticas_criar(void);

/**
 * @brief Destrói uma estrutura de estatísticas.
 */
void carregador_estatisticas_destruir(CarregadorEstatisticas estatisticas);

/** @brief Obtém o número de clientes válidos carregados. */
size_t carregador_estatisticas_get_clientes_validos(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de clientes inválidos encontrados. */
size_t carregador_estatisticas_get_clientes_invalidos(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de vendedores válidos carregados. */
size_t carregador_estatisticas_get_vendedores_validos(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de vendedores inválidos encontrados. */
size_t carregador_estatisticas_get_vendedores_invalidos(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de produtos válidos carregados. */
size_t carregador_estatisticas_get_produtos_validos(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de produtos inválidos encontrados. */
size_t carregador_estatisticas_get_produtos_invalidos(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de encomendas válidas carregadas. */
size_t carregador_estatisticas_get_encomendas_validas(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de encomendas inválidas encontradas. */
size_t carregador_estatisticas_get_encomendas_invalidas(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de linhas de encomenda válidas carregadas. */
size_t carregador_estatisticas_get_linhas_validas(CarregadorEstatisticas estatisticas);
/** @brief Obtém o número de linhas de encomenda inválidas encontradas. */
size_t carregador_estatisticas_get_linhas_invalidas(CarregadorEstatisticas estatisticas);

/*
 * O destino passa a possuir uma entidade quando o callback adicionar_* devolve true.
 * Se devolver false, a entidade continua a pertencer ao carregador e será destruída.
 * diretorio_resultados pode ser NULL para validar/carregar sem criar ficheiros de erros.
 */
bool carregador_csv_carregar(const char *diretorio_dataset, const char *diretorio_resultados,
                             CarregadorDestino destino,
                             CarregadorEstatisticas estatisticas, char *erro,
                             size_t capacidade_erro);

#endif
