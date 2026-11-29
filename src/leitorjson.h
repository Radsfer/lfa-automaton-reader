#ifndef LEITORJSON_H
#define LEITORJSON_H

#include "tipos.h"
#include <stdbool.h>
#include <stddef.h>

bool carregar_arquivo_json(const char *caminho, Automaton *a1, Automaton *a2,
                           bool *tem_a2, char *erro, size_t erro_len);

#endif
