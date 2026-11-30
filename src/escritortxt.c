#include "escritortxt.h"
#include "utilidades.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool finish_file(FILE *f, const char *caminho, char *erro,
                        size_t erro_len) {
    if (ferror(f)) {
        fclose(f);
        set_error(erro, erro_len, "falha ao gravar o arquivo: %s", caminho);
        return false;
    }
    if (fclose(f) != 0) {
        set_error(erro, erro_len, "falha ao gravar o arquivo: %s", caminho);
        return false;
    }
    return true;
}

static void write_automato(FILE *f, const Automaton *a, const char *titulo) {
    size_t i, j;

    fprintf(f, "=========================\n%s\n=========================\n\n",
            titulo);

    if (a->description && a->description[0])
        fprintf(f, "Descrição: %s\n\n", a->description);

    fputs("Alfabeto: ", f);
    for (i = 0; i < a->alphabet.count; i++) {
        if (i)
            fputs(", ", f);
        fputs(a->alphabet.items[i], f);
    }
    fputc('\n', f);

    fputs("Estados: ", f);
    for (i = 0; i < a->states.count; i++) {
        if (i)
            fputs(", ", f);
        fputs(a->states.items[i], f);
    }
    fputc('\n', f);

    fputs("Estados Iniciais: ", f);
    for (i = 0; i < a->initials.count; i++) {
        if (i)
            fputs(", ", f);
        fputs(state_name(a, a->initials.items[i]), f);
    }
    fputc('\n', f);

    fputs("Estados Finais: ", f);
    for (i = 0; i < a->finals.count; i++) {
        if (i)
            fputs(", ", f);
        fputs(state_name(a, a->finals.items[i]), f);
    }
    fputc('\n', f);

    fputs("Transições:\n", f);
    for (i = 0; i < a->transitions.count; i++) {
        Transition *t = &a->transitions.items[i];
        for (j = 0; j < t->dests.count; j++)
            fprintf(f, "%s --%s--> %s\n",
                    state_name(a, t->origin), t->symbol,
                    state_name(a, t->dests.items[j]));
    }
    fputs("=========================\n", f);
}

bool salvar_automato_txt(const char *caminho, const Automaton *a,
                         const char *titulo, char *erro, size_t erro_len) {
    FILE *f;

    erro[0] = '\0';
    errno = 0;
    f = fopen(caminho, "wb");
    if (!f) {
        set_error(erro, erro_len, "não foi possível criar o arquivo: %s", caminho);
        return false;
    }
    write_automato(f, a, titulo);
    return finish_file(f, caminho, erro, erro_len);
}

bool salvar_automata_txt(const char *caminho, const Automaton *a1,
                         const Automaton *a2, bool tem_a2,
                         const char *titulo, char *erro, size_t erro_len) {
    FILE *f;
    char *t1 = NULL, *t2 = NULL;
    bool ok;

    if (!tem_a2)
        return salvar_automato_txt(caminho, a1, titulo, erro, erro_len);

    erro[0] = '\0';
    errno = 0;
    f = fopen(caminho, "wb");
    if (!f) {
        set_error(erro, erro_len, "não foi possível criar o arquivo: %s", caminho);
        return false;
    }

    t1 = format_alloc("AUTOMATO 1 — %s", a1->description && a1->description[0]
                                            ? a1->description : "sem descrição");
    t2 = format_alloc("AUTOMATO 2 — %s", a2->description && a2->description[0]
                                            ? a2->description : "sem descrição");
    fputs("=========================\n", f);
    fprintf(f, "%s\n", titulo);
    fputs("=========================\n\n", f);
    write_automato(f, a1, t1);
    fputc('\n', f);
    write_automato(f, a2, t2);
    free(t1);
    free(t2);
    ok = finish_file(f, caminho, erro, erro_len);
    return ok;
}

bool salvar_originais_resultado_txt(const char *caminho,
                                    const Automaton *orig1,
                                    const Automaton *orig2,
                                    const Automaton *resultado,
                                    const char *titulo,
                                    char *erro, size_t erro_len) {
    FILE *f;
    bool ok;

    erro[0] = '\0';
    errno = 0;
    f = fopen(caminho, "wb");
    if (!f) {
        set_error(erro, erro_len, "não foi possível criar o arquivo: %s", caminho);
        return false;
    }

    fputs("=========================\n", f);
    fprintf(f, "%s\n", titulo);
    fputs("=========================\n\n", f);
    write_automato(f, orig1, "AUTOMATO 1 — original");
    fputc('\n', f);
    write_automato(f, orig2, "AUTOMATO 2 — original");
    fputc('\n', f);
    write_automato(f, resultado, "RESULTADO — automato1 atual");
    ok = finish_file(f, caminho, erro, erro_len);
    return ok;
}
