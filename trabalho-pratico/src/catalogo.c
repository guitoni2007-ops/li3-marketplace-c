#include "catalogo.h"
#include "utilidades.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    Produto produto;
    unsigned int unidades_vendidas;
    double receita_gerada;
} RegistoProduto;

typedef struct {
    Encomenda encomenda;
    LinhaEncomenda *linhas;
    uint16_t num_linhas;
    uint16_t cap_linhas;
    double total_encomenda;
    bool linhas_ordenadas;
} RegistoEncomenda;

struct catalogo {
    TabelaHash clientes;
    TabelaHash vendedores;
    TabelaHash produtos;
    TabelaHash encomendas;
    ArrayDinamico lista_produtos;
    /* Cache para acelerar a carga consecutiva de linhas da mesma encomenda */
    RegistoEncomenda *ultimo_reg_enc;
    char ultimo_id_enc[24];
};

/* --- Callbacks de libertação de recursos --- */

static void destruir_cliente_cb(void *ptr) {
    if (ptr != NULL) {
        cliente_destruir((Cliente)ptr);
    }
}

static void destruir_vendedor_cb(void *ptr) {
    if (ptr != NULL) {
        vendedor_destruir((Vendedor)ptr);
    }
}

static void destruir_registo_produto_cb(void *ptr) {
    if (ptr != NULL) {
        RegistoProduto *reg = (RegistoProduto *)ptr;
        if (reg->produto != NULL) {
            produto_destruir(reg->produto);
        }
        free(reg);
    }
}

static void destruir_registo_encomenda_cb(void *ptr) {
    if (ptr != NULL) {
        RegistoEncomenda *reg = (RegistoEncomenda *)ptr;
        if (reg->encomenda != NULL) {
            encomenda_destruir(reg->encomenda);
        }
        if (reg->linhas != NULL) {
            for (uint16_t i = 0; i < reg->num_linhas; i++) {
                linha_encomenda_destruir(reg->linhas[i]);
            }
            free(reg->linhas);
        }
        free(reg);
    }
}

/* --- Callbacks do Carregador CSV --- */

static bool cliente_existe_cb(void *contexto, const char *id) {
    Catalogo cat = (Catalogo)contexto;
    return tabela_hash_contem(cat->clientes, id);
}

static bool vendedor_existe_cb(void *contexto, const char *id) {
    Catalogo cat = (Catalogo)contexto;
    return tabela_hash_contem(cat->vendedores, id);
}

static bool produto_existe_cb(void *contexto, const char *id) {
    Catalogo cat = (Catalogo)contexto;
    return tabela_hash_contem(cat->produtos, id);
}

static bool encomenda_existe_cb(void *contexto, const char *id) {
    Catalogo cat = (Catalogo)contexto;
    if (cat->ultimo_reg_enc != NULL && strcmp(cat->ultimo_id_enc, id) == 0) {
        return true;
    }
    return tabela_hash_contem(cat->encomendas, id);
}

static bool adicionar_cliente_cb(void *contexto, Cliente cliente) {
    Catalogo cat = (Catalogo)contexto;
    const char *id = cliente_get_id(cliente);
    return tabela_hash_inserir(cat->clientes, id, cliente);
}

static bool adicionar_vendedor_cb(void *contexto, Vendedor vendedor) {
    Catalogo cat = (Catalogo)contexto;
    const char *id = vendedor_get_id(vendedor);
    return tabela_hash_inserir(cat->vendedores, id, vendedor);
}

static bool adicionar_produto_cb(void *contexto, Produto produto) {
    Catalogo cat = (Catalogo)contexto;
    const char *id = produto_get_id(produto);

    RegistoProduto *reg = malloc(sizeof(RegistoProduto));
    if (reg == NULL) return false;

    reg->produto = produto;
    reg->unidades_vendidas = 0;
    reg->receita_gerada = 0.0;

    if (!tabela_hash_inserir(cat->produtos, id, reg)) {
        free(reg);
        return false;
    }

    if (!array_dinamico_adicionar(cat->lista_produtos, reg)) {
        return false;
    }

    return true;
}

static bool adicionar_encomenda_cb(void *contexto, Encomenda encomenda) {
    Catalogo cat = (Catalogo)contexto;
    const char *id = encomenda_get_id(encomenda);

    RegistoEncomenda *reg = malloc(sizeof(RegistoEncomenda));
    if (reg == NULL) return false;

    reg->encomenda = encomenda;
    reg->linhas = NULL;
    reg->num_linhas = 0;
    reg->cap_linhas = 0;
    reg->total_encomenda = 0.0;
    reg->linhas_ordenadas = true;

    if (!tabela_hash_inserir(cat->encomendas, id, reg)) {
        free(reg);
        return false;
    }

    return true;
}

static bool adicionar_linha_encomenda_cb(void *contexto, LinhaEncomenda linha) {
    Catalogo cat = (Catalogo)contexto;
    const char *id_enc = linha_encomenda_get_id_encomenda(linha);
    const char *id_prod = linha_encomenda_get_id_produto(linha);

    RegistoEncomenda *reg_enc = NULL;
    if (cat->ultimo_reg_enc != NULL && strcmp(cat->ultimo_id_enc, id_enc) == 0) {
        reg_enc = cat->ultimo_reg_enc;
    } else {
        reg_enc = (RegistoEncomenda *)tabela_hash_obter(cat->encomendas, id_enc);
        if (reg_enc == NULL) return false;
        cat->ultimo_reg_enc = reg_enc;
        strncpy(cat->ultimo_id_enc, id_enc, sizeof(cat->ultimo_id_enc) - 1);
        cat->ultimo_id_enc[sizeof(cat->ultimo_id_enc) - 1] = '\0';
    }

    if (reg_enc->num_linhas == reg_enc->cap_linhas) {
        uint16_t nova_cap = reg_enc->cap_linhas == 0 ? 2 : (uint16_t)(reg_enc->cap_linhas * 2);
        LinhaEncomenda *novas = realloc(reg_enc->linhas, nova_cap * sizeof(LinhaEncomenda));
        if (novas == NULL) return false;
        reg_enc->linhas = novas;
        reg_enc->cap_linhas = nova_cap;
    }

    reg_enc->linhas[reg_enc->num_linhas++] = linha;
    reg_enc->linhas_ordenadas = false;

    unsigned int qtd = linha_encomenda_get_quantidade(linha);
    double preco_unitario = linha_encomenda_get_preco_unitario(linha);
    double subtotal = (double)qtd * preco_unitario;
    reg_enc->total_encomenda += subtotal;

    /* Apenas encomendas não canceladas contribuem para as agregações do produto */
    const char *estado_enc = encomenda_get_estado(reg_enc->encomenda);
    if (strcmp(estado_enc, "cancelada") != 0) {
        RegistoProduto *reg_prod = (RegistoProduto *)tabela_hash_obter(cat->produtos, id_prod);
        if (reg_prod != NULL) {
            reg_prod->unidades_vendidas += qtd;
            reg_prod->receita_gerada += subtotal;
        }
    }

    return true;
}

/* --- Criação e Destruição do Catálogo --- */

Catalogo catalogo_criar(void) {
    Catalogo cat = malloc(sizeof(struct catalogo));
    if (cat == NULL) return NULL;

    cat->clientes = tabela_hash_criar(131072, destruir_cliente_cb);
    cat->vendedores = tabela_hash_criar(16384, destruir_vendedor_cb);
    cat->produtos = tabela_hash_criar(262144, destruir_registo_produto_cb);
    cat->encomendas = tabela_hash_criar(2097152, destruir_registo_encomenda_cb);
    cat->lista_produtos = array_dinamico_criar(262144, NULL);
    cat->ultimo_reg_enc = NULL;
    cat->ultimo_id_enc[0] = '\0';

    if (cat->clientes == NULL || cat->vendedores == NULL || cat->produtos == NULL ||
        cat->encomendas == NULL || cat->lista_produtos == NULL) {
        catalogo_destruir(cat);
        return NULL;
    }

    return cat;
}

void catalogo_destruir(Catalogo cat) {
    if (cat == NULL) return;

    if (cat->lista_produtos != NULL) {
        array_dinamico_destruir(cat->lista_produtos);
    }
    if (cat->encomendas != NULL) {
        tabela_hash_destruir(cat->encomendas);
    }
    if (cat->produtos != NULL) {
        tabela_hash_destruir(cat->produtos);
    }
    if (cat->vendedores != NULL) {
        tabela_hash_destruir(cat->vendedores);
    }
    if (cat->clientes != NULL) {
        tabela_hash_destruir(cat->clientes);
    }

    free(cat);
}

CarregadorDestino catalogo_obter_destino(Catalogo cat) {
    return carregador_destino_criar(
        cat,
        cliente_existe_cb,
        vendedor_existe_cb,
        produto_existe_cb,
        encomenda_existe_cb,
        adicionar_cliente_cb,
        adicionar_vendedor_cb,
        adicionar_produto_cb,
        adicionar_encomenda_cb,
        adicionar_linha_encomenda_cb);
}

/* --- Comparadores de ordenação --- */

static int comparar_produtos_q2(const void *a, const void *b) {
    const RegistoProduto *r1 = *(const RegistoProduto * const *)a;
    const RegistoProduto *r2 = *(const RegistoProduto * const *)b;

    if (r1->unidades_vendidas > r2->unidades_vendidas) return -1;
    if (r1->unidades_vendidas < r2->unidades_vendidas) return 1;

    /* Desempate por id_produto ascendente */
    return strcmp(produto_get_id(r1->produto), produto_get_id(r2->produto));
}

static int comparar_linhas_q3(const void *a, const void *b) {
    const LinhaEncomenda l1 = *(const LinhaEncomenda *)a;
    const LinhaEncomenda l2 = *(const LinhaEncomenda *)b;
    return strcmp(linha_encomenda_get_id_produto(l1), linha_encomenda_get_id_produto(l2));
}

void catalogo_preparar_consultas(Catalogo cat) {
    if (cat == NULL || cat->lista_produtos == NULL) return;
    array_dinamico_ordenar(cat->lista_produtos, comparar_produtos_q2);
}

/* --- Lookups e Acesso --- */

Cliente catalogo_obter_cliente(Catalogo cat, const char *id) {
    if (cat == NULL || id == NULL) return NULL;
    return (Cliente)tabela_hash_obter(cat->clientes, id);
}

Vendedor catalogo_obter_vendedor(Catalogo cat, const char *id) {
    if (cat == NULL || id == NULL) return NULL;
    return (Vendedor)tabela_hash_obter(cat->vendedores, id);
}

Produto catalogo_obter_produto(Catalogo cat, const char *id) {
    if (cat == NULL || id == NULL) return NULL;
    RegistoProduto *reg = (RegistoProduto *)tabela_hash_obter(cat->produtos, id);
    return reg != NULL ? reg->produto : NULL;
}

Encomenda catalogo_obter_encomenda(Catalogo cat, const char *id) {
    if (cat == NULL || id == NULL) return NULL;
    if (cat->ultimo_reg_enc != NULL && strcmp(cat->ultimo_id_enc, id) == 0) {
        return cat->ultimo_reg_enc->encomenda;
    }
    RegistoEncomenda *reg = (RegistoEncomenda *)tabela_hash_obter(cat->encomendas, id);
    return reg != NULL ? reg->encomenda : NULL;
}

bool catalogo_obter_metricas_produto(Catalogo cat, const char *id_produto,
                                     unsigned int *unidades, double *receita) {
    if (cat == NULL || id_produto == NULL) return false;
    RegistoProduto *reg = (RegistoProduto *)tabela_hash_obter(cat->produtos, id_produto);
    if (reg == NULL) return false;

    if (unidades != NULL) *unidades = reg->unidades_vendidas;
    if (receita != NULL) *receita = reg->receita_gerada;
    return true;
}

size_t catalogo_obter_linhas_encomenda(Catalogo cat, const char *id_encomenda,
                                      LinhaEncomenda **linhas, double *total) {
    if (cat == NULL || id_encomenda == NULL) return 0;
    RegistoEncomenda *reg = (RegistoEncomenda *)tabela_hash_obter(cat->encomendas, id_encomenda);
    if (reg == NULL) return 0;

    if (total != NULL) {
        *total = reg->total_encomenda;
    }

    if (reg->num_linhas > 0 && !reg->linhas_ordenadas) {
        qsort(reg->linhas, reg->num_linhas, sizeof(LinhaEncomenda), comparar_linhas_q3);
        reg->linhas_ordenadas = true;
    }

    if (linhas != NULL) {
        *linhas = reg->linhas;
    }

    return (size_t)reg->num_linhas;
}

ArrayDinamico catalogo_obter_produtos_ordenados(Catalogo cat) {
    return cat != NULL ? cat->lista_produtos : NULL;
}

Produto catalogo_obter_produto_ordenado(Catalogo cat, size_t indice,
                                       unsigned int *unidades, double *receita) {
    if (cat == NULL || cat->lista_produtos == NULL) return NULL;
    RegistoProduto *reg = (RegistoProduto *)array_dinamico_obter(cat->lista_produtos, indice);
    if (reg == NULL) return NULL;

    if (unidades != NULL) *unidades = reg->unidades_vendidas;
    if (receita != NULL) *receita = reg->receita_gerada;
    return reg->produto;
}

size_t catalogo_total_produtos_ordenados(Catalogo cat) {
    if (cat == NULL || cat->lista_produtos == NULL) return 0;
    return array_dinamico_tamanho(cat->lista_produtos);
}

size_t catalogo_total_clientes(Catalogo cat) {
    return cat != NULL ? tabela_hash_tamanho(cat->clientes) : 0;
}

size_t catalogo_total_vendedores(Catalogo cat) {
    return cat != NULL ? tabela_hash_tamanho(cat->vendedores) : 0;
}

size_t catalogo_total_produtos(Catalogo cat) {
    return cat != NULL ? tabela_hash_tamanho(cat->produtos) : 0;
}

size_t catalogo_total_encomendas(Catalogo cat) {
    return cat != NULL ? tabela_hash_tamanho(cat->encomendas) : 0;
}
