#include "validacao.h"

#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static bool campos_presentes(const char *const campos[], size_t numero_campos) {
    if (campos == NULL) return false;
    for (size_t i = 0; i < numero_campos; i++) {
        if (campos[i] == NULL) return false;
    }
    return true;
}

bool validar_id(const char *texto, char prefixo) {
    if (texto == NULL || texto[0] != prefixo || !isdigit((unsigned char)texto[1])) return false;

    for (const char *caracter = texto + 2; *caracter != '\0'; caracter++) {
        if (!isdigit((unsigned char)*caracter)) return false;
    }
    return true;
}

bool validar_data(const char *texto) {
    if (texto == NULL) return false;
    for (int i = 0; i < 4; i++) {
        if (!isdigit((unsigned char)texto[i])) return false;
    }
    if (texto[4] != '-') return false;
    if (!isdigit((unsigned char)texto[5]) || !isdigit((unsigned char)texto[6])) return false;
    if (texto[7] != '-') return false;
    if (!isdigit((unsigned char)texto[8]) || !isdigit((unsigned char)texto[9])) return false;
    if (texto[10] != '\0') return false;

    int mes = (texto[5] - '0') * 10 + (texto[6] - '0');
    int dia = (texto[8] - '0') * 10 + (texto[9] - '0');
    return mes >= 1 && mes <= 12 && dia >= 1 && dia <= 31;
}

bool validar_preco(const char *texto, double *preco) {
    if (texto == NULL || texto[0] == '\0') return false;

    size_t i = 0;
    double inteiro = 0.0;
    while (isdigit((unsigned char)texto[i])) {
        inteiro = inteiro * 10.0 + (texto[i] - '0');
        i++;
    }
    if (i == 0) return false;

    double fracao = 0.0;
    if (texto[i] == '.') {
        i++;
        size_t casas = 0;
        while (isdigit((unsigned char)texto[i])) {
            casas++;
            if (casas == 1) fracao += (texto[i] - '0') * 10.0;
            else if (casas == 2) fracao += (texto[i] - '0');
            i++;
        }
        if (casas == 0 || casas > 2) return false;
        fracao /= 100.0;
    }
    if (texto[i] != '\0') return false;

    if (preco != NULL) *preco = inteiro + fracao;
    return true;
}

bool validar_quantidade(const char *texto, unsigned int *quantidade) {
    if (texto == NULL || texto[0] < '1' || texto[0] > '9') return false;

    unsigned long valor = (unsigned char)(texto[0] - '0');
    for (const char *caracter = texto + 1; *caracter != '\0'; caracter++) {
        if (!isdigit((unsigned char)*caracter)) return false;
        valor = valor * 10 + (*caracter - '0');
        if (valor > UINT_MAX) return false;
    }

    if (quantidade != NULL) *quantidade = (unsigned int)valor;
    return true;
}

bool validar_nome(const char *texto) {
    return texto != NULL && texto[0] != '\0' && strchr(texto, ';') == NULL;
}

bool validar_token(const char *texto) {
    if (texto == NULL || texto[0] == '\0' || strchr(texto, ';') != NULL) return false;
    return strchr(texto, ' ') == NULL;
}

bool validar_cliente_csv(const char *const campos[4]) {
    return campos_presentes(campos, 4) && validar_id(campos[0], 'C') &&
           validar_nome(campos[1]) &&
           validar_token(campos[2]) && validar_data(campos[3]);
}

bool validar_vendedor_csv(const char *const campos[4]) {
    return campos_presentes(campos, 4) && validar_id(campos[0], 'V') &&
           validar_nome(campos[1]) &&
           validar_token(campos[2]) && validar_data(campos[3]);
}

bool validar_produto_csv(const char *const campos[6], ValidacaoExisteId vendedor_existe,
                         void *contexto) {
    if (!campos_presentes(campos, 6) || vendedor_existe == NULL) return false;
    return validar_id(campos[0], 'P') && validar_nome(campos[1]) && validar_token(campos[2]) &&
           validar_preco(campos[3], NULL) && validar_id(campos[4], 'V') &&
           (strcmp(campos[5], "ativo") == 0 || strcmp(campos[5], "descontinuado") == 0) &&
           vendedor_existe(contexto, campos[4]);
}

bool validar_encomenda_csv(const char *const campos[4], ValidacaoExisteId cliente_existe,
                           void *contexto) {
    if (!campos_presentes(campos, 4) || cliente_existe == NULL) return false;
    return validar_id(campos[0], 'O') && validar_id(campos[1], 'C') &&
           validar_data(campos[2]) &&
           (strcmp(campos[3], "paga") == 0 || strcmp(campos[3], "enviada") == 0 ||
            strcmp(campos[3], "entregue") == 0 || strcmp(campos[3], "cancelada") == 0) &&
           cliente_existe(contexto, campos[1]);
}

bool validar_linha_encomenda_csv(const char *const campos[4],
                                 ValidacaoExisteId encomenda_existe,
                                 ValidacaoExisteId produto_existe, void *contexto) {
    if (!campos_presentes(campos, 4) || encomenda_existe == NULL ||
        produto_existe == NULL) {
        return false;
    }
    return validar_id(campos[0], 'O') && validar_id(campos[1], 'P') &&
           validar_quantidade(campos[2], NULL) && validar_preco(campos[3], NULL) &&
           encomenda_existe(contexto, campos[0]) && produto_existe(contexto, campos[1]);
}
