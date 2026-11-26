#ifndef QUERIES_H
#define QUERIES_H

#include "catalogo.h"
#include "parser_comandos.h"

#include <stdbool.h>

/**
 * @brief Executa um comando de query e grava o resultado no ficheiro correspondente.
 * Se a query for desconhecida ou não implementada, termina de forma segura escrevendo resultado vazio.
 * @param catalogo Catálogo carregado.
 * @param cmd Comando a executar.
 * @param diretorio_resultados Diretório onde gravar o ficheiro de saída.
 * @param num_comando Número ordinal do comando no ficheiro de comandos.
 * @return true em caso de sucesso, false se ocorrer erro de ficheiro.
 */
bool query_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando);

/**
 * @brief Executa especificamente a Query 1: Resumo de um produto.
 */
void query1_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando);

/**
 * @brief Executa especificamente a Query 2: Top N produtos mais vendidos.
 */
void query2_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando);

/**
 * @brief Executa especificamente a Query 3: Detalhe de uma encomenda.
 */
void query3_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando);

#endif
