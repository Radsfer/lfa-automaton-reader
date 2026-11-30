# Documentação técnica — Manipulador de Autômatos Finitos em C

Esta documentação descreve a implementação deste projeto: arquitetura,
estruturas de dados, fluxo de execução, parser, operações, exportação,
interfaces, tratamento de erros, portabilidade e rastreabilidade dos
requisitos. Os algoritmos estão detalhados em
[ALGORITMOS.md](ALGORITMOS.md); os casos testados, em [TESTES.md](TESTES.md).

## Integrantes

- Luiza Magalhães Miranda
- Rafael Adolfo Silva Ferreira

## 1. Objetivo e escopo

O programa lê um arquivo JSON com um ou dois autômatos finitos:

- `automato1` (obrigatório);
- `automato2` (opcional; obrigatório nas operações 6, 7 e 8);
- `descricao` (opcional por autômato; metadado textual).

E oferece:

1. conversão de multiestado inicial para AFN-λ;
2. conversão de AFN-λ para AFN;
3. conversão de AFN para AFD;
4. minimização de AFD;
5. teste de palavras;
6. união de dois AFDs;
7. interseção de dois AFDs;
8. diferença L1 − L2;
9. complemento de um AFD;
10. gravação do resultado em JSON;
11. exportação dos AFs atuais (com `descricao`, quando presente).

O formato de entrada e saída segue o SRS do trabalho; o campo `descricao` foi
incorporado como requisito adicional (REQ-FUNC-015).

## 2. Arquitetura

O código é dividido em módulos pequenos, com uma responsabilidade principal
cada:

| Arquivo | Responsabilidade |
|---|---|
| `src/tipos.h` | tipos dinâmicos (`StrVec`, `IndexVec`, `Transition`, `TransVec`, `Automaton`) e enum de operação binária |
| `src/utilidades.c/.h` | memória, vetores, autômato, fecho-λ, movimentos, validação, impressão |
| `src/leitorjson.c/.h` | leitura do arquivo, scanner JSON, parser da estrutura do SRS, validação e construção do `Automaton` |
| `src/escritorjson.c/.h` | serialização JSON do resultado de operação |
| `src/escritortxt.c/.h` | exportação TXT e resultado `.txt`, com `descricao` |
| `src/simulador.c/.h` | teste de palavras e validação de símbolos |
| `src/conversores.c/.h` | operações 1–9 (fecho, subconjuntos, minimização, produto, complemento) |
| `src/main.c` | menu, CLI, cadeia, opção 5 e exportação |

O `Makefile` compila todos os módulos com `-std=c11 -Wall -Wextra -Wpedantic`
e gera `src/automatos`. Não há dependência externa.

### 2.1 Estruturas de dados

```c
typedef struct { char **items; size_t count, cap; } StrVec;
typedef struct { size_t *items; size_t count, cap; } IndexVec;

typedef struct {
    size_t origin;      /* índice em states */
    char *symbol;       /* nome do símbolo, ou "λ" */
    IndexVec dests;     /* índices em states */
} Transition;

typedef struct {
    Transition *items;
    size_t count, cap;
} TransVec;

typedef struct {
    StrVec alphabet;    /* nomes dos símbolos */
    StrVec states;      /* nomes dos estados */
    IndexVec initials;  /* índices em states */
    IndexVec finals;    /* índices em states */
    TransVec transitions;
    char *description;  /* campo opcional "descricao" */
} Automaton;
```

Decisões:

- **Estados e símbolos são strings** (`StrVec`), preservando nomes como
  `Q0`, `q,0` e `,`;
- **Transições usam índices** de estado e o **nome do símbolo**, para permitir
  `λ` (que não pertence ao alfabeto) sem um índice artificial;
- uma transição é **agrupada** por `(origem, símbolo)` e contém vários
  destinos, o que atende AFN/AFN-λ e simplifica a saída em triplas;
- `initials`/`finals` são índices, não nomes, para evitar comparações
  repetidas nas operações;
- todos os vetores crescem com `realloc`; não há limite fixo de 50 estados
  no produto;
- a memória é liberada em `automaton_free`, `strvec_free`, `indexvec_free` e
  `transvec_free`; os testes rodam com ASan/UBSan.

## 3. Fluxo de execução

```text
arquivo JSON
   │
   ▼
leitorjson.c
   ├─ read_file: lê bytes, remove BOM UTF-8, recusa UTF-16/32, recusa vazio
   ├─ scanner: strings/escapes, números, arrays, objetos, linha/coluna
   ├─ parse_document: automato1/automato2 e aliases do formato plano
   ├─ build_automaton: valida campos e converte nomes → índices
   └─ automaton_validate: estados, iniciais/finais, transições e símbolos
   │
   ▼
main.c: carrega a1 (e a2, se houver)
   │
   ▼
aplicar_operacao (conversores.c)
   ├─ 1 multi → AFN-λ
   ├─ 2 AFN-λ → AFN
   ├─ 3 AFN → AFD
   ├─ 4 garantir AFD + minimizar
   ├─ 6–8 garantir AFDs + produto
   ├─ 9 garantir AFD + complemento
   └─ 5 simulador.c (teste de palavras)
   │
   ▼
escritorjson.c
   └─ salvar_automato_json: resultado plano de 5 campos
escritortxt.c
   ├─ salvar_automato_txt: resultado de operação em TXT
   ├─ salvar_automata_txt: exportação -e com um ou dois autômatos
   └─ salvar_originais_resultado_txt: menu E “originais + resultado”
```

No menu, o resultado de uma transformação substitui o autômato atual, o que
permite encadear operações. No CLI `-c`, a cadeia é aplicada sobre o mesmo
autômato, lendo o JSON uma única vez.

## 4. Leitura e validação do JSON

### 4.1 Formatos aceitos

1. **Formato do SRS**:

```json
{
  "automato1": { "alfabeto": [...], "estados": [...], ... },
  "automato2": { ... }
}
```

2. **Formato plano/legado** (sem `automato1`):

```json
{
  "alfabeto": [...],
  "estados": [...],
  "estadosI": [...],
  "estadosF": [...],
  "transicoes": [...]
}
```

- `automato2` pode vir como `{}` ou com apenas chaves desconhecidas: é
  tratado como ausente.
- `estados_iniciais`/`estados_finais` e `estadosI`/`estadosF` são aceitos;
  `alfabeto`/`alfabet0` também.
- transições podem ser arrays `[origem, destino, símbolo]` ou objetos
  `{"origem": ..., "destino": ..., "simbolo": ...}`.
- chaves desconhecidas são ignoradas; `palavras_teste` é um exemplo.
- **`descricao`** (string) é reconhecida em cada autômato e armazenada; não
  entra na validação semântica.

### 4.2 Strings e escapes

O parser implementa strings JSON com `\"`, `\\`, `\/`, `\b`, `\f`, `\n`,
`\r`, `\t` e `\uXXXX` (incluindo pares substitutos) convertidos para UTF-8.
Isso permite nomes/símbolos como `ε`, `"q,0"` e `","`.

### 4.3 Validação

`build_automaton` e `automaton_validate` verificam:

- campos obrigatórios: `alfabeto`, `estados`, `estados_iniciais`,
  `estados_finais`, `transicoes`;
- estado inicial/final existente em `estados`;
- origem e destino de cada transição existentes;
- símbolo da transição no alfabeto, ou lambda (`λ`; `&`, `ε`, `epsilon`, `eps` e `lambda` são aliases);
- lambda/aliases são reservados e não podem estar em `alfabeto`;
- chaves duplicadas conhecidas são recusadas;
- pelo menos um estado inicial;
- estados/símbolos não vazios;
- limites de memória do sistema (sem limite fixo de estados).

Mensagens citam o campo, o índice da transição e os valores; erros de sintaxe
citam linha/coluna. Casos de transição com a ordem trocada recebem uma
mensagem específica com “2ª posição”.

### 4.4 `descricao`

O fluxo do campo é:

```text
parse_string("descricao") → RawAutomaton.description
build_automaton          → Automaton.description
operações                → propagam a descrição para o resultado
automaton_print          → imprime "Descrição: ..." no console
salvar_automata_txt      → imprime "Descrição: ..." no TXT
salvar_automato_json     → NÃO inclui "descricao" (5 campos do SRS)
```

A descrição é um metadado: não entra na semântica, mas é **propagada** para o
resultado das operações e **impressa** no console e no TXT (seja exportação
`E`/`-e`, seja resultado de operação com caminho `.txt`). O JSON de operação
continua com os cinco campos do SRS.

## 5. Operações

As operações são implementadas em `conversores.c`:

| Op. | Função | Entrada | Resultado |
|---|---|---|---|
| 1 | `automato_multi_para_afne` | AFN com ≥2 iniciais | AFN-λ com um novo inicial e `λ` para cada inicial antigo |
| 2 | `automato_afne_para_afn` | AFN-λ ou AFN sem λ | AFN sem `λ`; sem λ, cópia equivalente |
| 3 | `automato_afn_para_afd` | AFN sem `λ` | AFD por subconjuntos, estados alcançáveis e `∅` quando falta transição |
| 4 | `automato_minimizar` | AFD | AFD mínimo (inalcançáveis removidos + estados equivalentes unidos) |
| 6 | `automato_produto` | dois AFDs | AFD da união |
| 7 | `automato_produto` | dois AFDs | AFD da interseção |
| 8 | `automato_produto` | dois AFDs | AFD da diferença L1 − L2 |
| 9 | `automato_complemento` | AFD | AFD completo com finais invertidos |

Antes das operações 4 e 6–9, `automato_garantir_afd` converte λ/AFN para AFD
quando necessário. A operação 1 exige 2 ou mais iniciais. A operação 2 é
idempotente: se o autômato já é um AFN sem λ, devolve uma cópia equivalente em
vez de erro. A operação 3 exige ausência de λ.

O produto usa a **união dos alfabetos**; símbolos ausentes em um dos AFDs são
tratados pelo estado de erro `∅` da completação. O complemento é relativo ao
alfabeto do autômato de entrada.

A descrição detalhada, incluindo complexidade e argumentos de corretude, está
em [ALGORITMOS.md](ALGORITMOS.md).

## 6. Teste de palavras

`simulador.c` implementa:

- `automato_aceita`: conjunto de estados atuais, fecho-λ inicial, `move` por
  caractere e fecho-λ após cada movimento; aceita se o conjunto final contém
  um estado final;
- `palavra_valida`: verifica se cada caractere da palavra é um símbolo de um
  caractere do alfabeto; retorna a lista de símbolos inválidos.

A palavra vazia é representada por string vazia; o CLI/menu aceitam `λ` ou
`<vazio>`. O TXT tem uma palavra por linha, ignora linhas vazias, remove BOM
UTF-8 e recusa UTF-16/32. `ε` é apenas alias de transição lambda na entrada;
não é marcador de palavra vazia. A vírgula é caractere literal, não separador;
o número exibido é a linha física.

Com dois autômatos carregados, a opção 5 do menu pergunta qual usar:

```text
1 - automato1 atual/resultado
2 - automato2 original
3 - automato1 original
```

A opção 3 usa a cópia do automato1 guardada no carregamento; depois de uma
operação, ela continua sendo o autômato de entrada, enquanto a opção 1 é o
resultado.

## 7. Gravação e exportação

### 7.1 Resultado de operação

`salvar_automato_json` grava o objeto plano com exatamente os cinco campos:

```json
{
  "alfabeto": [...],
  "estados": [...],
  "estados_finais": [...],
  "estados_iniciais": [...],
  "transicoes": [["origem", "destino", "simbolo"]]
}
```

As transições agrupadas internamente são expandidas para triplas. Esse
formato é o mesmo do SRS e é aceito de volta pelo parser.

### 7.2 Exportação de AF(s) em TXT

`salvar_automata_txt` é usado por `-e` no CLI, `salvar_automato_txt` é usado
quando o caminho de uma operação termina em `.txt`, e
`salvar_originais_resultado_txt` é usado pela opção “originais + resultado” do
menu:

- **um autômato**: uma seção com `Alfabeto`, `Estados`, `Estados Iniciais`,
  `Estados Finais`, `Transições` e `Descrição` (se houver);
- **dois autômatos**: com “somente atual”, uma seção; com “originais +
  resultado”, as seções `AUTOMATO 1 — original`, `AUTOMATO 2 — original` e
  `RESULTADO — automato1 atual`.

O TXT é legível e inclui a descrição; é o formato de “voltar o input”. O
parser do programa lê JSON, não TXT. Para um resultado JSON, use `S` ou um
caminho `.json`.

### 7.3 `S` × `E`

- `S` (“Salvar autômato atual”) grava o **automato1 atual** em
  `resultado.json`, no formato de resultado (sem `descricao`);
- `E` (“Exportar AF(s)”) grava os AFs atuais em TXT no caminho
  informado. Com dois autômatos, pergunta se exporta somente o atual
  (resultado) ou os originais + resultado; a segunda opção cria as seções
  `AUTOMATO 1 — original`, `AUTOMATO 2 — original` e
  `RESULTADO — automato1 atual`.

## 8. Interfaces

### 8.1 Menu

A ordem das opções é a do enunciado (0–9) seguida de `L`, `V`, `S`, `E`:

```text
0 Sair
1 multiestado inicial → AFN-lambda
2 AFN-lambda → AFN
3 AFN → AFD
4 minimizar AFD
5 testar palavra
6 união
7 interseção
8 diferença
9 complemento
L ler/recarregar JSON
V ver autômato atual
S salvar autômato atual
E exportar AF(s)
```

O menu carrega o JSON no início e mantém o autômato atual; cada transformação
grava `resultado.json`, mostra o autômato e atualiza o atual.

### 8.2 CLI

```text
automatos                          menu interativo
automatos --menu <entrada> [palavras.txt]
automatos <1..9> <entrada> [saida]  uma operação
automatos 5 <entrada> <palavras> [1|2]
automatos 5 <entrada> <arquivo.txt> [1|2]
automatos 5 <entrada> @arquivo.txt [1|2]
automatos -c <entrada> "<ops>" [saida]
automatos -e <entrada> [saida]
```

`--menu` carrega o JSON, testa o TXT opcional e mantém o loop do menu. O
atalho `make run <entrada> [palavras.txt]` usa esse modo.

- o resultado de operação vai para `saida` ou `resultado.json`;
- a exportação `-e` vai para `saida` ou `af_exportado.txt` (TXT);
- em `5`, a lista separada por vírgula é o modo direto; um caminho existente
  ou `@caminho` é lido como TXT (uma palavra por linha);
- `-c` aplica 1–4 e 6–9 em sequência sobre a mesma leitura; a operação 5 não
  entra na cadeia.

### 8.3 Códigos de saída

- `0`: sucesso;
- `1`: erro de leitura, validação, operação ou gravação;
- `2`: uso incorreto do harness de teste (`testar_leitor`).

## 9. Tratamento de erros

O programa distingue:

- **arquivo**: não encontrado, vazio, UTF-16/32, não abrível;
- **sintaxe**: JSON malformado, string não terminada, escape inválido,
  separador ausente, linha/coluna;
- **campos**: chaves obrigatórias ausentes, valores vazios;
- **referências**: estado inicial/final/origem/destino inexistente;
- **símbolo**: fora do alfabeto; transição com ordem trocada;
- **operações**: λ onde não pode, AFN onde exige AFD, `automato2` ausente
  (mensagem cita `automato2`), autômato inválido;
- **palavras**: arquivo TXT inexistente, UTF-16, símbolos fora do alfabeto;
- **saída**: caminho não criável, falha de escrita.

O parser informa `linha N, coluna M` para erros sintáticos e cita o índice da
transição para erros de referência. Os testes verificam os trechos essenciais
das mensagens.

## 10. Portabilidade e compilação

- C11, sem bibliotecas externas;
- POSIX/libc: `getcwd`, `access`, `unistd.h`; nenhum código específico de
  macOS ou de uma distribuição;
- `make` usa gcc por padrão (ou `make CC=clang`);
- `make test` compila e roda a suíte;
- `make asan` gera `src/automatos_asan` com ASan/UBSan;
- testado em macOS, Debian 12, Ubuntu 24.04 e Linux Mint 22.1 com gcc;
  o Mint 22.1 é baseado no Ubuntu 24.04 e usa a mesma libc/gcc.

## 11. Rastreabilidade dos requisitos

| Requisito | Implementação | Verificação |
|---|---|---|
| REQ-FUNC-001 (ler JSON) | `leitorjson.c` / `build_automaton` | `testar_leitor` (41 casos), `test_srs.py` |
| REQ-FUNC-002 (validar) | `build_automaton`, `automaton_validate` | `bad_state`, `bad_symbol`, `test_srs.py` |
| REQ-FUNC-003 (multi → λ) | `automato_multi_para_afne` | `test_srs.py` op1 |
| REQ-FUNC-004 (λ → AFN) | `automato_afne_para_afn` | `test_srs.py` op2 |
| REQ-FUNC-005 (AFN → AFD) | `automato_afn_para_afd` | `test_srs.py` op3 |
| REQ-FUNC-006 (minimizar) | `automato_minimizar` | `test_srs.py` op4, `test_ano_passado.py` |
| REQ-FUNC-007 (palavras) | `simulador.c` | `test_srs.py` op5, `test_c_extras.py` |
| REQ-FUNC-008 (união) | `automato_produto` / `OP_UNIAO` | `test_srs.py` op6 |
| REQ-FUNC-009 (interseção) | `automato_produto` / `OP_INTERSECAO` | `test_srs.py` op7 |
| REQ-FUNC-010 (diferença) | `automato_produto` / `OP_DIFERENCA` | `test_srs.py` op8 |
| REQ-FUNC-011 (complemento) | `automato_complemento` | `test_srs.py` op9 |
| REQ-FUNC-012 (gravar resultado) | `salvar_automato_json` | schema/JSON nos testes |
| REQ-FUNC-013 (`automato2` ausente) | `aplicar_operacao` | `test_srs.py` op6–8 |
| REQ-FUNC-014 (exportar AFs em TXT) | `salvar_automata_txt`, `salvar_originais_resultado_txt`, `E`, `-e` | `test_c_extras.py` exportação TXT |
| REQ-FUNC-015 (`descricao`) | parser + `Automaton.description` + `automaton_print` + TXT | `descricao.json`, `test_c_extras.py` |
| REQ-DES-001 (C) | todo o projeto | build/testes |
| REQ-DES-002 (suíte de testes) | testes automatizados do projeto | 229 verificações do C |
| REQ-CONF-001 (prazo) | — | entrega |

## 12. Limitações e decisões

- **Símbolos de um caractere**: o simulador é caractere a caractere. Símbolos
  multi-caractere exigiriam um tokenizador e uma regra de desambiguação; o
  SRS usa símbolos de um caractere.
- **Formato antigo**: o produto não lê `estadoInicial`/mapa de transições; o
  script de teste converte os arquivos antigos para o SRS. Isso é o mesmo
  comportamento esperado do enunciado.
- **Nomes/ordem dos estados gerados**: a suíte compara linguagem e
  isomorfismo; não há garantia de JSON byte a byte.
- **Complexidade**: subconjuntos pode ser exponencial; produto é
  |Q1|×|Q2|; minimização é O(n²·|Σ|). Estruturas dinâmicas removem o teto de
  50 estados, mas não mudam a complexidade.
- **`descricao`**: metadado; não altera a linguagem; é impresso no
  console/TXT do resultado e preservado na exportação TXT; o JSON de
  operação continua com os cinco campos do SRS.
- **Testes finitos**: as linguagens são comparadas até um limite de palavras
  e, para AFDs de referência, por isomorfismo; não é uma prova formal para
  toda entrada possível.

## 13. Documentos relacionados

- [README da entrega](../README.md)
- [Algoritmos](ALGORITMOS.md)
- [Testes](TESTES.md)
- [SRS](SRS_TRABALHO_LFA_v1.0.md)
- [Índice de requisitos](requisitos/README.md) — fichas individuais REQ-FUNC, REQ-DES e REQ-CONF.
