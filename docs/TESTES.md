# Casos e resultados dos testes

> **Autoria:** Rafael Adolfo Silva Ferreira e Luiza Magalhães Miranda.


Este documento lista a suíte deste projeto, os casos cobertos, os
fixtures e os resultados esperados. A fonte de verdade continua sendo o código
em `tests/`; aqui está o mapa completo.

## 1. Como rodar

```bash
make test
```

O alvo `make test`:

1. compila `src/automatos`;
2. compila `tests/testar_leitor.c`;
3. roda os 41 casos de leitura;
4. roda `tests/test_srs.py` (107 verificações) com `AUTOMATOS_BIN` apontando
   para o binário C;
5. roda `tests/test_ano_passado.py` (42 verificações) com os fixtures locais;
6. roda `tests/test_c_extras.py` (39 verificações).

Resultado esperado:

```text
Todos os 107 testes passaram.
Todos os 42 testes passaram.
Todos os 39 testes extras do C passaram.
Testes de leitura: 41/41 OK.
```

Total: **41 + 107 + 42 + 39 = 229**.

## 2. Camada 1 — parser (`testar_leitor.c`)

O harness aceita três modos:

- `ok`: o arquivo deve carregar o `automato1`;
- `ok2`: deve carregar `automato1` e `automato2`;
- `erro`: deve falhar e a mensagem deve conter um texto esperado.

### 2.1 Formato plano/legado (12 casos)

| Fixture | O que cobre |
|---|---|
| `afn_pretty.json` | JSON indentado, formato plano |
| `alfabet0.json` | alias `alfabet0` |
| `afn_minificado.json` | AFN plano |
| `afn_duas_por_linha.json` | dois valores por linha |
| `afn_chaves_embaralhadas.json` | ordem das chaves diferente |
| `afne_pretty.json` | AFN-λ plano e indentado |
| `afne_escapado.json` | lambda como `\u03b5` |
| `afne_epsilon_texto.json` | lambda como `epsilon` |
| `transicoes_objeto.json` | transições como objeto |
| `finais_vazio.json` | lista de finais vazia |
| `bom_utf8.json` | BOM UTF-8 |
| `linha_longa.json` | linha maior que 255 caracteres |

### 2.2 Formato do SRS (17 casos)

| Fixture | O que cobre |
|---|---|
| `a1.json` | A1 do SRS |
| `a1_minificado.json` | A1 já minimizado |
| `a1_a2.json` | `automato1` + `automato2` (`ok2`) |
| `a2_first.json` | `automato2` antes de `automato1` (`ok2`) |
| `multi.json` | múltiplos estados iniciais |
| `min.json` | AFD para minimização |
| `afn.json` | AFN simples |
| `simbolo_virgula.json` | símbolo `","` no alfabeto |
| `estado_virgula.json` | estado `"q,0"` |
| `usuario_palavras.json` | entrada do usuário com `palavras_teste` ignorado |
| `usuario_binario.json` | dois AFDs parciais disjuntos (`ok2`) |
| `descricao.json` | `descricao` em `automato1`/`automato2` (`ok2`) |
| `empty_a2.json` | `automato2: {}` tratado como ausente |
| `sem_finais.json` | AFD completo **sem estados finais** (linguagem vazia) |
| `sem_transicoes.json` | autômato sem transições e sem finais |
| `uma_linha.json` | JSON inteiro em **uma linha** |
| `linhas_quebradas.json` | quebras/indentação estranhas, mas JSON válido |

### 2.3 Casos inválidos (12 casos)

| Fixture | Trecho esperado |
|---|---|
| `chave_ausente.json` | `chaves obrigatórias ausentes` |
| `estado_inexistente.json` | `não está na lista de estados` |
| `transicao_trocada.json` | `2ª posição` |
| `estado_inicial_vazio.json` | `nenhum estado inicial` |
| `sintaxe_invalida.json` | `linha 4` |
| `virgula_extra.json` | `esperava uma string` |
| `utf16.json` | `UTF-16` |
| `bad_state.json` | `Q9` |
| `bad_symbol.json` | `não pertence ao alfabeto` |
| `no_a1.json` | `automato1` |
| `alfabeto_lambda.json` | símbolo reservado para lambda |
| `chave_duplicada.json` | chave duplicada |

## 3. Camada 2 — operações (`test_srs.py`, 107 verificações)

A camada usa os fixtures de `tests/casos_srs/` e o binário C. Para operações
de transformação, ela simula o resultado e compara a linguagem com a esperada
para **todas as palavras até um limite**, além de checar determinismo,
completude, alcançabilidade e schema.

### 3.1 Parser e validação

- A1: 3 estados, 2 símbolos, 1 inicial, 1 final, 5 triplas;
- lambda `λ` reconhecido;
- `automato2` carregado;
- formato plano legado (`estadosI`/`estadosF`/`ε`);
- erros `bad_state`, `bad_symbol` e `no_a1`.

### 3.2 Operações 1–9

| Operação | Casos principais |
|---|---|
| 1 | multi-inicial → um novo inicial com `λ` para Q0 e Q1; mesma linguagem |
| 2 | sem `λ`; finais Q1/Q2; palavras `a`, `ba`, `ab` |
| 3 | AFD determinístico, completo, apenas alcançáveis; linguagem preservada |
| 4 | remove inalcançável; minimiza; linguagem preservada |
| 5 | palavra vazia, aceitas/rejeitadas, escolha entre atual/resultado, automato2 e automato1 original |
| 6 | união: linguagem L1 ∪ L2 |
| 7 | interseção: linguagem L1 ∩ L2 |
| 8 | diferença: linguagem L1 − L2 |
| 9 | complemento: AFD completo, alcançável, linguagem complementar |

### 3.3 Outros cenários

- **alfabetos diferentes** nas operações binárias: união dos alfabetos e
  estado de erro;
- **complemento** com transições ausentes (completação);
- **vírgula**: símbolo `","`, estado `"q,0"`, palavras com vírgula via
  `@arquivo`;
- **schema JSON**: cinco campos, triplas válidas, determinismo/completude;
- **cadeia** `2,3,4` e `2,3,6`: uma leitura do JSON e várias operações;
- **cadeia inválida**: operação 5 ou inválida na cadeia é rejeitada;
- **menu sequencial**: carrega uma vez e aplica 2, 3 e 4;
- **entradas do usuário**: os dois arquivos com `automato2`/`automato2: {}`,
  `palavras_teste` ignorado, vírgula e exportação.

## 4. Camada 3 — autômatos do ano passado (`test_ano_passado.py`, 42)

Os arquivos antigos ficam em `tests/ano_passado/` e são convertidos pelo
script para o modelo do SRS (o produto não aceita o formato antigo).

| Arquivo | Verificações |
|---|---|
| `multi.json` | multi-inicial; minimização; linguagem; palavras `b`/`ab` aceitas e `a`/`ba`/`bb` rejeitadas |
| `afn-toafd.json` | AFN→AFD; determinístico; completo; 3 estados; linguagem = AFN de entrada e AFD esperado; **isomorfismo** com o esperado |
| `lambda-toafn.json` | AFN-λ→AFN; sem `λ`; linguagem = original e esperado; transições iguais; finais esperados contidos nos nossos; AFN→AFD |
| `afn-minimizado.json` | aluno 7 estados × professor 4; linguagem; minimização para 4; alcançáveis; isomorfismo com `automatoProfessor`; professor minimizado |

O caso `lambda-toafn` é o conhecido: nosso resultado tem finais `q1, q2` e o
arquivo antigo listava só `q1`, mas `q2 --λ--> q1`; pelo fecho, `q2` também é
final. A linguagem é igual e o teste aceita o conjunto esperado como
subconjunto.

## 5. Camada 4 — extras do C (`test_c_extras.py`, 39)

### 5.1 Opção 5 — terminal/TXT (13)

- CLI com caminho TXT: 4 palavras, linhas físicas, ACEITA/REJEITA;
- CLI com `@arquivo.txt`;
- menu, modo 1 (terminal): `abab` aceita, `abb` rejeita;
- menu, modo 2 (TXT): linha 1 aceita, linha 3 rejeita.

### 5.2 Exportação TXT (7)

- `-e` com dois AFs: executa e grava TXT com `AUTOMATO 1` e `AUTOMATO 2`;
- `-e` com um AF: grava uma seção;
- menu `E`: grava somente o resultante quando escolhido `1`;
- menu `E`: opção `2` grava originais + resultado.

### 5.3 `descricao` (5)

- `-e` com `descricao.json`: executa;
- exportação TXT preserva as duas descrições;
- operação 4 com saída `.txt` executa;
- resultado TXT imprime a descrição;
- resultado no console também imprime a descrição.

### 5.4 Casos-limite e erros (11)

- AFD sem finais (linguagem vazia): minimiza; todas as palavras são
  rejeitadas; o complemento aceita todas;
- autômato sem transições: minimiza;
- JSON em uma linha: lê e opera;
- JSON com quebras/indentação estranhas: lê e opera;
- operação 1 com 1 inicial: erro controlado;
- operação 2 em AFN sem λ: identidade (cópia equivalente);
- `λ`/alias no alfabeto: erro de símbolo reservado;
- chave duplicada: erro citando a chave;
- operação 3 em AFN-λ: erro controlado;
- operação 6 sem `automato2`: erro citando `automato2`.

### 5.5 `--menu` / `make run` (3)

- `--menu entrada.json palavras.txt` carrega e testa o TXT;
- a palavra vazia aparece como `λ`;
- depois do teste, entra no menu (`Escolha uma opção:`).

## 6. Ambientes e resultados

| Ambiente | Resultado |
|---|---|
| macOS — build normal | 229/229 |
| macOS — ASan + UBSan | 229/229, sem erros/leaks |
| Debian 12 + gcc | 229/229 |
| Ubuntu 24.04 + gcc | 229/229 |
| Linux Mint 22.1 + gcc | 229/229 |

Comandos:

```bash
make clean && make && make test

# ASan
make asan
AUTOMATOS_BIN="$PWD/src/automatos_asan" ./tests/run_tests.sh
```

## 7. O que os testes provam e o que não provam

- **Provam** que os fixtures e os casos construídos se comportam como
  esperado: linguagem, determinismo, completude, alcançabilidade, schema,
  parser, interface e exportação.
- As comparações de linguagem usam palavras até um limite; para AFDs de
  referência há isomorfismo, o que é uma checagem estrutural forte.
- **Não** são uma prova formal para toda entrada possível. Em particular, o
  teste não cobre símbolos multi-caractere (limitação conhecida), arquivos do
  formato antigo diretamente no produto, nem todos os JSONs malformados
  possíveis.
- O parser é testado com os 41 fixtures; o campo `descricao` tem caso
  dedicado.
