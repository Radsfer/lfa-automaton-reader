#include "conversores.h"
#include "escritorjson.h"
#include "escritortxt.h"
#include "leitorjson.h"
#include "simulador.h"
#include "tipos.h"
#include "utilidades.h"

#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DEFAULT_JSON_PATH "automatos/automato.json"
#define RESULTADO_JSON "resultado.json"
#define PATH_BUF 4096

static const char *g_argv0 = "automatos";

/* ------------------------------------------------------------------ */
/* caminhos                                                           */
/* ------------------------------------------------------------------ */

static bool file_exists(const char *p) {
    return p && *p && access(p, F_OK) == 0;
}

static char *dirname_dup(const char *p) {
    const char *slash;
    size_t n;
    char *r;
    if (!p || !*p)
        return xstrdup(".");
    slash = strrchr(p, '/');
    if (!slash)
        return xstrdup(".");
    if (slash == p)
        return xstrdup("/");
    n = (size_t)(slash - p);
    r = xmalloc(n + 1);
    memcpy(r, p, n);
    r[n] = '\0';
    return r;
}

static char *basename_dup(const char *p) {
    const char *slash;
    if (!p)
        return xstrdup("");
    slash = strrchr(p, '/');
    return xstrdup(slash ? slash + 1 : p);
}

static char *path_join(const char *a, const char *b) {
    size_t n;
    if (!a || !*a)
        return xstrdup(b ? b : "");
    if (!b || !*b)
        return xstrdup(a);
    n = strlen(a);
    if (a[n - 1] == '/')
        return format_alloc("%s%s", a, b);
    return format_alloc("%s/%s", a, b);
}

static char *exe_dir(const char *argv0) {
    /* Sem realpath: o Makefile/testes chamam o binário com caminho
       relativo ou absoluto; se vier do PATH, o cwd já é tentado. */
    if (argv0 && *argv0 && strchr(argv0, '/'))
        return dirname_dup(argv0);
    return xstrdup(".");
}

static char *resolver_caminho(const char *entrada, const char *padrao,
                              const char *subpasta, const char *argv0) {
    char *nome = trim_dup(entrada ? entrada : "");
    char cwd[PATH_BUF];
    char *dir_exe, *pai, *base_nome;
    char *c = NULL;
    const char *bases[3];
    int i;

    if (nome[0] == '\0') {
        free(nome);
        nome = xstrdup(padrao ? padrao : "");
    }
    if (nome[0] == '\0')
        return nome;
    if (file_exists(nome))
        return nome;

    if (!getcwd(cwd, sizeof(cwd)))
        cwd[0] = '\0';
    dir_exe = exe_dir(argv0);
    pai = dirname_dup(dir_exe);
    base_nome = basename_dup(nome);
    bases[0] = cwd;
    bases[1] = dir_exe;
    bases[2] = pai;

    for (i = 0; i < 3; i++) {
        if (!bases[i] || !bases[i][0])
            continue;
        c = path_join(bases[i], nome);
        if (file_exists(c))
            goto found;
        free(c);
        if (subpasta && *subpasta) {
            char *sub = path_join(bases[i], subpasta);
            c = path_join(sub, nome);
            free(sub);
            if (file_exists(c))
                goto found;
            free(c);
            sub = path_join(bases[i], subpasta);
            c = path_join(sub, base_nome);
            free(sub);
            if (file_exists(c))
                goto found;
            free(c);
        }
    }

    free(base_nome);
    free(dir_exe);
    free(pai);
    return nome;

found:
    free(base_nome);
    free(dir_exe);
    free(pai);
    free(nome);
    return c;
}

/* ------------------------------------------------------------------ */
/* strings e entrada                                                  */
/* ------------------------------------------------------------------ */

static char *trim_inplace(char *s) {
    char *ini = s;
    char *fim;
    while (*ini && isspace((unsigned char)*ini))
        ini++;
    if (ini != s)
        memmove(s, ini, strlen(ini) + 1);
    fim = s + strlen(s);
    while (fim > s && isspace((unsigned char)fim[-1]))
        *--fim = '\0';
    return s;
}

static void upper_inplace(char *s) {
    for (; *s; s++)
        *s = (char)toupper((unsigned char)*s);
}

static bool equals_ci(const char *a, const char *b) {
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (tolower(ca) != tolower(cb))
            return false;
    }
    return *a == '\0' && *b == '\0';
}

static char *read_line(FILE *f, bool *eof) {
    size_t cap = 128, len = 0;
    char *buf = xmalloc(cap);
    int c;

    *eof = false;
    while ((c = fgetc(f)) != EOF) {
        if (c == '\n') {
            buf[len] = '\0';
            return buf;
        }
        if (len + 1 >= cap) {
            cap *= 2;
            buf = xrealloc(buf, cap);
        }
        buf[len++] = (char)c;
    }
    *eof = true;
    if (len == 0) {
        free(buf);
        return NULL;
    }
    buf[len] = '\0';
    return buf;
}

/* ------------------------------------------------------------------ */
/* impressão e gravação                                               */
/* ------------------------------------------------------------------ */

static const char *titulo_operacao(int op) {
    switch (op) {
    case 1: return "AFN-lambda resultante";
    case 2: return "AFN resultante (sem lambda)";
    case 3: return "AFD resultante";
    case 4: return "AFD minimizado";
    case 6: return "União L1 ∪ L2";
    case 7: return "Interseção L1 ∩ L2";
    case 8: return "Diferença L1 - L2";
    case 9: return "Complemento de automato1";
    default: return "Resultado";
    }
}

static void salvar_resultado(const Automaton *a, const char *titulo) {
    char erro[1024];
    automaton_print(a, titulo);
    if (salvar_automato_json(RESULTADO_JSON, a, erro, sizeof(erro)))
        printf("JSON salvo em %s\n", RESULTADO_JSON);
    else
        printf("Erro ao salvar JSON: %s\n", erro);
}

static bool tem_extensao_txt(const char *caminho) {
    size_t n = strlen(caminho);
    return n >= 4 && caminho[n - 4] == '.' &&
           (tolower((unsigned char)caminho[n - 3]) == 't') &&
           (tolower((unsigned char)caminho[n - 2]) == 'x') &&
           (tolower((unsigned char)caminho[n - 1]) == 't');
}

static bool salvar_cli(const Automaton *a, const char *caminho,
                       const char *titulo) {
    char erro[1024];
    const char *destino = (caminho && *caminho) ? caminho : RESULTADO_JSON;
    bool txt = tem_extensao_txt(destino);
    automaton_print(a, titulo);
    if (txt) {
        if (!salvar_automato_txt(destino, a, titulo, erro, sizeof(erro))) {
            printf("Erro ao salvar TXT: %s\n", erro);
            return false;
        }
    } else {
        if (!salvar_automato_json(destino, a, erro, sizeof(erro))) {
            printf("Erro ao salvar JSON: %s\n", erro);
            return false;
        }
    }
    printf("Resultado salvo em %s\n", destino);
    return true;
}

static bool exportar_afs(const Automaton *a1, const Automaton *a2,
                         bool tem_a2, const char *destino) {
    char erro[1024];
    if (!salvar_automata_txt(destino, a1, a2, tem_a2, "AF(s) exportado(s)",
                             erro, sizeof(erro))) {
        printf("Erro ao exportar TXT: %s\n", erro);
        return false;
    }
    printf("AF(s) exportado(s) em %s\n", destino);
    return true;
}

static bool exportar_originais_resultado(const Automaton *orig1,
                                         const Automaton *orig2,
                                         const Automaton *resultado,
                                         const char *destino) {
    char erro[1024];
    if (!salvar_originais_resultado_txt(destino, orig1, orig2, resultado,
                                        "AF(s) exportado(s) — originais + resultado",
                                        erro, sizeof(erro))) {
        printf("Erro ao exportar TXT: %s\n", erro);
        return false;
    }
    printf("AF(s) exportado(s) em %s\n", destino);
    return true;
}

/* ------------------------------------------------------------------ */
/* operações                                                          */
/* ------------------------------------------------------------------ */

static bool aplicar_operacao(int op, Automaton *a1, Automaton *a2,
                             bool tem_a2, char *erro, size_t erro_len) {
    Automaton res;
    erro[0] = '\0';

    if (op == 1)
        return automato_multi_para_afne(a1, erro, erro_len);

    if (op == 2) {
        if (!automato_afne_para_afn(a1, &res, erro, erro_len)) {
            automaton_free(&res);
            return false;
        }
        automaton_move(a1, &res);
        return true;
    }

    if (op == 3) {
        if (!automato_afn_para_afd(a1, &res, erro, erro_len)) {
            automaton_free(&res);
            return false;
        }
        automaton_move(a1, &res);
        return true;
    }

    if (op == 4) {
        if (!automato_garantir_afd(a1, erro, erro_len))
            return false;
        if (!automato_minimizar(a1, &res, erro, erro_len)) {
            automaton_free(&res);
            return false;
        }
        automaton_move(a1, &res);
        return true;
    }

    if (op >= 6 && op <= 8) {
        OperacaoBinaria bop;
        if (!tem_a2) {
            set_error(erro, erro_len,
                      "a operação exige o objeto \"automato2\" no arquivo JSON");
            return false;
        }
        if (!automato_garantir_afd(a1, erro, erro_len))
            return false;
        if (!automato_garantir_afd(a2, erro, erro_len))
            return false;
        bop = (op == 6) ? OP_UNIAO : (op == 7) ? OP_INTERSECAO : OP_DIFERENCA;
        if (!automato_produto(a1, a2, bop, &res, erro, erro_len)) {
            automaton_free(&res);
            return false;
        }
        automaton_move(a1, &res);
        return true;
    }

    if (op == 9) {
        if (!automato_garantir_afd(a1, erro, erro_len))
            return false;
        if (!automato_complemento(a1, &res, erro, erro_len)) {
            automaton_free(&res);
            return false;
        }
        automaton_move(a1, &res);
        return true;
    }

    set_error(erro, erro_len, "operação inválida");
    return false;
}

/* ------------------------------------------------------------------ */
/* teste de palavras                                                  */
/* ------------------------------------------------------------------ */

static void avaliar_palavra(const Automaton *a, const char *palavra,
                            bool com_linha, int linha) {
    char invalidos[256];
    char exibir[1024];
    if (*palavra)
        snprintf(exibir, sizeof(exibir), "%s", palavra);
    else
        snprintf(exibir, sizeof(exibir), "λ");

    if (!palavra_valida(a, palavra, invalidos, sizeof(invalidos))) {
        if (com_linha)
            printf("%d: '%s' -> ERRO: contém símbolos fora do alfabeto: %s\n",
                   linha, exibir, invalidos);
        else
            printf("%s -> ERRO: símbolos fora do alfabeto: %s\n", exibir, invalidos);
        return;
    }

    if (automato_aceita(a, palavra)) {
        if (com_linha)
            printf("%d: '%s' -> ACEITA\n", linha, exibir);
        else
            printf("%s -> ACEITA\n", exibir);
    } else {
        if (com_linha)
            printf("%d: '%s' -> REJEITA\n", linha, exibir);
        else
            printf("%s -> REJEITA\n", exibir);
    }
}

static void testar_palavra_cli(const Automaton *a) {
    char *linha;
    bool eof;

    printf("\nDigite palavras para testar. ENTER = palavra vazia; 'sair' encerra.\n");
    for (;;) {
        char invalidos[256];
        printf("Palavra: ");
        fflush(stdout);
        linha = read_line(stdin, &eof);
        if (!linha)
            break;
        trim_inplace(linha);
        if (eof && linha[0] == '\0') {
            free(linha);
            break;
        }
        if (equals_ci(linha, "sair")) {
            free(linha);
            break;
        }
        if (strcmp(linha, "λ") == 0 || strcmp(linha, "<vazio>") == 0)
            linha[0] = '\0';

        if (!palavra_valida(a, linha, invalidos, sizeof(invalidos))) {
            printf("Erro: A palavra contém símbolos fora do alfabeto: %s\n",
                   invalidos);
        } else if (automato_aceita(a, linha)) {
            printf("Resultado: ACEITA\n");
        } else {
            printf("Resultado: REJEITA\n");
        }
        free(linha);
    }
}

static void testar_palavras_arquivo(const Automaton *a, const char *caminho) {
    FILE *f = fopen(caminho, "rb");
    char *linha;
    bool eof;
    int numero = 0, testadas = 0;
    bool primeira = true;

    if (!f) {
        printf("Erro ao ler arquivo TXT: %s\n", caminho);
        return;
    }

    printf("\nTestando palavras do arquivo '%s':\n\n", caminho);

    while ((linha = read_line(f, &eof)) != NULL) {
        size_t n;
        numero++;
        if (primeira) {
            primeira = false;
            n = strlen(linha);
            if (n >= 3 && (unsigned char)linha[0] == 0xEF &&
                (unsigned char)linha[1] == 0xBB &&
                (unsigned char)linha[2] == 0xBF) {
                memmove(linha, linha + 3, n - 3 + 1);
            } else if (n >= 2 &&
                       (((unsigned char)linha[0] == 0xFF &&
                         (unsigned char)linha[1] == 0xFE) ||
                        ((unsigned char)linha[0] == 0xFE &&
                         (unsigned char)linha[1] == 0xFF))) {
                printf("Erro: o arquivo parece estar em UTF-16/UTF-32; salve-o em UTF-8.\n");
                free(linha);
                fclose(f);
                return;
            }
        }
        trim_inplace(linha);
        if (linha[0] == '\0') {
            free(linha);
            continue;
        }
        if (strcmp(linha, "λ") == 0 || strcmp(linha, "<vazio>") == 0)
            linha[0] = '\0';
        testadas++;
        avaliar_palavra(a, linha, true, numero);
        free(linha);
    }

    if (testadas == 0)
        printf("Nenhuma palavra não vazia foi encontrada no arquivo.\n");
    fclose(f);
}

static void testar_palavras_lista(const Automaton *a, const char *lista) {
    const char *p = lista;
    while (*p) {
        const char *q = strchr(p, ',');
        size_t n = q ? (size_t)(q - p) : strlen(p);
        char *token = xmalloc(n + 1);
        memcpy(token, p, n);
        token[n] = '\0';
        trim_inplace(token);
        if (token[0] != '\0') {
            if (strcmp(token, "λ") == 0 || strcmp(token, "<vazio>") == 0)
                token[0] = '\0';
            avaliar_palavra(a, token, false, 0);
        }
        free(token);
        if (!q)
            break;
        p = q + 1;
    }
}

static void testar_automato_menu(const Automaton *a) {
    char *modo;
    bool eof;
    printf("\nComo deseja testar palavras?\n");
    printf("1 - Digitar manualmente\n");
    printf("2 - Ler de arquivo TXT (use λ para a palavra vazia)\n");
    printf("Escolha o modo (1/2): ");
    fflush(stdout);
    modo = read_line(stdin, &eof);
    if (!modo)
        return;
    trim_inplace(modo);
    if (strcmp(modo, "2") == 0) {
        char *caminho;
        printf("Caminho do arquivo TXT: ");
        fflush(stdout);
        caminho = read_line(stdin, &eof);
        if (!caminho) {
            free(modo);
            return;
        }
        trim_inplace(caminho);
        if (caminho[0] == '\0') {
            printf("Caminho do arquivo TXT não informado.\n");
        } else {
            char *resolvido = resolver_caminho(caminho, "", "", g_argv0);
            testar_palavras_arquivo(a, resolvido);
            free(resolvido);
        }
        free(caminho);
    } else {
        testar_palavra_cli(a);
    }
    free(modo);
}

/* ------------------------------------------------------------------ */
/* carregar                                                           */
/* ------------------------------------------------------------------ */

static bool carregar_no_menu(Automaton *a1, Automaton *a2, bool *tem_a2) {
    char *caminho, *resolvido;
    bool eof;
    bool ok;
    Automaton t1, t2;
    bool t2tem;
    char erro[1024];

    printf("Nome do arquivo JSON [automato.json]: ");
    fflush(stdout);
    caminho = read_line(stdin, &eof);
    if (!caminho)
        return false;
    trim_inplace(caminho);
    resolvido = resolver_caminho(caminho, DEFAULT_JSON_PATH, "automatos", g_argv0);
    free(caminho);

    ok = carregar_arquivo_json(resolvido, &t1, &t2, &t2tem, erro, sizeof(erro));
    if (!ok) {
        printf("Erro ao carregar JSON: %s\n", erro);
        free(resolvido);
        return false;
    }

    automaton_move(a1, &t1);
    automaton_move(a2, &t2);
    *tem_a2 = t2tem;
    printf("Carregado: %zu estados, %zu símbolos\n",
           a1->states.count, a1->alphabet.count);
    if (t2tem)
        printf("automato2 carregado: %zu estados\n", a2->states.count);
    free(resolvido);
    return true;
}

/* ------------------------------------------------------------------ */
/* menu                                                               */
/* ------------------------------------------------------------------ */

static void guardar_originais(Automaton *orig1, Automaton *orig2,
                              bool *tem_originais,
                              const Automaton *a1, const Automaton *a2) {
    automaton_free(orig1);
    automaton_free(orig2);
    automaton_clone(a1, orig1);
    automaton_clone(a2, orig2);
    *tem_originais = true;
}

static void menu_principal(const char *entrada_inicial,
                           const char *palavras_iniciais) {
    Automaton a1, a2;
    Automaton orig1, orig2;
    bool tem_a2 = false, carregado = false, tem_originais = false;
    bool continuar = true;
    char *linha;
    bool eof;

    automaton_init(&a1);
    automaton_init(&a2);
    automaton_init(&orig1);
    automaton_init(&orig2);

    printf("\n=========================\n");
    printf(" Trabalho de LFA - Autômatos\n");
    printf("=========================\n");

    if (entrada_inicial && *entrada_inicial) {
        char *caminho = resolver_caminho(entrada_inicial, DEFAULT_JSON_PATH,
                                         "automatos", g_argv0);
        Automaton t1, t2;
        bool t2tem;
        char erro[1024];

        if (!carregar_arquivo_json(caminho, &t1, &t2, &t2tem,
                                   erro, sizeof(erro))) {
            printf("Erro ao carregar JSON: %s\n", erro);
            free(caminho);
            automaton_free(&a1);
            automaton_free(&a2);
            automaton_free(&orig1);
            automaton_free(&orig2);
            exit(1);
        }
        automaton_move(&a1, &t1);
        automaton_move(&a2, &t2);
        tem_a2 = t2tem;
        carregado = true;
        guardar_originais(&orig1, &orig2, &tem_originais, &a1, &a2);
        printf("Carregado: %zu estados, %zu símbolos\n",
               a1.states.count, a1.alphabet.count);
        if (tem_a2)
            printf("automato2 carregado: %zu estados\n", a2.states.count);
        free(caminho);

        if (palavras_iniciais && *palavras_iniciais) {
            char *arq = resolver_caminho(palavras_iniciais, "", "", g_argv0);
            testar_palavras_arquivo(&a1, arq);
            free(arq);
        }
    } else {
        printf("Carregue o autômato inicial.\n");
        carregado = carregar_no_menu(&a1, &a2, &tem_a2);
        if (carregado)
            guardar_originais(&orig1, &orig2, &tem_originais, &a1, &a2);
    }

    while (continuar) {
        printf("\n=========================\n");
        printf("          MENU           \n");
        printf("=========================\n");
        if (carregado) {
            printf("Atual: %zu estados, %zu símbolos, automato2: %s\n",
                   a1.states.count, a1.alphabet.count,
                   tem_a2 ? "sim" : "não");
        } else {
            printf("Nenhum autômato carregado.\n");
        }
        printf("\n");
        printf("0 - Sair\n");
        printf("1 - Converter multiestado inicial para AFN-lambda\n");
        printf("2 - Converter AFN-lambda para AFN\n");
        printf("3 - Converter AFN para AFD\n");
        printf("4 - Minimizar AFD\n");
        printf("5 - Testar palavra\n");
        printf("6 - União de dois AFDs\n");
        printf("7 - Interseção de dois AFDs\n");
        printf("8 - Diferença L1 - L2\n");
        printf("9 - Complemento de um AFD\n");
        printf("L - Ler/recarregar autômato do JSON\n");
        printf("V - Ver autômato atual\n");
        printf("S - Salvar autômato atual em JSON\n");
        printf("E - Exportar AF(s) em TXT\n");
        printf("\n");
        printf("Escolha uma opção: ");
        fflush(stdout);

        linha = read_line(stdin, &eof);
        if (!linha)
            break;
        trim_inplace(linha);
        upper_inplace(linha);

        if (strcmp(linha, "L") == 0) {
            if (carregar_no_menu(&a1, &a2, &tem_a2)) {
                carregado = true;
                guardar_originais(&orig1, &orig2, &tem_originais, &a1, &a2);
            }
            free(linha);
            continue;
        }
        if (strcmp(linha, "V") == 0) {
            if (!carregado)
                printf("Nenhum autômato carregado.\n");
            else {
                automaton_print(&a1, "Autômato atual (automato1)");
                if (tem_a2)
                    automaton_print(&a2, "Autômato atual (automato2)");
            }
            free(linha);
            continue;
        }
        if (strcmp(linha, "S") == 0) {
            if (!carregado)
                printf("Nenhum autômato carregado.\n");
            else
                salvar_resultado(&a1, "Autômato atual");
            free(linha);
            continue;
        }

        if (strcmp(linha, "E") == 0) {
            if (!carregado) {
                printf("Nenhum autômato carregado.\n");
            } else {
                char *caminho;
                bool e;
                int escolha_export = 1;

                if (tem_a2 && tem_originais) {
                    char *modo;
                    bool e2;
                    escolha_export = 2;
                    printf("Exportar:\n");
                    printf("1 - Somente o autômato atual (resultado)\n");
                    printf("2 - Originais + resultado (automato1 original + automato2 original + resultado atual) [2]\n");
                    printf("Escolha [2]: ");
                    fflush(stdout);
                    modo = read_line(stdin, &e2);
                    if (modo) {
                        trim_inplace(modo);
                        if (strcmp(modo, "1") == 0)
                            escolha_export = 1;
                        free(modo);
                    }
                }

                printf("Nome do arquivo de exportação [af_exportado.txt]: ");
                fflush(stdout);
                caminho = read_line(stdin, &e);
                if (caminho) {
                    trim_inplace(caminho);
                    if (caminho[0] == '\0') {
                        free(caminho);
                        caminho = xstrdup("af_exportado.txt");
                    }
                    if (escolha_export == 2)
                        exportar_originais_resultado(&orig1, &orig2, &a1, caminho);
                    else
                        exportar_afs(&a1, NULL, false, caminho);
                    free(caminho);
                }
            }
            free(linha);
            continue;
        }

        {
            char *fim = NULL;
            long op = strtol(linha, &fim, 10);
            bool numero = (fim && *fim == '\0' && fim != linha);
            free(linha);
            if (!numero) {
                printf("Opção inválida. Tente novamente.\n");
                continue;
            }
            if (op != 0 && op != 5 && !carregado) {
                printf("Carregue um autômato primeiro (opção L).\n");
                continue;
            }
            if (op == 0) {
                printf("Saindo...\n");
                continuar = false;
            } else if (op == 5) {
                if (!carregado) {
                    printf("Carregue um autômato primeiro (opção L).\n");
                } else if (tem_a2) {
                    char *escolha;
                    bool e2;
                    if (tem_originais)
                        printf("Testar em qual autômato?\n"
                               "1 - automato1 atual/resultado\n"
                               "2 - automato2 original\n"
                               "3 - automato1 original\n"
                               "Escolha [1]: ");
                    else
                        printf("Testar no automato 1 ou 2? [1]: ");
                    fflush(stdout);
                    escolha = read_line(stdin, &e2);
                    if (escolha) {
                        trim_inplace(escolha);
                        if (strcmp(escolha, "2") == 0)
                            testar_automato_menu(&a2);
                        else if (strcmp(escolha, "3") == 0 && tem_originais)
                            testar_automato_menu(&orig1);
                        else
                            testar_automato_menu(&a1);
                        free(escolha);
                    }
                } else {
                    testar_automato_menu(&a1);
                }
            } else if (op >= 1 && op <= 9 && op != 5) {
                char erro[1024];
                if (aplicar_operacao((int)op, &a1, &a2, tem_a2,
                                     erro, sizeof(erro)))
                    salvar_resultado(&a1, titulo_operacao((int)op));
                else if (erro[0])
                    printf("Erro: %s\n", erro);
            } else {
                printf("Opção inválida. Tente novamente.\n");
            }
        }
    }

    automaton_free(&a1);
    automaton_free(&a2);
    automaton_free(&orig1);
    automaton_free(&orig2);
}

static void mostrar_uso(void);

static bool executar_menu_cli(int argc, char **argv) {
    if (argc < 2 ||
        (strcmp(argv[1], "--menu") != 0 && strcmp(argv[1], "-m") != 0))
        return false;
    if (argc < 3) {
        mostrar_uso();
        exit(1);
    }
    menu_principal(argv[2], (argc >= 4) ? argv[3] : NULL);
    exit(0);
}

/* ------------------------------------------------------------------ */
/* CLI                                                                */
/* ------------------------------------------------------------------ */

static void mostrar_uso(void) {
    printf("uso:\n");
    printf("  automatos                       -> menu interativo\n");
    printf("  automatos <1..9> <entrada.json> [saida.json]\n");
    printf("  automatos 5 <entrada.json> \"<palavra1,palavra2,...>\" [1|2]\n");
    printf("  automatos 5 <entrada.json> @palavras.txt [1|2]\n");
    printf("  automatos 5 <entrada.json> palavras.txt [1|2]\n");
    printf("  automatos --menu <entrada.json> [palavras.txt]\n");
    printf("  automatos -c <entrada.json> \"<op1,op2,...>\" [saida.json]\n");
    printf("  automatos -e <entrada.json> [saida.txt]\n");
    printf("\n");
    printf("  operações: 1 multi->AFN-lambda, 2 AFN-lambda->AFN, 3 AFN->AFD,\n");
    printf("             4 minimizar, 5 testar palavras, 6 união, 7 interseção,\n");
    printf("             8 diferença, 9 complemento\n");
    printf("  no modo 5, use λ (ou <vazio>) para testar a palavra vazia.\n");
    printf("  no modo 5, use @arquivo.txt (ou um caminho de arquivo) para\n");
    printf("  ler uma palavra por linha.\n");
    printf("  no modo -c, as operações são aplicadas em sequência sobre o mesmo\n");
    printf("  autômato (1-4 e 6-9; a operação 5 não entra na cadeia).\n");
    printf("  no modo -e, exporta o(s) AF(s) atuais em TXT; se houver automato2,\n");
    printf("  grava as duas seções AUTOMATO 1/2, senão grava uma seção.\n");
    printf("  no menu E, com automato2, escolha somente o atual ou ambos.\n");
    printf("  no modo --menu, carrega o JSON, testa o TXT opcional e entra no menu;\n");
    printf("  use make run <entrada.json> [palavras.txt] para esse fluxo.\n");
}

static bool carregar_cli(const char *entrada, Automaton *a1, Automaton *a2,
                         bool *tem_a2) {
    char erro[1024];
    char *resolvido = resolver_caminho(entrada, DEFAULT_JSON_PATH,
                                       "automatos", g_argv0);
    bool ok = carregar_arquivo_json(resolvido, a1, a2, tem_a2,
                                    erro, sizeof(erro));
    if (!ok)
        printf("Erro ao carregar JSON: %s\n", erro);
    free(resolvido);
    return ok;
}

static bool executar_export(int argc, char **argv) {
    Automaton a1, a2;
    bool tem_a2;
    const char *saida;

    if (argc < 2 || strcmp(argv[1], "-e") != 0)
        return false;
    if (argc < 3) {
        mostrar_uso();
        exit(1);
    }

    saida = (argc >= 4) ? argv[3] : "af_exportado.txt";
    automaton_init(&a1);
    automaton_init(&a2);
    if (!carregar_cli(argv[2], &a1, &a2, &tem_a2)) {
        automaton_free(&a1);
        automaton_free(&a2);
        exit(1);
    }
    if (!exportar_afs(&a1, &a2, tem_a2, saida)) {
        automaton_free(&a1);
        automaton_free(&a2);
        exit(1);
    }
    automaton_free(&a1);
    automaton_free(&a2);
    exit(0);
}

static bool executar_cadeia(int argc, char **argv) {
    const char *entrada, *ops, *saida;
    Automaton a1, a2;
    bool tem_a2;
    const char *p;
    char erro[1024];

    if (argc < 2 || strcmp(argv[1], "-c") != 0)
        return false;

    if (argc < 4) {
        mostrar_uso();
        exit(1);
    }

    entrada = argv[2];
    ops = argv[3];
    saida = (argc >= 5) ? argv[4] : "";

    automaton_init(&a1);
    automaton_init(&a2);
    if (!carregar_cli(entrada, &a1, &a2, &tem_a2)) {
        automaton_free(&a1);
        automaton_free(&a2);
        exit(1);
    }

    p = ops;
    while (*p) {
        const char *q = strchr(p, ',');
        size_t n = q ? (size_t)(q - p) : strlen(p);
        char *tok = xmalloc(n + 1);
        char *fim = NULL;
        long op;
        memcpy(tok, p, n);
        tok[n] = '\0';
        trim_inplace(tok);
        if (tok[0] != '\0') {
            op = strtol(tok, &fim, 10);
            if (!fim || *fim != '\0' || op < 1 || op > 9 || op == 5) {
                printf("Operação inválida na cadeia: %s\n", tok);
                free(tok);
                automaton_free(&a1);
                automaton_free(&a2);
                exit(1);
            }
            printf("\n[%ld] %s\n", op, titulo_operacao((int)op));
            if (!aplicar_operacao((int)op, &a1, &a2, tem_a2,
                                  erro, sizeof(erro))) {
                if (erro[0])
                    printf("Erro: %s\n", erro);
                free(tok);
                automaton_free(&a1);
                automaton_free(&a2);
                exit(1);
            }
            printf("ok: %zu estados, %zu símbolos\n",
                   a1.states.count, a1.alphabet.count);
        }
        free(tok);
        if (!q)
            break;
        p = q + 1;
    }

    if (!salvar_cli(&a1, saida, "Resultado da cadeia")) {
        automaton_free(&a1);
        automaton_free(&a2);
        exit(1);
    }
    automaton_free(&a1);
    automaton_free(&a2);
    exit(0);
}

static bool executar_cli(int argc, char **argv) {
    long op;
    char *fim = NULL;
    Automaton a1, a2;
    bool tem_a2;
    char erro[1024];

    if (argc < 2)
        return false;

    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
        mostrar_uso();
        exit(0);
    }
    if (strcmp(argv[1], "-c") == 0)
        return false;

    if (argc < 3) {
        mostrar_uso();
        exit(1);
    }

    op = strtol(argv[1], &fim, 10);
    if (!fim || *fim != '\0' || op < 1 || op > 9)
        return false;

    automaton_init(&a1);
    automaton_init(&a2);

    if (!carregar_cli(argv[2], &a1, &a2, &tem_a2)) {
        automaton_free(&a1);
        automaton_free(&a2);
        exit(1);
    }

    if (op == 5) {
        const char *palavras;
        const char *escolha;
        const Automaton *escolhido;
        if (argc < 4) {
            printf("Erro: informe as palavras (use λ para a palavra vazia).\n");
            automaton_free(&a1);
            automaton_free(&a2);
            exit(1);
        }
        palavras = argv[3];
        escolha = (argc >= 5) ? argv[4] : "1";
        {
            char *e = trim_dup(escolha);
            bool do2 = strcmp(e, "2") == 0;
            free(e);
            if (do2 && !tem_a2) {
                printf("Erro: a operação exige o objeto \"automato2\" no arquivo JSON.\n");
                automaton_free(&a1);
                automaton_free(&a2);
                exit(1);
            }
            escolhido = do2 ? &a2 : &a1;
        }

        if ((palavras[0] == '@') || file_exists(palavras)) {
            char *arquivo;
            if (palavras[0] == '@')
                arquivo = resolver_caminho(palavras + 1, "", "", g_argv0);
            else
                arquivo = resolver_caminho(palavras, "", "", g_argv0);
            if (!file_exists(arquivo)) {
                printf("Erro: arquivo de palavras não encontrado: %s\n", arquivo);
                free(arquivo);
                automaton_free(&a1);
                automaton_free(&a2);
                exit(1);
            }
            testar_palavras_arquivo(escolhido, arquivo);
            free(arquivo);
        } else {
            testar_palavras_lista(escolhido, palavras);
        }

        automaton_free(&a1);
        automaton_free(&a2);
        exit(0);
    }

    if (!aplicar_operacao((int)op, &a1, &a2, tem_a2, erro, sizeof(erro))) {
        if (erro[0])
            printf("Erro: %s\n", erro);
        automaton_free(&a1);
        automaton_free(&a2);
        exit(1);
    }

    if (!salvar_cli(&a1, (argc >= 4) ? argv[3] : "",
                    titulo_operacao((int)op))) {
        automaton_free(&a1);
        automaton_free(&a2);
        exit(1);
    }

    automaton_free(&a1);
    automaton_free(&a2);
    exit(0);
}

int main(int argc, char **argv) {
    if (argc > 0 && argv[0])
        g_argv0 = argv[0];

    if (executar_menu_cli(argc, argv))
        return 0;
    if (executar_export(argc, argv))
        return 0;
    if (executar_cadeia(argc, argv))
        return 0;
    if (executar_cli(argc, argv))
        return 0;

    if (argc > 1) {
        mostrar_uso();
        return 1;
    }

    menu_principal(NULL, NULL);
    return 0;
}
