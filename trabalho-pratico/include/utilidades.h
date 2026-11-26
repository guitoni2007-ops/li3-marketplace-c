#ifndef UTILIDADES_H
#define UTILIDADES_H

#include <stdbool.h>

/** @brief Cria uma cópia alocada de uma string. */
char *util_strdup(const char *texto);

/** @brief Compara duas strings não nulas. */
bool util_streq(const char *esquerda, const char *direita);

#endif
