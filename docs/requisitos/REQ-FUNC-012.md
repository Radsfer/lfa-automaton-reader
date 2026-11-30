# Ficha de Requisito

> **Norma de referência:** ISO/IEC/IEEE 29148:2018 (Seções 5.2.5 e 5.2.8)

---

## Identificação

| Campo | Valor |
|-------|-------|
| **ID** | `REQ-FUNC-012` |
| **Autores/Integrantes** | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira |
| **Nome** | Gravação do resultado em JSON ou TXT |
| **Tipo** | Funcional |
| **Prioridade** | Essencial |
| **Status** | Implementado |
| **Versão** | 1.0 |

---

## Descrição

### Texto do Requisito
> O sistema deve gravar o autômato resultante de cada operação em JSON com os mesmos campos do formato de entrada ou, quando o caminho de saída terminar em `.txt`, em TXT legível com os mesmos dados.

### Condições de Aplicação
- Uma operação foi concluída com sucesso.
- O caminho de saída foi informado ou o padrão resultado.json será usado.

---

## Rastreabilidade

| Campo | Valor |
|-------|-------|
| **Fonte (Source)** | SRS, seção 3.2 |
| **Requisito Pai** | [SRS_TRABALHO_LFA_v1.0](../SRS_TRABALHO_LFA_v1.0.md) |
| **Requisitos Filhos** | Nenhum |
| **Casos de Uso / Histórias Relacionadas** | Saída de qualquer operação. |

---

## Justificativa (Rationale)

Permitir reutilizar o resultado em operações posteriores ou inspecioná-lo em texto.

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
Funcionalidade: Gravação do resultado
  Cenário: Salvar o resultado de uma operação
    Dado um caminho de saída terminado em .txt
    Quando a operação é concluída
    Então o arquivo TXT contém os mesmos dados do autômato
    E um caminho .json produz JSON válido com os cinco campos
```

### Casos de Teste Associados
| ID do Teste | Descrição | Resultado Esperado |
|-------------|-----------|--------------------|
| TEST-FUNC-012 | Saída JSON e TXT | O arquivo contém "alfabeto", "estados", "estados_finais", "estados_iniciais" e "transicoes" em JSON válido ou, no caminho .txt, os mesmos dados em TXT legível. |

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
- REQ-FUNC-001, REQ-FUNC-002 e a operação correspondente.

### Notas e Suposições
- Implementação em `src/escritorjson.c`, `src/escritortxt.c` e `src/main.c`; testes em `tests/test_c_extras.py` e `tests/test_srs.py`.

### Anexos / Referências
- [SRS](../SRS_TRABALHO_LFA_v1.0.md)
- [Documentação técnica](../DOCUMENTACAO.md)
- [Matriz de testes](../TESTES.md)

---

## Histórico de Alterações

| Versão | Data | Autor | Alteração |
|--------|------|-------|-----------|
| 1.0 | 29/11/2026 | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira | Individualização a partir da SRS 1.1 |
