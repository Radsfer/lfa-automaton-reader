#ifndef UTILIDADES_H
#define UTILIDADES_H

#include "tipos.h"
#include <stddef.h>

/* memória e strings */
void *xmalloc(size_t n);
void *xcalloc(size_t n, size_t size);
void *xrealloc(void *p, size_t n);
char *xstrdup(const char *s);
char *trim_dup(const char *s);
char *format_alloc(const char *fmt, ...);
void set_error(char *err, size_t errlen, const char *fmt, ...);

/* StrVec */
void strvec_init(StrVec *v);
void strvec_free(StrVec *v);
void strvec_clear(StrVec *v);
void strvec_push(StrVec *v, const char *s);
void strvec_push_owned(StrVec *v, char *s);
bool strvec_contains(const StrVec *v, const char *s);
long strvec_index(const StrVec *v, const char *s);

/* IndexVec */
void indexvec_init(IndexVec *v);
void indexvec_free(IndexVec *v);
void indexvec_clear(IndexVec *v);
void indexvec_push(IndexVec *v, size_t value);
void indexvec_add_unique(IndexVec *v, size_t value);
bool indexvec_contains(const IndexVec *v, size_t value);
bool indexvec_equal_set(const IndexVec *a, const IndexVec *b);
bool indexvec_is_subset(const IndexVec *sub, const IndexVec *sup);
bool indexvec_intersects(const IndexVec *a, const IndexVec *b);

/* TransVec */
void transvec_init(TransVec *v);
void transvec_free(TransVec *v);
void transvec_clear(TransVec *v);
Transition *transvec_find(TransVec *v, size_t origin, const char *symbol);
void transvec_add(TransVec *v, size_t origin, const char *symbol, size_t dest);
void transvec_add_dest(Transition *t, size_t dest);

/* Automaton */
void automaton_init(Automaton *a);
void automaton_free(Automaton *a);
void automaton_clear(Automaton *a);
void automaton_clone(const Automaton *src, Automaton *dst);
void automaton_move(Automaton *dst, Automaton *src);
size_t automaton_add_state(Automaton *a, const char *name);
size_t automaton_add_symbol(Automaton *a, const char *symbol);
long automaton_find_state(const Automaton *a, const char *name);
long automaton_find_symbol(const Automaton *a, const char *symbol);
void automaton_add_initial(Automaton *a, size_t idx);
void automaton_add_final(Automaton *a, size_t idx);
void automaton_add_transition(Automaton *a, size_t origin,
                              const char *symbol, size_t dest);
void automaton_print(const Automaton *a, const char *title);
bool automaton_has_epsilon(const Automaton *a);
bool automaton_is_deterministic(const Automaton *a);
bool automaton_validate(const Automaton *a, char *err, size_t errlen);
char *automaton_unique_state_name(const Automaton *a, const char *base);
size_t automaton_unique_state_add(Automaton *a, const char *base);

/* lambda */
bool epsilon_is(const char *s);
char *normalize_symbol(const char *s, const StrVec *alphabet);

/* auxiliares */
const char *state_name(const Automaton *a, size_t idx);
const char *symbol_name(const Automaton *a, size_t idx);
size_t automaton_triple_count(const Automaton *a);
char *subset_name(const Automaton *a, const IndexVec *subset);
void automaton_move_set(const Automaton *a, const IndexVec *from,
                    const char *symbol, IndexVec *out);
void automaton_epsilon_closure(const Automaton *a, const IndexVec *start,
                               IndexVec *out);

#endif
