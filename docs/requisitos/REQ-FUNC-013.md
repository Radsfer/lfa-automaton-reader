# Ficha de Requisito

> **Norma de referência:** ISO/IEC/IEEE 29148:2018 (Seções 5.2.5 e 5.2.8)

---

## Identificação

| Campo | Valor |
|-------|-------|
| **ID** | `REQ-FUNC-013` |
| **Autores/Integrantes** | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira |
| **Nome** | Erro quando automato2 está ausente |
| **Tipo** | Funcional |
| **Prioridade** | Essencial |
| **Status** | Implementado |
| **Versão** | 1.0 |

---

## Descrição

### Texto do Requisito
> O sistema deve encerrar com mensagem de erro que cite "automato2" quando a operação de união, interseção ou subtração for solicitada e "automato2" estiver ausente.

### Condições de Aplicação
- A operação é 6, 7 ou 8.
- O JSON não contém "automato2".

---

## Rastreabilidade

| Campo | Valor |
|-------|-------|
| **Fonte (Source)** | SRS, seção 3.2 |
| **Requisito Pai** | [SRS_TRABALHO_LFA_v1.0](../SRS_TRABALHO_LFA_v1.0.md) |
| **Requisitos Filhos** | Nenhum |
| **Casos de Uso / Histórias Relacionadas** | Operações 6, 7 e 8. |

---

## Justificativa (Rationale)

Evitar resultados indefinidos em operações binárias sem o segundo autômato.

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
Funcionalidade: Operação binária sem automato2
  Cenário: Solicitar união sem o segundo autômato
    Dado um JSON com apenas o automato1
    Quando a operação 6 é solicitada
    Então o sistema exibe erro citando "automato2"
    E não gera resultado
```

### Casos de Teste Associados
| ID do Teste | Descrição | Resultado Esperado |
|-------------|-----------|--------------------|
| TEST-FUNC-013 | União sem automato2 | O sistema exibe erro citando "automato2" e não gera resultado. |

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
- REQ-FUNC-001, REQ-FUNC-002, REQ-FUNC-008, REQ-FUNC-009 e REQ-FUNC-010.

### Notas e Suposições
- Implementação em `src/main.c` (`aplicar_operacao`); testes em `tests/test_c_extras.py`.

### Anexos / Referências
- [SRS](../SRS_TRABALHO_LFA_v1.0.md)
- [Documentação técnica](../DOCUMENTACAO.md)
- [Matriz de testes](../TESTES.md)

---

## Histórico de Alterações

| Versão | Data | Autor | Alteração |
|--------|------|-------|-----------|
| 1.0 | 29/11/2026 | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira | Individualização a partir da SRS 1.1 |
