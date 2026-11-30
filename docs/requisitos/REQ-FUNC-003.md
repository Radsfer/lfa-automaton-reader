# Ficha de Requisito

> **Norma de referência:** ISO/IEC/IEEE 29148:2018 (Seções 5.2.5 e 5.2.8)

---

## Identificação

| Campo | Valor |
|-------|-------|
| **ID** | `REQ-FUNC-003` |
| **Autores/Integrantes** | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira |
| **Nome** | Conversão de múltiplos estados iniciais |
| **Tipo** | Funcional |
| **Prioridade** | Essencial |
| **Status** | Implementado |
| **Versão** | 1.0 |

---

## Descrição

### Texto do Requisito
> O sistema deve converter um AFN com N estados iniciais (N ≥ 2) em um AFN-lambda equivalente com exatamente um estado inicial, adicionando um novo estado inicial com transições "λ" para cada estado inicial original.

### Condições de Aplicação
- O autômato tem N ≥ 2 estados iniciais.
- A operação 1 é solicitada.

---

## Rastreabilidade

| Campo | Valor |
|-------|-------|
| **Fonte (Source)** | SRS, seção 3.2 |
| **Requisito Pai** | [SRS_TRABALHO_LFA_v1.0](../SRS_TRABALHO_LFA_v1.0.md) |
| **Requisitos Filhos** | Nenhum |
| **Casos de Uso / Histórias Relacionadas** | Operação 1. |

---

## Justificativa (Rationale)

Permitir a sequência de conversões a partir de um AFN com vários estados iniciais.

---

## Critérios de Verificação e Aceitação

### Método de Verificação
- [x] Inspeção / Revisão
- [x] Teste
- [ ] Demonstração
- [ ] Análise
- [ ] Simulação

### Critérios de Aceitação (Gherkin / BDD recomendado)
```gherkin
Funcionalidade: Conversão de múltiplos estados iniciais
  Cenário: Converter um AFN com dois estados iniciais
    Dado um AFN com os estados iniciais Q0 e Q1
    Quando a operação 1 é aplicada
    Então o AFN-lambda resultante tem um novo estado inicial
    E há transições λ do novo inicial para Q0 e Q1
```

### Casos de Teste Associados
| ID do Teste | Descrição | Resultado Esperado |
|-------------|-----------|--------------------|
| TEST-FUNC-003 | AFN com dois estados iniciais | O AFN-lambda resultante tem 1 estado inicial com transições "λ" para Q0 e Q1 e reconhece a mesma linguagem. |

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
- REQ-FUNC-001 e REQ-FUNC-002.

### Notas e Suposições
- Implementação em `src/conversores.c` (`automato_multi_para_afne`); testes em `tests/test_srs.py`.

### Anexos / Referências
- [SRS](../SRS_TRABALHO_LFA_v1.0.md)
- [Documentação técnica](../DOCUMENTACAO.md)
- [Matriz de testes](../TESTES.md)

---

## Histórico de Alterações

| Versão | Data | Autor | Alteração |
|--------|------|-------|-----------|
| 1.0 | 29/11/2026 | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira | Individualização a partir da SRS 1.1 |
