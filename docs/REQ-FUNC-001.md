# Ficha de Requisito

> **Norma de referência:** ISO/IEC/IEEE 29148:2018 (Seções 5.2.5 e 5.2.8)

---

## Identificação

| Campo | Valor |
|-------|-------|
| **ID** | `REQ-FUNC-001` |
| **Autores/Integrantes** | Luiza Magalhães Miranda; Rafael Adolfo Silva Ferreira |
| **Nome** | Leitura da entrada JSON |
| **Tipo** | Funcional |
| **Prioridade** | Essencial |
| **Status** | Proposto |
| **Versão** | 1.0 |

---

## Descrição

### Texto do Requisito
> O sistema deve ler um arquivo JSON contendo o objeto "automato1" e, opcionalmente, o objeto "automato2", cada um com os campos "alfabeto", "estados", "estados_finais", "estados_iniciais" e "transicoes" e, opcionalmente, o campo "descricao" (string).

### Condições de Aplicação
- Condição 1: Arquivo de entrada existente e legível
- Condição 2: "automato2" é lido somente se presente
- Condição 3: "descricao" é lida como metadado, sem uso semântico

---

## Rastreabilidade

| Campo | Valor |
|-------|-------|
| **Fonte (Source)** | Quadro (formato de entrada) |
| **Requisito Pai** | SRS_TRABALHO_LFA_v1.0 |
| **Requisitos Filhos** | Nenhum |
| **Casos de Uso / Histórias Relacionadas** | Nenhum |

---

## Justificativa (Rationale)

Todas as operações dependem de uma entrada padronizada.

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
Funcionalidade: Leitura da entrada JSON
  Cenário: Leitura do autômato A1
    Dado o arquivo JSON contém o autômato A1 em "automato1"
    Quando o sistema lê o arquivo
    Então o sistema carrega 3 estados, 2 símbolos, 1 estado inicial, 1 estado final e 5 transições
```

### Casos de Teste Associados
| ID do Teste | Descrição | Resultado Esperado |
|-------------|-----------|--------------------|
| TEST-FUNC-001 | Leitura do autômato A1 | o sistema carrega 3 estados, 2 símbolos, 1 estado inicial, 1 estado final e 5 transições |
| TEST-FUNC-001b | Leitura com `descricao` | o sistema carrega o autômato e a exportação preserva o texto |

---

## Análise de Conformidade com a Norma

| Característica | Atende? | Observações |
|----------------|---------|-------------|
| **Necessary (Necessário)** | [x] Sim [ ] Não | Capacidade essencial para o trabalho. |
| **Appropriate (Apropriado)** | [x] Sim [ ] Não | Descreve o que, não o como. |
| **Unambiguous (Não ambíguo)** | [x] Sim [ ] Não | Uma única interpretação. |
| **Complete (Completo)** | [x] Sim [ ] Não | Condições e entradas descritas. |
| **Singular (Singular)** | [x] Sim [ ] Não | Uma capacidade por requisito. |
| **Feasible (Factível)** | [x] Sim [ ] Não | Realizável até 19/11/2026. |
| **Verifiable (Verificável)** | [x] Sim [ ] Não | Cenário Gherkin abaixo. |
| **Correct (Correto)** | [x] Sim [ ] Não | Conforme o quadro. |
| **Conforming (Conforme)** | [x] Sim [ ] Não | Segue o template. |

---

## Informações Complementares

### Restrições e Dependências
- Formato JSON conforme quadro

### Notas e Suposições
- O arquivo está em codificação ASCII/UTF-8

### Anexos / Referências
- Quadro (formato de entrada)

---

## Histórico de Alterações

| Versão | Data | Autor | Alteração |
|--------|------|-------|-----------|
| 1.0 | 07/11/2026 | Rafael Adolfo Silva Ferreira | Criação inicial |
