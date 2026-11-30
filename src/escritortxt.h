#ifndef ESCRITORTXT_H
#define ESCRITORTXT_H

#include "tipos.h"
#include <stdbool.h>
#include <stddef.h>

bool salvar_automato_txt(const char *caminho, const Automaton *a,
                         const char *titulo, char *erro, size_t erro_len);
bool salvar_automata_txt(const char *caminho, const Automaton *a1,
                         const Automaton *a2, bool tem_a2,
                         const char *titulo, char *erro, size_t erro_len);
bool salvar_originais_resultado_txt(const char *caminho,
                                    const Automaton *orig1,
                                    const Automaton *orig2,
                                    const Automaton *resultado,
                                    const char *titulo,
                                    char *erro, size_t erro_len);

#endif
