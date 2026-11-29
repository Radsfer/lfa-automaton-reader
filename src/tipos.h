#ifndef TIPOS_H
#define TIPOS_H

#include <stddef.h>
#include <stdbool.h>

/* Símbolo lambda usado internamente e na saída. */
#define EPSILON "&"

typedef struct {
    char **items;
    size_t count;
    size_t cap;
} StrVec;

typedef struct {
    size_t *items;
    size_t count;
    size_t cap;
} IndexVec;

/* Uma transição agrupada: origem --símbolo--> destinos. */
typedef struct {
    size_t origin;      /* índice em states */
    char *symbol;       /* nome do símbolo (ou "&") */
    IndexVec dests;     /* índices em states */
} Transition;

typedef struct {
    Transition *items;
    size_t count;
    size_t cap;
} TransVec;

typedef struct {
    StrVec alphabet;    /* nomes dos símbolos */
    StrVec states;      /* nomes dos estados */
    IndexVec initials;  /* índices em states */
    IndexVec finals;    /* índices em states */
    TransVec transitions;
    char *description;  /* campo opcional "descricao" (metadado) */
} Automaton;

typedef enum {
    OP_UNIAO,
    OP_INTERSECAO,
    OP_DIFERENCA
} OperacaoBinaria;

#endif
