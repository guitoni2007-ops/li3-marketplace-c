#include "queries.h"
#include "escrita_resultados.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void query1_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando) {
    FILE *f = escrita_abrir_ficheiro_comando(diretorio_resultados, num_comando);
    if (f == NULL) return;

    if (comando_get_num_argumentos(cmd) < 1) {
        escrita_resultado_vazio(f);
        escrita_fechar_ficheiro(f);
        return;
    }

    const char *id_produto = comando_get_argumento(cmd, 0);
    Produto prod = catalogo_obter_produto(catalogo, id_produto);
    if (prod == NULL) {
        escrita_resultado_vazio(f);
        escrita_fechar_ficheiro(f);
        return;
    }

    const char *nome = produto_get_nome(prod);
    const char *categoria = produto_get_categoria(prod);
    double preco = produto_get_preco_atual(prod);
    const char *estado = produto_get_estado(prod);
    const char *id_vendedor = produto_get_id_vendedor(prod);

    Vendedor vend = catalogo_obter_vendedor(catalogo, id_vendedor);
    const char *nome_vendedor = vend != NULL ? vendedor_get_nome(vend) : "";

    unsigned int unidades = 0;
    double receita = 0.0;
    catalogo_obter_metricas_produto(catalogo, id_produto, &unidades, &receita);

    char separador = comando_get_separador(cmd);
    escrita_resultado_q1(f, separador, nome, categoria, preco, estado, nome_vendedor, unidades, receita);
    escrita_fechar_ficheiro(f);
}

void query2_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando) {
    FILE *f = escrita_abrir_ficheiro_comando(diretorio_resultados, num_comando);
    if (f == NULL) return;

    if (comando_get_num_argumentos(cmd) < 1) {
        escrita_resultado_vazio(f);
        escrita_fechar_ficheiro(f);
        return;
    }

    int n_req = atoi(comando_get_argumento(cmd, 0));
    if (n_req <= 0) {
        escrita_resultado_vazio(f);
        escrita_fechar_ficheiro(f);
        return;
    }

    const char *filtro_categoria = NULL;
    if (comando_get_num_argumentos(cmd) >= 2) {
        filtro_categoria = comando_get_argumento(cmd, 1);
    }

    char separador = comando_get_separador(cmd);
    size_t total = catalogo_total_produtos_ordenados(catalogo);
    size_t escritos = 0;

    for (size_t i = 0; i < total && escritos < (size_t)n_req; i++) {
        unsigned int unidades = 0;
        double receita = 0.0;
        Produto p = catalogo_obter_produto_ordenado(catalogo, i, &unidades, &receita);
        if (p == NULL) continue;

        if (filtro_categoria != NULL && strcmp(produto_get_categoria(p), filtro_categoria) != 0) {
            continue;
        }

        escrita_resultado_q2_linha(f, separador, produto_get_nome(p), produto_get_categoria(p),
                                   unidades, receita);
        escritos++;
    }

    if (escritos == 0) {
        escrita_resultado_vazio(f);
    }

    escrita_fechar_ficheiro(f);
}

void query3_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando) {
    FILE *f = escrita_abrir_ficheiro_comando(diretorio_resultados, num_comando);
    if (f == NULL) return;

    if (comando_get_num_argumentos(cmd) < 1) {
        escrita_resultado_vazio(f);
        escrita_fechar_ficheiro(f);
        return;
    }

    const char *id_encomenda = comando_get_argumento(cmd, 0);
    Encomenda enc = catalogo_obter_encomenda(catalogo, id_encomenda);
    if (enc == NULL) {
        escrita_resultado_vazio(f);
        escrita_fechar_ficheiro(f);
        return;
    }

    Cliente cliente = catalogo_obter_cliente(catalogo, encomenda_get_id_cliente(enc));
    const char *nome_cliente = cliente != NULL ? cliente_get_nome(cliente) : "";
    const char *data = encomenda_get_data(enc);
    const char *estado = encomenda_get_estado(enc);

    LinhaEncomenda *linhas = NULL;
    double total_encomenda = 0.0;
    size_t num_linhas = catalogo_obter_linhas_encomenda(catalogo, id_encomenda, &linhas, &total_encomenda);

    char separador = comando_get_separador(cmd);
    escrita_resultado_q3_cabecalho(f, separador, nome_cliente, data, estado, total_encomenda);

    for (size_t i = 0; i < num_linhas; i++) {
        LinhaEncomenda l = linhas[i];
        const char *id_prod = linha_encomenda_get_id_produto(l);
        Produto prod = catalogo_obter_produto(catalogo, id_prod);
        const char *nome_prod = prod != NULL ? produto_get_nome(prod) : "";
        unsigned int qtd = linha_encomenda_get_quantidade(l);
        double preco_unitario = linha_encomenda_get_preco_unitario(l);
        double subtotal = (double)qtd * preco_unitario;

        escrita_resultado_q3_linha(f, separador, id_prod, nome_prod, qtd, preco_unitario, subtotal);
    }

    escrita_fechar_ficheiro(f);
}

bool query_executar(Catalogo catalogo, Comando cmd, const char *diretorio_resultados, int num_comando) {
    if (catalogo == NULL || cmd == NULL || diretorio_resultados == NULL || num_comando <= 0) {
        return false;
    }

    switch (comando_get_id_query(cmd)) {
        case 1:
            query1_executar(catalogo, cmd, diretorio_resultados, num_comando);
            break;
        case 2:
            query2_executar(catalogo, cmd, diretorio_resultados, num_comando);
            break;
        case 3:
            query3_executar(catalogo, cmd, diretorio_resultados, num_comando);
            break;
        default: {
            FILE *f = escrita_abrir_ficheiro_comando(diretorio_resultados, num_comando);
            if (f != NULL) {
                escrita_resultado_vazio(f);
                escrita_fechar_ficheiro(f);
            }
            break;
        }
    }

    return true;
}
