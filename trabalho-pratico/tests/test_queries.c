#define _POSIX_C_SOURCE 200809L

#include "carregador_csv.h"
#include "catalogo.h"
#include "escrita_resultados.h"
#include "estruturas.h"
#include "parser_comandos.h"
#include "queries.h"
#include "utilidades.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(char * const *)a, *(char * const *)b);
}

static void testar_redimensionamento_tabela_hash(void) {
    enum { NUM_CHAVES = 128 };
    TabelaHash th = tabela_hash_criar(4, free);
    assert(th != NULL);

    char chaves[NUM_CHAVES][16];
    for (size_t i = 0; i < NUM_CHAVES; i++) {
        int n = snprintf(chaves[i], sizeof(chaves[i]), "chave-%03zu", i);
        assert(n > 0 && (size_t)n < sizeof(chaves[i]));

        char valor[24];
        n = snprintf(valor, sizeof(valor), "valor-%03zu", i);
        assert(n > 0 && (size_t)n < sizeof(valor));
        char *copia = util_strdup(valor);
        assert(copia != NULL);
        assert(tabela_hash_inserir(th, chaves[i], copia));
    }

    const char *chave_longa = "identificador-com-mais-de-dezoito-caracteres";
    char *valor_longo = util_strdup("valor-longo");
    assert(valor_longo != NULL);
    assert(tabela_hash_inserir(th, chave_longa, valor_longo));
    assert(tabela_hash_tamanho(th) == NUM_CHAVES + 1);
    assert(strcmp(tabela_hash_obter(th, chave_longa), "valor-longo") == 0);

    for (size_t i = 0; i < NUM_CHAVES; i++) {
        char esperado[24];
        int n = snprintf(esperado, sizeof(esperado), "valor-%03zu", i);
        assert(n > 0 && (size_t)n < sizeof(esperado));
        assert(strcmp(tabela_hash_obter(th, chaves[i]), esperado) == 0);
    }

    char *valor_substituto = util_strdup("substituido");
    assert(valor_substituto != NULL);
    assert(tabela_hash_inserir(th, chaves[NUM_CHAVES / 2], valor_substituto));
    assert(tabela_hash_tamanho(th) == NUM_CHAVES + 1);
    assert(strcmp(tabela_hash_obter(th, chaves[NUM_CHAVES / 2]), "substituido") == 0);

    tabela_hash_destruir(th);
}

static void testar_estruturas(void) {
    /* Testar TabelaHash */
    TabelaHash th = tabela_hash_criar(4, free);
    assert(th != NULL);

    assert(tabela_hash_inserir(th, "chave1", util_strdup("valor1")));
    assert(tabela_hash_inserir(th, "chave2", util_strdup("valor2")));
    assert(tabela_hash_inserir(th, "chave3", util_strdup("valor3")));
    assert(tabela_hash_tamanho(th) == 3);

    assert(tabela_hash_contem(th, "chave2"));
    assert(!tabela_hash_contem(th, "chaveX"));

    char *v = (char *)tabela_hash_obter(th, "chave1");
    assert(v != NULL && strcmp(v, "valor1") == 0);

    /* Atualização de valor existente */
    assert(tabela_hash_inserir(th, "chave1", util_strdup("novo_valor1")));
    v = (char *)tabela_hash_obter(th, "chave1");
    assert(v != NULL && strcmp(v, "novo_valor1") == 0);
    assert(tabela_hash_tamanho(th) == 3);

    tabela_hash_destruir(th);

    /* Testar ArrayDinamico */
    ArrayDinamico arr = array_dinamico_criar(2, free);
    assert(arr != NULL);

    assert(array_dinamico_adicionar(arr, util_strdup("C")));
    assert(array_dinamico_adicionar(arr, util_strdup("A")));
    assert(array_dinamico_adicionar(arr, util_strdup("B")));
    assert(array_dinamico_tamanho(arr) == 3);

    /* Testar ordenação qsort de strings */
    array_dinamico_ordenar(arr, cmp_str);

    assert(strcmp((char *)array_dinamico_obter(arr, 0), "A") == 0);
    assert(strcmp((char *)array_dinamico_obter(arr, 1), "B") == 0);
    assert(strcmp((char *)array_dinamico_obter(arr, 2), "C") == 0);

    array_dinamico_destruir(arr);
}

static void testar_parser(void) {
    Comando c1 = comando_criar("1 P000007\n");
    assert(c1 != NULL);
    assert(comando_get_id_query(c1) == 1);
    assert(!comando_tem_variante_s(c1));
    assert(comando_get_separador(c1) == ';');
    assert(comando_get_num_argumentos(c1) == 1);
    assert(strcmp(comando_get_argumento(c1, 0), "P000007") == 0);
    comando_destruir(c1);

    Comando c2 = comando_criar("  2S   10   Eletronica  \r\n");
    assert(c2 != NULL);
    assert(comando_get_id_query(c2) == 2);
    assert(comando_tem_variante_s(c2));
    assert(comando_get_separador(c2) == '=');
    assert(comando_get_num_argumentos(c2) == 2);
    assert(strcmp(comando_get_argumento(c2, 0), "10") == 0);
    assert(strcmp(comando_get_argumento(c2, 1), "Eletronica") == 0);
    comando_destruir(c2);

    Comando c_invalido = comando_criar("   \n\r");
    assert(c_invalido == NULL);
}

static void escrever_ficheiro(const char *pasta, const char *nome, const char *conteudo) {
    char caminho[1024];
    snprintf(caminho, sizeof(caminho), "%s/%s", pasta, nome);
    FILE *f = fopen(caminho, "w");
    assert(f != NULL);
    fputs(conteudo, f);
    fclose(f);
}

static void ler_conteudo_ficheiro(const char *caminho, char *buffer, size_t cap) {
    FILE *f = fopen(caminho, "r");
    assert(f != NULL);
    size_t lidos = fread(buffer, 1, cap - 1, f);
    buffer[lidos] = '\0';
    fclose(f);
}

static void testar_queries_integracao(void) {
    char base_dir[] = "/tmp/li3_teste_queries_XXXXXX";
    assert(mkdtemp(base_dir) != NULL);

    char dataset_dir[256], resultados_dir[256];
    snprintf(dataset_dir, sizeof(dataset_dir), "%s/dataset", base_dir);
    snprintf(resultados_dir, sizeof(resultados_dir), "%s/resultados", base_dir);
    assert(mkdir(dataset_dir, 0777) == 0);
    assert(mkdir(resultados_dir, 0777) == 0);

    /* Criar CSVs de teste */
    escrever_ficheiro(dataset_dir, "clientes.csv",
                      "id;nome;regiao;data_registo\n"
                      "C001;Ana Silva;Norte;2024-01-10\n"
                      "C002;Bruno Dias;Centro;2024-02-15\n");

    escrever_ficheiro(dataset_dir, "vendedores.csv",
                      "id;nome;categoria_negocio;data_adesao\n"
                      "V001;MegaTech;Eletronica;2023-05-01\n");

    escrever_ficheiro(dataset_dir, "produtos.csv",
                      "id;nome;categoria;preco_atual;id_vendedor;estado\n"
                      "P001;Teclado Mecanico;Informatica;50.00;V001;ativo\n"
                      "P002;Rato Optico;Informatica;20.00;V001;ativo\n"
                      "P003;Mesa Gamer;Mobiliario;150.00;V001;descontinuado\n"
                      "P004;Cadeira Gamer;Mobiliario;200.00;V001;ativo\n");

    escrever_ficheiro(dataset_dir, "encomendas.csv",
                      "id;id_cliente;data;estado\n"
                      "O001;C001;2024-06-01;entregue\n"
                      "O002;C002;2024-06-02;paga\n"
                      "O003;C001;2024-06-03;cancelada\n"
                      "O004;C002;2024-06-04;paga\n");

    escrever_ficheiro(dataset_dir, "linhas_encomenda.csv",
                      "id_encomenda;id_produto;quantidade;preco_unitario\n"
                      "O001;P001;2;45.00\n"
                      "O001;P002;1;20.00\n"
                      "O002;P001;3;50.00\n"
                      "O003;P001;10;40.00\n");

    Catalogo catalogo = catalogo_criar();
    assert(catalogo != NULL);

    CarregadorDestino destino = catalogo_obter_destino(catalogo);
    CarregadorEstatisticas stats = carregador_estatisticas_criar();
    assert(destino != NULL && stats != NULL);
    char erro[256] = {0};

    bool ok = carregador_csv_carregar(dataset_dir, resultados_dir, destino, stats, erro, sizeof(erro));
    assert(ok);
    assert(carregador_estatisticas_get_clientes_validos(stats) == 2);
    assert(carregador_estatisticas_get_vendedores_validos(stats) == 1);
    assert(carregador_estatisticas_get_produtos_validos(stats) == 4);
    assert(carregador_estatisticas_get_encomendas_validas(stats) == 4);
    assert(carregador_estatisticas_get_linhas_validas(stats) == 4);
    carregador_destino_destruir(destino);
    carregador_estatisticas_destruir(stats);

    catalogo_preparar_consultas(catalogo);

    Comando q1_sem_argumentos = comando_criar("1");
    Comando q2_sem_argumentos = comando_criar("2");
    Comando q2_limite_zero = comando_criar("2 0");
    Comando q3_sem_argumentos = comando_criar("3");
    assert(q1_sem_argumentos != NULL && q2_sem_argumentos != NULL &&
           q2_limite_zero != NULL && q3_sem_argumentos != NULL);

    assert(!query_executar(NULL, q1_sem_argumentos, resultados_dir, 12));
    assert(!query_executar(catalogo, NULL, resultados_dir, 12));
    assert(!query_executar(catalogo, q1_sem_argumentos, NULL, 12));
    assert(!query_executar(catalogo, q1_sem_argumentos, resultados_dir, 0));

    assert(query_executar(catalogo, q1_sem_argumentos, resultados_dir, 12));
    assert(query_executar(catalogo, q2_sem_argumentos, resultados_dir, 13));
    assert(query_executar(catalogo, q2_limite_zero, resultados_dir, 14));
    assert(query_executar(catalogo, q3_sem_argumentos, resultados_dir, 15));
    comando_destruir(q1_sem_argumentos);
    comando_destruir(q2_sem_argumentos);
    comando_destruir(q2_limite_zero);
    comando_destruir(q3_sem_argumentos);

    char buf[1024];
    char fpath[1024];
    for (int numero = 12; numero <= 15; numero++) {
        snprintf(fpath, sizeof(fpath), "%s/command%d_output.txt", resultados_dir, numero);
        ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
        assert(strcmp(buf, "\n") == 0);
    }

    /* Teste Q1: P001 (Teclado Mecanico).
     * Encomendas não canceladas que têm P001:
     * O001: qtd 2, preco 45.00 -> 90.00
     * O002: qtd 3, preco 50.00 -> 150.00
     * O003 é cancelada, NÃO conta!
     * Unidades = 5, Receita = 240.00
     */
    Comando q1 = comando_criar("1 P001");
    query_executar(catalogo, q1, resultados_dir, 1);
    comando_destruir(q1);

    snprintf(fpath, sizeof(fpath), "%s/command1_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Teclado Mecanico;Informatica;50.00;ativo;MegaTech;5;240.00\n") == 0);

    /* Teste Q1 com variante S: separador '=' */
    Comando q1s = comando_criar("1S P001");
    query_executar(catalogo, q1s, resultados_dir, 2);
    comando_destruir(q1s);

    snprintf(fpath, sizeof(fpath), "%s/command2_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Teclado Mecanico=Informatica=50.00=ativo=MegaTech=5=240.00\n") == 0);

    /* Teste Q1 com produto inexistente */
    Comando q1_inex = comando_criar("1 P999");
    query_executar(catalogo, q1_inex, resultados_dir, 3);
    comando_destruir(q1_inex);

    snprintf(fpath, sizeof(fpath), "%s/command3_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "\n") == 0);

    /* Teste Q2: Top 2 produtos mais vendidos no total.
     * P001: 5 unidades, 240.00
     * P002: 1 unidade, 20.00
     * P003: 0 unidades, 0.00
     */
    Comando q2 = comando_criar("2 2");
    query_executar(catalogo, q2, resultados_dir, 4);
    comando_destruir(q2);

    snprintf(fpath, sizeof(fpath), "%s/command4_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Teclado Mecanico;Informatica;5;240.00\n"
                       "Rato Optico;Informatica;1;20.00\n") == 0);

    /* Teste Q2 com filtro de categoria */
    Comando q2_cat = comando_criar("2 5 Mobiliario");
    query_executar(catalogo, q2_cat, resultados_dir, 5);
    comando_destruir(q2_cat);

    snprintf(fpath, sizeof(fpath), "%s/command5_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Mesa Gamer;Mobiliario;0;0.00\n"
                       "Cadeira Gamer;Mobiliario;0;0.00\n") == 0);

    /* Produtos sem vendas empatam; o desempate deve usar o identificador. */
    Comando q2_empate = comando_criar("2 10");
    assert(q2_empate != NULL);
    assert(query_executar(catalogo, q2_empate, resultados_dir, 8));
    comando_destruir(q2_empate);

    snprintf(fpath, sizeof(fpath), "%s/command8_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Teclado Mecanico;Informatica;5;240.00\n"
                       "Rato Optico;Informatica;1;20.00\n"
                       "Mesa Gamer;Mobiliario;0;0.00\n"
                       "Cadeira Gamer;Mobiliario;0;0.00\n") == 0);

    Comando q2_sem_resultados = comando_criar("2 5 Brinquedos");
    assert(q2_sem_resultados != NULL);
    assert(query_executar(catalogo, q2_sem_resultados, resultados_dir, 9));
    comando_destruir(q2_sem_resultados);

    snprintf(fpath, sizeof(fpath), "%s/command9_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "\n") == 0);

    Comando query_desconhecida = comando_criar("9");
    assert(query_desconhecida != NULL);
    assert(query_executar(catalogo, query_desconhecida, resultados_dir, 10));
    comando_destruir(query_desconhecida);

    snprintf(fpath, sizeof(fpath), "%s/command10_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "\n") == 0);

    /* Teste Q3: Detalhe de encomenda O001.
     * Cliente C001 (Ana Silva), data 2024-06-01, estado entregue, total = 90.00 + 20.00 = 110.00.
     * Linhas ordenadas por id_produto ascendente (P001, P002):
     */
    Comando q3 = comando_criar("3 O001");
    query_executar(catalogo, q3, resultados_dir, 6);
    comando_destruir(q3);

    snprintf(fpath, sizeof(fpath), "%s/command6_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Ana Silva;2024-06-01;entregue;110.00\n"
                       "P001;Teclado Mecanico;2;45.00;90.00\n"
                       "P002;Rato Optico;1;20.00;20.00\n") == 0);

    /* Teste Q3: Encomenda cancelada O003 é exibida tal como está */
    Comando q3_canc = comando_criar("3 O003");
    query_executar(catalogo, q3_canc, resultados_dir, 7);
    comando_destruir(q3_canc);

    snprintf(fpath, sizeof(fpath), "%s/command7_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Ana Silva;2024-06-03;cancelada;400.00\n"
                       "P001;Teclado Mecanico;10;40.00;400.00\n") == 0);

    /* Encomenda sem linhas deve produzir o cabeçalho com total zero. */
    Comando q3_sem_linhas = comando_criar("3 O004");
    assert(q3_sem_linhas != NULL);
    assert(query_executar(catalogo, q3_sem_linhas, resultados_dir, 11));
    comando_destruir(q3_sem_linhas);

    snprintf(fpath, sizeof(fpath), "%s/command11_output.txt", resultados_dir);
    ler_conteudo_ficheiro(fpath, buf, sizeof(buf));
    assert(strcmp(buf, "Bruno Dias;2024-06-04;paga;0.00\n") == 0);

    /* Limpeza */
    catalogo_destruir(catalogo);

    /* Remove ficheiros de teste */
    const char *csvs[] = {"clientes.csv", "vendedores.csv", "produtos.csv", "encomendas.csv", "linhas_encomenda.csv"};
    for (size_t i = 0; i < 5; i++) {
        snprintf(fpath, sizeof(fpath), "%s/%s", dataset_dir, csvs[i]);
        unlink(fpath);
    }
    const char *errs[] = {"clientes_errors.csv", "vendedores_errors.csv", "produtos_errors.csv",
                          "encomendas_errors.csv", "linhas_encomenda_errors.csv"};
    for (size_t i = 0; i < 5; i++) {
        snprintf(fpath, sizeof(fpath), "%s/%s", resultados_dir, errs[i]);
        unlink(fpath);
    }
    for (int i = 1; i <= 15; i++) {
        snprintf(fpath, sizeof(fpath), "%s/command%d_output.txt", resultados_dir, i);
        unlink(fpath);
    }
    rmdir(dataset_dir);
    rmdir(resultados_dir);
    rmdir(base_dir);
}

int main(void) {
    testar_redimensionamento_tabela_hash();
    testar_estruturas();
    testar_parser();
    testar_queries_integracao();
    return 0;
}
