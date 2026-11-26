CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -g -Iinclude
LDFLAGS :=

ENTIDADES_SRC := src/utilidades.c src/cliente.c src/vendedor.c src/produto.c src/encomenda.c src/linha_encomenda.c src/validacao.c src/carregador_csv.c
ENTIDADES_OBJ := $(ENTIDADES_SRC:.c=.o)

MODULOS_SRC := $(ENTIDADES_SRC) src/estruturas.c src/catalogo.c src/parser_comandos.c src/escrita_resultados.c src/queries.c
MODULOS_OBJ := $(MODULOS_SRC:.c=.o)

.PHONY: all clean test asan valgrind-entidades valgrind-entrada valgrind-queries verify-a verify-c

all: programa-principal programa-testes

programa-principal: src/programa_principal.o $(MODULOS_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

programa-testes: src/programa_testes.o $(MODULOS_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

tests/test_entidades: tests/test_entidades.o $(ENTIDADES_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

tests/test_entrada: tests/test_entrada.o $(ENTIDADES_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

tests/test_queries: tests/test_queries.o $(MODULOS_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

test: tests/test_entidades tests/test_entrada tests/test_queries
	./tests/test_entidades
	./tests/test_entrada
	./tests/test_queries

asan:
	$(MAKE) clean
	$(MAKE) test CFLAGS='-std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g -fsanitize=address -fno-omit-frame-pointer -Iinclude' LDFLAGS='-fsanitize=address'

valgrind-entidades: tests/test_entidades
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./tests/test_entidades

valgrind-entrada: tests/test_entrada
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./tests/test_entrada

valgrind-queries: tests/test_queries
	valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./tests/test_queries

verify-a: test
	@printf '\n=== Gil Abreu: entidades opacas e cópias profundas — OK ===\n'
	@printf '%s\n' 'Headers: include/{cliente,vendedor,produto,encomenda,linha_encomenda}.h'
	@printf '%s\n' 'Implementações: src/{cliente,vendedor,produto,encomenda,linha_encomenda}.c'

verify-c: test
	@printf '\n=== Guilherme Martins: catálogo, gestores, parser, queries e executáveis — OK ===\n'
	@printf '%s\n' 'Headers: include/{estruturas,catalogo,parser_comandos,escrita_resultados,queries}.h'
	@printf '%s\n' 'Implementações: src/{estruturas,catalogo,parser_comandos,escrita_resultados,queries,programa_principal,programa_testes}.c'

clean:
	rm -f src/*.o tests/*.o tests/test_entidades tests/test_entrada tests/test_queries programa-principal programa-testes
