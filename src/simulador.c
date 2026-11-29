#include "simulador.h"
#include "utilidades.h"

#include <stdio.h>
#include <string.h>

static bool simbolo_de_char(const Automaton *a, char c) {
    size_t i;
    for (i = 0; i < a->alphabet.count; i++) {
        const char *s = a->alphabet.items[i];
        if (s[0] == c && s[1] == '\0')
            return true;
    }
    return false;
}

bool automato_aceita(const Automaton *a, const char *palavra) {
    IndexVec atual, prox;
    const char *p;
    bool aceita = false;

    indexvec_init(&atual);
    indexvec_init(&prox);
    automaton_epsilon_closure(a, &a->initials, &atual);

    for (p = palavra; *p; p++) {
        char sym[2];
        sym[0] = *p;
        sym[1] = '\0';
        automaton_move_set(a, &atual, sym, &prox);
        automaton_epsilon_closure(a, &prox, &atual);
        if (atual.count == 0)
            break;
    }

    aceita = indexvec_intersects(&atual, &a->finals);
    indexvec_free(&atual);
    indexvec_free(&prox);
    return aceita;
}

bool palavra_valida(const Automaton *a, const char *palavra,
                    char *invalidos, size_t invalidos_len) {
    const char *p;
    bool valida = true;

    if (invalidos && invalidos_len)
        invalidos[0] = '\0';

    for (p = palavra; *p; p++) {
        if (simbolo_de_char(a, *p))
            continue;
        valida = false;
        if (invalidos && invalidos_len) {
            char tmp[2];
            char *found;
            tmp[0] = *p;
            tmp[1] = '\0';
            found = strstr(invalidos, tmp);
            if (!found) {
                size_t n = strlen(invalidos);
                if (n > 0 && n + 2 < invalidos_len) {
                    strcat(invalidos, ", ");
                    n += 2;
                }
                if (n + 1 < invalidos_len)
                    strcat(invalidos, tmp);
            }
        }
    }
    return valida;
}
