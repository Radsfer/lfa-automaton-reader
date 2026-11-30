#include "utilidades.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) {
        fprintf(stderr, "sem memória\n");
        exit(1);
    }
    return p;
}

void *xcalloc(size_t n, size_t size) {
    void *p = calloc(n ? n : 1, size ? size : 1);
    if (!p) {
        fprintf(stderr, "sem memória\n");
        exit(1);
    }
    return p;
}

void *xrealloc(void *p, size_t n) {
    void *q = realloc(p, n ? n : 1);
    if (!q) {
        fprintf(stderr, "sem memória\n");
        exit(1);
    }
    return q;
}

char *xstrdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);
    memcpy(p, s, n);
    return p;
}

char *trim_dup(const char *s) {
    const char *ini = s;
    const char *fim;
    size_t n;
    char *r;

    while (*ini && isspace((unsigned char)*ini))
        ini++;
    fim = ini + strlen(ini);
    while (fim > ini && isspace((unsigned char)fim[-1]))
        fim--;
    n = (size_t)(fim - ini);
    r = xmalloc(n + 1);
    memcpy(r, ini, n);
    r[n] = '\0';
    return r;
}

char *format_alloc(const char *fmt, ...) {
    va_list ap, cp;
    int n;
    char *buf;

    va_start(ap, fmt);
    va_copy(cp, ap);
    n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (n < 0) {
        va_end(ap);
        return xstrdup("");
    }
    buf = xmalloc((size_t)n + 1);
    vsnprintf(buf, (size_t)n + 1, fmt, ap);
    va_end(ap);
    return buf;
}

void set_error(char *err, size_t errlen, const char *fmt, ...) {
    va_list ap;
    if (!err || errlen == 0)
        return;
    va_start(ap, fmt);
    vsnprintf(err, errlen, fmt, ap);
    va_end(ap);
}

/* ------------------------------------------------------------------ */
/* StrVec                                                             */
/* ------------------------------------------------------------------ */

void strvec_init(StrVec *v) {
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

void strvec_clear(StrVec *v) {
    size_t i;
    for (i = 0; i < v->count; i++)
        free(v->items[i]);
    v->count = 0;
}

void strvec_free(StrVec *v) {
    strvec_clear(v);
    free(v->items);
    v->items = NULL;
    v->cap = 0;
}

static void strvec_reserve(StrVec *v, size_t need) {
    if (need <= v->cap)
        return;
    while (v->cap < need)
        v->cap = v->cap ? v->cap * 2 : 8;
    v->items = xrealloc(v->items, v->cap * sizeof(char *));
}

void strvec_push(StrVec *v, const char *s) {
    strvec_push_owned(v, xstrdup(s));
}

void strvec_push_owned(StrVec *v, char *s) {
    strvec_reserve(v, v->count + 1);
    v->items[v->count++] = s;
}

bool strvec_contains(const StrVec *v, const char *s) {
    size_t i;
    for (i = 0; i < v->count; i++)
        if (strcmp(v->items[i], s) == 0)
            return true;
    return false;
}

long strvec_index(const StrVec *v, const char *s) {
    size_t i;
    for (i = 0; i < v->count; i++)
        if (strcmp(v->items[i], s) == 0)
            return (long)i;
    return -1;
}

/* ------------------------------------------------------------------ */
/* IndexVec                                                           */
/* ------------------------------------------------------------------ */

void indexvec_init(IndexVec *v) {
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

void indexvec_clear(IndexVec *v) {
    v->count = 0;
}

void indexvec_free(IndexVec *v) {
    free(v->items);
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

static void indexvec_reserve(IndexVec *v, size_t need) {
    if (need <= v->cap)
        return;
    while (v->cap < need)
        v->cap = v->cap ? v->cap * 2 : 8;
    v->items = xrealloc(v->items, v->cap * sizeof(size_t));
}

void indexvec_push(IndexVec *v, size_t value) {
    indexvec_reserve(v, v->count + 1);
    v->items[v->count++] = value;
}

void indexvec_add_unique(IndexVec *v, size_t value) {
    if (!indexvec_contains(v, value))
        indexvec_push(v, value);
}

bool indexvec_contains(const IndexVec *v, size_t value) {
    size_t i;
    for (i = 0; i < v->count; i++)
        if (v->items[i] == value)
            return true;
    return false;
}

bool indexvec_equal_set(const IndexVec *a, const IndexVec *b) {
    size_t i;
    if (a->count != b->count)
        return false;
    for (i = 0; i < a->count; i++)
        if (!indexvec_contains(b, a->items[i]))
            return false;
    return true;
}

bool indexvec_is_subset(const IndexVec *sub, const IndexVec *sup) {
    size_t i;
    for (i = 0; i < sub->count; i++)
        if (!indexvec_contains(sup, sub->items[i]))
            return false;
    return true;
}

bool indexvec_intersects(const IndexVec *a, const IndexVec *b) {
    size_t i;
    for (i = 0; i < a->count; i++)
        if (indexvec_contains(b, a->items[i]))
            return true;
    return false;
}

/* ------------------------------------------------------------------ */
/* TransVec                                                           */
/* ------------------------------------------------------------------ */

void transvec_init(TransVec *v) {
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

void transvec_clear(TransVec *v) {
    size_t i;
    for (i = 0; i < v->count; i++) {
        free(v->items[i].symbol);
        indexvec_free(&v->items[i].dests);
    }
    v->count = 0;
}

void transvec_free(TransVec *v) {
    transvec_clear(v);
    free(v->items);
    v->items = NULL;
    v->cap = 0;
}

Transition *transvec_find(TransVec *v, size_t origin, const char *symbol) {
    size_t i;
    for (i = 0; i < v->count; i++)
        if (v->items[i].origin == origin &&
            strcmp(v->items[i].symbol, symbol) == 0)
            return &v->items[i];
    return NULL;
}

void transvec_add_dest(Transition *t, size_t dest) {
    indexvec_add_unique(&t->dests, dest);
}

void transvec_add(TransVec *v, size_t origin, const char *symbol, size_t dest) {
    Transition *t = transvec_find(v, origin, symbol);
    if (t) {
        transvec_add_dest(t, dest);
        return;
    }
    if (v->count == v->cap) {
        v->cap = v->cap ? v->cap * 2 : 8;
        v->items = xrealloc(v->items, v->cap * sizeof(Transition));
    }
    t = &v->items[v->count++];
    t->origin = origin;
    t->symbol = xstrdup(symbol);
    indexvec_init(&t->dests);
    indexvec_push(&t->dests, dest);
}

/* ------------------------------------------------------------------ */
/* Automaton                                                          */
/* ------------------------------------------------------------------ */

void automaton_init(Automaton *a) {
    strvec_init(&a->alphabet);
    strvec_init(&a->states);
    indexvec_init(&a->initials);
    indexvec_init(&a->finals);
    transvec_init(&a->transitions);
    a->description = NULL;
}

void automaton_free(Automaton *a) {
    strvec_free(&a->alphabet);
    strvec_free(&a->states);
    indexvec_free(&a->initials);
    indexvec_free(&a->finals);
    transvec_free(&a->transitions);
    free(a->description);
    a->description = NULL;
}

void automaton_clear(Automaton *a) {
    automaton_free(a);
    automaton_init(a);
}

void automaton_clone(const Automaton *src, Automaton *dst) {
    size_t i, j;
    automaton_init(dst);
    for (i = 0; i < src->alphabet.count; i++)
        strvec_push(&dst->alphabet, src->alphabet.items[i]);
    for (i = 0; i < src->states.count; i++)
        strvec_push(&dst->states, src->states.items[i]);
    for (i = 0; i < src->initials.count; i++)
        indexvec_push(&dst->initials, src->initials.items[i]);
    for (i = 0; i < src->finals.count; i++)
        indexvec_push(&dst->finals, src->finals.items[i]);
    if (src->description)
        dst->description = xstrdup(src->description);
    for (i = 0; i < src->transitions.count; i++) {
        Transition *t = &src->transitions.items[i];
        for (j = 0; j < t->dests.count; j++)
            transvec_add(&dst->transitions, t->origin, t->symbol,
                         t->dests.items[j]);
    }
}

void automaton_move(Automaton *dst, Automaton *src) {
    automaton_free(dst);
    *dst = *src;
    automaton_init(src);
}

size_t automaton_add_state(Automaton *a, const char *name) {
    strvec_push(&a->states, name);
    return a->states.count - 1;
}

size_t automaton_add_symbol(Automaton *a, const char *symbol) {
    strvec_push(&a->alphabet, symbol);
    return a->alphabet.count - 1;
}

long automaton_find_state(const Automaton *a, const char *name) {
    return strvec_index(&a->states, name);
}

long automaton_find_symbol(const Automaton *a, const char *symbol) {
    return strvec_index(&a->alphabet, symbol);
}

void automaton_add_initial(Automaton *a, size_t idx) {
    indexvec_add_unique(&a->initials, idx);
}

void automaton_add_final(Automaton *a, size_t idx) {
    indexvec_add_unique(&a->finals, idx);
}

void automaton_add_transition(Automaton *a, size_t origin,
                              const char *symbol, size_t dest) {
    transvec_add(&a->transitions, origin, symbol, dest);
}

const char *state_name(const Automaton *a, size_t idx) {
    if (idx >= a->states.count)
        return "";
    return a->states.items[idx];
}

const char *symbol_name(const Automaton *a, size_t idx) {
    if (idx >= a->alphabet.count)
        return "";
    return a->alphabet.items[idx];
}

size_t automaton_triple_count(const Automaton *a) {
    size_t i, total = 0;
    for (i = 0; i < a->transitions.count; i++)
        total += a->transitions.items[i].dests.count;
    return total;
}

void automaton_print(const Automaton *a, const char *title) {
    size_t i, j;
    printf("\n=========================\n%s\n=========================\n\n", title);

    if (a->description && a->description[0])
        printf("Descrição: %s\n\n", a->description);

    printf("Alfabeto: ");
    for (i = 0; i < a->alphabet.count; i++) {
        printf("%s", a->alphabet.items[i]);
        if (i + 1 < a->alphabet.count)
            printf(", ");
    }
    printf("\n");

    printf("Estados: ");
    for (i = 0; i < a->states.count; i++) {
        printf("%s", a->states.items[i]);
        if (i + 1 < a->states.count)
            printf(", ");
    }
    printf("\n");

    printf("Estados Iniciais: ");
    for (i = 0; i < a->initials.count; i++) {
        printf("%s", state_name(a, a->initials.items[i]));
        if (i + 1 < a->initials.count)
            printf(", ");
    }
    printf("\n");

    printf("Estados Finais: ");
    for (i = 0; i < a->finals.count; i++) {
        printf("%s", state_name(a, a->finals.items[i]));
        if (i + 1 < a->finals.count)
            printf(", ");
    }
    printf("\n");

    printf("Transições:\n");
    for (i = 0; i < a->transitions.count; i++) {
        Transition *t = &a->transitions.items[i];
        for (j = 0; j < t->dests.count; j++)
            printf("%s --%s--> %s\n",
                   state_name(a, t->origin), t->symbol,
                   state_name(a, t->dests.items[j]));
    }
    printf("=========================\n\n");
}

bool automaton_has_epsilon(const Automaton *a) {
    size_t i;
    for (i = 0; i < a->transitions.count; i++)
        if (strcmp(a->transitions.items[i].symbol, EPSILON) == 0)
            return true;
    return false;
}

bool automaton_is_deterministic(const Automaton *a) {
    size_t i;
    if (a->initials.count != 1)
        return false;
    if (automaton_has_epsilon(a))
        return false;
    for (i = 0; i < a->transitions.count; i++)
        if (a->transitions.items[i].dests.count != 1)
            return false;
    return true;
}

bool automaton_validate(const Automaton *a, char *err, size_t errlen) {
    size_t i, j;
    if (a->states.count == 0) {
        set_error(err, errlen, "o autômato não possui estados");
        return false;
    }
    if (a->alphabet.count == 0) {
        set_error(err, errlen, "o alfabeto do autômato está vazio");
        return false;
    }
    if (a->initials.count == 0) {
        set_error(err, errlen, "o autômato não possui nenhum estado inicial");
        return false;
    }
    for (i = 0; i < a->states.count; i++) {
        if (a->states.items[i][0] == '\0') {
            set_error(err, errlen, "há um estado com nome vazio");
            return false;
        }
    }
    for (i = 0; i < a->alphabet.count; i++) {
        if (a->alphabet.items[i][0] == '\0') {
            set_error(err, errlen, "há um símbolo com nome vazio no alfabeto");
            return false;
        }
    }
    for (i = 0; i < a->initials.count; i++) {
        if (a->initials.items[i] >= a->states.count) {
            set_error(err, errlen, "estado inicial inválido");
            return false;
        }
    }
    for (i = 0; i < a->finals.count; i++) {
        if (a->finals.items[i] >= a->states.count) {
            set_error(err, errlen, "estado final inválido");
            return false;
        }
    }
    for (i = 0; i < a->transitions.count; i++) {
        Transition *t = &a->transitions.items[i];
        if (t->origin >= a->states.count) {
            set_error(err, errlen, "transição com origem inválida");
            return false;
        }
        if (t->symbol[0] == '\0') {
            set_error(err, errlen, "transição com símbolo vazio");
            return false;
        }
        if (strcmp(t->symbol, EPSILON) != 0 &&
            !strvec_contains(&a->alphabet, t->symbol)) {
            set_error(err, errlen, "símbolo \"%s\" não pertence ao alfabeto",
                      t->symbol);
            return false;
        }
        if (t->dests.count == 0) {
            set_error(err, errlen, "transição sem destino");
            return false;
        }
        for (j = 0; j < t->dests.count; j++) {
            if (t->dests.items[j] >= a->states.count) {
                set_error(err, errlen, "transição com destino inválido");
                return false;
            }
        }
    }
    return true;
}

char *automaton_unique_state_name(const Automaton *a, const char *base) {
    size_t i = 1;
    char *name;
    if (!strvec_contains(&a->states, base))
        return xstrdup(base);
    do {
        name = format_alloc("%s%zu", base, i++);
    } while (strvec_contains(&a->states, name) && (free(name), 1));
    return name;
}

size_t automaton_unique_state_add(Automaton *a, const char *base) {
    char *name = automaton_unique_state_name(a, base);
    size_t idx = automaton_add_state(a, name);
    free(name);
    return idx;
}

/* ------------------------------------------------------------------ */
/* lambda                                                             */
/* ------------------------------------------------------------------ */

static bool ascii_equal_ci(const char *a, const char *b) {
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (tolower(ca) != tolower(cb))
            return false;
    }
    return *a == '\0' && *b == '\0';
}

bool epsilon_is(const char *s) {
    char *t = trim_dup(s);
    bool r;
    if (strcmp(t, EPSILON) == 0 || strcmp(t, "&") == 0 ||
        strcmp(t, "ε") == 0 || strcmp(t, "λ") == 0 ||
        strcmp(t, "Λ") == 0) {
        free(t);
        return true;
    }
    r = ascii_equal_ci(t, "epsilon") || ascii_equal_ci(t, "eps") ||
        ascii_equal_ci(t, "lambda");
    free(t);
    return r;
}

char *normalize_symbol(const char *s, const StrVec *alphabet) {
    char *t = trim_dup(s);
    if (strvec_contains(alphabet, t)) {
        return t;
    }
    if (epsilon_is(t)) {
        free(t);
        return xstrdup(EPSILON);
    }
    return t;
}


/* ------------------------------------------------------------------ */
/* movimentos e fecho-lambda                                          */
/* ------------------------------------------------------------------ */

void automaton_move_set(const Automaton *a, const IndexVec *from,
                    const char *symbol, IndexVec *out) {
    size_t i, j;
    indexvec_clear(out);
    for (i = 0; i < from->count; i++) {
        size_t estado = from->items[i];
        for (j = 0; j < a->transitions.count; j++) {
            Transition *t = &a->transitions.items[j];
            size_t k;
            if (t->origin != estado || strcmp(t->symbol, symbol) != 0)
                continue;
            for (k = 0; k < t->dests.count; k++)
                indexvec_add_unique(out, t->dests.items[k]);
        }
    }
}

void automaton_epsilon_closure(const Automaton *a, const IndexVec *start,
                               IndexVec *out) {
    IndexVec stack;
    size_t i;

    indexvec_init(&stack);
    indexvec_clear(out);
    for (i = 0; i < start->count; i++) {
        indexvec_add_unique(out, start->items[i]);
        indexvec_add_unique(&stack, start->items[i]);
    }

    while (stack.count > 0) {
        size_t estado = stack.items[--stack.count];
        for (i = 0; i < a->transitions.count; i++) {
            Transition *t = &a->transitions.items[i];
            size_t j;
            if (t->origin != estado || strcmp(t->symbol, EPSILON) != 0)
                continue;
            for (j = 0; j < t->dests.count; j++) {
                size_t dest = t->dests.items[j];
                if (!indexvec_contains(out, dest)) {
                    indexvec_push(out, dest);
                    indexvec_push(&stack, dest);
                }
            }
        }
    }
    indexvec_free(&stack);
}

/* ------------------------------------------------------------------ */
/* nomes de subconjuntos                                              */
/* ------------------------------------------------------------------ */

char *subset_name(const Automaton *a, const IndexVec *subset) {
    size_t i, len = 0, cap = 64;
    char *buf;

    if (subset->count == 0)
        return xstrdup("∅");

    buf = xmalloc(cap);
    buf[0] = '\0';
    for (i = 0; i < subset->count; i++) {
        const char *name = state_name(a, subset->items[i]);
        size_t n = strlen(name);
        if (len + n + 2 > cap) {
            while (len + n + 2 > cap)
                cap *= 2;
            buf = xrealloc(buf, cap);
        }
        if (i > 0)
            buf[len++] = ',';
        memcpy(buf + len, name, n);
        len += n;
        buf[len] = '\0';
    }
    return buf;
}
