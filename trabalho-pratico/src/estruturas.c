#include "estruturas.h"
#include "utilidades.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* --- Implementação de TabelaHash com Endereçamento Aberto --- */

typedef struct {
    char *chave_heap;
    void *valor;
    uint32_t hash;
    uint8_t ocupado;
    char chave[19];
} EntradaHash;

struct tabela_hash {
    EntradaHash *entradas;
    size_t capacidade;
    size_t tamanho;
    void (*destruir_valor)(void *);
};

static uint32_t hash_string(const char *str) {
    uint32_t hash = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)str; *p != '\0'; p++) {
        hash ^= (uint32_t)(*p);
        hash *= 16777619u;
    }
    return hash;
}

static size_t proxima_potencia_2(size_t n) {
    if (n < 16) return 16;
    size_t pot = 16;
    while (pot < n) {
        pot <<= 1;
    }
    return pot;
}

TabelaHash tabela_hash_criar(size_t capacidade_inicial, void (*destruir_valor)(void *)) {
    size_t cap = proxima_potencia_2(capacidade_inicial);

    TabelaHash th = malloc(sizeof(struct tabela_hash));
    if (th == NULL) return NULL;

    th->entradas = calloc(cap, sizeof(EntradaHash));
    if (th->entradas == NULL) {
        free(th);
        return NULL;
    }

    th->capacidade = cap;
    th->tamanho = 0;
    th->destruir_valor = destruir_valor;
    return th;
}

static bool tabela_hash_redimensionar(TabelaHash th, size_t nova_capacidade) {
    EntradaHash *novas = calloc(nova_capacidade, sizeof(EntradaHash));
    if (novas == NULL) return false;

    size_t nova_mask = nova_capacidade - 1;
    for (size_t i = 0; i < th->capacidade; i++) {
        if (th->entradas[i].ocupado) {
            uint32_t h = th->entradas[i].hash;
            size_t idx = (size_t)(h & nova_mask);
            while (novas[idx].ocupado) {
                idx = (idx + 1) & nova_mask;
            }
            novas[idx] = th->entradas[i];
        }
    }

    free(th->entradas);
    th->entradas = novas;
    th->capacidade = nova_capacidade;
    return true;
}

void tabela_hash_destruir(TabelaHash th) {
    if (th == NULL) return;

    if (th->entradas != NULL) {
        for (size_t i = 0; i < th->capacidade; i++) {
            if (th->entradas[i].ocupado) {
                if (th->destruir_valor != NULL) {
                    th->destruir_valor(th->entradas[i].valor);
                }
                free(th->entradas[i].chave_heap);
            }
        }
        free(th->entradas);
    }

    free(th);
}

bool tabela_hash_inserir(TabelaHash th, const char *chave, void *valor) {
    if (th == NULL || chave == NULL) return false;

    if (th->tamanho * 10 >= th->capacidade * 7) {
        if (!tabela_hash_redimensionar(th, th->capacidade * 2)) {
            return false;
        }
    }

    uint32_t h = hash_string(chave);
    size_t mask = th->capacidade - 1;
    size_t idx = (size_t)(h & mask);

    while (th->entradas[idx].ocupado) {
        if (th->entradas[idx].hash == h) {
            const char *k = th->entradas[idx].chave_heap ? th->entradas[idx].chave_heap : th->entradas[idx].chave;
            if (strcmp(k, chave) == 0) {
                if (th->destruir_valor != NULL && th->entradas[idx].valor != valor) {
                    th->destruir_valor(th->entradas[idx].valor);
                }
                th->entradas[idx].valor = valor;
                return true;
            }
        }
        idx = (idx + 1) & mask;
    }

    EntradaHash *e = &th->entradas[idx];
    e->hash = h;
    e->valor = valor;
    e->ocupado = 1;

    size_t len = strlen(chave);
    if (len < sizeof(e->chave)) {
        e->chave_heap = NULL;
        memcpy(e->chave, chave, len + 1);
    } else {
        e->chave_heap = util_strdup(chave);
        if (e->chave_heap == NULL) {
            e->ocupado = 0;
            return false;
        }
        e->chave[0] = '\0';
    }

    th->tamanho++;
    return true;
}

void *tabela_hash_obter(TabelaHash th, const char *chave) {
    if (th == NULL || chave == NULL || th->tamanho == 0) return NULL;

    uint32_t h = hash_string(chave);
    size_t mask = th->capacidade - 1;
    size_t idx = (size_t)(h & mask);

    while (th->entradas[idx].ocupado) {
        if (th->entradas[idx].hash == h) {
            const char *k = th->entradas[idx].chave_heap ? th->entradas[idx].chave_heap : th->entradas[idx].chave;
            if (strcmp(k, chave) == 0) {
                return th->entradas[idx].valor;
            }
        }
        idx = (idx + 1) & mask;
    }

    return NULL;
}

bool tabela_hash_contem(TabelaHash th, const char *chave) {
    return tabela_hash_obter(th, chave) != NULL;
}

size_t tabela_hash_tamanho(TabelaHash th) {
    return th != NULL ? th->tamanho : 0;
}

void tabela_hash_iterar(TabelaHash th, void (*callback)(const char *chave, void *valor, void *user_data),
                        void *user_data) {
    if (th == NULL || callback == NULL) return;

    for (size_t i = 0; i < th->capacidade; i++) {
        if (th->entradas[i].ocupado) {
            const char *k = th->entradas[i].chave_heap ? th->entradas[i].chave_heap : th->entradas[i].chave;
            callback(k, th->entradas[i].valor, user_data);
        }
    }
}

/* --- Implementação de ArrayDinamico --- */

struct array_dinamico {
    void **elementos;
    size_t tamanho;
    size_t capacidade;
    void (*destruir_elemento)(void *);
};

ArrayDinamico array_dinamico_criar(size_t capacidade_inicial, void (*destruir_elemento)(void *)) {
    if (capacidade_inicial < 4) {
        capacidade_inicial = 4;
    }

    ArrayDinamico arr = malloc(sizeof(struct array_dinamico));
    if (arr == NULL) return NULL;

    arr->elementos = malloc(capacidade_inicial * sizeof(void *));
    if (arr->elementos == NULL) {
        free(arr);
        return NULL;
    }

    arr->capacidade = capacidade_inicial;
    arr->tamanho = 0;
    arr->destruir_elemento = destruir_elemento;
    return arr;
}

void array_dinamico_destruir(ArrayDinamico arr) {
    if (arr == NULL) return;

    if (arr->destruir_elemento != NULL) {
        for (size_t i = 0; i < arr->tamanho; i++) {
            arr->destruir_elemento(arr->elementos[i]);
        }
    }

    free(arr->elementos);
    free(arr);
}

bool array_dinamico_adicionar(ArrayDinamico arr, void *elemento) {
    if (arr == NULL) return false;

    if (arr->tamanho == arr->capacidade) {
        size_t nova_capacidade = arr->capacidade * 2;
        void **novos_elementos = realloc(arr->elementos, nova_capacidade * sizeof(void *));
        if (novos_elementos == NULL) return false;
        arr->elementos = novos_elementos;
        arr->capacidade = nova_capacidade;
    }

    arr->elementos[arr->tamanho++] = elemento;
    return true;
}

void *array_dinamico_obter(ArrayDinamico arr, size_t indice) {
    if (arr == NULL || indice >= arr->tamanho) return NULL;
    return arr->elementos[indice];
}

size_t array_dinamico_tamanho(ArrayDinamico arr) {
    return arr != NULL ? arr->tamanho : 0;
}

void **array_dinamico_elementos(ArrayDinamico arr) {
    return arr != NULL ? arr->elementos : NULL;
}

void array_dinamico_ordenar(ArrayDinamico arr, int (*comparador)(const void *, const void *)) {
    if (arr == NULL || arr->tamanho < 2 || comparador == NULL) return;
    qsort(arr->elementos, arr->tamanho, sizeof(void *), comparador);
}
