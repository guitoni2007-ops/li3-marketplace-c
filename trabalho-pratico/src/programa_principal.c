#define _POSIX_C_SOURCE 200809L

#include "carregador_csv.h"
#include "catalogo.h"
#include "parser_comandos.h"
#include "queries.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <diretoria-dataset> <ficheiro-comandos>\n", argv[0]);
        return 1;
    }

    const char *diretoria_dataset = argv[1];
    const char *ficheiro_comandos = argv[2];
    const char *diretoria_resultados = "resultados";

    mkdir(diretoria_resultados, 0777);

    Catalogo catalogo = catalogo_criar();
    if (catalogo == NULL) {
        fprintf(stderr, "Erro: falha ao inicializar o catalogo.\n");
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

    char *linha = NULL;
    size_t cap = 0;
    ssize_t lidos;
    int num_comando = 1;

    while ((lidos = getline(&linha, &cap, f_cmd)) != -1) {
        Comando cmd = comando_criar(linha);
        if (cmd != NULL) {
            query_executar(catalogo, cmd, diretoria_resultados, num_comando);
            comando_destruir(cmd);
            num_comando++;
        }
    }

    free(linha);
    fclose(f_cmd);
    catalogo_destruir(catalogo);

    return 0;
}
