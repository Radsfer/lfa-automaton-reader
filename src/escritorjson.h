#ifndef ESCRITORJSON_H
#define ESCRITORJSON_H

#include "tipos.h"
#include <stdbool.h>
#include <stddef.h>

bool salvar_automato_json(const char *caminho, const Automaton *a,
                          char *erro, size_t erro_len);
bool salvar_automata_json(const char *caminho, const Automaton *a1,
                          const Automaton *a2, bool tem_a2,
                          char *erro, size_t erro_len);

#endif
