#define _POSIX_C_SOURCE 200809L

#include "escrita_resultados.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

FILE *escrita_abrir_ficheiro_comando(const char *diretorio_resultados, int num_comando) {
    if (diretorio_resultados == NULL || num_comando <= 0) return NULL;

    mkdir(diretorio_resultados, 0777);

    char caminho[512];
    int n = snprintf(caminho, sizeof(caminho), "%s/command%d_output.txt", diretorio_resultados, num_comando);
    if (n < 0 || (size_t)n >= sizeof(caminho)) return NULL;

    return fopen(caminho, "w");
}

void escrita_fechar_ficheiro(FILE *f) {
    if (f != NULL) {
        fclose(f);
    }
}

void escrita_resultado_vazio(FILE *f) {
    if (f != NULL) {
        fputc('\n', f);
    }
}

void escrita_resultado_q1(FILE *f, char separador, const char *nome, const char *categoria,
                          double preco_atual, const char *estado, const char *vendedor,
                          unsigned int unidades, double receita) {
    if (f == NULL) return;
    fprintf(f, "%s%c%s%c%.2f%c%s%c%s%c%u%c%.2f\n",
            nome ? nome : "", separador,
            categoria ? categoria : "", separador,
            preco_atual, separador,
            estado ? estado : "", separador,
            vendedor ? vendedor : "", separador,
            unidades, separador,
            receita);
}

void escrita_resultado_q2_linha(FILE *f, char separador, const char *nome,
                                const char *categoria, unsigned int unidades, double receita) {
    if (f == NULL) return;
    fprintf(f, "%s%c%s%c%u%c%.2f\n",
            nome ? nome : "", separador,
            categoria ? categoria : "", separador,
            unidades, separador,
            receita);
}

void escrita_resultado_q3_cabecalho(FILE *f, char separador, const char *nome_cliente,
                                    const char *data, const char *estado, double total_encomenda) {
    if (f == NULL) return;
    fprintf(f, "%s%c%s%c%s%c%.2f\n",
            nome_cliente ? nome_cliente : "", separador,
            data ? data : "", separador,
            estado ? estado : "", separador,
            total_encomenda);
}

void escrita_resultado_q3_linha(FILE *f, char separador, const char *id_produto,
                                const char *nome_produto, unsigned int quantidade,
                                double preco_unitario, double subtotal) {
    if (f == NULL) return;
    fprintf(f, "%s%c%s%c%u%c%.2f%c%.2f\n",
            id_produto ? id_produto : "", separador,
            nome_produto ? nome_produto : "", separador,
            quantidade, separador,
            preco_unitario, separador,
            subtotal);
}

void escrita_relatorio_testes(size_t total_q1, size_t ok_q1,
                              size_t total_q2, size_t ok_q2,
                              size_t total_q3, size_t ok_q3,
                              const char *discrepancias,
                              long memoria_kb,
                              double tempo_q1_ms, double tempo_q2_ms, double tempo_q3_ms,
                              double tempo_total_s) {
    if (total_q1 > 0) {
        printf("Q1: %zu de %zu testes %s\n", ok_q1, total_q1, ok_q1 == total_q1 ? "ok!" : "ok");
    }
    if (total_q2 > 0) {
        printf("Q2: %zu de %zu testes %s\n", ok_q2, total_q2, ok_q2 == total_q2 ? "ok!" : "ok");
    }
    if (total_q3 > 0) {
        printf("Q3: %zu de %zu testes %s\n", ok_q3, total_q3, ok_q3 == total_q3 ? "ok!" : "ok");
    }

    if (discrepancias != NULL && *discrepancias != '\0') {
        printf("%s", discrepancias);
    }

    if (memoria_kb >= 1024) {
        printf("Memória utilizada: %ldMB\n", memoria_kb / 1024);
    } else {
        printf("Memória utilizada: %ldKB\n", memoria_kb);
    }

    printf("Tempos de execução:\n");
    if (total_q1 > 0) printf("Q1: %.1f ms\n", tempo_q1_ms);
    if (total_q2 > 0) printf("Q2: %.1f ms\n", tempo_q2_ms);
    if (total_q3 > 0) printf("Q3: %.1f ms\n", tempo_q3_ms);
    printf("Tempo total: %.2fs\n", tempo_total_s);
}
