#include "conversores.h"
#include "utilidades.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* auxiliares                                                         */
/* ------------------------------------------------------------------ */

static const Transition *find_trans(const Automaton *a, size_t origin,
                                    const char *symbol) {
    size_t i;
    for (i = 0; i < a->transitions.count; i++) {
        const Transition *t = &a->transitions.items[i];
        if (t->origin == origin && strcmp(t->symbol, symbol) == 0)
            return t;
    }
    return NULL;
}

static long dest_of(const Automaton *a, size_t origin, const char *symbol) {
    const Transition *t = find_trans(a, origin, symbol);
    if (!t || t->dests.count != 1)
        return -1;
    return (long)t->dests.items[0];
}

/* ------------------------------------------------------------------ */
/* remoção de estados inalcançáveis                                   */
/* ------------------------------------------------------------------ */

bool automato_remover_inalcancaveis(const Automaton *in, Automaton *out,
                                    char *erro, size_t erro_len) {
    size_t n = in->states.count;
    size_t i, j;
    bool *reach;
    size_t *map;
    IndexVec queue;

    automaton_init(out);
    if (in->description)
        out->description = xstrdup(in->description);
    if (in->initials.count == 0) {
        set_error(erro, erro_len, "o autômato não possui nenhum estado inicial");
        return false;
    }

    reach = xcalloc(n ? n : 1, sizeof(bool));
    map = xmalloc((n ? n : 1) * sizeof(size_t));
    indexvec_init(&queue);

    for (i = 0; i < in->initials.count; i++) {
        size_t s = in->initials.items[i];
        if (s < n && !reach[s]) {
            reach[s] = true;
            indexvec_push(&queue, s);
        }
    }

    for (i = 0; i < queue.count; i++) {
        size_t estado = queue.items[i];
        for (j = 0; j < in->transitions.count; j++) {
            const Transition *t = &in->transitions.items[j];
            size_t k;
            if (t->origin != estado)
                continue;
            for (k = 0; k < t->dests.count; k++) {
                size_t d = t->dests.items[k];
                if (d < n && !reach[d]) {
                    reach[d] = true;
                    indexvec_push(&queue, d);
                }
            }
        }
    }

    for (i = 0; i < in->alphabet.count; i++)
        strvec_push(&out->alphabet, in->alphabet.items[i]);

    for (i = 0; i < n; i++) {
        map[i] = (size_t)-1;
        if (reach[i]) {
            map[i] = out->states.count;
            automaton_add_state(out, in->states.items[i]);
        }
    }

    for (i = 0; i < in->initials.count; i++) {
        size_t s = in->initials.items[i];
        if (s < n && reach[s])
            automaton_add_initial(out, map[s]);
    }
    for (i = 0; i < in->finals.count; i++) {
        size_t s = in->finals.items[i];
        if (s < n && reach[s])
            automaton_add_final(out, map[s]);
    }

    for (i = 0; i < in->transitions.count; i++) {
        const Transition *t = &in->transitions.items[i];
        size_t k;
        if (t->origin >= n || !reach[t->origin])
            continue;
        for (k = 0; k < t->dests.count; k++) {
            size_t d = t->dests.items[k];
            if (d < n && reach[d])
                automaton_add_transition(out, map[t->origin], t->symbol, map[d]);
        }
    }

    free(reach);
    free(map);
    indexvec_free(&queue);
    return true;
}

/* ------------------------------------------------------------------ */
/* minimização                                                        */
/* ------------------------------------------------------------------ */

bool automato_minimizar(const Automaton *in, Automaton *out,
                        char *erro, size_t erro_len) {
    Automaton base;
    size_t n, nc, i, j, gcount = 0;
    bool *final, *marked;
    long *dest;
    int *group;
    size_t *rep;
    bool *gfinal;
    bool changed;

    automaton_init(out);
    if (in->description)
        out->description = xstrdup(in->description);

    if (!automaton_is_deterministic(in)) {
        set_error(erro, erro_len,
                  "a minimização exige um AFD determinístico (um estado inicial, sem lambda e um destino por transição)");
        return false;
    }

    if (!automato_remover_inalcancaveis(in, &base, erro, erro_len)) {
        automaton_free(&base);
        return false;
    }

    n = base.states.count;
    nc = base.alphabet.count;
    if (n == 0 || nc == 0) {
        set_error(erro, erro_len, "autômato vazio não pode ser minimizado");
        automaton_free(&base);
        return false;
    }

    final = xcalloc(n, sizeof(bool));
    marked = xcalloc(n * n, sizeof(bool));
    dest = xmalloc(n * nc * sizeof(long));
    group = xmalloc(n * sizeof(int));
    rep = xmalloc(n * sizeof(size_t));

    for (i = 0; i < base.finals.count; i++) {
        size_t s = base.finals.items[i];
        if (s < n)
            final[s] = true;
    }

    for (i = 0; i < n; i++) {
        for (j = 0; j < nc; j++) {
            const Transition *t = find_trans(&base, i, base.alphabet.items[j]);
            dest[i * nc + j] = (t && t->dests.count == 1)
                                   ? (long)t->dests.items[0]
                                   : -1;
        }
    }

    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++)
            if (final[i] != final[j])
                marked[i * n + j] = true;

    do {
        changed = false;
        for (i = 0; i < n; i++) {
            for (j = i + 1; j < n; j++) {
                size_t k;
                if (marked[i * n + j])
                    continue;
                for (k = 0; k < nc; k++) {
                    long di = dest[i * nc + k];
                    long dj = dest[j * nc + k];
                    bool mark = false;
                    if (di < 0 && dj < 0)
                        continue;
                    if (di < 0 || dj < 0) {
                        mark = true;
                    } else if (di != dj) {
                        size_t a = (size_t)(di < dj ? di : dj);
                        size_t b = (size_t)(di < dj ? dj : di);
                        if (marked[a * n + b])
                            mark = true;
                    }
                    if (mark) {
                        marked[i * n + j] = true;
                        changed = true;
                        break;
                    }
                }
            }
        }
    } while (changed);

    for (i = 0; i < n; i++)
        group[i] = -1;
    for (i = 0; i < n; i++) {
        for (j = 0; j < i; j++) {
            if (!marked[j * n + i]) {
                group[i] = group[j];
                break;
            }
        }
        if (group[i] < 0) {
            group[i] = (int)gcount;
            rep[gcount] = i;
            gcount++;
        }
    }

    gfinal = xcalloc(gcount ? gcount : 1, sizeof(bool));
    for (i = 0; i < n; i++)
        if (final[i])
            gfinal[group[i]] = true;

    for (i = 0; i < base.alphabet.count; i++)
        strvec_push(&out->alphabet, base.alphabet.items[i]);
    for (i = 0; i < gcount; i++) {
        char *name = format_alloc("Q%zu", i + 1);
        automaton_add_state(out, name);
        free(name);
    }
    automaton_add_initial(out, (size_t)group[base.initials.items[0]]);
    for (i = 0; i < gcount; i++)
        if (gfinal[i])
            automaton_add_final(out, i);

    for (i = 0; i < gcount; i++) {
        size_t r = rep[i];
        for (j = 0; j < nc; j++) {
            long d = dest[r * nc + j];
            if (d >= 0)
                automaton_add_transition(out, i, base.alphabet.items[j],
                                         (size_t)group[d]);
        }
    }

    free(final);
    free(marked);
    free(dest);
    free(group);
    free(rep);
    free(gfinal);
    automaton_free(&base);
    return true;
}

/* ------------------------------------------------------------------ */
/* 1) multiestado inicial -> AFN-lambda                                */
/* ------------------------------------------------------------------ */

bool automato_multi_para_afne(Automaton *a, char *erro, size_t erro_len) {
    size_t i, novo;
    char *name;
    IndexVec velhos;

    if (a->initials.count <= 1) {
        set_error(erro, erro_len,
                  "o autômato possui apenas %zu estado(s) inicial(is); a operação 1 exige 2 ou mais",
                  a->initials.count);
        return false;
    }

    indexvec_init(&velhos);
    for (i = 0; i < a->initials.count; i++)
        indexvec_push(&velhos, a->initials.items[i]);

    name = automaton_unique_state_name(a, "Q0_novo");
    novo = automaton_add_state(a, name);
    free(name);
    for (i = 0; i < velhos.count; i++)
        automaton_add_transition(a, novo, EPSILON, velhos.items[i]);

    indexvec_clear(&a->initials);
    indexvec_push(&a->initials, novo);
    indexvec_free(&velhos);
    return true;
}

/* ------------------------------------------------------------------ */
/* 2) AFN-lambda -> AFN                                               */
/* ------------------------------------------------------------------ */

bool automato_afne_para_afn(const Automaton *in, Automaton *out,
                            char *erro, size_t erro_len) {
    size_t n, i, j, k, x, y;
    IndexVec *closures;
    IndexVec start;

    automaton_init(out);
    if (!automaton_has_epsilon(in)) {
        set_error(erro, erro_len,
                  "este autômato já é um AFN normal (não possui transições λ); nenhuma conversão foi realizada");
        return false;
    }

    automaton_clone(in, out);
    transvec_clear(&out->transitions);
    indexvec_clear(&out->initials);
    indexvec_clear(&out->finals);

    n = in->states.count;
    closures = xcalloc(n ? n : 1, sizeof(IndexVec));
    for (i = 0; i < n; i++) {
        indexvec_init(&start);
        indexvec_push(&start, i);
        indexvec_init(&closures[i]);
        automaton_epsilon_closure(in, &start, &closures[i]);
        indexvec_free(&start);
    }

    for (i = 0; i < n; i++) {
        for (j = 0; j < in->alphabet.count; j++) {
            const char *sym = in->alphabet.items[j];
            for (k = 0; k < closures[i].count; k++) {
                size_t q = closures[i].items[k];
                const Transition *t = find_trans(in, q, sym);
                size_t d;
                if (!t)
                    continue;
                for (d = 0; d < t->dests.count; d++) {
                    size_t dest = t->dests.items[d];
                    if (dest >= n)
                        continue;
                    for (x = 0; x < closures[dest].count; x++)
                        automaton_add_transition(out, i, sym,
                                                 closures[dest].items[x]);
                }
            }
        }
    }

    for (i = 0; i < n; i++)
        if (indexvec_intersects(&closures[i], &in->finals))
            automaton_add_final(out, i);

    for (i = 0; i < in->initials.count; i++) {
        size_t q = in->initials.items[i];
        if (q >= n)
            continue;
        for (y = 0; y < closures[q].count; y++)
            automaton_add_initial(out, closures[q].items[y]);
    }

    for (i = 0; i < n; i++)
        indexvec_free(&closures[i]);
    free(closures);
    return true;
}

/* ------------------------------------------------------------------ */
/* subconjuntos                                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    IndexVec states;
    char *name;
} Subset;

typedef struct {
    Subset *items;
    size_t count;
    size_t cap;
} SubsetVec;

static void subsetvec_init(SubsetVec *v) {
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

static size_t subsetvec_add(SubsetVec *v, const IndexVec *states,
                            const Automaton *base) {
    Subset *s;
    size_t i;
    if (v->count == v->cap) {
        v->cap = v->cap ? v->cap * 2 : 8;
        v->items = xrealloc(v->items, v->cap * sizeof(Subset));
    }
    s = &v->items[v->count];
    indexvec_init(&s->states);
    for (i = 0; i < states->count; i++)
        indexvec_push(&s->states, states->items[i]);
    s->name = subset_name(base, states);
    return v->count++;
}

static long subsetvec_find(const SubsetVec *v, const IndexVec *states) {
    size_t i;
    for (i = 0; i < v->count; i++)
        if (indexvec_equal_set(&v->items[i].states, states))
            return (long)i;
    return -1;
}

static void subsetvec_free(SubsetVec *v) {
    size_t i;
    for (i = 0; i < v->count; i++) {
        indexvec_free(&v->items[i].states);
        free(v->items[i].name);
    }
    free(v->items);
    v->items = NULL;
    v->count = v->cap = 0;
}

/* ------------------------------------------------------------------ */
/* 3) AFN -> AFD                                                     */
/* ------------------------------------------------------------------ */

bool automato_afn_para_afd(const Automaton *in, Automaton *out,
                           char *erro, size_t erro_len) {
    SubsetVec subs;
    IndexVec queue;
    IndexVec dead_origins;
    StrVec dead_symbols;
    IndexVec start, moved;
    size_t head, i, j;
    bool dead_needed = false;

    automaton_init(out);
    if (in->description)
        out->description = xstrdup(in->description);
    if (automaton_has_epsilon(in)) {
        set_error(erro, erro_len,
                  "o AFN contém transições λ; converta para AFN antes de determinizar");
        return false;
    }
    if (in->initials.count == 0) {
        set_error(erro, erro_len, "o autômato não possui nenhum estado inicial");
        return false;
    }

    for (i = 0; i < in->alphabet.count; i++)
        strvec_push(&out->alphabet, in->alphabet.items[i]);

    subsetvec_init(&subs);
    indexvec_init(&queue);
    indexvec_init(&dead_origins);
    strvec_init(&dead_symbols);

    indexvec_init(&start);
    for (i = 0; i < in->initials.count; i++)
        indexvec_push(&start, in->initials.items[i]);
    {
        size_t sidx = subsetvec_add(&subs, &start, in);
        automaton_add_state(out, subs.items[sidx].name);
        automaton_add_initial(out, 0);
        indexvec_push(&queue, sidx);
    }
    indexvec_free(&start);

    head = 0;
    while (head < queue.count) {
        size_t qi = queue.items[head++];
        for (i = 0; i < in->alphabet.count; i++) {
            const char *sym = in->alphabet.items[i];
            long found;
            size_t dest;

            indexvec_init(&moved);
            automaton_move_set(in, &subs.items[qi].states, sym, &moved);
            if (moved.count == 0) {
                dead_needed = true;
                indexvec_push(&dead_origins, qi);
                strvec_push(&dead_symbols, sym);
                indexvec_free(&moved);
                continue;
            }
            found = subsetvec_find(&subs, &moved);
            if (found < 0) {
                dest = subsetvec_add(&subs, &moved, in);
                automaton_add_state(out, subs.items[dest].name);
                indexvec_push(&queue, dest);
            } else {
                dest = (size_t)found;
            }
            automaton_add_transition(out, qi, sym, dest);
            indexvec_free(&moved);
        }
        if (indexvec_intersects(&subs.items[qi].states, &in->finals))
            automaton_add_final(out, qi);
    }

    if (dead_needed) {
        char *name = automaton_unique_state_name(out, "∅");
        size_t dead = automaton_add_state(out, name);
        free(name);
        for (i = 0; i < in->alphabet.count; i++)
            automaton_add_transition(out, dead, in->alphabet.items[i], dead);
        for (j = 0; j < dead_origins.count; j++)
            automaton_add_transition(out, dead_origins.items[j],
                                     dead_symbols.items[j], dead);
    }

    subsetvec_free(&subs);
    indexvec_free(&queue);
    indexvec_free(&dead_origins);
    strvec_free(&dead_symbols);
    return true;
}

/* ------------------------------------------------------------------ */
/* completar AFD                                                      */
/* ------------------------------------------------------------------ */

bool automato_completar(const Automaton *in, const StrVec *target,
                        Automaton *out, char *erro, size_t erro_len) {
    size_t i, j;
    bool precisa = false;

    automaton_init(out);
    if (!automaton_is_deterministic(in)) {
        set_error(erro, erro_len,
                  "a operação exige um AFD determinístico (um inicial, sem λ e um destino por transição)");
        return false;
    }

    automaton_clone(in, out);

    for (i = 0; i < target->count; i++)
        if (!strvec_contains(&out->alphabet, target->items[i]))
            strvec_push(&out->alphabet, target->items[i]);

    for (i = 0; i < in->states.count; i++) {
        for (j = 0; j < target->count; j++) {
            const Transition *t = find_trans(out, i, target->items[j]);
            if (!t || t->dests.count == 0) {
                precisa = true;
                break;
            }
        }
        if (precisa)
            break;
    }

    if (precisa) {
        char *name = automaton_unique_state_name(out, "∅");
        size_t dead = automaton_add_state(out, name);
        free(name);

        for (j = 0; j < target->count; j++)
            automaton_add_transition(out, dead, target->items[j], dead);

        for (i = 0; i < out->states.count; i++) {
            for (j = 0; j < target->count; j++) {
                const Transition *t = find_trans(out, i, target->items[j]);
                if (!t)
                    automaton_add_transition(out, i, target->items[j], dead);
            }
        }
    }

    return true;
}

/* ------------------------------------------------------------------ */
/* 6-8) produto                                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    size_t a;
    size_t b;
} Pair;

typedef struct {
    Pair *items;
    size_t count;
    size_t cap;
} PairVec;

static void pairvec_init(PairVec *v) {
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

static size_t pairvec_add(PairVec *v, size_t a, size_t b) {
    if (v->count == v->cap) {
        v->cap = v->cap ? v->cap * 2 : 8;
        v->items = xrealloc(v->items, v->cap * sizeof(Pair));
    }
    v->items[v->count].a = a;
    v->items[v->count].b = b;
    return v->count++;
}

static long pairvec_find(const PairVec *v, size_t a, size_t b) {
    size_t i;
    for (i = 0; i < v->count; i++)
        if (v->items[i].a == a && v->items[i].b == b)
            return (long)i;
    return -1;
}

static void pairvec_free(PairVec *v) {
    free(v->items);
    v->items = NULL;
    v->count = v->cap = 0;
}

bool automato_produto(const Automaton *a1, const Automaton *a2,
                      OperacaoBinaria op, Automaton *out,
                      char *erro, size_t erro_len) {
    StrVec target;
    Automaton c1, c2;
    PairVec pairs;
    IndexVec queue;
    size_t i, k, head;
    bool ok = false;

    automaton_init(out);
    if (a1->description)
        out->description = xstrdup(a1->description);
    pairvec_init(&pairs);
    indexvec_init(&queue);
    if (!automaton_is_deterministic(a1) || !automaton_is_deterministic(a2)) {
        set_error(erro, erro_len,
                  "as operações 6–8 exigem AFDs determinísticos");
        return false;
    }
    if (a1->initials.count != 1 || a2->initials.count != 1) {
        set_error(erro, erro_len,
                  "as operações 6–8 exigem exatamente 1 estado inicial em cada autômato");
        return false;
    }

    strvec_init(&target);
    for (i = 0; i < a1->alphabet.count; i++)
        if (!strvec_contains(&target, a1->alphabet.items[i]))
            strvec_push(&target, a1->alphabet.items[i]);
    for (i = 0; i < a2->alphabet.count; i++)
        if (!strvec_contains(&target, a2->alphabet.items[i]))
            strvec_push(&target, a2->alphabet.items[i]);

    automaton_init(&c1);
    automaton_init(&c2);
    if (!automato_completar(a1, &target, &c1, erro, erro_len))
        goto done;
    if (!automato_completar(a2, &target, &c2, erro, erro_len))
        goto done;

    for (i = 0; i < target.count; i++)
        strvec_push(&out->alphabet, target.items[i]);

    {
        size_t p = pairvec_add(&pairs, c1.initials.items[0],
                               c2.initials.items[0]);
        char *name = format_alloc("P%zu", p + 1);
        automaton_add_state(out, name);
        free(name);
        automaton_add_initial(out, p);
        indexvec_push(&queue, p);
    }

    head = 0;
    while (head < queue.count) {
        size_t qi = queue.items[head++];
        Pair p = pairs.items[qi];

        for (k = 0; k < target.count; k++) {
            const char *sym = target.items[k];
            long d1 = dest_of(&c1, p.a, sym);
            long d2 = dest_of(&c2, p.b, sym);
            long found;
            size_t np;
            if (d1 < 0 || d2 < 0) {
                set_error(erro, erro_len,
                          "transição ausente durante o produto (símbolo \"%s\")", sym);
                goto done;
            }
            found = pairvec_find(&pairs, (size_t)d1, (size_t)d2);
            if (found < 0) {
                char *name;
                np = pairvec_add(&pairs, (size_t)d1, (size_t)d2);
                name = format_alloc("P%zu", np + 1);
                automaton_add_state(out, name);
                free(name);
                indexvec_push(&queue, np);
            } else {
                np = (size_t)found;
            }
            automaton_add_transition(out, qi, sym, np);
        }

        {
            bool f1 = indexvec_contains(&c1.finals, p.a);
            bool f2 = indexvec_contains(&c2.finals, p.b);
            bool final = false;
            if (op == OP_UNIAO)
                final = f1 || f2;
            else if (op == OP_INTERSECAO)
                final = f1 && f2;
            else if (op == OP_DIFERENCA)
                final = f1 && !f2;
            if (final)
                automaton_add_final(out, qi);
        }
    }

    ok = true;

done:
    if (!ok) {
        automaton_free(out);
        automaton_init(out);
    }
    strvec_free(&target);
    automaton_free(&c1);
    automaton_free(&c2);
    pairvec_free(&pairs);
    indexvec_free(&queue);
    return ok;
}

/* ------------------------------------------------------------------ */
/* 9) complemento                                                     */
/* ------------------------------------------------------------------ */

bool automato_complemento(const Automaton *in, Automaton *out,
                          char *erro, size_t erro_len) {
    size_t i;

    automaton_init(out);
    if (!automato_completar(in, &in->alphabet, out, erro, erro_len)) {
        automaton_free(out);
        return false;
    }

    indexvec_clear(&out->finals);
    for (i = 0; i < out->states.count; i++)
        if (!indexvec_contains(&in->finals, i))
            automaton_add_final(out, i);
    return true;
}

/* ------------------------------------------------------------------ */
/* garantir AFD                                                       */
/* ------------------------------------------------------------------ */

bool automato_garantir_afd(Automaton *a, char *erro, size_t erro_len) {
    Automaton tmp;

    if (automaton_has_epsilon(a)) {
        if (!automato_afne_para_afn(a, &tmp, erro, erro_len)) {
            automaton_free(&tmp);
            return false;
        }
        automaton_move(a, &tmp);
    }

    if (!automaton_is_deterministic(a)) {
        if (!automato_afn_para_afd(a, &tmp, erro, erro_len)) {
            automaton_free(&tmp);
            return false;
        }
        automaton_move(a, &tmp);
    }

    if (!automaton_is_deterministic(a)) {
        set_error(erro, erro_len,
                  "não foi possível converter o autômato para um AFD determinístico");
        return false;
    }
    return true;
}
