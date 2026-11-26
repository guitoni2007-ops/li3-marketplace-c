# LI3 — Motor de Processamento e Consulta de Marketplace (Fase 1)

Projeto desenvolvido em **C11** no âmbito da unidade curricular de **Laboratórios de Informática III** (2º Ano — Engenharia Informática, Universidade do Minho).

O sistema processa, valida e indexa grandes volumes de dados provenientes de ficheiros CSV (`clientes`, `vendedores`, `produtos`, `encomendas` e `linhas_encomenda`), respondendo a consultas analíticas com foco em baixo consumo de memória, encapsulamento estrito e elevado desempenho.

---

## Estrutura do Projeto

```text
trabalho-pratico/
├── include/                  # Ficheiros de cabeçalho (.h) com tipos opacos
├── src/                      # Implementações (.c), main principal e main de testes
├── tests/                    # Testes unitários e funcionais (entidades, entrada, queries)
├── exemplo/                  # Dataset mínimo de exemplo, input.txt e resultados esperados
├── resultados/               # Diretoria onde são gravados os outputs (commandN_output.txt e *_errors.csv)
├── resultados-esperados/     # Diretoria para datasets/resultados de referência externos
└── Makefile                  # Compilação rigorosa (-std=c11 -Wall -Wextra -Wpedantic -Werror -O2)
```

---

## Arquitetura e Decisões Técnicas

- **Encapsulamento Estrito (Tipos Opacos):** Todos os módulos expõem apenas ponteiros incompletos nos ficheiros `.h` (`Cliente`, `Vendedor`, `Produto`, `Encomenda`, `LinhaEncomenda`, `Catalogo`, `TabelaHash`, `ArrayDinamico`, `Comando`, `CarregadorDestino`, `CarregadorEstatisticas`), ocultando a representação interna.
- **Alocação Contígua em Memória:** Cada entidade é alocada num único bloco na *heap* (`sizeof(struct)` + strings contíguas via `memcpy`), reduzindo drasticamente a fragmentação e o *overhead* de metadados do alocador.
- **Tabela de Dispersão com Endereçamento Aberto:** Implementação própria de `TabelaHash` com *linear probing*, função de dispersão FNV-1a (32 bits), capacidades em potências de 2 com máscara de bits (`h & (cap - 1)`), fator de carga de 70% e chaves *inline* de até 18 caracteres sem alocação dinâmica.
- **Inversão de Dependências no Carregamento:** O módulo `carregador_csv` comunica com o catálogo exclusivamente através de *callbacks* (`CarregadorDestino`), mantendo baixo acoplamento.
- **Pré-cálculo e Cache de Localidade:** As agregações de vendas são atualizadas em tempo real durante o carregamento, com cache do último registo de encomenda acedido, e os produtos são pré-ordenados uma única vez em `catalogo_preparar_consultas`.

---

## Compilação

Dentro da pasta `trabalho-pratico`:

```bash
cd trabalho-pratico
make clean && make all
```

Isto gera os dois executáveis principais:
- `programa-principal`
- `programa-testes`

---

## Como Executar

### 1. Modo Normal (`programa-principal`)

Executa o carregamento completo do dataset, valida os dados (gerando `*_errors.csv` na pasta `resultados/`) e responde a todos os comandos do ficheiro de entrada, gravando os ficheiros `resultados/command1_output.txt`, `resultados/command2_output.txt`, etc.

```bash
cd trabalho-pratico
./programa-principal <diretoria-dataset> <ficheiro-comandos>
```

**Exemplo pronto a correr (incluído no repositório):**
```bash
./programa-principal exemplo/dataset exemplo/input.txt
```

---

### 2. Modo de Avaliação e Benchmarking (`programa-testes`)

O `programa-testes` executa todo o fluxo do sistema, compara cada ficheiro gerado linha a linha com os ficheiros de referência fornecidos pelos docentes, mede o tempo médio de cada tipo de query (`clock_gettime`) e reporta o pico máximo de memória RAM residente utilizada (`getrusage`).

#### Correr diretamente com o exemplo incluído
```bash
cd trabalho-pratico
./programa-testes exemplo/dataset exemplo/input.txt exemplo/resultados-esperados
```

#### Preparar os Datasets Completos da UC (opcional)
Caso tenhas os ficheiros comprimidos fornecidos na pasta `resultados-esperados/` (ou noutra diretoria), extrai-os para a estrutura esperada:

```bash
cd trabalho-pratico
mkdir -p datasets

# Extrair os datasets (ex.: com-erros e sem-erros)
unzip -o "resultados-esperados/com-erros(1)(1).zip" -d datasets/
unzip -o "resultados-esperados/sem-erros(1).zip" -d datasets/

# Extrair os resultados esperados
unzip -o "resultados-esperados/resultados(1).zip" -d ./
```

#### Correr o `programa-testes`

**Com o dataset `com-erros` (comparação completa contra `resultados-com-erros/`):**
```bash
cd trabalho-pratico
./programa-testes datasets/com-erros "resultados-esperados/input(1).txt" resultados-com-erros
```

Saída típica obtida:
```text
Q1: 10 de 10 testes ok!
Q2: 10 de 10 testes ok!
Q3: 10 de 10 testes ok!
Memória utilizada: 1671MB
Tempos de execução:
Q1: 0.0 ms
Q2: 27.7 ms
Q3: 0.0 ms
Tempo total: 5.79s
```

**Com o dataset `sem-erros` (medição de tempo/memória sobre dataset limpo):**
```bash
cd trabalho-pratico
./programa-testes datasets/sem-erros "resultados-esperados/input(1).txt" resultados-com-erros
```
*(Nota: quando não existem ficheiros de referência específicos para o dataset `sem-erros`, o programa reporta eventuais diferenças face a `resultados-com-erros`, permitindo igualmente medir o tempo total e a memória consumida).*

---

## Testes Unitários e Verificação de Memória

O `Makefile` disponibiliza alvos dedicados para validar a corretude funcional e a ausência de fugas de memória (*memory leaks*):

```bash
cd trabalho-pratico

# Correr toda a suíte de testes unitários (entidades, entrada/carregador, queries)
make test

# Compilar e correr todos os testes com AddressSanitizer (-fsanitize=address)
make asan

# Correr cada suíte de testes sob o Valgrind
make valgrind-entidades
make valgrind-entrada
make valgrind-queries

# Verificação modular por elemento
make verify-a
make verify-c
```

---

## Consultas Suportadas

| Query | Sintaxe | Descrição |
| :--- | :--- | :--- |
| **Q1** | `1 <id_produto>` | Devolve resumo do produto (nome, categoria, preço, estado, vendedor, unidades vendidas e receita gerada). |
| **Q2** | `2 <N> [categoria]` | Lista os *N* produtos mais vendidos (ordenados por unidades vendidas descendente e ID ascendente), com filtro opcional por categoria. |
| **Q3** | `3 <id_encomenda>` | Devolve os dados da encomenda, nome do cliente, total faturado e todas as linhas ordenadas por ID de produto ascendente. |

> **Variante `S`:** Prefixar o comando com `S` (ex.: `1S`, `2S`, `3S`) altera o carácter separador dos campos de saída de `;` para `=`.

---

## Autores (Grupo 34)

- **Gil Abreu** ([GilAbreuUM](https://github.com/GilAbreuUM))
- **João Coelho** ([jpacoelho2007-cmyk](https://github.com/jpacoelho2007-cmyk)) 
- **Guilherme Martins** ([guitoni2007-ops](https://github.com/guitoni2007-ops)) 
