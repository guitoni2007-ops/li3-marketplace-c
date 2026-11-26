# LI3 — Motor de Processamento e Consulta de Marketplace (Fase 1)

Projeto desenvolvido em **C11** no âmbito da unidade curricular de **Laboratórios de Informática III** (2º Ano — Engenharia Informática, Universidade do Minho).

## Arquitetura e Módulos

- **Entidades Opacas (`cliente`, `vendedor`, `produto`, `encomenda`, `linha_encomenda`):**
  - Tipos opacos com encapsulamento estrito, cópia profunda e alocação contígua em bloco único para minimizar fragmentação de memória.
- **Validação e Carregamento CSV (`validacao`, `carregador_csv`):**
  - Validação sintática e referencial em fluxo contínuo, com segregação de registos inválidos para ficheiros `*_errors.csv` e inversão de dependência por callbacks opacos (`CarregadorDestino`, `CarregadorEstatisticas`).
- **Estruturas de Dados e Catálogo (`estruturas`, `catalogo`):**
  - Tabela de dispersão com endereçamento aberto (*linear probing*), hash FNV-1a, potências de 2 com máscara de bits e chaves inline.
  - Agregação de métricas em tempo real durante a carga e pré-ordenação para consultas rápidas.
- **Comandos e Queries (`parser_comandos`, `escrita_resultados`, `queries`):**
  - Suporte a `Q1` (resumo de produto), `Q2` (top N produtos mais vendidos com filtro opcional de categoria) e `Q3` (detalhe de encomenda e respetivas linhas), incluindo variante `S` (`=`).
- **Executáveis:**
  - `programa-principal`: execução em lote sobre dataset e ficheiro de comandos.
  - `programa-testes`: validação linha a linha contra resultados esperados, medição de tempos (`clock_gettime`) e pico de memória (`getrusage`).

## Compilação e Testes

```bash
cd trabalho-pratico
make all
make test
make asan
```

## Autores (Grupo 34)

- Gil Abreu (`GilAbreuUM`)
- João Coelho (`jpacoelho2007-cmyk`)
- Guilherme Martins (`guitoni2007-ops`)
