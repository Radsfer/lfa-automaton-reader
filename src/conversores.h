#ifndef CONVERSORES_H
#define CONVERSORES_H

#include "tipos.h"
#include <stdbool.h>
#include <stddef.h>

bool automato_multi_para_afne(Automaton *a, char *erro, size_t erro_len);
bool automato_afne_para_afn(const Automaton *in, Automaton *out,
                            char *erro, size_t erro_len);
bool automato_afn_para_afd(const Automaton *in, Automaton *out,
                           char *erro, size_t erro_len);
bool automato_minimizar(const Automaton *in, Automaton *out,
                        char *erro, size_t erro_len);
bool automato_garantir_afd(Automaton *a, char *erro, size_t erro_len);
bool automato_produto(const Automaton *a1, const Automaton *a2,
                      OperacaoBinaria op, Automaton *out,
                      char *erro, size_t erro_len);
bool automato_complemento(const Automaton *in, Automaton *out,
                          char *erro, size_t erro_len);
bool automato_remover_inalcancaveis(const Automaton *in, Automaton *out,
                                    char *erro, size_t erro_len);
bool automato_completar(const Automaton *in, const StrVec *target,
                        Automaton *out, char *erro, size_t erro_len);

#endif
