# Especificação de Requisitos de Software (SRS)

> **Norma de referência:** ISO/IEC/IEEE 29148:2018  
> **Projeto:** Trabalho de Linguagens Formais e Autômatos — Manipulação de Autômatos Finitos  
> **Versão:** 1.1  
> **Data:** 29/11/2026  
> **Integrantes:** Luiza Magalhães Miranda e Rafael Adolfo Silva Ferreira

> **Revisão 1.1 (29/11/2026):** Luiza Magalhães Miranda — responsável pela
> revisão e atualização da SRS para a entrega final em C.

---

## Histórico de Revisões

| Versão | Data | Autor | Alterações |
|--------|------|-------|------------|
| 1.0 | 07/11/2026 | Rafael Adolfo Silva Ferreira | Rascunho inicial |
| 1.1 | 29/11/2026 | Luiza Magalhães Miranda | Revisão para a entrega final em C: consistência com a implementação, testes, lambda `λ`, exportação TXT, `descricao` e referências internas |

---

## 1. Introdução

### 1.1 Propósito (Purpose)
Este documento especifica os requisitos do sistema de manipulação de autômatos finitos, responsável por ler autômatos em JSON, convertê-los entre AFN, AFN-lambda e AFD, minimizá-los, testar palavras e realizar operações entre autômatos.

### 1.2 Escopo (Scope)
- **a)** Produto: Manipulador de Autômatos Finitos (nome provisório);
- **b)** O produto lerá um ou dois autômatos em JSON e executará as 9 operações do trabalho: conversão de AFN com múltiplos estados iniciais para AFN-lambda, AFN-lambda para AFN, AFN para AFD, minimização de AFD, teste de palavras, união, interseção, subtração e complemento;
- **c)** Objetivo: atender ao trabalho da disciplina, com entrega em 29/11/2026 às 23h59, usando C (puro) como linguagem de implementação;
- **d)** Não há especificação de nível superior além do enunciado no quadro.

### 1.3 Referências (References)

| Referência | Título | Versão | Data | Fonte |
|------------|--------|--------|------|-------|
| [REF-001] | Foto do quadro: formato de entrada, linguagens extra e prazo (trab-lfa.jpeg) | — | — | Disciplina |
| [REF-002] | Foto do quadro: lista das 9 operações (trab-lfa-how.jpeg) | — | — | Disciplina |
| [REF-003] | ISO/IEC/IEEE 29148:2018 | 2018 | 2018 | ISO/IEC/IEEE |

### 1.4 Termos (Terms)

| Termo | Definição |
|-------|-----------|
| Autômato finito | Modelo formado por alfabeto, estados, estados iniciais, estados finais e transições |
| Transição lambda | Transição sem consumo de símbolo, representada por "λ" na entrada; "&", "ε", "epsilon", "eps" e "lambda" são aliases aceitos |
| Fecho-lambda | Conjunto de estados alcançáveis de um estado apenas por transições lambda |
| Estado de erro | Estado não final, sem saída para outro estado, usado para completar um AFD |

### 1.5 Abreviações (Abbreviations)

| Abreviação | Significado |
|------------|-------------|
| SRS | Software Requirements Specification |
| AFN | Autômato Finito Não Determinístico |
| AFN-lambda | AFN com transições lambda |
| AFD | Autômato Finito Determinístico |
| JSON | JavaScript Object Notation |
| TBD | To Be Defined (a definir) |

---

## 2. Visão Geral do Produto (Product Overview)

### 2.1 Perspectiva do Produto (Product Perspective)
Produto independente, executado por linha de comando, que recebe um arquivo JSON e produz um autômato resultante ou uma resposta de aceitação de palavras.

#### 2.1.1 Interfaces de Sistema
Não aplicável.

#### 2.1.2 Interfaces de Usuário
Interface textual: menu interativo e linha de comando. As palavras podem ser digitadas no terminal ou lidas de um arquivo TXT com uma palavra por linha; o(s) AF(s) atual(is) podem ser exportados em TXT (TBD-001).

#### 2.1.3 Interfaces de Hardware
Não aplicável.

#### 2.1.4 Interfaces de Software
Compilador C (gcc ou clang, C11; nome e versão em TBD-006), sem bibliotecas externas. Formato de dados: JSON conforme [REF-001].

Estrutura da entrada:
```json
{
  "automato1": {
    "descricao": "Exemplo A1 do quadro",
    "alfabeto": ["a", "b"],
    "estados": ["Q0", "Q1", "Q2"],
    "estados_finais": ["Q2"],
    "estados_iniciais": ["Q0"],
    "transicoes": [["Q0","Q0","a"], ["Q0","Q0","b"], ["Q0","Q1","a"], ["Q1","Q2","b"], ["Q1","Q2","λ"]]
  },
  "automato2": { }
}
```
Cada transição tem a forma [origem, destino, símbolo]. "automato2" é opcional. Cada autômato pode ter o campo opcional "descricao" (string), que é um metadado: não participa das operações, é impresso no resultado e preservado na exportação TXT.

#### 2.1.5 Interfaces de Comunicação
Não aplicável.

#### 2.1.6 Restrições de Memória
TBD-008.

#### 2.1.7 Operações
Menu interativo e execução não interativa por operação, com leitura de arquivo JSON e gravação do resultado.

#### 2.1.8 Requisitos de Adaptação de Site
Não aplicável.

#### 2.1.9 Interfaces com Serviços
Não aplicável.

### 2.2 Funções do Produto (Product Functions)
Ler e validar autômatos; converter (múltiplos iniciais → AFN-lambda → AFN → AFD); minimizar AFD; testar palavras; união, interseção, subtração e complemento; gravar o resultado de operação em JSON; exportar os AFs atuais em TXT; reconhecer, imprimir e preservar a descrição opcional.

### 2.3 Características do Usuário (User Characteristics)
Estudantes e avaliador da disciplina, com conhecimento de teoria de autômatos e uso de linha de comando.

### 2.4 Limitações (Limitations)
- Linguagem de implementação: C (puro, C11), sem bibliotecas externas (REQ-DES-001);
- Prazo: 29/11/2026 às 23h59 (REQ-CONF-001);
- A implementação C deve ser acompanhada de uma suíte de testes automatizados que valide o parser, as operações e os casos-limite (REQ-DES-002).

### 2.5 Suposições e Dependências (Assumptions and Dependencies)
- A entrega usa C (puro) como linguagem extra;
- As operações binárias (itens 6 a 8) recebem dois AFDs; o complemento (item 9) recebe um AFD;
- A suíte de testes automatizados deve cobrir o parser, as operações e os casos-limite (TBD-007).

### 2.6 Distribuição de Requisitos (Apportioning of Requirements)
Alocação por módulo C; a suíte de testes automatizados cobre o comportamento esperado (TBD-007). Nenhum requisito adiado para versões futuras.

### 2.7 Requisitos Especificados (Specified Requirements)
Os requisitos estão na seção 3 e em fichas individuais em `docs/requisitos/`; a identificação única é `REQ-[CATEGORIA]-[NNN]`. O índice das fichas está em [`docs/requisitos/README.md`](requisitos/README.md).

---

## 3. Requisitos Específicos (Specific Requirements)

### 3.1 Interfaces Externas (External Interfaces)

| Item | Propósito | Fonte/Destino | Formato |
|------|-----------|---------------|---------|
| Arquivo de entrada | Fornecer "automato1" e, opcionalmente, "automato2" | Usuário | JSON (seção 2.1.4) |
| Palavras de teste | Palavras a verificar | Usuário | TBD-001 |
| Arquivo de saída | Autômato resultante | Usuário | JSON, mesmos campos da entrada |
| Exportação de AFs | AF(s) atual(is), sem transformação | Usuário | TXT legível (uma ou duas seções) |
| Descrição | Metadado textual opcional por autômato | Usuário | string JSON; impressa no resultado/exportação TXT |
| Mensagens de erro | Informar entrada inválida | Usuário | Texto |

### 3.2 Funções (Functions)

| ID | Requisito |
|----|-----------|
| REQ-FUNC-001 | O sistema deve ler um arquivo JSON contendo o objeto "automato1" e, opcionalmente, o objeto "automato2", cada um com os campos "alfabeto", "estados", "estados_finais", "estados_iniciais" e "transicoes" e, opcionalmente, "descricao". |
| REQ-FUNC-002 | O sistema deve rejeitar, com mensagem de erro que identifique o campo e o valor inválidos, todo autômato em que: (a) um estado final ou inicial não pertença a "estados"; (b) uma transição referencie estado inexistente; (c) o símbolo de uma transição não pertença ao alfabeto nem seja "λ"; (d) o alfabeto contenha "λ" ou um alias reservado; (e) haja chave duplicada no documento, no autômato ou na transição. |
| REQ-FUNC-003 | O sistema deve converter um AFN com N estados iniciais (N ≥ 2) em um AFN-lambda equivalente com exatamente um estado inicial, adicionando um novo estado inicial com transições "λ" para cada estado inicial original. |
| REQ-FUNC-004 | O sistema deve converter um AFN-lambda em um AFN equivalente sem transições "λ", calculando o fecho-lambda de cada estado e ajustando transições e estados finais. Se não houver transições λ, deve devolver um AFN equivalente ao de entrada. |
| REQ-FUNC-005 | O sistema deve converter um AFN em um AFD equivalente pela construção de subconjuntos, gerando somente os estados alcançáveis a partir do estado inicial. |
| REQ-FUNC-006 | O sistema deve produzir, a partir de um AFD, o AFD equivalente com o menor número possível de estados, removendo estados inalcançáveis e unindo estados equivalentes. |
| REQ-FUNC-007 | O sistema deve informar, para cada palavra fornecida, se ela é aceita ou rejeitada pelo autômato indicado, incluindo a palavra vazia. Com dois autômatos carregados, o menu deve permitir escolher entre o automato1 atual/resultado, o automato2 original e o automato1 original. |
| REQ-FUNC-008 | O sistema deve gerar um AFD que reconheça a união das linguagens de dois AFDs ("automato1" e "automato2"). |
| REQ-FUNC-009 | O sistema deve gerar um AFD que reconheça a interseção das linguagens de dois AFDs. |
| REQ-FUNC-010 | O sistema deve gerar um AFD que reconheça a diferença L1 − L2 entre as linguagens de dois AFDs, na ordem "automato1" menos "automato2". |
| REQ-FUNC-011 | O sistema deve gerar um AFD que reconheça o complemento da linguagem de um AFD, completando-o previamente com estado de erro quando houver transições ausentes e invertendo os estados finais. |
| REQ-FUNC-012 | O sistema deve gravar o autômato resultante de cada operação em JSON com os mesmos campos do formato de entrada ou, quando o caminho de saída terminar em `.txt`, em TXT legível com os mesmos dados. |
| REQ-FUNC-013 | O sistema deve encerrar com mensagem de erro que cite "automato2" quando a operação de união, interseção ou subtração for solicitada e "automato2" estiver ausente. |
| REQ-FUNC-014 | O sistema deve permitir exportar o(s) AF(s) atual(is) sem transformação para TXT. Quando houver `automato2`, o menu deve permitir escolher entre somente o autômato atual (resultado) ou os originais + resultado; “somente atual” gera uma seção, e “originais + resultado” gera as seções `AUTOMATO 1 — original`, `AUTOMATO 2 — original` e `RESULTADO — automato1 atual`. O TXT deve listar alfabeto, estados, iniciais, finais e transições. |
| REQ-FUNC-015 | O sistema deve reconhecer e ler o campo opcional `descricao` (string) de cada autômato de entrada, sem usá-lo na semântica das operações, imprimi-lo no resultado (console e TXT) e preservá-lo na exportação TXT (REQ-FUNC-014). O JSON de operação continua com os cinco campos do SRS. |

Sequência de operações: validar (FUNC-002) antes de qualquer operação; conversão completa AFN com múltiplos iniciais → AFN-lambda → AFN → AFD (FUNC-003 a FUNC-005). Respostas a situações anormais: FUNC-002 e FUNC-013.

### 3.3 Requisitos de Usabilidade
TBD-009.

### 3.4 Requisitos de Desempenho
TBD-008. Valores numéricos serão definidos após medição.

### 3.5 Requisitos Lógicos de Banco de Dados
Não aplicável.

### 3.6 Restrições de Design

| ID | Requisito |
|----|-----------|
| REQ-DES-001 | O sistema deve ser implementado em C (C11), sem bibliotecas externas. |
| REQ-DES-002 | O sistema deve ser acompanhado de uma suíte de testes automatizados que valide o parser, as operações e os casos-limite. |
| REQ-CONF-001 | O sistema e a documentação devem ser entregues até 29/11/2026 às 23h59. |

### 3.7 Conformidade com Padrões
Formato de entrada e saída conforme [REF-001] (REQ-FUNC-001 e REQ-FUNC-012). Prazo em REQ-CONF-001.

### 3.8 Atributos do Sistema de Software
- **Manutenibilidade:** um módulo C por operação (TBD-007);
- **Portabilidade:** gcc/clang em macOS, Debian, Ubuntu e Linux Mint, com C11 (TBD-006).

---

## 4. Verificação (Verification)

| Requisito | Método | Critério de aceitação |
|-----------|--------|-----------------------|
| REQ-FUNC-001 | Teste | o sistema carrega 3 estados, 2 símbolos, 1 estado inicial, 1 estado final e 5 transições |
| REQ-FUNC-002 | Teste | o sistema encerra com erro citando "transicoes" e "Q9" e não executa a operação; também rejeita λ no alfabeto e chave duplicada |
| REQ-FUNC-003 | Teste, Inspeção / Revisão | o AFN-lambda resultante tem 1 estado inicial com transições "λ" para Q0 e Q1 e reconhece a mesma linguagem |
| REQ-FUNC-004 | Teste | o AFN resultante não contém transições "λ", Q1 é estado final e as palavras "a", "ba" e "ab" são aceitas; sem λ na entrada, a saída é equivalente à entrada |
| REQ-FUNC-005 | Teste | cada par (estado, símbolo) do AFD possui no máximo uma transição e a linguagem reconhecida é a mesma |
| REQ-FUNC-006 | Teste, Análise | os estados equivalentes são unidos e o número de estados diminui sem alterar a linguagem |
| REQ-FUNC-007 | Teste, Demonstração | o sistema responde aceita, aceita, rejeitada e rejeitada, respectivamente; com dois autômatos, testa a opção escolhida (atual/resultado, automato2 ou automato1 original) |
| REQ-FUNC-008 | Teste | uma palavra é aceita pelo resultado se, e somente se, for aceita por L1 ou por L2 |
| REQ-FUNC-009 | Teste | uma palavra é aceita pelo resultado se, e somente se, for aceita por L1 e por L2 |
| REQ-FUNC-010 | Teste | uma palavra é aceita pelo resultado se, e somente se, for aceita por L1 e rejeitada por L2 |
| REQ-FUNC-011 | Teste | uma palavra de {a,b}* é aceita pelo resultado se, e somente se, for rejeitada por L1 |
| REQ-FUNC-012 | Teste, Inspeção / Revisão | o arquivo contém "alfabeto", "estados", "estados_finais", "estados_iniciais" e "transicoes" em JSON válido ou, no caminho `.txt`, os mesmos dados em TXT legível |
| REQ-FUNC-013 | Teste | o sistema exibe erro citando "automato2" e não gera resultado |
| REQ-FUNC-014 | Teste, Inspeção / Revisão | o arquivo exportado é TXT; com dois AFs, “somente atual” contém uma seção e “originais + resultado” contém as três seções; com um AF, uma seção; lista os cinco campos |
| REQ-FUNC-015 | Teste | um autômato com `descricao` carrega e opera normalmente; o resultado (console/TXT) imprime o texto e a exportação TXT o preserva; o JSON de operação mantém os cinco campos |
| REQ-DES-001 | Inspeção / Revisão | as operações do trabalho são executadas por um programa C |
| REQ-DES-002 | Inspeção / Revisão, Teste | a suíte de testes automatizados passa (229/229 no C) |
| REQ-CONF-001 | Inspeção / Revisão | a submissão ocorre em até 29/11/2026 às 23h59 |

Autômato de referência para os testes: A1 do quadro. Ele aceita as palavras terminadas em "a" ou em "ab".

As fichas individuais, com critérios de aceitação e casos de teste, estão no
[índice de requisitos](requisitos/README.md).

---

## 5. Informações de Suporte (Supporting Information)
A numeração das operações segue a ordem do quadro: 1 múltiplos iniciais → AFN-lambda; 2 AFN-lambda → AFN; 3 AFN → AFD; 4 minimizar AFD; 5 teste de palavras; 6 união; 7 interseção; 8 subtração; 9 complemento. Estas informações fazem parte dos requisitos.

---

## Apêndice C — Lista de Itens a Definir (TBD)

| ID | Localização | Descrição | Responsável | Prazo |
|----|-------------|-----------|-------------|-------|
| TBD-001 | 2.1.2, FUNC-007, FUNC-012 | Como o usuário escolhe a operação, informa palavras (e a palavra vazia) e o arquivo de saída | Rafael | 12/11/2026 |
| TBD-002 | FUNC-008 a FUNC-010 | Tratamento de alfabetos diferentes entre os dois autômatos | Rafael | 12/11/2026 |
| TBD-003 | FUNC-003 | Comportamento com 1 estado inicial | Rafael | 12/11/2026 |
| TBD-004 | FUNC-005 | Nomeação dos estados gerados na determinização | Rafael | 12/11/2026 |
| TBD-005 | FUNC-006 | AFD parcial ou completo na entrada da minimização | Rafael | 12/11/2026 |
| TBD-006 | 2.1.4, DES-001 | Compilador C e versão (gcc/clang) | Rafael | 12/11/2026 |
| TBD-007 | DES-002 | Escopo da suíte de testes automatizados | Rafael | 10/11/2026 |
| TBD-008 | 2.1.6, 3.4 | Limites de memória e desempenho | Rafael | 15/11/2026 |
| TBD-009 | 3.3 | Requisitos de usabilidade | Rafael | 15/11/2026 |
