#define _POSIX_C_SOURCE 200809L

#include "carregador_csv.h"
#include "catalogo.h"
#include "escrita_resultados.h"
#include "parser_comandos.h"
#include "queries.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>

static double diferenca_tempo_ms(struct timespec inicio, struct timespec fim) {
    return (double)(fim.tv_sec - inicio.tv_sec) * 1000.0 +
           (double)(fim.tv_nsec - inicio.tv_nsec) / 1000000.0;
}

static double diferenca_tempo_s(struct timespec inicio, struct timespec fim) {
    return (double)(fim.tv_sec - inicio.tv_sec) +
           (double)(fim.tv_nsec - inicio.tv_nsec) / 1000000000.0;
}

static bool comparar_ficheiros(const char *caminho_obtido, const char *caminho_esperado, size_t *primeira_linha_diferente) {
    FILE *f_obt = fopen(caminho_obtido, "r");
    FILE *f_esp = fopen(caminho_esperado, "r");

    if (f_obt == NULL || f_esp == NULL) {
        if (f_obt != NULL) fclose(f_obt);
        if (f_esp != NULL) fclose(f_esp);
        *primeira_linha_diferente = 1;
        return false;
    }

    char *linha_obt = NULL;
    char *linha_esp = NULL;
    size_t cap_obt = 0, cap_esp = 0;
    ssize_t lidos_obt, lidos_esp;
    size_t num_linha = 1;
    bool iguais = true;

    while (true) {
        lidos_obt = getline(&linha_obt, &cap_obt, f_obt);
        lidos_esp = getline(&linha_esp, &cap_esp, f_esp);

        if (lidos_obt == -1 && lidos_esp == -1) {
            break;
        }

        if (lidos_obt == -1 || lidos_esp == -1 || strcmp(linha_obt, linha_esp) != 0) {
            iguais = false;
            *primeira_linha_diferente = num_linha;
            break;
        }

        num_linha++;
    }

    free(linha_obt);
    free(linha_esp);
    fclose(f_obt);
    fclose(f_esp);
    return iguais;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <diretoria-dataset> <ficheiro-comandos> <diretoria-esperados>\n", argv[0]);
        return 1;
    }

    struct timespec inicio_total, fim_total;
    clock_gettime(CLOCK_REALTIME, &inicio_total);

    const char *diretoria_dataset = argv[1];
    const char *ficheiro_comandos = argv[2];
    const char *diretoria_esperados = argv[3];
    const char *diretoria_resultados = "resultados";

    mkdir(diretoria_resultados, 0777);

    Catalogo catalogo = catalogo_criar();
    if (catalogo == NULL) {
        fprintf(stderr, "Erro ao criar catalogo.\n");
        return 1;
    }

    CarregadorDestino destino = catalogo_obter_destino(catalogo);
    char erro[512] = {0};

    bool carregou = carregador_csv_carregar(diretoria_dataset, diretoria_resultados, destino, NULL, erro, sizeof(erro));
    carregador_destino_destruir(destino);
    if (!carregou) {
        fprintf(stderr, "Erro ao carregar dataset: %s\n", erro);
        catalogo_destruir(catalogo);
        return 1;
    }

    catalogo_preparar_consultas(catalogo);

    FILE *f_cmd = fopen(ficheiro_comandos, "r");
    if (f_cmd == NULL) {
        fprintf(stderr, "Erro ao abrir ficheiro de comandos: %s\n", ficheiro_comandos);
        catalogo_destruir(catalogo);
        return 1;
    }

    size_t total_q[4] = {0};
    size_t ok_q[4] = {0};
    double tempo_q[4] = {0.0};

    char buffer_discrepancias[8192] = {0};
    size_t tam_discrepancias = 0;

    char *linha = NULL;
    size_t cap = 0;
    ssize_t lidos;
    int num_comando = 1;

    while ((lidos = getline(&linha, &cap, f_cmd)) != -1) {
        Comando cmd = comando_criar(linha);
        if (cmd == NULL) continue;

        int q_id = comando_get_id_query(cmd);
        struct timespec cmd_inicio, cmd_fim;

        clock_gettime(CLOCK_REALTIME, &cmd_inicio);
        query_executar(catalogo, cmd, diretoria_resultados, num_comando);
        clock_gettime(CLOCK_REALTIME, &cmd_fim);

        double duracao_ms = diferenca_tempo_ms(cmd_inicio, cmd_fim);

        if (q_id >= 1 && q_id <= 3) {
            total_q[q_id]++;
            tempo_q[q_id] += duracao_ms;
        }

        char caminho_obtido[512];
        char caminho_esperado[512];
        snprintf(caminho_obtido, sizeof(caminho_obtido), "%s/command%d_output.txt", diretoria_resultados, num_comando);
        snprintf(caminho_esperado, sizeof(caminho_esperado), "%s/command%d_output.txt", diretoria_esperados, num_comando);

        size_t primeira_dif = 0;
        if (comparar_ficheiros(caminho_obtido, caminho_esperado, &primeira_dif)) {
            if (q_id >= 1 && q_id <= 3) {
                ok_q[q_id]++;
            }
        } else {
            char linha_disc[256];
            int n = snprintf(linha_disc, sizeof(linha_disc),
                             "Discrepância na query %d: linha %zu de \"resultados/command%d_output.txt\"\n",
                             num_comando, primeira_dif, num_comando);
            if (n > 0 && tam_discrepancias + (size_t)n < sizeof(buffer_discrepancias)) {
                strcat(buffer_discrepancias, linha_disc);
                tam_discrepancias += (size_t)n;
            }
        }

        comando_destruir(cmd);
        num_comando++;
    }

    free(linha);
    fclose(f_cmd);

    clock_gettime(CLOCK_REALTIME, &fim_total);
    double tempo_total_s = diferenca_tempo_s(inicio_total, fim_total);

    struct rusage r_usage;
    getrusage(RUSAGE_SELF, &r_usage);
    long memoria_kb = r_usage.ru_maxrss;

    double media_q1 = total_q[1] > 0 ? (tempo_q[1] / (double)total_q[1]) : 0.0;
    double media_q2 = total_q[2] > 0 ? (tempo_q[2] / (double)total_q[2]) : 0.0;
    double media_q3 = total_q[3] > 0 ? (tempo_q[3] / (double)total_q[3]) : 0.0;

    escrita_relatorio_testes(total_q[1], ok_q[1],
                            total_q[2], ok_q[2],
                            total_q[3], ok_q[3],
                            buffer_discrepancias,
                            memoria_kb,
                            media_q1, media_q2, media_q3,
                            tempo_total_s);

    catalogo_destruir(catalogo);
    return 0;
}
