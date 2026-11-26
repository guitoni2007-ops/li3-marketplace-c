#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Tipo opaco que representa uma tabela de dispersão com chaves string.
 */
typedef struct tabela_hash *TabelaHash;

/**
 * @brief Cria uma nova tabela de dispersão.
 * @param capacidade_inicial Capacidade inicial (número de baldes).
 * @param destruir_valor Função de libertação do valor (ou NULL se não aplicável).
 * @return Nova instância de TabelaHash ou NULL em caso de erro.
 */
TabelaHash tabela_hash_criar(size_t capacidade_inicial, void (*destruir_valor)(void *));

/**
 * @brief Destrói a tabela de dispersão e liberta recursos associados.
 * @param th Tabela a destruir.
 */
void tabela_hash_destruir(TabelaHash th);

/**
 * @brief Insere ou substitui uma chave e respetivo valor na tabela.
 * @param th Tabela onde inserir.
 * @param chave Chave da entrada (é criada uma cópia interna).
 * @param valor Valor associado.
 * @return true em caso de sucesso, false se ocorrer erro de alocação.
 */
bool tabela_hash_inserir(TabelaHash th, const char *chave, void *valor);

/**
 * @brief Obtém o valor associado a uma determinada chave.
 * @param th Tabela de pesquisa.
 * @param chave Chave a procurar.
 * @return Apontador para o valor se encontrado, ou NULL.
 */
void *tabela_hash_obter(TabelaHash th, const char *chave);

/**
 * @brief Verifica se a chave existe na tabela.
 * @param th Tabela de pesquisa.
 * @param chave Chave a procurar.
 * @return true se a chave existir, false caso contrário.
 */
bool tabela_hash_contem(TabelaHash th, const char *chave);

/**
 * @brief Devolve o número total de elementos armazenados na tabela.
 * @param th Tabela de dispersão.
 * @return Número de elementos.
 */
size_t tabela_hash_tamanho(TabelaHash th);

/**
 * @brief Itera sobre todas as entradas da tabela de dispersão.
 * @param th Tabela de dispersão.
 * @param callback Função invocada para cada par chave/valor.
 * @param user_data Dados contextuais passados ao callback.
 */
void tabela_hash_iterar(TabelaHash th, void (*callback)(const char *chave, void *valor, void *user_data),
                        void *user_data);

/**
 * @brief Tipo opaco que representa um array dinâmico genérico.
 */
typedef struct array_dinamico *ArrayDinamico;

/**
 * @brief Cria um novo array dinâmico.
 * @param capacidade_inicial Capacidade inicial do array.
 * @param destruir_elemento Função de libertação dos elementos (ou NULL se não aplicável).
 * @return Nova instância de ArrayDinamico ou NULL em caso de erro.
 */
ArrayDinamico array_dinamico_criar(size_t capacidade_inicial, void (*destruir_elemento)(void *));

/**
 * @brief Destrói o array dinâmico e opcionalmente liberta os seus elementos.
 * @param arr Array a destruir.
 */
void array_dinamico_destruir(ArrayDinamico arr);

/**
 * @brief Adiciona um elemento ao fim do array dinâmico, redimensionando se necessário.
 * @param arr Array dinâmico.
 * @param elemento Apontador para o elemento a adicionar.
 * @return true em caso de sucesso, false caso ocorra falha de alocação.
 */
bool array_dinamico_adicionar(ArrayDinamico arr, void *elemento);

/**
 * @brief Obtém o elemento presente num determinado índice.
 * @param arr Array dinâmico.
 * @param indice Índice do elemento.
 * @return Apontador para o elemento ou NULL se o índice estiver fora dos limites.
 */
void *array_dinamico_obter(ArrayDinamico arr, size_t indice);

/**
 * @brief Devolve o número atual de elementos no array.
 * @param arr Array dinâmico.
 * @return Tamanho do array.
 */
size_t array_dinamico_tamanho(ArrayDinamico arr);

/**
 * @brief Devolve o apontador direto para o array interno de apontadores.
 * @param arr Array dinâmico.
 * @return Apontador para o buffer de elementos.
 */
void **array_dinamico_elementos(ArrayDinamico arr);

/**
 * @brief Ordena os elementos do array utilizando qsort.
 * @param arr Array dinâmico.
 * @param comparador Função de comparação compatível com qsort.
 */
void array_dinamico_ordenar(ArrayDinamico arr, int (*comparador)(const void *, const void *));

#endif
