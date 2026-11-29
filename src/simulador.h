#ifndef SIMULADOR_H
#define SIMULADOR_H

#include "tipos.h"
#include <stdbool.h>
#include <stddef.h>

bool automato_aceita(const Automaton *a, const char *palavra);
bool palavra_valida(const Automaton *a, const char *palavra,
                    char *invalidos, size_t invalidos_len);

#endif
