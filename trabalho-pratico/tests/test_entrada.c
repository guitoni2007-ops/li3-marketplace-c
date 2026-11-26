#define _POSIX_C_SOURCE 200809L

#include "carregador_csv.h"
#include "utilidades.h"
#include "validacao.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { MAX_IDS = 16, NUM_TIPOS = 5 };
enum { IDS_CLIENTES, IDS_VENDEDORES, IDS_PRODUTOS, IDS_ENCOMENDAS, IDS_LINHAS };

typedef struct {
    char *ids[NUM_TIPOS][MAX_IDS];
    size_t quantidades[NUM_TIPOS];
} CatalogoTeste;

static bool existe_id(CatalogoTeste *catalogo, size_t tipo, const char *id) {
    for (size_t i = 0; i < catalogo->quantidades[tipo]; i++) {
        if (strcmp(catalogo->ids[tipo][i], id) == 0) return true;
    }
    return false;
}

static bool guardar_id(CatalogoTeste *catalogo, size_t tipo, const char *id) {
    if (catalogo->quantidades[tipo] == MAX_IDS) return false;
    char *copia = util_strdup(id);
    if (copia == NULL) return false;
    catalogo->ids[tipo][catalogo->quantidades[tipo]++] = copia;
    return true;
}

static bool cliente_existe(void *contexto, const char *id) {
    return existe_id(contexto, IDS_CLIENTES, id);
}

static bool vendedor_existe(void *contexto, const char *id) {
    return existe_id(contexto, IDS_VENDEDORES, id);
}

static bool produto_existe(void *contexto, const char *id) {
    return existe_id(contexto, IDS_PRODUTOS, id);
}

static bool encomenda_existe(void *contexto, const char *id) {
    return existe_id(contexto, IDS_ENCOMENDAS, id);
}

static bool adicionar_cliente(void *contexto, Cliente cliente) {
    if (!guardar_id(contexto, IDS_CLIENTES, cliente_get_id(cliente))) return false;
    cliente_destruir(cliente);
    return true;
}

static bool adicionar_vendedor(void *contexto, Vendedor vendedor) {
    if (!guardar_id(contexto, IDS_VENDEDORES, vendedor_get_id(vendedor))) return false;
    vendedor_destruir(vendedor);
    return true;
}

static bool adicionar_produto(void *contexto, Produto produto) {
    if (!guardar_id(contexto, IDS_PRODUTOS, produto_get_id(produto))) return false;
    produto_destruir(produto);
    return true;
}

static bool adicionar_encomenda(void *contexto, Encomenda encomenda) {
    if (!guardar_id(contexto, IDS_ENCOMENDAS, encomenda_get_id(encomenda))) return false;
    encomenda_destruir(encomenda);
    return true;
}

static bool adicionar_linha(void *contexto, LinhaEncomenda linha) {
    (void)contexto;
    linha_encomenda_destruir(linha);
    return true;
}

static void destruir_catalogo_teste(CatalogoTeste *catalogo) {
    for (size_t tipo = 0; tipo < NUM_TIPOS; tipo++) {
        for (size_t i = 0; i < catalogo->quantidades[tipo]; i++) {
            free(catalogo->ids[tipo][i]);
        }
    }
}

static void testa_validadores(void) {
    double preco;
    unsigned int quantidade;

    assert(validar_id("P0007", 'P'));
    assert(!validar_id("p0007", 'P'));
    assert(!validar_id("P", 'P'));
    assert(!validar_id("P00A7", 'P'));

    assert(validar_data("2026-02-31"));
    assert(!validar_data("2026-13-01"));
    assert(!validar_data("2026-05-32"));
    assert(!validar_data("2026/05/01"));
    assert(!validar_data("2026-5-01"));

    assert(validar_preco("3", &preco) && preco == 3.0);
    assert(validar_preco("003.5", &preco) && preco == 3.5);
    assert(validar_preco("0.00", &preco) && preco == 0.0);
    assert(!validar_preco("-3.50", NULL));
    assert(!validar_preco("3,50", NULL));
    assert(!validar_preco("3.500", NULL));
    assert(!validar_preco("3.", NULL));
    assert(!validar_preco(".50", NULL));
    assert(!validar_preco("1.2.3", NULL));

    assert(validar_quantidade("1", &quantidade) && quantidade == 1U);
    assert(validar_quantidade("120", &quantidade) && quantidade == 120U);
    assert(!validar_quantidade("0", NULL));
    assert(!validar_quantidade("007", NULL));
    assert(!validar_quantidade("-2", NULL));
    assert(!validar_quantidade("1.5", NULL));

    assert(validar_nome("Ana Silva"));
    assert(!validar_nome(""));
    assert(validar_token("Norte"));
    assert(!validar_token(""));
    assert(!validar_token("Norte Sul"));
}

static void escrever_ficheiro(const char *diretorio, const char *nome, const char *conteudo) {
    char caminho[512];
    int tamanho = snprintf(caminho, sizeof(caminho), "%s/%s", diretorio, nome);
    assert(tamanho > 0 && (size_t)tamanho < sizeof(caminho));
    FILE *ficheiro = fopen(caminho, "w");
    assert(ficheiro != NULL);
    size_t comprimento = strlen(conteudo);
    assert(fwrite(conteudo, 1, comprimento, ficheiro) == comprimento);
    assert(fclose(ficheiro) == 0);
}

static void verificar_ficheiro(const char *diretorio, const char *nome,
                               const char *esperado) {
    char caminho[512];
    int tamanho = snprintf(caminho, sizeof(caminho), "%s/%s", diretorio, nome);
    assert(tamanho > 0 && (size_t)tamanho < sizeof(caminho));
    FILE *ficheiro = fopen(caminho, "r");
    assert(ficheiro != NULL);

    char obtido[2048];
    size_t lidos = fread(obtido, 1, sizeof(obtido) - 1, ficheiro);
    assert(!ferror(ficheiro));
    obtido[lidos] = '\0';
    assert(feof(ficheiro));
    assert(fclose(ficheiro) == 0);
    assert(strcmp(obtido, esperado) == 0);
}

static void apagar_ficheiro(const char *diretorio, const char *nome) {
    char caminho[512];
    int tamanho = snprintf(caminho, sizeof(caminho), "%s/%s", diretorio, nome);
    assert(tamanho > 0 && (size_t)tamanho < sizeof(caminho));
    assert(unlink(caminho) == 0);
}

static void testa_carregador(void) {
    char raiz[] = "/tmp/li3-entrada-XXXXXX";
    assert(mkdtemp(raiz) != NULL);
    char dataset[512];
    char resultados[512];
    int n_dataset = snprintf(dataset, sizeof(dataset), "%s/dataset", raiz);
    int n_resultados = snprintf(resultados, sizeof(resultados), "%s/resultados", raiz);
    assert(n_dataset > 0 && (size_t)n_dataset < sizeof(dataset));
    assert(n_resultados > 0 && (size_t)n_resultados < sizeof(resultados));
    assert(mkdir(dataset, 0700) == 0);
    assert(mkdir(resultados, 0700) == 0);

    escrever_ficheiro(dataset, "clientes.csv",
                      "id;nome;regiao;data_registo\r\n"
                      "C001;Ana Silva;Norte;2026-02-31\r\n"
                      "C002;Bruno;Sul;2024-01-01\r\n"
                      "c003;Nome;Norte;2024-01-01\r\n"
                      "C004;Nome;Norte;2024-13-01\r\n"
                      "C005;Nome;Norte Sul;2024-01-01\r\n");
    escrever_ficheiro(dataset, "vendedores.csv",
                      "id;nome;categoria_negocio;data_adesao\n"
                      "V001;Loja;Eletronica;2024-01-01\n"
                      "V00X;Loja;Eletronica;2024-01-01\n");
    escrever_ficheiro(dataset, "produtos.csv",
                      "id;nome;categoria;preco_atual;id_vendedor;estado\n"
                      "P001;Teclado;Eletronica;29.90;V001;ativo\n"
                      "P002;Mouse;Eletronica;10;V999;ativo\n"
                      "P003;Cabo;Eletronica;3.500;V001;ativo\n"
                      "P004;Ecrã;Eletronica;30;V001;Ativo\n");
    escrever_ficheiro(dataset, "encomendas.csv",
                      "id;id_cliente;data;estado\n"
                      "O001;C001;2026-05-01;cancelada\n"
                      "O002;C999;2026-05-01;paga\n"
                      "O003;C001;2026-05-01;Cancelado\n");
    escrever_ficheiro(dataset, "linhas_encomenda.csv",
                      "id_encomenda;id_produto;quantidade;preco_unitario\n"
                      "O001;P001;1;3.5\n"
                      "O999;P001;2;3.50\n"
                      "O001;P999;2;3.50\n"
                      "O001;P001;007;3.50\n"
                      "O001;P001;2;3,50\n");

    CatalogoTeste catalogo = {0};
    CarregadorDestino destino = carregador_destino_criar(
        &catalogo, cliente_existe, vendedor_existe, produto_existe, encomenda_existe,
        adicionar_cliente, adicionar_vendedor, adicionar_produto, adicionar_encomenda,
        adicionar_linha);
    CarregadorEstatisticas estatisticas = carregador_estatisticas_criar();
    assert(destino != NULL && estatisticas != NULL);
    char erro[256];
    assert(carregador_csv_carregar(dataset, resultados, destino, estatisticas, erro,
                                   sizeof(erro)));
    assert(erro[0] == '\0');

    assert(carregador_estatisticas_get_clientes_validos(estatisticas) == 2 &&
           carregador_estatisticas_get_clientes_invalidos(estatisticas) == 3);
    assert(carregador_estatisticas_get_vendedores_validos(estatisticas) == 1 &&
           carregador_estatisticas_get_vendedores_invalidos(estatisticas) == 1);
    assert(carregador_estatisticas_get_produtos_validos(estatisticas) == 1 &&
           carregador_estatisticas_get_produtos_invalidos(estatisticas) == 3);
    assert(carregador_estatisticas_get_encomendas_validas(estatisticas) == 1 &&
           carregador_estatisticas_get_encomendas_invalidas(estatisticas) == 2);
    assert(carregador_estatisticas_get_linhas_validas(estatisticas) == 1 &&
           carregador_estatisticas_get_linhas_invalidas(estatisticas) == 4);
    carregador_destino_destruir(destino);

    verificar_ficheiro(resultados, "clientes_errors.csv",
                       "id;nome;regiao;data_registo\r\n"
                       "c003;Nome;Norte;2024-01-01\r\n"
                       "C004;Nome;Norte;2024-13-01\r\n"
                       "C005;Nome;Norte Sul;2024-01-01\r\n");
    verificar_ficheiro(resultados, "vendedores_errors.csv",
                       "id;nome;categoria_negocio;data_adesao\n"
                       "V00X;Loja;Eletronica;2024-01-01\n");
    verificar_ficheiro(resultados, "produtos_errors.csv",
                       "id;nome;categoria;preco_atual;id_vendedor;estado\n"
                       "P002;Mouse;Eletronica;10;V999;ativo\n"
                       "P003;Cabo;Eletronica;3.500;V001;ativo\n"
                       "P004;Ecrã;Eletronica;30;V001;Ativo\n");
    verificar_ficheiro(resultados, "encomendas_errors.csv",
                       "id;id_cliente;data;estado\n"
                       "O002;C999;2026-05-01;paga\n"
                       "O003;C001;2026-05-01;Cancelado\n");
    verificar_ficheiro(resultados, "linhas_encomenda_errors.csv",
                       "id_encomenda;id_produto;quantidade;preco_unitario\n"
                       "O999;P001;2;3.50\n"
                       "O001;P999;2;3.50\n"
                       "O001;P001;007;3.50\n"
                       "O001;P001;2;3,50\n");

    escrever_ficheiro(dataset, "clientes.csv",
                      "id;nome;regiao;data_registo\n"
                      "C101;Ana;Norte;2024-01-01\n");
    escrever_ficheiro(dataset, "vendedores.csv",
                      "id;nome;categoria_negocio;data_adesao\n"
                      "V101;Loja;Eletronica;2024-01-01\n");
    escrever_ficheiro(dataset, "produtos.csv",
                      "id;nome;categoria;preco_atual;id_vendedor;estado\n"
                      "P101;Teclado;Eletronica;29.90;V101;ativo\n");
    escrever_ficheiro(dataset, "encomendas.csv",
                      "id;id_cliente;data;estado\n"
                      "O101;C101;2024-01-01;paga\n");
    escrever_ficheiro(dataset, "linhas_encomenda.csv",
                      "id_encomenda;id_produto;quantidade;preco_unitario\n"
                      "O101;P101;1;29.90\n");

    CatalogoTeste catalogo_sem_erros = {0};
    CarregadorDestino destino_sem_erros = carregador_destino_criar(
        &catalogo_sem_erros, cliente_existe, vendedor_existe, produto_existe, encomenda_existe,
        adicionar_cliente, adicionar_vendedor, adicionar_produto, adicionar_encomenda,
        adicionar_linha);
    assert(destino_sem_erros != NULL);
    assert(carregador_csv_carregar(dataset, resultados, destino_sem_erros, estatisticas, erro,
                                   sizeof(erro)));
    carregador_destino_destruir(destino_sem_erros);
    carregador_estatisticas_destruir(estatisticas);
    verificar_ficheiro(resultados, "clientes_errors.csv",
                       "id;nome;regiao;data_registo\n");
    verificar_ficheiro(resultados, "vendedores_errors.csv",
                       "id;nome;categoria_negocio;data_adesao\n");
    verificar_ficheiro(resultados, "produtos_errors.csv",
                       "id;nome;categoria;preco_atual;id_vendedor;estado\n");
    verificar_ficheiro(resultados, "encomendas_errors.csv",
                       "id;id_cliente;data;estado\n");
    verificar_ficheiro(resultados, "linhas_encomenda_errors.csv",
                       "id_encomenda;id_produto;quantidade;preco_unitario\n");

    const char *entradas[] = {"clientes.csv", "vendedores.csv", "produtos.csv",
                              "encomendas.csv", "linhas_encomenda.csv"};
    const char *erros[] = {"clientes_errors.csv", "vendedores_errors.csv",
                           "produtos_errors.csv", "encomendas_errors.csv",
                           "linhas_encomenda_errors.csv"};
    for (size_t i = 0; i < sizeof(entradas) / sizeof(entradas[0]); i++) {
        apagar_ficheiro(dataset, entradas[i]);
        apagar_ficheiro(resultados, erros[i]);
    }
    assert(rmdir(dataset) == 0);
    assert(rmdir(resultados) == 0);
    assert(rmdir(raiz) == 0);
    destruir_catalogo_teste(&catalogo);
    destruir_catalogo_teste(&catalogo_sem_erros);
}

int main(void) {
    testa_validadores();
    testa_carregador();
    return 0;
}
