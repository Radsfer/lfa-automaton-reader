# Ficha de Requisito

> **Norma de referência:** ISO/IEC/IEEE 29148:2018 (Seções 5.2.5 e 5.2.8)

---

## Identificação

| Campo | Valor |
|-------|-------|
| **ID** | `REQ-FUNC-014` |
| **Autores/Integrantes** | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira |
| **Nome** | Exportação TXT dos autômatos atuais |
| **Tipo** | Funcional |
| **Prioridade** | Essencial |
| **Status** | Implementado |
| **Versão** | 1.0 |

---

## Descrição

### Texto do Requisito
> O sistema deve permitir exportar o(s) AF(s) atual(is) sem transformação para TXT. Quando houver `automato2`, o menu deve permitir escolher entre somente o autômato atual (resultado), ambos ou os originais + resultado; “ambos” gera as seções `AUTOMATO 1` e `AUTOMATO 2`, “somente atual” gera uma seção e “originais + resultado” gera também `RESULTADO — automato1 atual`. O TXT deve listar alfabeto, estados, iniciais, finais e transições.

### Condições de Aplicação
- Há pelo menos um autômato carregado.
- A exportação -e ou a opção E do menu é solicitada.
- Com dois autômatos, o menu E permite escolher “somente atual”, “ambos” ou “originais + resultado”.

---

## Rastreabilidade

| Campo | Valor |
|-------|-------|
| **Fonte (Source)** | SRS, seção 3.2 |
| **Requisito Pai** | [SRS_TRABALHO_LFA_v1.0](../SRS_TRABALHO_LFA_v1.0.md) |
| **Requisitos Filhos** | Nenhum |
| **Casos de Uso / Histórias Relacionadas** | Exportação -e e menu E. |

---

## Justificativa (Rationale)

Permitir inspecionar o autômato atual sem executar uma operação.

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
Funcionalidade: Exportação TXT
  Cenário: Exportar dois autômatos
    Dado um JSON com automato1 e automato2
    Quando a exportação com "ambos" é solicitada
    Então o TXT contém as seções AUTOMATO 1 e AUTOMATO 2

  Cenário: Exportar originais + resultado
    Dado um JSON com automato1 e automato2 e uma operação aplicada
    Quando a exportação com "originais + resultado" é solicitada
    Então o TXT contém AUTOMATO 1 original, AUTOMATO 2 original e RESULTADO
    E lista alfabeto, estados, iniciais, finais e transições
```

### Casos de Teste Associados
| ID do Teste | Descrição | Resultado Esperado |
|-------------|-----------|--------------------|
| TEST-FUNC-014 | Exportação com um e dois autômatos | O arquivo exportado é TXT; com dois AFs, “ambos” contém AUTOMATO 1/AUTOMATO 2, “somente atual” contém uma seção e “originais + resultado” contém as três seções; com um AF, uma seção; lista os cinco campos. |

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
- Implementação em `src/escritortxt.c` e `src/main.c`; testes em `tests/test_c_extras.py`.

### Anexos / Referências
- [SRS](../SRS_TRABALHO_LFA_v1.0.md)
- [Documentação técnica](../DOCUMENTACAO.md)
- [Matriz de testes](../TESTES.md)

---

## Histórico de Alterações

| Versão | Data | Autor | Alteração |
|--------|------|-------|-----------|
| 1.0 | 29/11/2026 | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira | Individualização a partir da SRS 1.1 |
