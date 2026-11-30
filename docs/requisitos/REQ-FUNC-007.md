# Ficha de Requisito

> **Norma de referência:** ISO/IEC/IEEE 29148:2018 (Seções 5.2.5 e 5.2.8)

---

## Identificação

| Campo | Valor |
|-------|-------|
| **ID** | `REQ-FUNC-007` |
| **Autores/Integrantes** | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira |
| **Nome** | Teste de palavras |
| **Tipo** | Funcional |
| **Prioridade** | Essencial |
| **Status** | Implementado |
| **Versão** | 1.0 |

---

## Descrição

### Texto do Requisito
> O sistema deve informar, para cada palavra fornecida, se ela é aceita ou rejeitada pelo autômato indicado, incluindo a palavra vazia. Com dois autômatos carregados, o menu deve permitir escolher entre o automato1 atual/resultado, o automato2 original e o automato1 original.

### Condições de Aplicação
- Há um autômato carregado.
- A palavra é fornecida pelo terminal ou por TXT.
- A palavra vazia é representada por λ ou <vazio>.
- Com dois autômatos, a escolha do autômato é feita antes do modo de teste.

---

## Rastreabilidade

| Campo | Valor |
|-------|-------|
| **Fonte (Source)** | SRS, seção 3.2 |
| **Requisito Pai** | [SRS_TRABALHO_LFA_v1.0](../SRS_TRABALHO_LFA_v1.0.md) |
| **Requisitos Filhos** | Nenhum |
| **Casos de Uso / Histórias Relacionadas** | Operação 5. |

---

## Justificativa (Rationale)

Verificar o comportamento do autômato e comparar resultados antes/depois de conversões.

---

## Critérios de Verificação e Aceitação

### Método de Verificação
- [ ] Inspeção / Revisão
- [x] Teste
- [x] Demonstração
- [ ] Análise
- [ ] Simulação

### Critérios de Aceitação (Gherkin / BDD recomendado)
```gherkin
Funcionalidade: Teste de palavras
  Cenário: Testar palavras em um AFN
    Dado um autômato carregado
    Quando o usuário informa as palavras λ, a, ab e b
    Então o sistema responde ACEITA ou REJEITA para cada palavra
    E a palavra vazia é aceita conforme o autômato
```

### Casos de Teste Associados
| ID do Teste | Descrição | Resultado Esperado |
|-------------|-----------|--------------------|
| TEST-FUNC-007 | Teste de palavra vazia e palavras não vazias | O sistema responde aceita, aceita, rejeitada e rejeitada para as palavras previstas; com dois autômatos, testa a opção escolhida. |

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
- Implementação em `src/simulador.c` e `src/main.c`; testes em `tests/test_c_extras.py` e `tests/test_srs.py`.

### Anexos / Referências
- [SRS](../SRS_TRABALHO_LFA_v1.0.md)
- [Documentação técnica](../DOCUMENTACAO.md)
- [Matriz de testes](../TESTES.md)

---

## Histórico de Alterações

| Versão | Data | Autor | Alteração |
|--------|------|-------|-----------|
| 1.0 | 29/11/2026 | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira | Individualização a partir da SRS 1.1 |
