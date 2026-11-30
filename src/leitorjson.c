#include "leitorjson.h"
#include "utilidades.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* estruturas cruas                                                    */
/* ------------------------------------------------------------------ */

typedef struct {
    char *v[3];
    size_t count;
} RawTrans;

typedef struct {
    RawTrans *items;
    size_t count;
    size_t cap;
} RawTransVec;

typedef struct {
    StrVec alphabet;
    StrVec states;
    StrVec initials;
    StrVec finals;
    RawTransVec transitions;
    char *description;
    bool has_description;
    bool has_alphabet;
    bool has_states;
    bool has_initials;
    bool has_finals;
    bool has_transitions;
} RawAutomaton;

typedef struct {
    RawAutomaton a1;
    RawAutomaton a2;
    bool seen_a1;
    bool seen_a2;
} RawDoc;

static void raw_trans_init(RawTrans *t) {
    t->v[0] = t->v[1] = t->v[2] = NULL;
    t->count = 0;
}

static void raw_trans_free(RawTrans *t) {
    size_t i;
    for (i = 0; i < 3; i++) {
        free(t->v[i]);
        t->v[i] = NULL;
    }
    t->count = 0;
}

static void raw_transvec_init(RawTransVec *v) {
    v->items = NULL;
    v->count = 0;
    v->cap = 0;
}

static void raw_transvec_clear(RawTransVec *v) {
    size_t i;
    for (i = 0; i < v->count; i++)
        raw_trans_free(&v->items[i]);
    v->count = 0;
}

static void raw_transvec_free(RawTransVec *v) {
    raw_transvec_clear(v);
    free(v->items);
    v->items = NULL;
    v->cap = 0;
}

static RawTrans *raw_transvec_push(RawTransVec *v) {
    if (v->count == v->cap) {
        v->cap = v->cap ? v->cap * 2 : 8;
        v->items = xrealloc(v->items, v->cap * sizeof(RawTrans));
    }
    raw_trans_init(&v->items[v->count]);
    return &v->items[v->count++];
}

static void raw_auto_init(RawAutomaton *a) {
    strvec_init(&a->alphabet);
    strvec_init(&a->states);
    strvec_init(&a->initials);
    strvec_init(&a->finals);
    raw_transvec_init(&a->transitions);
    a->description = NULL;
    a->has_description = false;
    a->has_alphabet = a->has_states = a->has_initials = false;
    a->has_finals = a->has_transitions = false;
}

static void raw_auto_free(RawAutomaton *a) {
    strvec_free(&a->alphabet);
    strvec_free(&a->states);
    strvec_free(&a->initials);
    strvec_free(&a->finals);
    raw_transvec_free(&a->transitions);
    free(a->description);
    a->description = NULL;
}

static bool raw_has_fields(const RawAutomaton *a) {
    return a->has_alphabet || a->has_states || a->has_initials ||
           a->has_finals || a->has_transitions;
}

/* ------------------------------------------------------------------ */
/* leitura do arquivo                                                  */
/* ------------------------------------------------------------------ */

static bool read_file(const char *path, char **out, char *err, size_t errlen) {
    FILE *f;
    long size;
    char *buf;
    size_t n;

    *out = NULL;
    errno = 0;
    f = fopen(path, "rb");
    if (!f) {
        if (errno == ENOENT)
            set_error(err, errlen, "arquivo não encontrado: %s", path);
        else
            set_error(err, errlen, "não foi possível abrir o arquivo: %s", path);
        return false;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        set_error(err, errlen, "não foi possível ler o arquivo: %s", path);
        return false;
    }
    size = ftell(f);
    if (size < 0) {
        fclose(f);
        set_error(err, errlen, "não foi possível ler o arquivo: %s", path);
        return false;
    }
    rewind(f);
    buf = xmalloc((size_t)size + 1);
    n = fread(buf, 1, (size_t)size, f);
    if (ferror(f)) {
        free(buf);
        fclose(f);
        set_error(err, errlen, "não foi possível ler o arquivo: %s", path);
        return false;
    }
    fclose(f);
    buf[n] = '\0';

    /* BOM UTF-8 */
    if (n >= 3 && (unsigned char)buf[0] == 0xEF &&
        (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF) {
        memmove(buf, buf + 3, n - 3 + 1);
        n -= 3;
    }
    /* BOM UTF-16/UTF-32 */
    if (n >= 2 &&
        (((unsigned char)buf[0] == 0xFF && (unsigned char)buf[1] == 0xFE) ||
         ((unsigned char)buf[0] == 0xFE && (unsigned char)buf[1] == 0xFF))) {
        free(buf);
        set_error(err, errlen,
                  "o arquivo parece estar em UTF-16/UTF-32; salve-o em UTF-8");
        return false;
    }
    if (n == 0) {
        free(buf);
        set_error(err, errlen, "o arquivo está vazio");
        return false;
    }
    *out = buf;
    return true;
}

/* ------------------------------------------------------------------ */
/* scanner                                                            */
/* ------------------------------------------------------------------ */

typedef struct {
    const char *s;
    size_t len;
    size_t pos;
    int line;
    int col;
    bool failed;
    char err[1024];
} Scanner;

static void scan_init(Scanner *s, const char *text) {
    s->s = text;
    s->len = strlen(text);
    s->pos = 0;
    s->line = 1;
    s->col = 1;
    s->failed = false;
    s->err[0] = '\0';
}

static bool scan_at_end(const Scanner *s) {
    return s->pos >= s->len;
}

static char scan_peek(const Scanner *s) {
    return scan_at_end(s) ? '\0' : s->s[s->pos];
}

static void scan_advance(Scanner *s) {
    char c;
    if (scan_at_end(s))
        return;
    c = s->s[s->pos++];
    if (c == '\n') {
        s->line++;
        s->col = 1;
    } else {
        s->col++;
    }
}

static void scan_fail(Scanner *s, const char *fmt, ...) {
    char msg[800];
    va_list ap;
    if (s->failed)
        return;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    s->failed = true;
    snprintf(s->err, sizeof(s->err), "linha %d, coluna %d: %s",
             s->line, s->col, msg);
}

static void scan_skip_ws(Scanner *s) {
    while (!scan_at_end(s) && isspace((unsigned char)scan_peek(s)))
        scan_advance(s);
}

static bool scan_expect(Scanner *s, char c, const char *ctx) {
    scan_skip_ws(s);
    if (scan_at_end(s)) {
        scan_fail(s, "fim inesperado do arquivo; esperava \"%c\" %s", c, ctx);
        return false;
    }
    if (scan_peek(s) != c) {
        scan_fail(s, "esperava \"%c\" %s, mas encontrou \"%c\"",
                  c, ctx, scan_peek(s));
        return false;
    }
    scan_advance(s);
    return true;
}

static bool scan_consume(Scanner *s, char c) {
    scan_skip_ws(s);
    if (!scan_at_end(s) && scan_peek(s) == c) {
        scan_advance(s);
        return true;
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* string builder e UTF-8                                             */
/* ------------------------------------------------------------------ */

typedef struct {
    char *s;
    size_t len;
    size_t cap;
} Sb;

static void sb_init(Sb *b) {
    b->cap = 32;
    b->s = xmalloc(b->cap);
    b->s[0] = '\0';
    b->len = 0;
}

static void sb_reserve(Sb *b, size_t extra) {
    if (b->len + extra + 1 <= b->cap)
        return;
    while (b->len + extra + 1 > b->cap)
        b->cap *= 2;
    b->s = xrealloc(b->s, b->cap);
}

static void sb_putc(Sb *b, char c) {
    sb_reserve(b, 1);
    b->s[b->len++] = c;
    b->s[b->len] = '\0';
}

static char *sb_take(Sb *b) {
    char *r = b->s;
    b->s = NULL;
    b->len = b->cap = 0;
    return r;
}

static void sb_free(Sb *b) {
    free(b->s);
    b->s = NULL;
    b->len = b->cap = 0;
}

static void sb_utf8(Sb *b, unsigned long cp) {
    if (cp <= 0x7F) {
        sb_putc(b, (char)cp);
    } else if (cp <= 0x7FF) {
        sb_putc(b, (char)(0xC0 | (cp >> 6)));
        sb_putc(b, (char)(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        sb_putc(b, (char)(0xE0 | (cp >> 12)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        sb_putc(b, (char)(0x80 | (cp & 0x3F)));
    } else {
        sb_putc(b, (char)(0xF0 | (cp >> 18)));
        sb_putc(b, (char)(0x80 | ((cp >> 12) & 0x3F)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        sb_putc(b, (char)(0x80 | (cp & 0x3F)));
    }
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static bool parse_hex4(Scanner *s, unsigned long *out) {
    int i, v;
    unsigned long cp = 0;
    for (i = 0; i < 4; i++) {
        if (scan_at_end(s)) {
            scan_fail(s, "fim inesperado dentro da sequência \\u");
            return false;
        }
        v = hex_value(scan_peek(s));
        if (v < 0) {
            scan_fail(s, "sequência \\u inválida: esperava 4 dígitos hexadecimais");
            return false;
        }
        cp = (cp << 4) | (unsigned long)v;
        scan_advance(s);
    }
    *out = cp;
    return true;
}

static bool parse_string(Scanner *s, char **out) {
    Sb b;
    char c;
    unsigned long cp, lo;

    *out = NULL;
    scan_skip_ws(s);
    if (scan_at_end(s) || scan_peek(s) != '"') {
        scan_fail(s, "esperava \"\\\"\" para iniciar uma string");
        return false;
    }
    scan_advance(s);
    sb_init(&b);

    while (!scan_at_end(s)) {
        c = scan_peek(s);
        scan_advance(s);
        if (c == '"') {
            *out = sb_take(&b);
            return true;
        }
        if (c != '\\') {
            sb_putc(&b, c);
            continue;
        }
        if (scan_at_end(s)) {
            scan_fail(s, "sequência de escape incompleta");
            sb_free(&b);
            return false;
        }
        c = scan_peek(s);
        scan_advance(s);
        switch (c) {
        case '"': sb_putc(&b, '"'); break;
        case '\\': sb_putc(&b, '\\'); break;
        case '/': sb_putc(&b, '/'); break;
        case 'b': sb_putc(&b, '\b'); break;
        case 'f': sb_putc(&b, '\f'); break;
        case 'n': sb_putc(&b, '\n'); break;
        case 'r': sb_putc(&b, '\r'); break;
        case 't': sb_putc(&b, '\t'); break;
        case 'u':
            if (!parse_hex4(s, &cp)) {
                sb_free(&b);
                return false;
            }
            if (cp >= 0xD800 && cp <= 0xDBFF) {
                if (!scan_at_end(s) && scan_peek(s) == '\\') {
                    scan_advance(s);
                    if (scan_peek(s) == 'u') {
                        scan_advance(s);
                        if (!parse_hex4(s, &lo)) {
                            sb_free(&b);
                            return false;
                        }
                        if (lo >= 0xDC00 && lo <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) +
                                 (lo - 0xDC00);
                        } else {
                            scan_fail(s, "par substituto inválido em \\u");
                            sb_free(&b);
                            return false;
                        }
                    } else {
                        scan_fail(s, "par substituto inválido em \\u");
                        sb_free(&b);
                        return false;
                    }
                } else {
                    scan_fail(s, "par substituto inválido em \\u");
                    sb_free(&b);
                    return false;
                }
            }
            sb_utf8(&b, cp);
            break;
        default:
            scan_fail(s, "sequência de escape desconhecida: \\%c", c);
            sb_free(&b);
            return false;
        }
    }

    scan_fail(s, "string não terminada (falta a aspa dupla de fechamento)");
    sb_free(&b);
    return false;
}

static bool parse_number(Scanner *s, char **out) {
    size_t start;
    bool digit = false;

    *out = NULL;
    scan_skip_ws(s);
    start = s->pos;
    if (!scan_at_end(s) && scan_peek(s) == '-')
        scan_advance(s);
    while (!scan_at_end(s) && isdigit((unsigned char)scan_peek(s))) {
        digit = true;
        scan_advance(s);
    }
    if (!scan_at_end(s) && scan_peek(s) == '.') {
        scan_advance(s);
        while (!scan_at_end(s) && isdigit((unsigned char)scan_peek(s))) {
            digit = true;
            scan_advance(s);
        }
    }
    if (!scan_at_end(s) && (scan_peek(s) == 'e' || scan_peek(s) == 'E')) {
        scan_advance(s);
        if (!scan_at_end(s) && (scan_peek(s) == '+' || scan_peek(s) == '-'))
            scan_advance(s);
        while (!scan_at_end(s) && isdigit((unsigned char)scan_peek(s)))
            scan_advance(s);
    }
    if (!digit) {
        scan_fail(s, "número inválido");
        return false;
    }
    *out = xmalloc(s->pos - start + 1);
    memcpy(*out, s->s + start, s->pos - start);
    (*out)[s->pos - start] = '\0';
    return true;
}

static bool parse_scalar(Scanner *s, char **out) {
    char c;
    *out = NULL;
    scan_skip_ws(s);
    c = scan_peek(s);
    if (c == '"')
        return parse_string(s, out);
    if (c == '-' || isdigit((unsigned char)c))
        return parse_number(s, out);
    if (scan_at_end(s))
        scan_fail(s, "esperava uma string ou número, mas chegou ao fim do arquivo");
    else
        scan_fail(s, "esperava uma string ou número, mas encontrou \"%c\"", c);
    return false;
}

static bool skip_value(Scanner *s, int depth) {
    char c, *str = NULL;

    if (depth > 512) {
        scan_fail(s, "estrutura JSON aninhada demais");
        return false;
    }
    scan_skip_ws(s);
    if (scan_at_end(s)) {
        scan_fail(s, "fim inesperado do arquivo");
        return false;
    }
    c = scan_peek(s);
    if (c == '"')
        return parse_string(s, &str) ? (free(str), true) : false;
    if (c == '{') {
        scan_advance(s);
        if (scan_consume(s, '}'))
            return true;
        for (;;) {
            free(str); str = NULL;
            if (!parse_string(s, &str))
                return false;
            free(str); str = NULL;
            if (!scan_expect(s, ':', "depois da chave"))
                return false;
            if (!skip_value(s, depth + 1))
                return false;
            if (scan_consume(s, ','))
                continue;
            if (scan_consume(s, '}'))
                return true;
            scan_fail(s, "esperava \",\" ou \"}\" no objeto");
            return false;
        }
    }
    if (c == '[') {
        scan_advance(s);
        if (scan_consume(s, ']'))
            return true;
        for (;;) {
            if (!skip_value(s, depth + 1))
                return false;
            if (scan_consume(s, ','))
                continue;
            if (scan_consume(s, ']'))
                return true;
            scan_fail(s, "esperava \",\" ou \"]\" no array");
            return false;
        }
    }
    if (c == 't') {
        static const char *w = "true";
        size_t i;
        for (i = 0; i < 4; i++) {
            if (scan_at_end(s) || scan_peek(s) != w[i]) {
                scan_fail(s, "valor inválido; esperava \"true\"");
                return false;
            }
            scan_advance(s);
        }
        return true;
    }
    if (c == 'f') {
        static const char *w = "false";
        size_t i;
        for (i = 0; i < 5; i++) {
            if (scan_at_end(s) || scan_peek(s) != w[i]) {
                scan_fail(s, "valor inválido; esperava \"false\"");
                return false;
            }
            scan_advance(s);
        }
        return true;
    }
    if (c == 'n') {
        static const char *w = "null";
        size_t i;
        for (i = 0; i < 4; i++) {
            if (scan_at_end(s) || scan_peek(s) != w[i]) {
                scan_fail(s, "valor inválido; esperava \"null\"");
                return false;
            }
            scan_advance(s);
        }
        return true;
    }
    if (c == '-' || isdigit((unsigned char)c))
        return parse_number(s, &str) ? (free(str), true) : false;

    scan_fail(s, "valor inválido começando com \"%c\"", c);
    return false;
}

/* ------------------------------------------------------------------ */
/* arrays e transições                                                */
/* ------------------------------------------------------------------ */

static bool parse_string_array(Scanner *s, StrVec *out, const char *field) {
    char *v;
    strvec_clear(out);
    scan_skip_ws(s);
    if (scan_at_end(s) || scan_peek(s) != '[') {
        scan_fail(s, "esperava \"[\" para iniciar o array \"%s\"", field);
        return false;
    }
    scan_advance(s);
    if (scan_consume(s, ']'))
        return true;

    for (;;) {
        if (!parse_scalar(s, &v))
            return false;
        strvec_push_owned(out, v);
        if (scan_consume(s, ','))
            continue;
        if (scan_consume(s, ']'))
            return true;
        scan_fail(s, "esperava \",\" ou \"]\" no array \"%s\"", field);
        return false;
    }
}

static bool parse_transition_array(Scanner *s, RawTransVec *out) {
    StrVec vals;
    RawTrans *rt;
    size_t i;
    char *v;

    strvec_init(&vals);
    scan_skip_ws(s);
    if (scan_at_end(s) || scan_peek(s) != '[') {
        scan_fail(s, "esperava \"[\" para iniciar uma transição");
        strvec_free(&vals);
        return false;
    }
    scan_advance(s);
    if (!scan_consume(s, ']')) {
        for (;;) {
            if (!parse_scalar(s, &v)) {
                strvec_free(&vals);
                return false;
            }
            strvec_push_owned(&vals, v);
            if (scan_consume(s, ','))
                continue;
            if (scan_consume(s, ']'))
                break;
            scan_fail(s, "esperava \",\" ou \"]\" dentro da transição");
            strvec_free(&vals);
            return false;
        }
    }

    rt = raw_transvec_push(out);
    rt->count = vals.count;
    for (i = 0; i < vals.count && i < 3; i++)
        rt->v[i] = vals.items[i];
    for (i = 3; i < vals.count; i++)
        free(vals.items[i]);
    free(vals.items);
    return true;
}

static bool parse_transition_object(Scanner *s, RawTransVec *out) {
    char *key, *val;
    char *origem = NULL, *destino = NULL, *simbolo = NULL;
    bool viu_origem = false, viu_destino = false, viu_simbolo = false;
    RawTrans *rt;

    scan_skip_ws(s);
    if (scan_at_end(s) || scan_peek(s) != '{') {
        scan_fail(s, "esperava \"{\" para iniciar uma transição em objeto");
        return false;
    }
    scan_advance(s);
    if (!scan_consume(s, '}')) {
        for (;;) {
            if (!parse_string(s, &key))
                goto fail;
            if (!scan_expect(s, ':', "depois da chave da transição")) {
                free(key);
                goto fail;
            }
            if (!parse_scalar(s, &val)) {
                free(key);
                goto fail;
            }
            if (strcmp(key, "origem") == 0) {
                if (viu_origem) {
                    scan_fail(s, "chave \"origem\" duplicada na transição");
                    free(key);
                    free(val);
                    goto fail;
                }
                viu_origem = true;
                free(origem);
                origem = val;
            } else if (strcmp(key, "destino") == 0) {
                if (viu_destino) {
                    scan_fail(s, "chave \"destino\" duplicada na transição");
                    free(key);
                    free(val);
                    goto fail;
                }
                viu_destino = true;
                free(destino);
                destino = val;
            } else if (strcmp(key, "simbolo") == 0) {
                if (viu_simbolo) {
                    scan_fail(s, "chave \"simbolo\" duplicada na transição");
                    free(key);
                    free(val);
                    goto fail;
                }
                viu_simbolo = true;
                free(simbolo);
                simbolo = val;
            } else {
                free(val);
            }
            free(key);
            if (scan_consume(s, ','))
                continue;
            if (scan_consume(s, '}'))
                break;
            scan_fail(s, "esperava \",\" ou \"}\" na transição");
            goto fail;
        }
    }

    if (!origem || !destino || !simbolo) {
        scan_fail(s, "a transição em objeto precisa das chaves \"origem\", \"destino\" e \"simbolo\"");
        goto fail;
    }
    rt = raw_transvec_push(out);
    rt->count = 3;
    rt->v[0] = origem;
    rt->v[1] = destino;
    rt->v[2] = simbolo;
    return true;

fail:
    free(origem);
    free(destino);
    free(simbolo);
    return false;
}

static bool parse_transitions(Scanner *s, RawTransVec *out) {
    raw_transvec_clear(out);
    scan_skip_ws(s);
    if (scan_at_end(s) || scan_peek(s) != '[') {
        scan_fail(s, "esperava \"[\" para iniciar o array \"transicoes\"");
        return false;
    }
    scan_advance(s);
    if (scan_consume(s, ']'))
        return true;

    for (;;) {
        scan_skip_ws(s);
        if (scan_peek(s) == '[') {
            if (!parse_transition_array(s, out))
                return false;
        } else if (scan_peek(s) == '{') {
            if (!parse_transition_object(s, out))
                return false;
        } else {
            scan_fail(s, "cada transição deve ser um array [origem, destino, símbolo] "
                         "ou um objeto {\"origem\": ..., \"destino\": ..., \"simbolo\": ...}");
            return false;
        }
        if (scan_consume(s, ','))
            continue;
        if (scan_consume(s, ']'))
            return true;
        scan_fail(s, "esperava \",\" ou \"]\" no array \"transicoes\"");
        return false;
    }
}

/* ------------------------------------------------------------------ */
/* objeto de autômato                                                 */
/* ------------------------------------------------------------------ */

static bool process_automaton_field(Scanner *s, const char *key,
                                    RawAutomaton *a, bool *recognized) {
    *recognized = true;
    if (strcmp(key, "descricao") == 0) {
        char *desc;
        if (a->has_description) {
            scan_fail(s, "chave \"descricao\" duplicada");
            return false;
        }
        if (!parse_string(s, &desc))
            return false;
        a->has_description = true;
        free(a->description);
        a->description = desc;
        return true;
    }
    if (strcmp(key, "alfabeto") == 0 || strcmp(key, "alfabet0") == 0) {
        if (a->has_alphabet) {
            scan_fail(s, "chave \"%s\" duplicada", key);
            return false;
        }
        strvec_clear(&a->alphabet);
        a->has_alphabet = true;
        return parse_string_array(s, &a->alphabet, key);
    }
    if (strcmp(key, "estados") == 0) {
        if (a->has_states) {
            scan_fail(s, "chave \"estados\" duplicada");
            return false;
        }
        strvec_clear(&a->states);
        a->has_states = true;
        return parse_string_array(s, &a->states, key);
    }
    if (strcmp(key, "estadosI") == 0 || strcmp(key, "estados_iniciais") == 0) {
        if (a->has_initials) {
            scan_fail(s, "chave \"%s\" duplicada", key);
            return false;
        }
        strvec_clear(&a->initials);
        a->has_initials = true;
        return parse_string_array(s, &a->initials, key);
    }
    if (strcmp(key, "estadosF") == 0 || strcmp(key, "estados_finais") == 0) {
        if (a->has_finals) {
            scan_fail(s, "chave \"%s\" duplicada", key);
            return false;
        }
        strvec_clear(&a->finals);
        a->has_finals = true;
        return parse_string_array(s, &a->finals, key);
    }
    if (strcmp(key, "transicoes") == 0) {
        if (a->has_transitions) {
            scan_fail(s, "chave \"transicoes\" duplicada");
            return false;
        }
        a->has_transitions = true;
        return parse_transitions(s, &a->transitions);
    }
    *recognized = false;
    return true;
}

static bool parse_automaton_object(Scanner *s, RawAutomaton *a) {
    char *key;
    bool recognized;

    raw_auto_init(a);
    if (!scan_expect(s, '{', "para iniciar um objeto de autômato"))
        return false;
    if (scan_consume(s, '}'))
        return true;

    for (;;) {
        if (!parse_string(s, &key))
            return false;
        if (!scan_expect(s, ':', "depois da chave")) {
            free(key);
            return false;
        }
        if (!process_automaton_field(s, key, a, &recognized)) {
            free(key);
            return false;
        }
        free(key);
        if (!recognized && !skip_value(s, 0))
            return false;
        if (scan_consume(s, ','))
            continue;
        if (scan_consume(s, '}'))
            return true;
        scan_fail(s, "esperava \",\" ou \"}\" no objeto do autômato");
        return false;
    }
}

static bool parse_document(Scanner *s, RawDoc *doc) {
    char *key;
    bool recognized;

    doc->seen_a1 = false;
    doc->seen_a2 = false;
    raw_auto_init(&doc->a1);
    raw_auto_init(&doc->a2);

    if (!scan_expect(s, '{', "para iniciar o objeto JSON"))
        return false;
    if (scan_consume(s, '}'))
        goto fim;

    for (;;) {
        if (!parse_string(s, &key))
            return false;
        if (!scan_expect(s, ':', "depois da chave")) {
            free(key);
            return false;
        }
        if (strcmp(key, "automato1") == 0) {
            if (doc->seen_a1) {
                scan_fail(s, "chave \"automato1\" duplicada");
                free(key);
                return false;
            }
            free(key);
            raw_auto_free(&doc->a1);
            if (!parse_automaton_object(s, &doc->a1))
                return false;
            doc->seen_a1 = true;
        } else if (strcmp(key, "automato2") == 0) {
            if (doc->seen_a2) {
                scan_fail(s, "chave \"automato2\" duplicada");
                free(key);
                return false;
            }
            free(key);
            raw_auto_free(&doc->a2);
            if (!parse_automaton_object(s, &doc->a2))
                return false;
            doc->seen_a2 = true;
        } else {
            if (!process_automaton_field(s, key, &doc->a1, &recognized)) {
                free(key);
                return false;
            }
            free(key);
            if (recognized)
                doc->seen_a1 = true;
            else if (!skip_value(s, 0))
                return false;
        }
        if (scan_consume(s, ','))
            continue;
        if (scan_consume(s, '}'))
            break;
        scan_fail(s, "esperava \",\" ou \"}\" no objeto principal");
        return false;
    }

fim:
    scan_skip_ws(s);
    if (!scan_at_end(s)) {
        scan_fail(s, "conteúdo inesperado depois do objeto JSON");
        return false;
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* raw -> Automaton                                                   */
/* ------------------------------------------------------------------ */

static void add_missing(char *buf, size_t size, const char *name) {
    size_t n = strlen(buf);
    if (n > 0 && n + 2 < size)
        strcat(buf, ", ");
    if (strlen(buf) + strlen(name) + 1 < size)
        strcat(buf, name);
}

static bool build_automaton(const RawAutomaton *raw, const char *ctx,
                            Automaton *out, char *err, size_t errlen) {
    char faltando[256] = "";
    size_t i, j;
    char *s;
    long idx;

    automaton_init(out);
    if (raw->description)
        out->description = xstrdup(raw->description);

    if (!raw->has_alphabet)
        add_missing(faltando, sizeof(faltando), "alfabeto");
    if (!raw->has_states)
        add_missing(faltando, sizeof(faltando), "estados");
    if (!raw->has_initials)
        add_missing(faltando, sizeof(faltando), "estados_iniciais");
    if (!raw->has_finals)
        add_missing(faltando, sizeof(faltando), "estados_finais");
    if (!raw->has_transitions)
        add_missing(faltando, sizeof(faltando), "transicoes");
    if (faltando[0] != '\0') {
        set_error(err, errlen, "%s: chaves obrigatórias ausentes no JSON: %s",
                  ctx, faltando);
        return false;
    }

    for (i = 0; i < raw->alphabet.count; i++) {
        s = trim_dup(raw->alphabet.items[i]);
        if (s[0] == '\0') {
            set_error(err, errlen,
                      "%s: alfabeto: o símbolo na posição %zu está vazio",
                      ctx, i + 1);
            free(s);
            return false;
        }
        if (epsilon_is(s)) {
            set_error(err, errlen,
                      "%s: alfabeto: o símbolo \"%s\" é reservado para lambda e não pode pertencer ao alfabeto",
                      ctx, s);
            free(s);
            return false;
        }
        if (!strvec_contains(&out->alphabet, s))
            strvec_push_owned(&out->alphabet, s);
        else
            free(s);
    }

    for (i = 0; i < raw->states.count; i++) {
        s = trim_dup(raw->states.items[i]);
        if (s[0] == '\0') {
            set_error(err, errlen,
                      "%s: estados: o estado na posição %zu está vazio",
                      ctx, i + 1);
            free(s);
            return false;
        }
        if (!strvec_contains(&out->states, s))
            strvec_push_owned(&out->states, s);
        else
            free(s);
    }

    for (i = 0; i < raw->initials.count; i++) {
        s = trim_dup(raw->initials.items[i]);
        idx = automaton_find_state(out, s);
        if (s[0] == '\0' || idx < 0) {
            set_error(err, errlen,
                      "%s: estados_iniciais: o estado inicial \"%s\" não está na lista de estados",
                      ctx, s);
            free(s);
            return false;
        }
        automaton_add_initial(out, (size_t)idx);
        free(s);
    }

    for (i = 0; i < raw->finals.count; i++) {
        s = trim_dup(raw->finals.items[i]);
        idx = automaton_find_state(out, s);
        if (s[0] == '\0' || idx < 0) {
            set_error(err, errlen,
                      "%s: estados_finais: o estado final \"%s\" não está na lista de estados",
                      ctx, s);
            free(s);
            return false;
        }
        automaton_add_final(out, (size_t)idx);
        free(s);
    }

    for (i = 0; i < raw->transitions.count; i++) {
        RawTrans *rt = &raw->transitions.items[i];
        char *origem, *destino, *simbolo, *norm;
        long oi, di;
        bool simbolo_e_estado;

        if (rt->count != 3) {
            set_error(err, errlen,
                      "%s: transicoes[%zu]: esperava 3 valores [origem, destino, símbolo], mas encontrou %zu",
                      ctx, i + 1, rt->count);
            return false;
        }
        origem = trim_dup(rt->v[0]);
        destino = trim_dup(rt->v[1]);
        simbolo = trim_dup(rt->v[2]);

        if (origem[0] == '\0') {
            set_error(err, errlen, "%s: transicoes[%zu]: o estado de origem está vazio",
                      ctx, i + 1);
            free(origem); free(destino); free(simbolo);
            return false;
        }
        oi = automaton_find_state(out, origem);
        if (oi < 0) {
            set_error(err, errlen,
                      "%s: transicoes[%zu] [%s, %s, %s]: o estado de origem \"%s\" não está na lista de estados",
                      ctx, i + 1, origem, destino, simbolo, origem);
            free(origem); free(destino); free(simbolo);
            return false;
        }
        if (simbolo[0] == '\0') {
            set_error(err, errlen,
                      "%s: transicoes[%zu] [%s, %s, %s]: o símbolo está vazio",
                      ctx, i + 1, origem, destino, simbolo);
            free(origem); free(destino); free(simbolo);
            return false;
        }

        simbolo_e_estado = automaton_find_state(out, simbolo) >= 0;
        if (!strvec_contains(&out->alphabet, simbolo) && !epsilon_is(simbolo)) {
            if (strvec_contains(&out->alphabet, destino) && simbolo_e_estado) {
                set_error(err, errlen,
                          "%s: transicoes[%zu] [%s, %s, %s]: o símbolo está na 2ª posição; "
                          "o formato esperado é [origem, destino, símbolo]",
                          ctx, i + 1, origem, destino, simbolo);
            } else {
                set_error(err, errlen,
                          "%s: transicoes[%zu] [%s, %s, %s]: o símbolo \"%s\" não pertence ao alfabeto",
                          ctx, i + 1, origem, destino, simbolo, simbolo);
            }
            free(origem); free(destino); free(simbolo);
            return false;
        }
        norm = normalize_symbol(simbolo, &out->alphabet);
        free(simbolo);

        if (destino[0] == '\0') {
            set_error(err, errlen,
                      "%s: transicoes[%zu] [%s, %s, %s]: o estado de destino está vazio",
                      ctx, i + 1, origem, destino, norm);
            free(origem); free(destino); free(norm);
            return false;
        }
        di = automaton_find_state(out, destino);
        if (di < 0) {
            if (strvec_contains(&out->alphabet, destino) && simbolo_e_estado) {
                set_error(err, errlen,
                          "%s: transicoes[%zu] [%s, %s, %s]: a ordem parece ser "
                          "[origem, símbolo, destino]; o formato esperado é "
                          "[origem, destino, símbolo]",
                          ctx, i + 1, origem, destino, norm);
            } else {
                set_error(err, errlen,
                          "%s: transicoes[%zu] [%s, %s, %s]: o estado de destino \"%s\" não está na lista de estados",
                          ctx, i + 1, origem, destino, norm, destino);
            }
            free(origem); free(destino); free(norm);
            return false;
        }

        automaton_add_transition(out, (size_t)oi, norm, (size_t)di);
        free(origem);
        free(destino);
        free(norm);
    }

    {
        char verr[1024];
        if (!automaton_validate(out, verr, sizeof(verr))) {
            set_error(err, errlen, "%s: %s", ctx, verr);
            return false;
        }
    }
    (void)j;
    return true;
}

/* ------------------------------------------------------------------ */
/* API pública                                                        */
/* ------------------------------------------------------------------ */

bool carregar_arquivo_json(const char *caminho, Automaton *a1, Automaton *a2,
                           bool *tem_a2, char *erro, size_t erro_len) {
    char *texto = NULL;
    Scanner s;
    RawDoc doc;
    bool ok = false;

    automaton_init(a1);
    automaton_init(a2);
    *tem_a2 = false;
    if (erro && erro_len)
        erro[0] = '\0';

    if (!read_file(caminho, &texto, erro, erro_len))
        return false;

    scan_init(&s, texto);
    raw_auto_init(&doc.a1);
    raw_auto_init(&doc.a2);

    if (!parse_document(&s, &doc)) {
        set_error(erro, erro_len, "%s", s.err);
        goto done;
    }

    if (!doc.seen_a1) {
        set_error(erro, erro_len,
                  "o JSON não contém o objeto \"automato1\" nem os campos de um autômato no nível raiz");
        goto done;
    }

    if (!build_automaton(&doc.a1, "automato1", a1, erro, erro_len))
        goto done;

    if (doc.seen_a2 && raw_has_fields(&doc.a2)) {
        if (!build_automaton(&doc.a2, "automato2", a2, erro, erro_len))
            goto done;
        *tem_a2 = true;
    }

    ok = true;

done:
    raw_auto_free(&doc.a1);
    raw_auto_free(&doc.a2);
    free(texto);
    if (!ok) {
        automaton_free(a1);
        automaton_free(a2);
        automaton_init(a1);
        automaton_init(a2);
        *tem_a2 = false;
    }
    return ok;
}
