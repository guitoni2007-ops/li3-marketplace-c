#ifndef PARSER_COMANDOS_H
#define PARSER_COMANDOS_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Tipo opaco que representa um comando parsed.
 */
typedef struct comando *Comando;

/**
 * @brief Cria um comando a partir de uma linha de texto.
 * @param linha Linha lida do ficheiro de comandos.
 * @return Instância de Comando ou NULL se a linha for inválida ou vazia.
 */
Comando comando_criar(const char *linha);

/**
 * @brief Destrói o comando e liberta a memória alocada.
 * @param cmd Comando a destruir.
 */
void comando_destruir(Comando cmd);

/**
 * @brief Obtém o número da query associada (1, 2, 3, etc.).
 * @param cmd Comando.
 * @return Número da query.
 */
int comando_get_id_query(Comando cmd);

/**
 * @brief Verifica se o comando possui a flag de variante 'S'.
 * @param cmd Comando.
 * @return true se o comando usar separador '=', false se usar ';'.
 */
bool comando_tem_variante_s(Comando cmd);

/**
 * @brief Devolve o carácter separador a utilizar na escrita do resultado.
 * @param cmd Comando.
 * @return '=' se tiver variante S, ';' caso contrário.
 */
char comando_get_separador(Comando cmd);

/**
 * @brief Devolve o número total de argumentos do comando.
 * @param cmd Comando.
 * @return Número de argumentos.
 */
size_t comando_get_num_argumentos(Comando cmd);

/**
 * @brief Obtém um argumento específico por índice (começando em 0).
 * @param cmd Comando.
 * @param indice Índice do argumento pretendido.
 * @return String com o argumento ou NULL se fora dos limites.
 */
const char *comando_get_argumento(Comando cmd, size_t indice);

#endif
