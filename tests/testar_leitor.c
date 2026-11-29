#include "leitorjson.h"
#include "utilidades.h"

#include <stdio.h>
#include <string.h>

static void imprimir(const Automaton *a, const char *rotulo) {
    printf("  %s: %zu estados, %zu símbolos, %zu triplas\n",
           rotulo, a->states.count, a->alphabet.count,
           automaton_triple_count(a));
}

int main(int argc, char **argv) {
    Automaton a1, a2;
    bool tem_a2 = false;
    char erro[2048];
    const char *modo;
    bool ok;

    if (argc < 3) {
        fprintf(stderr, "uso: %s <arquivo.json> ok|ok2|erro [texto-esperado]\n",
                argv[0]);
        return 2;
    }

    modo = argv[2];
    ok = carregar_arquivo_json(argv[1], &a1, &a2, &tem_a2, erro, sizeof(erro));

    if (strcmp(modo, "ok") == 0 || strcmp(modo, "ok2") == 0) {
        if (!ok) {
            printf("FALHOU %s: %s\n", argv[1], erro);
            automaton_free(&a1);
            automaton_free(&a2);
            return 1;
        }
        if (strcmp(modo, "ok2") == 0 && !tem_a2) {
            printf("FALHOU %s: esperava automato2\n", argv[1]);
            automaton_free(&a1);
            automaton_free(&a2);
            return 1;
        }
        printf("OK %s\n", argv[1]);
        imprimir(&a1, "automato1");
        if (tem_a2)
            imprimir(&a2, "automato2");
        automaton_free(&a1);
        automaton_free(&a2);
        return 0;
    }

    if (strcmp(modo, "erro") == 0) {
        if (argc < 4) {
            fprintf(stderr, "modo erro exige o texto esperado\n");
            automaton_free(&a1);
            automaton_free(&a2);
            return 2;
        }
        if (ok) {
            printf("FALHOU %s: esperava erro, mas o arquivo foi aceito\n", argv[1]);
            automaton_free(&a1);
            automaton_free(&a2);
            return 1;
        }
        if (!strstr(erro, argv[3])) {
            printf("FALHOU %s: esperava \"%s\" na mensagem, mas foi: %s\n",
                   argv[1], argv[3], erro);
            automaton_free(&a1);
            automaton_free(&a2);
            return 1;
        }
        printf("OK %s: %s\n", argv[1], erro);
        automaton_free(&a1);
        automaton_free(&a2);
        return 0;
    }

    fprintf(stderr, "modo inválido: %s\n", modo);
    automaton_free(&a1);
    automaton_free(&a2);
    return 2;
}
