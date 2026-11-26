#ifndef ESCRITA_RESULTADOS_H
#define ESCRITA_RESULTADOS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/**
 * @brief Abre o ficheiro de saída para um determinado comando (commandN_output.txt).
 * @param diretorio_resultados Diretório onde gravar o ficheiro (ex: "resultados").
 * @param num_comando Número ordinal do comando (começando em 1).
 * @return Apontador FILE* aberto para escrita ou NULL em caso de erro.
 */
FILE *escrita_abrir_ficheiro_comando(const char *diretorio_resultados, int num_comando);

/**
 * @brief Fecha o ficheiro de resultado aberto.
 * @param f Descritor do ficheiro a fechar.
 */
void escrita_fechar_ficheiro(FILE *f);

/**
 * @brief Escreve uma linha vazia no ficheiro (newline único), indicando consulta sem resultados.
 * @param f Descritor do ficheiro.
 */
void escrita_resultado_vazio(FILE *f);

/**
 * @brief Escreve o resultado formatado da Query 1.
 * Formato: nome;categoria;preco_atual;estado;vendedor;unidades_vendidas;receita_gerada
 * @param f Descritor do ficheiro.
 * @param separador Carácter separador (';' ou '=').
 * @param nome Nome do produto.
 * @param categoria Categoria do produto.
 * @param preco_atual Preço corrente do produto.
 * @param estado Estado do produto ("ativo" ou "descontinuado").
 * @param vendedor Nome do vendedor.
 * @param unidades Unidades vendidas em encomendas válidas.
 * @param receita Receita gerada em encomendas válidas.
 */
void escrita_resultado_q1(FILE *f, char separador, const char *nome, const char *categoria,
                          double preco_atual, const char *estado, const char *vendedor,
                          unsigned int unidades, double receita);

/**
 * @brief Escreve uma linha do resultado da Query 2.
 * Formato: nome;categoria;unidades_vendidas;receita_gerada
 * @param f Descritor do ficheiro.
 * @param separador Carácter separador (';' ou '=').
 * @param nome Nome do produto.
 * @param categoria Categoria do produto.
 * @param unidades Unidades vendidas.
 * @param receita Receita gerada.
 */
void escrita_resultado_q2_linha(FILE *f, char separador, const char *nome,
                                const char *categoria, unsigned int unidades, double receita);

/**
 * @brief Escreve o cabeçalho da Query 3.
 * Formato: nome_cliente;data;estado;total_encomenda
 * @param f Descritor do ficheiro.
 * @param separador Carácter separador.
 * @param nome_cliente Nome do cliente da encomenda.
 * @param data Data da encomenda.
 * @param estado Estado da encomenda.
 * @param total_encomenda Total da encomenda (soma dos subtotais).
 */
void escrita_resultado_q3_cabecalho(FILE *f, char separador, const char *nome_cliente,
                                    const char *data, const char *estado, double total_encomenda);

/**
 * @brief Escreve uma linha de produto da Query 3.
 * Formato: id_produto;nome_produto;quantidade;preco_unitario;subtotal
 * @param f Descritor do ficheiro.
 * @param separador Carácter separador.
 * @param id_produto Identificador do produto.
 * @param nome_produto Nome do produto.
 * @param quantidade Quantidade na linha.
 * @param preco_unitario Preço unitário pago.
 * @param subtotal Subtotal da linha (quantidade * preco_unitario).
 */
void escrita_resultado_q3_linha(FILE *f, char separador, const char *id_produto,
                                const char *nome_produto, unsigned int quantidade,
                                double preco_unitario, double subtotal);

/**
 * @brief Imprime no ecrã (stdout) o relatório final de testes com formato oficial.
 */
void escrita_relatorio_testes(size_t total_q1, size_t ok_q1,
                              size_t total_q2, size_t ok_q2,
                              size_t total_q3, size_t ok_q3,
                              const char *discrepancias,
                              long memoria_kb,
                              double tempo_q1_ms, double tempo_q2_ms, double tempo_q3_ms,
                              double tempo_total_s);

#endif
