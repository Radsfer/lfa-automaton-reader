# Casos difíceis para os algoritmos

> **Autoria:** Rafael Adolfo Silva Ferreira e Luiza Magalhães Miranda.


Estudo complementar da entrega; este documento não altera o código de produção.

## Referências usadas

- Harvard, *NFAs vs. DFAs / Closure Properties*: construção de subconjuntos
  gera até \(2^n\) estados e usa a linguagem “o n-ésimo símbolo da direita é
  `a`” como exemplo de explosão:
  <https://people.seas.harvard.edu/~salil/cs121/fall12/lecnotes/SubsetClosure.pdf>
- Harvard, *Regular Expressions*: qualquer NFA de \(n\) estados pode virar um
  DFA de \(2^n\) estados:
  <https://scholar.harvard.edu/files/harrylewis/files/re_0.pdf>
- University of Nottingham, notas de Minimização: algoritmo de tabela
  (table-filling), que é \(O(n^2)\):
  <https://people.cs.nott.ac.uk/pszvc/g52mal/g52mal-notes.pdf>
- JKU, *Synchronized Product of Two Automata*: o produto tem estados
  \(Q_A \times Q_B\):
  <https://moodle.risc.jku.at/pluginfile.php/15928/course/section/1973/10-verifying-4.pdf?time=1768471042605>

## Casos gerados

1. **NFA “n-ésimo símbolo da direita é 1”**
   - alfabeto `{0,1}`;
   - estados `q0..qn`;
   - `q0` loop em `0/1`;
   - `q0 --1--> q1`;
   - `qi --0/1--> q(i+1)`;
   - final `qn`.
   - O AFD mínimo tem \(2^n\) estados.

2. **Produto de dois contadores**
   - `A` conta `a` módulo \(n\), `B` conta `b` módulo \(n\);
   - o produto tem \(n^2\) estados alcançáveis;
   - operação 6 (união).

3. **Minimização de DFA cíclico**
   - \(n\) estados `S0..S(n-1)`, final `S0`;
   - `a` incrementa, `b` fica;
   - todos os estados são distinguíveis; a tabela é \(O(n^2)\).

## Resultados

Máquina usada: macOS, binário C otimizado (`-O2`). Tempos indicativos.

### NFA → AFD

| n | Estados do AFD | Tempo | Saída JSON |
|---:|---:|---:|---:|
| 10 | 1.024 | 0,02 s | 145 KB |
| 12 | 4.096 | 0,09 s | 669 KB |
| 14 | 16.384 | 0,99 s | 3,0 MB |
| 15 | 32.768 | 3,69 s | 6,4 MB |
| 16 | 65.536 | 16,93 s | 13,6 MB |
| 17 | 131.072 | 93,33 s | 28,6 MB |

O estado final tem exatamente \(2^n\), confirmando a construção de
subconjuntos. A partir de \(n=17\) o tempo já passa de 90 s e a saída passa de
28 MB.

### Produto

| n | Estados | Tempo | Saída |
|---:|---:|---:|---:|
| 50 | 2.500 | 0,02 s | 163 KB |
| 100 | 10.000 | 0,15 s | 666 KB |
| 150 | 22.500 | 0,65 s | 1,6 MB |
| 200 | 40.000 | 2,04 s | 2,8 MB |
| 300 | 90.000 | 10,46 s | 6,4 MB |

O número de estados é \(n^2\). O produto funciona, mas cresce rápido.

### Minimização

| n | Estados de saída | Tempo |
|---:|---:|---:|
| 1.000 | 1.000 | 0,57 s |
| 3.000 | 3.000 | 14,88 s |
| 5.000 | 5.000 | 69,73 s |
| 7.000 | — | timeout em 120 s |

A tabela de distinguibilidade é \(O(n^2)\): 5.000 estados já levam ~70 s e
7.000 não terminaram em 120 s.

## Onde o código pode sofrer

- **AFN→AFD**: a busca de subconjuntos é linear e a saída pode ser
  exponencial. O caso \(n=17\) já leva 93 s e gera 131.072 estados/28 MB.
- **Produto**: a busca de pares é linear; \(n=300\) gera 90.000 estados e leva
  10 s. Valores maiores podem ficar inviáveis.
- **Minimização**: tabela \(n^2\); 5.000 estados ~70 s; 7.000 não terminou em
  120 s.
- **Teste de palavra em AFD enorme**: cada caractere percorre as transições
  lineares; palavras longas em autômatos grandes ficam lentas.
- **Símbolos multi-caractere**: limitação separada, já documentada; o
  simulador é byte a byte.

## Conclusão

Para os autômatos de exercício, o desempenho é tranquilo. Os casos que podem
“travar” são os de explosão exponencial/quadrática:

- NFA de “n-ésimo símbolo da direita” com \(n \ge 17\);
- produtos com centenas de estados por lado;
- minimização com milhares de estados distinguíveis.

Não é um bug de correção; é complexidade algorítmica e tamanho de saída. Se o
professor testar algo nessa faixa, o programa pode demorar ou consumir muita
memória, embora continue sem limite fixo de 50 estados.
