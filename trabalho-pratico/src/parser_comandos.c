#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "parser_comandos.h"
#include "utilidades.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

struct comando {
    int id_query;
    bool variante_s;
    char **argumentos;
    size_t num_argumentos;
};

Comando comando_criar(const char *linha) {
    if (linha == NULL) return NULL;

    /* Ignora espaços iniciais */
    while (*linha != '\0' && isspace((unsigned char)*linha)) {
        linha++;
    }
    if (*linha == '\0') return NULL;

    char *copia = util_strdup(linha);
    if (copia == NULL) return NULL;

    /* Remove newlines finais */
    size_t len = strlen(copia);
    while (len > 0 && (copia[len - 1] == '\n' || copia[len - 1] == '\r' || isspace((unsigned char)copia[len - 1]))) {
        copia[--len] = '\0';
    }
    if (len == 0) {
        free(copia);
        return NULL;
    }

    Comando cmd = malloc(sizeof(struct comando));
    if (cmd == NULL) {
        free(copia);
        return NULL;
    }

    cmd->id_query = 0;
    cmd->variante_s = false;
    cmd->argumentos = NULL;
    cmd->num_argumentos = 0;

    /* Parse do primeiro token: <numero_query>[S] */
    char *cursor = copia;
    char *token = strsep(&cursor, " ");
    while (token != NULL && *token == '\0') {
        token = strsep(&cursor, " ");
    }

    if (token == NULL || *token == '\0') {
        free(copia);
        free(cmd);
        return NULL;
    }

    size_t tlen = strlen(token);
    if (tlen > 0 && (token[tlen - 1] == 'S' || token[tlen - 1] == 's')) {
        cmd->variante_s = true;
        token[tlen - 1] = '\0';
    }

    cmd->id_query = atoi(token);

    /* Aloca argumentos restantes */
    size_t capacidade_args = 4;
    cmd->argumentos = malloc(capacidade_args * sizeof(char *));
    if (cmd->argumentos == NULL) {
        free(copia);
        free(cmd);
        return NULL;
    }

    while (cursor != NULL) {
        char *arg = strsep(&cursor, " ");
        if (arg != NULL && *arg != '\0') {
            if (cmd->num_argumentos == capacidade_args) {
                capacidade_args *= 2;
                char **novos = realloc(cmd->argumentos, capacidade_args * sizeof(char *));
                if (novos == NULL) {
                    comando_destruir(cmd);
                    free(copia);
                    return NULL;
                }
                cmd->argumentos = novos;
            }
            cmd->argumentos[cmd->num_argumentos] = util_strdup(arg);
            if (cmd->argumentos[cmd->num_argumentos] == NULL) {
                comando_destruir(cmd);
                free(copia);
                return NULL;
            }
            cmd->num_argumentos++;
        }
    }

    free(copia);
    return cmd;
}

void comando_destruir(Comando cmd) {
    if (cmd == NULL) return;

    if (cmd->argumentos != NULL) {
        for (size_t i = 0; i < cmd->num_argumentos; i++) {
            free(cmd->argumentos[i]);
        }
        free(cmd->argumentos);
    }
    free(cmd);
}

int comando_get_id_query(Comando cmd) {
    return cmd != NULL ? cmd->id_query : 0;
}

bool comando_tem_variante_s(Comando cmd) {
    return cmd != NULL && cmd->variante_s;
}

char comando_get_separador(Comando cmd) {
    return (cmd != NULL && cmd->variante_s) ? '=' : ';';
}

size_t comando_get_num_argumentos(Comando cmd) {
    return cmd != NULL ? cmd->num_argumentos : 0;
}

const char *comando_get_argumento(Comando cmd, size_t indice) {
    if (cmd == NULL || indice >= cmd->num_argumentos) return NULL;
    return cmd->argumentos[indice];
}
