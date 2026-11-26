#include "utilidades.h"

#include <stdlib.h>
#include <string.h>

char *util_strdup(const char *texto) {
    if (texto == NULL) return NULL;

    size_t tamanho = strlen(texto) + 1U;
    char *copia = malloc(tamanho);
    if (copia != NULL) memcpy(copia, texto, tamanho);
    return copia;
}

bool util_streq(const char *esquerda, const char *direita) {
    return esquerda != NULL && direita != NULL && strcmp(esquerda, direita) == 0;
}
