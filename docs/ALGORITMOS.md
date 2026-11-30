# Algoritmos utilizados

> **Autoria:** Rafael Adolfo Silva Ferreira e Luiza Magalhães Miranda.


Este documento descreve os algoritmos da implementação em C, com a ideia,
os passos, a complexidade e o argumento de corretude. Os nomes de funções se
referem aos arquivos em `../src/`.

## 0. Convenções e representação

- `Q` = conjunto de estados, `Σ` = alfabeto, `q0` = estado inicial, `F` =
  estados finais, `δ` = transições.
- O autômato em memória (`Automaton`) guarda:
  - `states`: nomes dos estados, em ordem de entrada;
  - `alphabet`: nomes dos símbolos;
  - `initials`/`finals`: índices em `states`;
  - `transitions`: para cada `(origem, símbolo)`, um vetor de índices de
    destino (permite AFN/AFN-λ);
  - `description`: metadado opcional, fora da semântica.
- `λ` é o lambda interno; `&`, `ε`, `epsilon`, `eps` e `lambda` são
  normalizados para `λ` na leitura.
- O fecho-λ é a base das operações 2, 3 e 5.

## 1. Parser JSON (leitura)

**Objetivo:** transformar o texto JSON em `Automaton`, validando a estrutura.

**Passos:**

1. Ler o arquivo completo; remover BOM UTF-8; recusar UTF-16/32 e vazio.
2. Scanner com posição, linha e coluna:
   - ignora espaços;
   - lê strings com escapes e `\uXXXX` (UTF-8);
   - lê números;
   - reconhece `{ } [ ] : ,`.
3. `parse_document`: aceita o wrapper `automato1`/`automato2` ou o formato
   plano; ignora chaves desconhecidas; lê `descricao`.
4. `build_automaton`: monta o `Automaton`:
   - normaliza/trim de nomes;
   - remove duplicatas de estados/símbolos;
   - converte nomes para índices;
   - valida referências e símbolos;
   - associa a descrição ao autômato.
5. `automaton_validate`: checagens finais.

**Complexidade:** O(tamanho do arquivo + número de transições) para o parsing;
a validação é linear no número de estados + transições + destinos.

**Corretude:** o parser é determinístico para a gramática do SRS; qualquer
desvio gera erro com linha/coluna ou campo/valor. O campo `descricao` é lido
como string e não altera a estrutura do autômato.

## 2. Fecho-λ

**Objetivo:** `fecho(q)` = estados alcançáveis de `q` usando zero ou mais
transições `λ`.

**Passos (`automaton_epsilon_closure`):**

1. Inserir os estados de partida no conjunto `out` e na pilha.
2. Enquanto a pilha não estiver vazia:
   - retirar `q`;
   - para cada transição de `q` com símbolo `λ`, inserir cada destino em
     `out` e na pilha, se ainda não estiver.
3. Retornar `out`.

**Complexidade:** O(V + E_λ) por fecho, onde V = estados e E_λ = transições λ.

**Corretude:** BFS/DFS sobre o grafo de transições λ; todo estado alcançável
por um caminho de `λ` é inserido, e só esses.

## 3. Operação 1 — multiestado inicial → AFN-λ

**Função:** `automato_multi_para_afne`.

**Entrada:** AFN com N ≥ 2 estados iniciais.

**Passos:**

1. Criar um estado novo `Q0_novo` (nome único).
2. Para cada inicial antigo `q`, adicionar `Q0_novo --λ--> q`.
3. Substituir o conjunto de iniciais por `{Q0_novo}`.

**Complexidade:** O(N).

**Corretude:** o novo estado alcança exatamente os antigos iniciais por λ,
sem consumir símbolo; a linguagem não muda. A operação falha com N ≤ 1, pois
não há o que unificar.

## 4. Operação 2 — AFN-λ → AFN

**Função:** `automato_afne_para_afn`.

**Entrada:** AFN-λ. Se não houver transições `λ`, a operação devolve uma cópia equivalente (identidade).

**Passos:**

1. Calcular `fecho(q)` para todo estado `q`.
2. Para cada estado `q` e símbolo `a ∈ Σ`:
   - para cada `p ∈ fecho(q)`, para cada transição `p --a--> r`, adicionar
     `q --a--> s` para todo `s ∈ fecho(r)`.
3. Finais: `q` é final se `fecho(q)` contém algum final original.
4. Iniciais: união dos fechos dos iniciais originais.
5. Não copiar transições `λ`.

**Complexidade:** O(n · (n + m_λ) + n · |Σ| · ...), limitada por
O(n²·|Σ| + n·m) com as estruturas usadas; memória O(n²) no pior caso.

**Corretude:** para cada caminho com λ antes/depois de um símbolo, o fecho
absorve os estados intermediários; a composição gera exatamente os destinos
alcançáveis consumindo o mesmo símbolo. Um estado é final se pode chegar a
um final por λ, que é a definição de final no AFN equivalente.

**Observação:** o fixture `tests/ano_passado/lambda-toafn.json` listava
apenas `q1` como final em um caso onde `q2 --λ--> q1`; o resultado correto inclui `q2`, pois
`fecho(q2)` contém `q1`. A linguagem é a mesma, mas o conjunto canônico de
finais é o nosso.

## 5. Operação 3 — AFN → AFD (construção de subconjuntos)

**Função:** `automato_afn_para_afd`.

**Entrada:** AFN sem transições `λ`.

**Passos:**

1. O estado inicial do AFD é o conjunto `{q0}` (ou os iniciais, se houver
   mais de um).
2. Para cada subconjunto `S` ainda não processado:
   - para cada símbolo `a`:
     - `move(S, a) = ∪_{q∈S} δ(q, a)`;
     - se vazio, ir para o estado de erro `∅`;
     - se não visitado, criar um novo estado do AFD com esse conjunto;
     - adicionar a transição `S --a--> move(S,a)`.
3. Um estado do AFD é final se seu conjunto contém algum final do AFN.
4. O estado `∅` (quando criado) é não final e tem auto-loops em todos os
   símbolos; ele é adicionado **depois** dos subconjuntos, para preservar a
   correspondência entre índice do subconjunto e índice do estado.

**Complexidade:** O(2^n) estados no pior caso; cada transição custa O(n).
Na prática, só subconjuntos alcançáveis são gerados.

**Corretude:** por indução sobre o comprimento da palavra, o estado do AFD
após ler `w` é exatamente o conjunto de estados do AFN alcançáveis com `w`.
Assim, a aceitação coincide. O estado `∅` representa a ausência de caminhos.

## 6. Operação 4 — minimização de AFD

**Funções:** `automato_minimizar`, `automato_remover_inalcancaveis`.

**Entrada:** AFD determinístico (a função principal garante isso).

**Passos:**

1. **Remover inalcançáveis:** BFS a partir do inicial; manter somente os
   estados alcançáveis e as transições entre eles.
2. Construir a tabela de distinguibilidade:
   - marcar pares `(p,q)` com `p ∈ F` e `q ∉ F` (ou vice-versa);
   - repetir até não mudar: para cada par não marcado e cada símbolo `a`,
     se `δ(p,a)` e `δ(q,a)` são distinguíveis (ou um é ausente e o outro
     não), marcar `(p,q)`.
3. Agrupar estados não marcados entre si:
   - percorrer os estados em ordem; cada estado se junta ao primeiro grupo
     anterior compatível, ou cria um novo grupo.
4. Construir o AFD mínimo:
   - um estado por grupo (`Q1`, `Q2`, ...);
   - inicial = grupo do inicial;
   - finais = grupos que contêm final;
   - transição do grupo `G` por `a` = grupo do destino do representante.

**Complexidade:** O(n²·|Σ|) para a tabela; memória O(n²).

**Corretude:** o algoritmo é o preenchimento da tabela de distinguibilidade
(Myhill–Nerode). Pares não marcados são equivalentes (nenhuma palavra os
distingue); a partição final é a classe de equivalência mínima. Remover
inalcançáveis não altera a linguagem e é necessário para o mínimo.

## 7. Operação 5 — teste de palavra

**Função:** `automato_aceita`.

**Passos:**

1. `atual = fecho(initials)`.
2. Para cada caractere `c` da palavra:
   - `movido = { δ(q, c) | q ∈ atual }`;
   - `atual = fecho(movido)`;
   - se `atual` vazio, rejeitar.
3. Aceitar se `atual ∩ F ≠ ∅`.

**Complexidade:** O(|w| · |Q| · |Σ|) no pior caso, com as buscas lineares
atuais.

**Corretude:** o conjunto `atual` representa todos os estados possíveis do
AFN/AFN-λ após ler o prefixo; o fecho cobre λ. A palavra vazia é o fecho do
inicial.

**Validação:** `palavra_valida` verifica se cada caractere é um símbolo de um
caractere do alfabeto; caso contrário, lista os símbolos inválidos.

## 8. Operações 6–8 — produto cartesiano

**Função:** `automato_produto` (`OP_UNIAO`, `OP_INTERSECAO`,
`OP_DIFERENCA`).

**Passos:**

1. Garantir que os dois autômatos são AFDs (um inicial, sem λ, um destino por
   transição).
2. Calcular a união dos alfabetos.
3. **Completar** cada AFD sobre a união:
   - adicionar símbolos ausentes;
   - criar o estado de erro `∅` se faltar alguma transição;
   - auto-loops no erro e transições ausentes para ele.
4. Construir o produto:
   - estado inicial `(q0_1, q0_2)`;
   - para cada par `(p,q)` e símbolo `a`, destino `(δ1(p,a), δ2(q,a))`;
   - final depende da operação:
     - união: `p ∈ F1 ou q ∈ F2`;
     - interseção: `p ∈ F1 e q ∈ F2`;
     - diferença: `p ∈ F1 e q ∉ F2`.
5. Nomear os estados como `P1`, `P2`, ...; só pares alcançáveis são criados.

**Complexidade:** O(|Q1| · |Q2| · |Σ|); memória O(|Q1| · |Q2|).

**Corretude:** para cada palavra `w`, o par após ler `w` é
`(δ1(q0_1,w), δ2(q0_2,w))`; a condição final implementa exatamente a
operação de conjuntos. A completação com `∅` só adiciona estados não finais
para transições ausentes, preservando as linguagens.

## 9. Operação 9 — complemento

**Função:** `automato_complemento`.

**Passos:**

1. Garantir AFD.
2. Completar o AFD com `∅` (se faltarem transições).
3. Inverter os finais: todo estado que não era final passa a final e
   vice-versa.

**Complexidade:** O(n · |Σ|) para completar + O(n) para inverter.

**Corretude:** em um AFD completo sobre `Σ`, cada palavra tem exatamente um
caminho; inverter os finais troca aceitação por rejeição, ou seja,
`L(complemento) = Σ* \ L(original)`.

## 10. Resultado JSON e exportação TXT

**Funções:** `salvar_automato_json` (resultado de operação em JSON),
`salvar_automato_txt` (resultado `.txt`), `salvar_automata_txt` (exportação
`-e`) e `salvar_originais_resultado_txt` (menu `E` “originais + resultado”).

- O resultado JSON de operação grava os cinco campos do SRS; as transições
  agrupadas são expandidas em triplas `[origem, destino, símbolo]`. Esse
  arquivo é relido pelo parser.
- A exportação TXT é legível e contém:
  - `Descrição`, se houver;
  - `Alfabeto`, `Estados`, `Estados Iniciais`, `Estados Finais`;
  - `Transições` no formato `origem --símbolo--> destino`;
  - uma seção para um autômato;
  - duas seções `AUTOMATO 1`/`AUTOMATO 2` no `-e` com dois;
  - três seções no menu `E` “originais + resultado”: as duas originais e
    `RESULTADO — automato1 atual`.
- A descrição é propagada para o resultado das operações e impressa no
  console/TXT; o JSON de operação permanece com cinco campos.
- Strings JSON são escapadas (`"`, `\`, controles); o TXT imprime o texto
  legível.

**Complexidade:** O(número de estados + triplas).

**Corretude:** o JSON gerado é sintaticamente válido e recarregável; o TXT
representa fielmente o autômato (estados, iniciais, finais e transições).

## 11. Resumo de complexidade

| Operação | Complexidade | Memória |
|---|---|---|
| Parser | O(tamanho do arquivo + triplas) | O(autômato) |
| Fecho-λ | O(V + E_λ) por fecho | O(V) |
| 1 multi→λ | O(N) | O(1) |
| 2 λ→AFN | O(n²·\|Σ\| + n·m) aprox. | O(n²) |
| 3 AFN→AFD | O(2^n · n · \|Σ\|) pior caso | O(2^n) |
| 4 minimizar | O(n²·\|Σ\|) | O(n²) |
| 5 palavra | O(\|w\|·n·\|Σ\|) aprox. | O(n) |
| 6–8 produto | O(n1·n2·\|Σ\|) | O(n1·n2) |
| 9 complemento | O(n·\|Σ\|) | O(n) |
| exportação | O(n + triplas) | O(1) além do arquivo |

A coluna de memória é auxiliar, além do autômato de saída; a operação 1
adiciona N transições ao autômato.
