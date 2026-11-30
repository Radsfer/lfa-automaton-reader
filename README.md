# Trabalho de LFA — Manipulador de Autômatos Finitos em C

Implementação em **C puro (C11, sem bibliotecas externas)** do trabalho de
Linguagens Formais e Autômatos. O programa lê um ou dois autômatos em JSON,
executa as 9 operações do enunciado, testa palavras, exporta os AFs em TXT
e grava os resultados de operação em JSON.

## Integrantes

- Luiza Magalhães Miranda
- Rafael Adolfo Silva Ferreira

## Sumário

- [Requisitos e compilação](#requisitos-e-compilação)
- [Execução](#execução)
- [Formato de entrada](#formato-de-entrada)
- [Formato de saída e exportação](#formato-de-saída-e-exportação)
- [Campo `descricao`](#campo-descricao)
- [Algoritmos](#algoritmos)
- [Testes](#testes)
- [Casos difíceis](#casos-difíceis)
- [Estrutura da pasta](#estrutura-da-pasta)
- [Limitações e decisões](#limitações-e-decisões)
- [Documentação detalhada](#documentação-detalhada)

## Requisitos e compilação

- Compilador C11: `gcc` (Linux Debian/Ubuntu/Mint) ou `gcc`/`clang` (macOS);
- `make`;
- `python3` apenas para a suíte de testes das operações;
- nenhuma biblioteca externa: só a libc/POSIX (`getcwd`, `access`, `unistd.h`);
- Docker não é necessário para compilar, rodar ou testar.

```bash
make
```

O executável é `src/automatos`. Para limpar:

```bash
make clean
```

Compilado e testado no **macOS** (Apple clang/gcc), no **Debian 12**, no
**Ubuntu 24.04** e no **Linux Mint 22.1** com gcc; a suíte também roda com
**AddressSanitizer/UBSan**. O Mint 22.1 é baseado no Ubuntu 24.04 e usa a
mesma libc/gcc; os dois foram testados em imagens separadas.
O código não tem dependência específica de distribuição.

## Execução

### Menu interativo

```bash
./src/automatos
```

O menu carrega o JSON uma vez e mantém o autômato atual; a ordem é a mesma do
enunciado:

```text
0 - Sair
1 - Converter multiestado inicial para AFN-lambda
2 - Converter AFN-lambda para AFN
3 - Converter AFN para AFD
4 - Minimizar AFD
5 - Testar palavra
6 - União de dois AFDs
7 - Interseção de dois AFDs
8 - Diferença L1 - L2
9 - Complemento de um AFD
L - Ler/recarregar autômato do JSON
V - Ver autômato atual
S - Salvar autômato atual em JSON
E - Exportar AF(s) em TXT
```

No `E`, quando houver `automato2`, o menu pergunta:

```text
1 - Somente o autômato atual (resultado)
2 - Originais + resultado (automato1 original + automato2 original + resultado atual) [2]
```

Cada operação de transformação grava `resultado.json`, mostra o autômato e
passa a usá-lo como autômato atual, permitindo encadear operações.

### Atalho `make run`

```bash
make run
make run automatos/srs_a1.json
make run automatos/srs_a1.json palavras.txt
```

- `make run` sem argumentos abre o menu e pede o JSON;
- `make run entrada.json` carrega o JSON e entra no menu já com ele;
- `make run entrada.json palavras.txt` carrega, testa o TXT e **continua no
  menu** com o autômato atual.

O último é o fluxo para converter/exportar depois do teste: ele não encerra
depois das palavras. O `make run` usa internamente `--menu`.

Para dois autômatos no mesmo JSON, o fluxo fica:

```bash
make run automatos/srs_a1_a2.json palavras.txt
# no menu: 6 (união), 5 (testar), 1 (resultado), depois E para TXT
```

### Linha de comando

```bash
# operações 2, 3, 4 e 9 (uma operação por execução)
./src/automatos 2 automatos/srs_a1.json saida.json
./src/automatos 3 automatos/srs_min.json saida.json
./src/automatos 4 automatos/srs_min.json saida.json
./src/automatos 9 automatos/srs_min.json saida.json

# operações binárias 6, 7 e 8
./src/automatos 6 automatos/srs_a1_a2.json uniao.json
./src/automatos 7 automatos/srs_a1_a2.json intersecao.json
./src/automatos 8 automatos/srs_a1_a2.json diferenca.json

# cadeia: lê o JSON uma vez e aplica 2, 3 e 4
./src/automatos -c automatos/srs_a1.json "2,3,4" final.json

# exportar os AFs atuais em TXT (sem transformação)
./src/automatos -e automatos/srs_a1_a2.json exportado.txt

# carregar/testar e continuar no menu
./src/automatos --menu automatos/srs_a1.json palavras.txt
```

Se a saída for omitida, o resultado vai para `resultado.json`. A opção `-e`
usa `af_exportado.txt` como nome padrão.

### Opção 5 — testar palavras

As palavras **não** são lidas do JSON: vêm do terminal ou de um arquivo TXT
com uma palavra por linha.

```bash
# lista separada por vírgulas (palavras que não contêm vírgula)
./src/automatos 5 automatos/srs_a1.json "λ,a,ab,ba,bb"

# arquivo TXT: uma palavra por linha
./src/automatos 5 automatos/srs_a1.json palavras.txt

# a forma @arquivo também é aceita
./src/automatos 5 automatos/srs_a1.json @palavras.txt

# testar no automato2
./src/automatos 5 automatos/srs_a1_a2.json palavras.txt 2
```

No menu, a opção `5` pergunta:

```text
1 - Digitar manualmente
2 - Ler de arquivo TXT (use λ para a palavra vazia)
```

Com dois autômatos, antes do teste o menu pergunta qual usar:

```text
1 - automato1 atual/resultado
2 - automato2 original
3 - automato1 original
```

A opção `3` só aparece quando há os dois autômatos carregados.

### Estrutura do TXT de palavras

É um arquivo de texto simples, **uma palavra por linha**:

```text
λ
a
ab
b
bb
aba
```

Regras:

- uma palavra por linha, sem cabeçalho, sem JSON e sem aspas;
- linha vazia é ignorada;
- `λ` ou `<vazio>` representa a palavra vazia;
- `ε` não é mais marcador de palavra vazia (só é alias de transição λ na
  entrada do autômato);
- espaços no início/fim de cada linha são removidos;
- a vírgula é um caractere normal da palavra, não separador;
- BOM UTF-8 da primeira linha é removido; UTF-16/32 é recusado;
- o número mostrado é a linha física do arquivo;
- a palavra é lida caractere a caractere (símbolos de um caractere).

Exemplo de saída:

```text
1: 'λ' -> REJEITA
2: 'a' -> ACEITA
3: 'ab' -> ACEITA
```

## Formato de entrada

O formato principal é o do SRS:

```json
{
  "automato1": {
    "descricao": "Exemplo A1",
    "alfabeto": ["a", "b"],
    "estados": ["Q0", "Q1", "Q2"],
    "estados_iniciais": ["Q0"],
    "estados_finais": ["Q2"],
    "transicoes": [
      ["Q0", "Q1", "a"],
      ["Q1", "Q2", "b"],
      ["Q1", "Q2", "λ"]
    ]
  },
  "automato2": { }
}
```

- A transição é `[origem, destino, símbolo]` — **destino antes do símbolo**.
- `automato2` é opcional nas operações 1–5 e 9; obrigatório nas 6–8.
  `"automato2": {}` é tratado como ausente.
- O lambda é `λ`; também são aceitos `&`, `ε`, `epsilon`, `eps` e `lambda` como aliases de entrada.
- `λ`/aliases são reservados: não podem aparecer em `alfabeto`.
- Chaves duplicadas conhecidas (no documento, no autômato ou na transição) são recusadas.
- O parser aceita os aliases `estadosI`/`estadosF`, `alfabet0`, o formato
  plano/legado e transições em objeto (`{"origem": ..., "destino": ...,
  "simbolo": ...}`), além do array.
- Chaves desconhecidas (por exemplo, `palavras_teste`) são ignoradas.
- `descricao` é opcional por autômato; veja a seção específica.
- Erros de parsing/validação citam o campo e, quando aplicável, linha/coluna.

## Formato de saída e exportação

O resultado de uma operação é um objeto **plano** com os cinco campos do SRS:

```json
{
  "alfabeto": ["a", "b"],
  "estados": ["Q1", "Q2"],
  "estados_finais": ["Q2"],
  "estados_iniciais": ["Q1"],
  "transicoes": [["Q1", "Q2", "a"]]
}
```

As transições agrupadas internamente por `(origem, símbolo)` são expandidas
para a lista de triplas. O arquivo JSON é válido e pode ser lido de volta.

Há três formas de gravar:

- **`S` / resultado de operação em JSON**: grava o autômato resultante
  (automato1 atual) no formato plano de 5 campos; é o formato que o parser
  relê.
- **resultado de operação com saída `.txt`**: se o caminho terminar em `.txt`,
  a operação grava o resultado em **TXT** (formato legível abaixo), em vez de
  JSON. Exemplo:
  ```bash
  ./src/automatos 2 automatos/srs_a1.json resultado.txt
  ```
- **`E` / `-e`**: **exporta os AFs atuais sem transformação em TXT**:
  - um autômato: uma seção com `Alfabeto`, `Estados`, `Estados Iniciais`,
    `Estados Finais` e `Transições`;
  - dois: o menu `E` pergunta se exporta somente o atual (resultado) ou os
    originais + resultado; em `-e`/CLI, grava as seções `AUTOMATO 1` e
    `AUTOMATO 2`.
  - o campo `descricao`, quando presente, é impresso na seção.

Formato do TXT (o mesmo da tela):

```text
=========================
AF(s) exportado(s)
=========================

=========================
AUTOMATO 1 — Exemplo A1
=========================

Descrição: Exemplo A1
Alfabeto: a, b
Estados: Q0, Q1
Estados Iniciais: Q0
Estados Finais: Q1
Transições:
Q0 --a--> Q1
=========================
```

O TXT é para leitura/entrega; o parser do programa lê JSON.

## Campo `descricao`

O professor adicionou o item opcional `"descricao"` (string) ao JSON de
entrada. O comportamento implementado é:

1. **Reconhece e lê** `descricao` em cada autômato (`automato1` e/ou
   `automato2`).
2. **Não usa** o texto em nenhuma operação: ele é metadado, não altera
   alfabeto, estados, transições, linguagem nem resultado.
3. **Imprime no resultado**: a descrição aparece no console e no TXT gerado
   pela operação (`saida.txt`) e pela exportação (`E`/`-e`).
4. **Preserva na exportação TXT**: o campo reaparece na seção do autômato.
5. **Mantém o JSON de operação com os cinco campos do SRS** (sem
   `descricao`); o metadado é para o resultado textual/exportação.

Exemplo de entrada com descrição e exportação:

```json
{
  "automato1": {
    "descricao": "AFN-lambda do exemplo A1",
    "alfabeto": ["a", "b"],
    "estados": ["Q0", "Q1", "Q2"],
    "estados_iniciais": ["Q0"],
    "estados_finais": ["Q2"],
    "transicoes": [["Q0", "Q1", "a"], ["Q1", "Q2", "b"], ["Q1", "Q2", "λ"]]
  }
}
```

```bash
./src/automatos -e entrada_com_descricao.json saida.txt
# saida.txt contém "Descrição: AFN-lambda do exemplo A1"
```

O campo é uma string JSON; se o valor não for string, o parser reporta erro
de sintaxe. O caso de teste `tests/casos_srs/descricao.json` cobre a leitura,
a operação e a preservação na exportação.

## Algoritmos

Resumo; detalhes em [`docs/ALGORITMOS.md`](docs/ALGORITMOS.md).

| Operação | Algoritmo |
|---|---|
| 1. multiestado inicial → AFN-λ | novo estado inicial + transições `λ` para cada inicial antigo |
| fecho-λ | BFS/pilha sobre transições `λ` |
| 2. AFN-λ → AFN | fecho-λ de cada estado; composição de transições; finais e iniciais pelo fecho |
| 3. AFN → AFD | construção de subconjuntos (powerset), somente subconjuntos alcançáveis; estado `∅` para transições ausentes |
| 4. minimização | remoção de inalcançáveis por BFS + tabela de distinguibilidade/partição |
| 5. teste de palavra | conjunto de estados atuais + `move` + fecho-λ, caractere a caractere |
| 6–8. união/interseção/diferença | produto cartesiano de AFDs completados com estado de erro sobre a união dos alfabetos |
| 9. complemento | completar o AFD com estado de erro e inverter os finais |
| parser | descida recursiva com scanner, strings/escapes, arrays/objetos e validação |
| exportação | TXT com uma, duas ou três seções (menu E), `descricao` e transições |

As estruturas são dinâmicas (`StrVec`, `IndexVec`, `TransVec`), sem limite
estático de 50 estados.

## Testes

```bash
make test
```

A suíte é independente e usa os fixtures locais:

| Camada | Verificações |
|---|---|
| Parser (`testar_leitor.c`) | **41** casos |
| Operações (`test_srs.py`) | **107** |
| Autômatos do ano passado (`test_ano_passado.py`) | **42** |
| Extras do C (`test_c_extras.py`) | **39** |
| **Total** | **229** |

A camada de operações compara a **linguagem** do autômato resultante com a
esperada para todas as palavras até um limite, além de determinismo,
completude, alcançabilidade e schema JSON; quando há autômato de referência,
a camada dos antigos verifica **isomorfismo**. Os extras cobrem a opção 5
(terminal/TXT), a exportação TXT, o campo `descricao` e o modo `--menu`. Há
ainda casos-limite:
AFD sem finais (linguagem vazia), autômato sem transições, JSON inteiro em uma
linha, quebras/indentação estranhas e erros controlados de operação.

Resultado esperado:

```text
Todos os 107 testes passaram.
Todos os 42 testes passaram.
Todos os 39 testes extras do C passaram.
Testes de leitura: 41/41 OK.
```

A suíte foi executada no macOS (normal e ASan/UBSan), Debian 12 + gcc,
Ubuntu 24.04 + gcc e Linux Mint 22.1 + gcc. Para ASan:

```bash
make asan
AUTOMATOS_BIN="$PWD/src/automatos_asan" ./tests/run_tests.sh
```

A matriz completa de casos está em [`docs/TESTES.md`](docs/TESTES.md).

## Casos difíceis

O estudo de explosão algorítmica (NFA→AFD, produto e minimização) está em
[`casos_dificeis/RELATORIO.md`](casos_dificeis/RELATORIO.md), com o gerador em
[`casos_dificeis/gerar_e_medir.py`](casos_dificeis/gerar_e_medir.py).

## Estrutura da pasta

```text
.
├── Makefile
├── README.md
├── automatos/                 exemplos de entrada
├── docs/
│   ├── DOCUMENTACAO.md        visão geral, arquitetura, fluxo e requisitos
│   ├── ALGORITMOS.md          algoritmos, complexidade e corretude
│   ├── TESTES.md              matriz de casos e resultados
│   ├── SRS_TRABALHO_LFA_v1.0.md
│   └── requisitos/
│       ├── README.md
│       └── REQ-*.md
├── src/
│   ├── tipos.h                estruturas dinâmicas e Automaton
│   ├── utilidades.c/.h        vetores, autômato, fecho-λ, movimentos
│   ├── leitorjson.c/.h        parser JSON recursivo + validação
│   ├── escritorjson.c/.h      saída JSON de operação
│   ├── escritortxt.c/.h       exportação TXT e resultado `.txt`
│   ├── simulador.c/.h         teste de palavras
│   ├── conversores.c/.h       operações 1–9
│   └── main.c                 menu, CLI, cadeia, opção 5, exportação
├── casos_dificeis/            estudo de explosão algorítmica
│   ├── RELATORIO.md
│   ├── gerar_e_medir.py
│   └── nfa_*.json, prod_*.json, min_*.json
└── tests/
    ├── testar_leitor.c        harness do parser (ok/ok2/erro)
    ├── test_srs.py            operações, cadeia, menu, vírgulas e usuário
    ├── test_ano_passado.py    autômatos antigos convertidos
    ├── test_c_extras.py       opção 5 + exportação + descrição + --menu
    ├── run_tests.sh
    ├── casos/                 fixtures do formato plano/legado
    ├── casos_srs/             fixtures do SRS
    └── ano_passado/           fixtures antigos
```

## Limitações e decisões

- O simulador lê a palavra caractere a caractere; símbolos com mais de um
  caractere não são tokenizados. O SRS usa símbolos de um caractere.
- O produto C aceita o formato do SRS e o formato plano/legado; os arquivos
  antigos do ano passado são convertidos **pelo script de teste**, não pelo
  produto, como no enunciado.
- No CLI `5`, a lista separada por vírgulas é ambígua para palavras que
  contêm vírgula; use arquivo TXT ou o caminho de arquivo.
- Os nomes dos estados gerados em algumas operações podem diferir dos nomes
  do professor; os testes comparam linguagem/isomorfismo, não JSON
  byte a byte.
- `descricao` é metadado: não altera a linguagem; é impressa no console/TXT
  do resultado e preservada na exportação TXT. O JSON de operação continua com
  os cinco campos do SRS.
- Os limites são dinâmicos; não há um teto fixo de 50 estados. Produto e
  minimização continuam com complexidade exponencial/polinomial conforme o
  algoritmo.

## Documentação detalhada

- [Documentação técnica](docs/DOCUMENTACAO.md) — arquitetura, fluxo, parser,
  operações, interfaces, erros e rastreabilidade.
- [Algoritmos](docs/ALGORITMOS.md) — passo a passo, complexidade e argumentos
  de corretude.
- [Testes](docs/TESTES.md) — todos os casos, fixtures, contagens e ambientes.
- [Casos difíceis](casos_dificeis/RELATORIO.md) — explosão NFA→AFD, produto e minimização.
- [SRS](docs/SRS_TRABALHO_LFA_v1.0.md) — requisitos atualizados para C; revisão 1.1 por Luiza Magalhães Miranda.
- [Fichas de requisitos](docs/requisitos/README.md) — 18 fichas individuais (REQ-FUNC, REQ-DES e REQ-CONF).
