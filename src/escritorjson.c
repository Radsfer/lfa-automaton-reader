#include "escritorjson.h"
#include "utilidades.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static void indent(FILE *f, int n) {
    int i;
    for (i = 0; i < n; i++)
        fputc(' ', f);
}

static void write_json_string(FILE *f, const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    fputc('"', f);
    while (*p) {
        unsigned char c = *p++;
        switch (c) {
        case '"': fputs("\\\"", f); break;
        case '\\': fputs("\\\\", f); break;
        case '\b': fputs("\\b", f); break;
        case '\f': fputs("\\f", f); break;
        case '\n': fputs("\\n", f); break;
        case '\r': fputs("\\r", f); break;
        case '\t': fputs("\\t", f); break;
        default:
            if (c < 0x20)
                fprintf(f, "\\u%04x", c);
            else
                fputc(c, f);
        }
    }
    fputc('"', f);
}

static void write_state_list(FILE *f, const Automaton *a, const IndexVec *v) {
    size_t i;
    fputc('[', f);
    for (i = 0; i < v->count; i++) {
        if (i)
            fputs(", ", f);
        write_json_string(f, state_name(a, v->items[i]));
    }
    fputc(']', f);
}

static void write_symbol_list(FILE *f, const StrVec *v) {
    size_t i;
    fputc('[', f);
    for (i = 0; i < v->count; i++) {
        if (i)
            fputs(", ", f);
        write_json_string(f, v->items[i]);
    }
    fputc(']', f);
}

/* Escreve o corpo de um autômato já com { ... }. "level" é a indentação
   do fecha-chaves; os campos ficam em level+2 e as triplas em level+4. */
static void write_automaton_body(FILE *f, const Automaton *a, int level,
                                bool incluir_descricao) {
    size_t i, j, total = 0, written = 0;

    for (i = 0; i < a->transitions.count; i++)
        total += a->transitions.items[i].dests.count;

    fputc('{', f);
    fputc('\n', f);

    if (incluir_descricao && a->description) {
        indent(f, level + 2);
        fputs("\"descricao\": ", f);
        write_json_string(f, a->description);
        fputs(",\n", f);
    }

    indent(f, level + 2);
    fputs("\"alfabeto\": ", f);
    write_symbol_list(f, &a->alphabet);

    fputs(",\n", f);
    indent(f, level + 2);
    fputs("\"estados\": [", f);
    for (i = 0; i < a->states.count; i++) {
        if (i)
            fputs(", ", f);
        write_json_string(f, a->states.items[i]);
    }
    fputc(']', f);

    fputs(",\n", f);
    indent(f, level + 2);
    fputs("\"estados_finais\": ", f);
    write_state_list(f, a, &a->finals);

    fputs(",\n", f);
    indent(f, level + 2);
    fputs("\"estados_iniciais\": ", f);
    write_state_list(f, a, &a->initials);

    fputs(",\n", f);
    indent(f, level + 2);
    fputs("\"transicoes\": ", f);
    if (total == 0) {
        fputs("[]", f);
    } else {
        fputs("[\n", f);
        for (i = 0; i < a->transitions.count; i++) {
            Transition *t = &a->transitions.items[i];
            for (j = 0; j < t->dests.count; j++) {
                indent(f, level + 4);
                fputc('[', f);
                write_json_string(f, state_name(a, t->origin));
                fputs(", ", f);
                write_json_string(f, state_name(a, t->dests.items[j]));
                fputs(", ", f);
                write_json_string(f, t->symbol);
                fputc(']', f);
                written++;
                if (written < total)
                    fputc(',', f);
                fputc('\n', f);
            }
        }
        indent(f, level + 2);
        fputc(']', f);
    }

    fputc('\n', f);
    indent(f, level);
    fputc('}', f);
}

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

bool salvar_automato_json(const char *caminho, const Automaton *a,
                          char *erro, size_t erro_len) {
    FILE *f;

    erro[0] = '\0';
    errno = 0;
    f = fopen(caminho, "wb");
    if (!f) {
        set_error(erro, erro_len, "não foi possível criar o arquivo: %s", caminho);
        return false;
    }

    write_automaton_body(f, a, 0, false);
    fputc('\n', f);
    return finish_file(f, caminho, erro, erro_len);
}

bool salvar_automata_json(const char *caminho, const Automaton *a1,
                          const Automaton *a2, bool tem_a2,
                          char *erro, size_t erro_len) {
    FILE *f;

    if (!tem_a2)
        return salvar_automato_json(caminho, a1, erro, erro_len);

    erro[0] = '\0';
    errno = 0;
    f = fopen(caminho, "wb");
    if (!f) {
        set_error(erro, erro_len, "não foi possível criar o arquivo: %s", caminho);
        return false;
    }

    fputs("{\n", f);
    indent(f, 2);
    fputs("\"automato1\": ", f);
    write_automaton_body(f, a1, 2, true);
    fputs(",\n", f);
    indent(f, 2);
    fputs("\"automato2\": ", f);
    write_automaton_body(f, a2, 2, true);
    fputs("\n}\n", f);
    return finish_file(f, caminho, erro, erro_len);
}
