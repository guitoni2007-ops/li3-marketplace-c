#define _POSIX_C_SOURCE 200809L

#include "carregador_csv.h"

#include "validacao.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct carregador_destino {
    void *contexto;
    CarregadorExisteFn cliente_existe;
    CarregadorExisteFn vendedor_existe;
    CarregadorExisteFn produto_existe;
    CarregadorExisteFn encomenda_existe;
    CarregadorAdicionarClienteFn adicionar_cliente;
    CarregadorAdicionarVendedorFn adicionar_vendedor;
    CarregadorAdicionarProdutoFn adicionar_produto;
    CarregadorAdicionarEncomendaFn adicionar_encomenda;
    CarregadorAdicionarLinhaFn adicionar_linha_encomenda;
};

struct carregador_estatisticas {
    size_t clientes_validos;
    size_t clientes_invalidos;
    size_t vendedores_validos;
    size_t vendedores_invalidos;
    size_t produtos_validos;
    size_t produtos_invalidos;
    size_t encomendas_validas;
    size_t encomendas_invalidas;
    size_t linhas_validas;
    size_t linhas_invalidas;
};

typedef enum {
    FICHEIRO_CLIENTES,
    FICHEIRO_VENDEDORES,
    FICHEIRO_PRODUTOS,
    FICHEIRO_ENCOMENDAS,
    FICHEIRO_LINHAS
} TipoFicheiro;

typedef struct {
    const char *nome_entrada;
    const char *nome_erros;
    size_t numero_campos;
    TipoFicheiro tipo;
} DescricaoFicheiro;

static const DescricaoFicheiro ficheiros[] = {
    {"clientes.csv", "clientes_errors.csv", 4, FICHEIRO_CLIENTES},
    {"vendedores.csv", "vendedores_errors.csv", 4, FICHEIRO_VENDEDORES},
    {"produtos.csv", "produtos_errors.csv", 6, FICHEIRO_PRODUTOS},
    {"encomendas.csv", "encomendas_errors.csv", 4, FICHEIRO_ENCOMENDAS},
    {"linhas_encomenda.csv", "linhas_encomenda_errors.csv", 4, FICHEIRO_LINHAS}
};

static void definir_erro(char *erro, size_t capacidade, const char *formato, ...) {
    if (erro == NULL || capacidade == 0) return;

    va_list argumentos;
    va_start(argumentos, formato);
    (void)vsnprintf(erro, capacidade, formato, argumentos);
    va_end(argumentos);
}

static char *juntar_caminho(const char *diretorio, const char *nome) {
    size_t tamanho_diretorio = strlen(diretorio);
    size_t tamanho_nome = strlen(nome);
    bool precisa_barra = tamanho_diretorio > 0 && diretorio[tamanho_diretorio - 1] != '/';
    size_t tamanho = tamanho_diretorio + (precisa_barra ? 1U : 0U) + tamanho_nome + 1U;
    char *caminho = malloc(tamanho);
    if (caminho == NULL) return NULL;

    (void)snprintf(caminho, tamanho, "%s%s%s", diretorio, precisa_barra ? "/" : "", nome);
    return caminho;
}

static bool separar_campos(char *linha, size_t numero_campos, char **campos) {
    if (linha == NULL || numero_campos == 0) return false;

    campos[0] = linha;
    size_t idx = 1;
    char *p = linha;

    while (*p != '\0') {
        if (*p == ';') {
            *p = '\0';
            if (idx < numero_campos) {
                campos[idx++] = p + 1;
            } else {
                return false;
            }
        } else if (*p == '\r' || *p == '\n') {
            *p = '\0';
            break;
        }
        p++;
    }

    return (idx == numero_campos);
}

static bool validar_registo(TipoFicheiro tipo, const char *const campos[],
                            CarregadorDestino destino) {
    switch (tipo) {
        case FICHEIRO_CLIENTES:
            return validar_cliente_csv(campos);
        case FICHEIRO_VENDEDORES:
            return validar_vendedor_csv(campos);
        case FICHEIRO_PRODUTOS:
            return validar_produto_csv(campos, destino->vendedor_existe, destino->contexto);
        case FICHEIRO_ENCOMENDAS:
            return validar_encomenda_csv(campos, destino->cliente_existe, destino->contexto);
        case FICHEIRO_LINHAS:
            return validar_linha_encomenda_csv(campos, destino->encomenda_existe,
                                               destino->produto_existe, destino->contexto);
    }
    return false;
}

static bool guardar_registo(TipoFicheiro tipo, const char *const campos[],
                            CarregadorDestino destino, char *erro,
                            size_t capacidade_erro) {
    switch (tipo) {
        case FICHEIRO_CLIENTES: {
            Cliente cliente = cliente_criar(campos[0], campos[1], campos[2], campos[3]);
            if (cliente == NULL) {
                definir_erro(erro, capacidade_erro, "Sem memória ao criar cliente.");
                return false;
            }
            if (!destino->adicionar_cliente(destino->contexto, cliente)) {
                cliente_destruir(cliente);
                definir_erro(erro, capacidade_erro, "Não foi possível guardar cliente %s.",
                             campos[0]);
                return false;
            }
            return true;
        }
        case FICHEIRO_VENDEDORES: {
            Vendedor vendedor =
                vendedor_criar(campos[0], campos[1], campos[2], campos[3]);
            if (vendedor == NULL) {
                definir_erro(erro, capacidade_erro, "Sem memória ao criar vendedor.");
                return false;
            }
            if (!destino->adicionar_vendedor(destino->contexto, vendedor)) {
                vendedor_destruir(vendedor);
                definir_erro(erro, capacidade_erro, "Não foi possível guardar vendedor %s.",
                             campos[0]);
                return false;
            }
            return true;
        }
        case FICHEIRO_PRODUTOS: {
            double preco;
            if (!validar_preco(campos[3], &preco)) {
                definir_erro(erro, capacidade_erro, "Preço inválido após validação do produto.");
                return false;
            }
            Produto produto =
                produto_criar(campos[0], campos[1], campos[2], preco, campos[4], campos[5]);
            if (produto == NULL) {
                definir_erro(erro, capacidade_erro, "Sem memória ao criar produto.");
                return false;
            }
            if (!destino->adicionar_produto(destino->contexto, produto)) {
                produto_destruir(produto);
                definir_erro(erro, capacidade_erro, "Não foi possível guardar produto %s.",
                             campos[0]);
                return false;
            }
            return true;
        }
        case FICHEIRO_ENCOMENDAS: {
            Encomenda encomenda =
                encomenda_criar(campos[0], campos[1], campos[2], campos[3]);
            if (encomenda == NULL) {
                definir_erro(erro, capacidade_erro, "Sem memória ao criar encomenda.");
                return false;
            }
            if (!destino->adicionar_encomenda(destino->contexto, encomenda)) {
                encomenda_destruir(encomenda);
                definir_erro(erro, capacidade_erro, "Não foi possível guardar encomenda %s.",
                             campos[0]);
                return false;
            }
            return true;
        }
        case FICHEIRO_LINHAS: {
            unsigned int quantidade;
            double preco;
            if (!validar_quantidade(campos[2], &quantidade) ||
                !validar_preco(campos[3], &preco)) {
                definir_erro(erro, capacidade_erro,
                             "Quantidade ou preço inválido após validação da linha.");
                return false;
            }
            LinhaEncomenda linha =
                linha_encomenda_criar(campos[0], campos[1], quantidade, preco);
            if (linha == NULL) {
                definir_erro(erro, capacidade_erro, "Sem memória ao criar linha de encomenda.");
                return false;
            }
            if (!destino->adicionar_linha_encomenda(destino->contexto, linha)) {
                linha_encomenda_destruir(linha);
                definir_erro(erro, capacidade_erro,
                             "Não foi possível guardar linha %s;%s.", campos[0], campos[1]);
                return false;
            }
            return true;
        }
    }

    definir_erro(erro, capacidade_erro, "Tipo de ficheiro CSV desconhecido.");
    return false;
}

static size_t *contador_valido(TipoFicheiro tipo, CarregadorEstatisticas estatisticas) {
    if (estatisticas == NULL) return NULL;
    switch (tipo) {
        case FICHEIRO_CLIENTES: return &estatisticas->clientes_validos;
        case FICHEIRO_VENDEDORES: return &estatisticas->vendedores_validos;
        case FICHEIRO_PRODUTOS: return &estatisticas->produtos_validos;
        case FICHEIRO_ENCOMENDAS: return &estatisticas->encomendas_validas;
        case FICHEIRO_LINHAS: return &estatisticas->linhas_validas;
    }
    return NULL;
}

static size_t *contador_invalido(TipoFicheiro tipo, CarregadorEstatisticas estatisticas) {
    if (estatisticas == NULL) return NULL;
    switch (tipo) {
        case FICHEIRO_CLIENTES: return &estatisticas->clientes_invalidos;
        case FICHEIRO_VENDEDORES: return &estatisticas->vendedores_invalidos;
        case FICHEIRO_PRODUTOS: return &estatisticas->produtos_invalidos;
        case FICHEIRO_ENCOMENDAS: return &estatisticas->encomendas_invalidas;
        case FICHEIRO_LINHAS: return &estatisticas->linhas_invalidas;
    }
    return NULL;
}

static bool processar_ficheiro(const char *diretorio_dataset, const char *diretorio_resultados,
                               const DescricaoFicheiro *descricao,
                               CarregadorDestino destino,
                               CarregadorEstatisticas estatisticas, char *erro,
                               size_t capacidade_erro) {
    char *caminho_entrada = juntar_caminho(diretorio_dataset, descricao->nome_entrada);
    if (caminho_entrada == NULL) {
        definir_erro(erro, capacidade_erro, "Sem memória ao criar caminho para %s.",
                     descricao->nome_entrada);
        return false;
    }

    FILE *entrada = fopen(caminho_entrada, "r");
    if (entrada == NULL) {
        definir_erro(erro, capacidade_erro, "Não foi possível abrir %s: %s", caminho_entrada,
                     strerror(errno));
        free(caminho_entrada);
        return false;
    }
    (void)setvbuf(entrada, NULL, _IOFBF, 131072);

    char *linha = NULL;
    size_t capacidade_linha = 0;
    char *copia = NULL;
    size_t capacidade_copia = 0;
    ssize_t tamanho_linha = getline(&linha, &capacidade_linha, entrada);
    if (tamanho_linha < 0) {
        definir_erro(erro, capacidade_erro, "Não foi possível ler o cabeçalho de %s.",
                     caminho_entrada);
        free(linha);
        (void)fclose(entrada);
        free(caminho_entrada);
        return false;
    }

    FILE *saida_erros = NULL;
    char *caminho_erros = NULL;
    if (diretorio_resultados != NULL) {
        caminho_erros = juntar_caminho(diretorio_resultados, descricao->nome_erros);
        if (caminho_erros == NULL) {
            definir_erro(erro, capacidade_erro, "Sem memória ao criar caminho para erros de %s.",
                         descricao->nome_entrada);
            free(linha);
            (void)fclose(entrada);
            free(caminho_entrada);
            return false;
        }
        saida_erros = fopen(caminho_erros, "w");
        if (saida_erros == NULL) {
            definir_erro(erro, capacidade_erro, "Não foi possível criar %s: %s", caminho_erros,
                         strerror(errno));
            free(caminho_erros);
            free(linha);
            (void)fclose(entrada);
            free(caminho_entrada);
            return false;
        }
        (void)setvbuf(saida_erros, NULL, _IOFBF, 65536);
        if (fwrite(linha, 1, (size_t)tamanho_linha, saida_erros) != (size_t)tamanho_linha) {
            definir_erro(erro, capacidade_erro, "Erro ao escrever cabeçalho em %s.",
                         caminho_erros);
            (void)fclose(saida_erros);
            free(caminho_erros);
            free(linha);
            (void)fclose(entrada);
            free(caminho_entrada);
            return false;
        }
    }

    bool sucesso = true;
    while ((tamanho_linha = getline(&linha, &capacidade_linha, entrada)) >= 0) {
        size_t tamanho_necessario = (size_t)tamanho_linha + 1U;
        if (tamanho_necessario > capacidade_copia) {
            char *nova_copia = realloc(copia, tamanho_necessario);
            if (nova_copia == NULL) {
                definir_erro(erro, capacidade_erro, "Sem memória ao processar %s.",
                             caminho_entrada);
                sucesso = false;
                break;
            }
            copia = nova_copia;
            capacidade_copia = tamanho_necessario;
        }
        memcpy(copia, linha, (size_t)tamanho_linha);
        copia[tamanho_linha] = '\0';

        char *campos[6] = {NULL};
        bool tem_campos = separar_campos(copia, descricao->numero_campos, campos);
        bool valido = tem_campos && validar_registo(descricao->tipo, (const char *const *)campos, destino);

        if (valido) {
            if (!guardar_registo(descricao->tipo, (const char *const *)campos, destino, erro, capacidade_erro)) {
                sucesso = false;
                break;
            }
            size_t *contador = contador_valido(descricao->tipo, estatisticas);
            if (contador != NULL) (*contador)++;
        } else {
            size_t *contador = contador_invalido(descricao->tipo, estatisticas);
            if (contador != NULL) (*contador)++;
            if (saida_erros != NULL &&
                fwrite(linha, 1, (size_t)tamanho_linha, saida_erros) != (size_t)tamanho_linha) {
                definir_erro(erro, capacidade_erro, "Erro ao escrever linha inválida em %s.",
                             caminho_erros);
                sucesso = false;
                break;
            }
        }
    }

    if (ferror(entrada)) {
        definir_erro(erro, capacidade_erro, "Erro ao ler %s.", caminho_entrada);
        sucesso = false;
    }
    if (saida_erros != NULL && fclose(saida_erros) != 0 && sucesso) {
        definir_erro(erro, capacidade_erro, "Erro ao fechar %s.", caminho_erros);
        sucesso = false;
    }
    if (fclose(entrada) != 0 && sucesso) {
        definir_erro(erro, capacidade_erro, "Erro ao fechar %s.", caminho_entrada);
        sucesso = false;
    }

    free(caminho_erros);
    free(copia);
    free(linha);
    free(caminho_entrada);
    return sucesso;
}

static bool destino_valido(CarregadorDestino destino) {
    return destino != NULL && destino->cliente_existe != NULL &&
           destino->vendedor_existe != NULL && destino->produto_existe != NULL &&
           destino->encomenda_existe != NULL && destino->adicionar_cliente != NULL &&
           destino->adicionar_vendedor != NULL && destino->adicionar_produto != NULL &&
           destino->adicionar_encomenda != NULL &&
           destino->adicionar_linha_encomenda != NULL;
}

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
    CarregadorAdicionarLinhaFn adicionar_linha_encomenda) {
    CarregadorDestino destino = malloc(sizeof(struct carregador_destino));
    if (destino == NULL) return NULL;

    destino->contexto = contexto;
    destino->cliente_existe = cliente_existe;
    destino->vendedor_existe = vendedor_existe;
    destino->produto_existe = produto_existe;
    destino->encomenda_existe = encomenda_existe;
    destino->adicionar_cliente = adicionar_cliente;
    destino->adicionar_vendedor = adicionar_vendedor;
    destino->adicionar_produto = adicionar_produto;
    destino->adicionar_encomenda = adicionar_encomenda;
    destino->adicionar_linha_encomenda = adicionar_linha_encomenda;
    return destino;
}

void carregador_destino_destruir(CarregadorDestino destino) {
    free(destino);
}

CarregadorEstatisticas carregador_estatisticas_criar(void) {
    return calloc(1, sizeof(struct carregador_estatisticas));
}

void carregador_estatisticas_destruir(CarregadorEstatisticas estatisticas) {
    free(estatisticas);
}

size_t carregador_estatisticas_get_clientes_validos(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->clientes_validos : 0;
}

size_t carregador_estatisticas_get_clientes_invalidos(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->clientes_invalidos : 0;
}

size_t carregador_estatisticas_get_vendedores_validos(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->vendedores_validos : 0;
}

size_t carregador_estatisticas_get_vendedores_invalidos(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->vendedores_invalidos : 0;
}

size_t carregador_estatisticas_get_produtos_validos(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->produtos_validos : 0;
}

size_t carregador_estatisticas_get_produtos_invalidos(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->produtos_invalidos : 0;
}

size_t carregador_estatisticas_get_encomendas_validas(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->encomendas_validas : 0;
}

size_t carregador_estatisticas_get_encomendas_invalidas(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->encomendas_invalidas : 0;
}

size_t carregador_estatisticas_get_linhas_validas(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->linhas_validas : 0;
}

size_t carregador_estatisticas_get_linhas_invalidas(CarregadorEstatisticas estatisticas) {
    return estatisticas != NULL ? estatisticas->linhas_invalidas : 0;
}

bool carregador_csv_carregar(const char *diretorio_dataset, const char *diretorio_resultados,
                             CarregadorDestino destino,
                             CarregadorEstatisticas estatisticas, char *erro,
                             size_t capacidade_erro) {
    if (erro != NULL && capacidade_erro > 0) erro[0] = '\0';
    if (diretorio_dataset == NULL || diretorio_dataset[0] == '\0' ||
        !destino_valido(destino)) {
        definir_erro(erro, capacidade_erro, "Argumentos ou callbacks do carregador inválidos.");
        return false;
    }
    if (estatisticas != NULL) memset(estatisticas, 0, sizeof(*estatisticas));

    for (size_t i = 0; i < sizeof(ficheiros) / sizeof(ficheiros[0]); i++) {
        if (!processar_ficheiro(diretorio_dataset, diretorio_resultados, &ficheiros[i], destino,
                                estatisticas, erro, capacidade_erro)) {
            return false;
        }
    }
    return true;
}
