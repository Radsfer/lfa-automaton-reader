# Ficha de Requisito

> **Norma de referência:** ISO/IEC/IEEE 29148:2018 (Seções 5.2.5 e 5.2.8)

---

## Identificação

| Campo | Valor |
|-------|-------|
| **ID** | `REQ-FUNC-002` |
| **Autores/Integrantes** | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira |
| **Nome** | Validação da entrada |
| **Tipo** | Funcional |
| **Prioridade** | Essencial |
| **Status** | Implementado |
| **Versão** | 1.0 |

---

## Descrição

### Texto do Requisito
> O sistema deve rejeitar, com mensagem de erro que identifique o campo e o valor inválidos, todo autômato em que: (a) um estado final ou inicial não pertença a "estados"; (b) uma transição referencie estado inexistente; (c) o símbolo de uma transição não pertença ao alfabeto nem seja "λ"; (d) o alfabeto contenha "λ" ou um alias reservado; (e) haja chave duplicada no documento, no autômato ou na transição.

### Condições de Aplicação
- O autômato foi lido pelo parser.
- A validação ocorre antes de qualquer operação.
- Casos com λ/alias no alfabeto ou chaves duplicadas também são rejeitados.
- A mensagem identifica campo e valor inválidos.

---

## Rastreabilidade

| Campo | Valor |
|-------|-------|
| **Fonte (Source)** | SRS, seção 3.2 |
| **Requisito Pai** | [SRS_TRABALHO_LFA_v1.0](../SRS_TRABALHO_LFA_v1.0.md) |
| **Requisitos Filhos** | Nenhum |
| **Casos de Uso / Histórias Relacionadas** | Toda carga de JSON. |

---

## Justificativa (Rationale)

Evitar que operações sejam executadas sobre uma estrutura inconsistente.

---

## Critérios de Verificação e Aceitação

### Método de Verificação
- [ ] Inspeção / Revisão
- [x] Teste
- [ ] Demonstração
- [ ] Análise
- [ ] Simulação

### Critérios de Aceitação (Gherkin / BDD recomendado)
```gherkin
Funcionalidade: Validação da entrada
  Cenário: Rejeitar transição para estado inexistente
    Dado um autômato com uma transição para "Q9"
    Quando o sistema tenta carregar o autômato
    Então o sistema encerra com erro citando "transicoes" e "Q9"
    E a operação não é executada
```

### Casos de Teste Associados
| ID do Teste | Descrição | Resultado Esperado |
|-------------|-----------|--------------------|
| TEST-FUNC-002 | Autômato com estado inexistente, λ no alfabeto ou chave duplicada | O sistema encerra com erro citando "transicoes"/"Q9", "reservado" ou "duplicada", conforme o caso, e não executa a operação. |

---

## Análise de Conformidade com a Norma

| Característica | Atende? | Observações |
|----------------|---------|-------------|
| **Necessary (Necessário)** | [x] Sim [ ] Não | Requisito previsto no escopo da disciplina. |
| **Appropriate (Apropriado)** | [x] Sim [ ] Não | Descreve o comportamento esperado, não a implementação. |
| **Unambiguous (Não ambíguo)** | [x] Sim [ ] Não | Critério de aceitação objetivo. |
| **Complete (Completo)** | [x] Sim [ ] Não | Condições, entrada e resultado descritos. |
| **Singular (Singular)** | [x] Sim [ ] Não | Uma capacidade por ficha. |
| **Feasible (Factível)** | [x] Sim [ ] Não | Implementado e coberto pela suíte. |
| **Verifiable (Verificável)** | [x] Sim [ ] Não | Método e caso de teste definidos. |
| **Correct (Correto)** | [x] Sim [ ] Não | Derivado da SRS 1.1. |
| **Conforming (Conforme)** | [x] Sim [ ] Não | Segue o template ISO/IEC/IEEE 29148. |

---

## Informações Complementares

### Restrições e Dependências
- REQ-FUNC-001.

### Notas e Suposições
- Validação em `src/leitorjson.c` (`build_automaton`); testes em `tests/casos_srs/bad_state.json` e `tests/test_srs.py`.

### Anexos / Referências
- [SRS](../SRS_TRABALHO_LFA_v1.0.md)
- [Documentação técnica](../DOCUMENTACAO.md)
- [Matriz de testes](../TESTES.md)

---

## Histórico de Alterações

| Versão | Data | Autor | Alteração |
|--------|------|-------|-----------|
| 1.0 | 29/11/2026 | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira | Individualização a partir da SRS 1.1 |
