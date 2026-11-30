#!/usr/bin/env python3
"""Testes de ponta a ponta do trabalho de LFA (implementação C).

Cobre o parser (formato do SRS, aliases e lambda "λ") e as 9 operações.
Para cada operação de transformação, o autômato resultante é simulado e a
linguagem é comparada com a esperada para todas as palavras até um tamanho.
"""

import itertools
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

BASE = Path(__file__).resolve().parent
RAIZ = BASE.parent
BIN = Path(os.environ.get("AUTOMATOS_BIN", str(RAIZ / "src" / "automatos")))
CASOS = BASE / "casos_srs"

EPSILON = {"λ", "&", "ε", "epsilon", "eps", "lambda"}

falhas = []
total = 0


def check(nome, condicao, detalhe=""):
    global total
    total += 1
    if condicao:
        print(f"OK     {nome}")
    else:
        print(f"FALHOU {nome}" + (f": {detalhe}" if detalhe else ""))
        falhas.append(nome)


def rodar(*args):
    return subprocess.run(
        [str(BIN), *map(str, args)],
        capture_output=True,
        text=True,
        timeout=60,
    )


def normalizar_transicoes(transicoes):
    saida = []
    for t in transicoes:
        if len(t) != 3:
            raise ValueError(f"transição inválida: {t!r}")
        origem, destino, simbolo = t
        if simbolo in EPSILON:
            simbolo = "λ"
        saida.append((origem, destino, simbolo))
    return saida


def carregar_automato(caminho, chave="automato1"):
    data = json.loads(Path(caminho).read_text(encoding="utf-8"))
    if "automato1" in data or "automato2" in data:
        data = data[chave]
    iniciais = data.get("estados_iniciais", data.get("estadosI"))
    finais = data.get("estados_finais", data.get("estadosF"))
    return {
        "alfabeto": list(data["alfabeto"]),
        "estados": list(data["estados"]),
        "iniciais": list(iniciais),
        "finais": list(finais),
        "transicoes": normalizar_transicoes(data["transicoes"]),
    }


def carregar_saida(caminho):
    data = json.loads(Path(caminho).read_text(encoding="utf-8"))
    if "automato1" in data:
        data = data["automato1"]
    return {
        "alfabeto": list(data["alfabeto"]),
        "estados": list(data["estados"]),
        "iniciais": list(data["estados_iniciais"]),
        "finais": list(data["estados_finais"]),
        "transicoes": normalizar_transicoes(data["transicoes"]),
    }


def tabela(automato):
    trans = {}
    for origem, destino, simbolo in automato["transicoes"]:
        trans.setdefault((origem, simbolo), set()).add(destino)
    return trans


def fecho_lambda(estados, trans):
    fecho = set(estados)
    pilha = list(estados)
    while pilha:
        atual = pilha.pop()
        for destino in trans.get((atual, "λ"), set()):
            if destino not in fecho:
                fecho.add(destino)
                pilha.append(destino)
    return fecho


def aceita(automato, palavra):
    trans = tabela(automato)
    atuais = fecho_lambda(set(automato["iniciais"]), trans)
    for c in palavra:
        proximos = set()
        for estado in atuais:
            proximos |= trans.get((estado, c), set())
        atuais = fecho_lambda(proximos, trans)
        if not atuais:
            break
    return bool(atuais & set(automato["finais"]))


def palavras(alfabeto, limite):
    yield ""
    for n in range(1, limite + 1):
        for tupla in itertools.product(alfabeto, repeat=n):
            yield "".join(tupla)


def verificar_linguagem(nome, automato, esperado, alfabeto, limite=5):
    for palavra in palavras(alfabeto, limite):
        obtido = aceita(automato, palavra)
        alvo = esperado(palavra)
        if obtido != alvo:
            check(nome, False,
                  f"palavra {palavra!r} -> {obtido}, esperado {alvo}")
            return False
    check(nome, True)
    return True


def eh_deterministico(automato):
    trans = tabela(automato)
    if len(automato["iniciais"]) != 1:
        return False
    return all(len(destinos) == 1 for destinos in trans.values())


def eh_completo(automato):
    trans = tabela(automato)
    for estado in automato["estados"]:
        for simbolo in automato["alfabeto"]:
            if len(trans.get((estado, simbolo), set())) != 1:
                return False
    return True


def alcancaveis(automato):
    trans = tabela(automato)
    vistos = set(automato["iniciais"])
    pilha = list(vistos)
    while pilha:
        atual = pilha.pop()
        for (origem, _), destinos in trans.items():
            if origem != atual:
                continue
            for destino in destinos:
                if destino not in vistos:
                    vistos.add(destino)
                    pilha.append(destino)
    return vistos


def tem_simbolo_lambda(automato):
    return any(simbolo == "λ" for _, _, simbolo in automato["transicoes"])


def verificar_schema(nome, caminho):
    data = json.loads(Path(caminho).read_text(encoding="utf-8"))
    if "automato1" in data:
        data = data["automato1"]
    obrigatorios = ["alfabeto", "estados", "estados_finais",
                    "estados_iniciais", "transicoes"]
    ok = all(chave in data for chave in obrigatorios)
    if ok:
        ok = (isinstance(data["transicoes"], list)
              and all(isinstance(t, list) and len(t) == 3
                      and all(isinstance(x, str) for x in t)
                      for t in data["transicoes"]))
    check(f"schema JSON: {nome}", ok)


def testar_parser():
    a1 = carregar_automato(CASOS / "a1.json")
    check("parse: 3 estados, 2 símbolos, 1 inicial, 1 final",
          len(a1["estados"]) == 3 and len(a1["alfabeto"]) == 2
          and len(a1["iniciais"]) == 1 and len(a1["finais"]) == 1)
    check("parse: 5 triplas de transição", len(a1["transicoes"]) == 5,
          repr(a1["transicoes"]))
    check("parse: lambda 'λ' reconhecido",
          ("Q1", "Q2", "λ") in a1["transicoes"])

    binario = carregar_automato(CASOS / "a1_a2.json", "automato2")
    check("parse: automato2 carregado",
          binario["estados"] == ["B0", "B1"] and binario["finais"] == ["B1"])

    legado = carregar_automato(RAIZ / "automatos" / "automato_afne.json")
    check("parse: formato plano legado (estadosI/estadosF/ε)",
          legado["iniciais"] == ["Q0"] and len(legado["estados"]) == 4
          and any(s == "λ" for _, _, s in legado["transicoes"]))

    for arquivo, trechos in [
        ("bad_state.json", ["transicoes", "Q9"]),
        ("bad_symbol.json", ["transicoes", "não pertence ao alfabeto"]),
        ("no_a1.json", ["automato1"]),
    ]:
        r = rodar("2", CASOS / arquivo)
        saida_erro = r.stdout + r.stderr
        check(f"erro de parsing: {arquivo}",
              r.returncode != 0
              and all(t in saida_erro for t in trechos),
              saida_erro.strip())


def testar_operacao_1(tmp):
    saida = tmp / "op1.json"
    r = rodar("1", CASOS / "multi.json", saida)
    check("op1: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return
    a = carregar_saida(saida)
    check("op1: exatamente 1 estado inicial", len(a["iniciais"]) == 1)
    inicial = a["iniciais"][0]
    trans = tabela(a)
    check("op1: transições 'λ' para Q0 e Q1",
          trans.get((inicial, "λ"), set()) == {"Q0", "Q1"})
    verificar_linguagem("op1: linguagem preservada", a,
                        lambda w: len(w) > 0, ["a", "b"])


def testar_operacao_2(tmp):
    saida = tmp / "op2.json"
    r = rodar("2", CASOS / "a1.json", saida)
    check("op2: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return
    a = carregar_saida(saida)
    check("op2: nenhuma transição 'λ'", not tem_simbolo_lambda(a))
    check("op2: Q1 é final", "Q1" in a["finais"])
    check("op2: aceita a, ba e ab",
          aceita(a, "a") and aceita(a, "ba") and aceita(a, "ab"))
    verificar_linguagem("op2: linguagem preservada", a,
                        lambda w: w.endswith("a") or w.endswith("ab"),
                        ["a", "b"])


def testar_operacao_3(tmp):
    saida = tmp / "op3.json"
    r = rodar("3", CASOS / "afn.json", saida)
    check("op3: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return
    a = carregar_saida(saida)
    check("op3: resultado determinístico", eh_deterministico(a))
    check("op3: apenas estados alcançáveis",
          alcancaveis(a) == set(a["estados"]))
    verificar_linguagem("op3: linguagem preservada", a,
                        lambda w: w.endswith("ab"), ["a", "b"])


def testar_operacao_4(tmp):
    saida = tmp / "op4.json"
    r = rodar("4", CASOS / "min.json", saida)
    check("op4: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return
    a = carregar_saida(saida)
    check("op4: remove o estado inalcançável D", "D" not in a["estados"])
    check("op4: todos os estados são alcançáveis",
          alcancaveis(a) == set(a["estados"]))
    check("op4: 3 estados após minimizar", len(a["estados"]) == 3,
          str(a["estados"]))
    verificar_linguagem("op4: linguagem preservada", a,
                        lambda w: len(w) >= 2, ["0", "1"])

    # Caso com estados equivalentes e final inalcançável: a linguagem é vazia
    # e o AFD mínimo tem 1 estado não final.
    saida2 = tmp / "op4_equiv.json"
    r2 = rodar("4", CASOS / "min_equiv.json", saida2)
    check("op4 equivalentes: executa", r2.returncode == 0,
          r2.stdout + r2.stderr)
    if r2.returncode == 0:
        a2 = carregar_saida(saida2)
        check("op4 equivalentes: 1 estado", len(a2["estados"]) == 1,
              str(a2["estados"]))
        check("op4 equivalentes: sem finais", len(a2["finais"]) == 0)
        verificar_linguagem("op4 equivalentes: linguagem vazia", a2,
                            lambda w: False, ["0", "1"])


def testar_operacao_5():
    palavras_teste = ["λ", "a", "b", "ab", "ba", "bb", "aba",
                      "bab", "aa", "aab", "abab"]
    r = rodar("5", CASOS / "a1.json", ",".join(palavras_teste))
    check("op5: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return

    l1 = lambda w: w.endswith("a") or w.endswith("ab")
    obtidos = {}
    for linha in r.stdout.splitlines():
        if " -> " not in linha:
            continue
        palavra, resultado = linha.split(" -> ", 1)
        palavra = "" if palavra == "λ" else palavra
        obtidos[palavra] = resultado.strip()

    ok = True
    detalhe = ""
    for palavra in palavras_teste:
        w = "" if palavra == "λ" else palavra
        esperado = "ACEITA" if l1(w) else "REJEITA"
        if obtidos.get(w) != esperado:
            ok = False
            detalhe = f"{palavra}: {obtidos.get(w)} (esperado {esperado})"
            break
    check("op5: palavra vazia e demais palavras", ok, detalhe)

    r2 = rodar("5", CASOS / "a1_a2.json", "a,b,bb,ab", "1")
    r3 = rodar("5", CASOS / "a1_a2.json", "a,b,bb,ab", "2")
    def resultados(saida):
        d = {}
        for linha in saida.splitlines():
            if " -> " in linha:
                p, res = linha.split(" -> ", 1)
                d[p] = res.strip()
        return d
    d1 = resultados(r2.stdout)
    d2 = resultados(r3.stdout)
    check("op5: escolha do automato1/automato2",
          d1.get("a") == "ACEITA" and d1.get("b") == "REJEITA"
          and d2.get("a") == "REJEITA" and d2.get("b") == "ACEITA",
          f"a1={d1} a2={d2}")


def testar_binarias(tmp):
    l1 = lambda w: w.endswith("a") or w.endswith("ab")
    l2 = lambda w: w.endswith("b")

    casos = [
        ("6", "union", lambda w: l1(w) or l2(w)),
        ("7", "intersection", lambda w: l1(w) and l2(w)),
        ("8", "difference", lambda w: l1(w) and not l2(w)),
    ]

    for op, nome, esperado in casos:
        saida = tmp / f"op{op}.json"
        r = rodar(op, CASOS / "a1_a2.json", saida)
        check(f"op{op}: executa", r.returncode == 0, r.stdout + r.stderr)
        if r.returncode != 0:
            continue
        a = carregar_saida(saida)
        check(f"op{op}: AFD determinístico", eh_deterministico(a))
        check(f"op{op}: AFD completo", eh_completo(a))
        check(f"op{op}: apenas estados alcançáveis",
              alcancaveis(a) == set(a["estados"]))
        verificar_linguagem(f"op{op}: linguagem {nome}", a, esperado,
                            ["a", "b"])

    # autômato ausente
    r = rodar("6", CASOS / "a1.json")
    check("op6: erro cita 'automato2' quando ausente",
          r.returncode != 0 and "automato2" in (r.stdout + r.stderr),
          (r.stdout + r.stderr).strip())



def testar_alfabetos_diferentes(tmp):
    saida = tmp / "op6_alfa.json"
    r = rodar("6", CASOS / "alfabetos_diferentes.json", saida)
    check("op6 alfabetos diferentes: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode != 0:
        return

    a = carregar_saida(saida)
    check("op6 alfabetos diferentes: alfabeto união",
          a["alfabeto"] == ["a", "b", "c"], str(a["alfabeto"]))
    check("op6 alfabetos diferentes: AFD completo", eh_completo(a))

    def l1(w):
        return all(c in "ab" for c in w) and (
            w.endswith("a") or w.endswith("ab"))

    def l2(w):
        return all(c in "bc" for c in w) and w.endswith("b")

    verificar_linguagem("op6 alfabetos diferentes: união", a,
                        lambda w: l1(w) or l2(w), ["a", "b", "c"], limite=4)


def testar_complemento(tmp):
    saida = tmp / "op9.json"
    r = rodar("9", CASOS / "a1.json", saida)
    check("op9: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return
    a = carregar_saida(saida)
    check("op9: AFD completo", eh_completo(a))
    check("op9: apenas estados alcançáveis",
          alcancaveis(a) == set(a["estados"]))
    verificar_linguagem(
        "op9: complemento de L1", a,
        lambda w: not (w.endswith("a") or w.endswith("ab")),
        ["a", "b"])



def testar_virgula(tmp):
    print("\n== vírgula em símbolo/estado e palavras ==")
    entrada = CASOS / "simbolo_virgula.json"

    out = tmp / "virgula_min.json"
    r = rodar("4", entrada, out)
    check("vírgula op4: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode == 0:
        a = carregar_saida(out)
        check("vírgula: símbolo ',' no alfabeto",
              "," in a["alfabeto"], str(a["alfabeto"]))
        check("vírgula: transição com símbolo ','",
              any(s == "," for _, _, s in a["transicoes"]),
              str(a["transicoes"]))

        def esperado(w):
            return (len(w) > 0 and w[0] in ("a", ",")
                    and all(c == "b" for c in w[1:]))

        verificar_linguagem("vírgula: linguagem com ','", a, esperado,
                            ["a", ",", "b"], 4)

    # Palavras com vírgula: o CLI usa ',' como separador; @arquivo.txt lê
    # uma palavra por linha e não quebra a palavra da vírgula.
    palavras = tmp / "palavras_virgula.txt"
    palavras.write_text("a\n,\nab\n,b\nb\na,\n", encoding="utf-8")
    r = rodar("5", entrada, "@" + str(palavras))
    check("vírgula op5 @arquivo: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode == 0:
        obtidos = {}
        for linha in r.stdout.splitlines():
            if " -> " not in linha:
                continue
            esquerda, resultado = linha.split(" -> ", 1)
            if ": '" in esquerda and esquerda.rstrip().endswith("'"):
                palavra = esquerda.split(": '", 1)[1][:-1]
                obtidos[palavra] = resultado.strip()

        esperado_palavras = {
            "a": "ACEITA",
            ",": "ACEITA",
            "ab": "ACEITA",
            ",b": "ACEITA",
            "b": "REJEITA",
            "a,": "REJEITA",
        }
        check("vírgula op5: palavras com vírgula", obtidos == esperado_palavras,
              str(obtidos))

    # Estado com vírgula no nome: o parser e o JSON de saída precisam
    # preservar "q,0" como um único estado.
    out2 = tmp / "estado_virgula_afd.json"
    r = rodar("3", CASOS / "estado_virgula.json", out2)
    check("estado com vírgula op3: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode == 0:
        a2 = carregar_saida(out2)
        check("estado com vírgula: 'q,0' preservado",
              "q,0" in a2["estados"], str(a2["estados"]))
        check("estado com vírgula: transição de 'q,0'",
              any(o == "q,0" and s == "a" for o, d, s in a2["transicoes"]),
              str(a2["transicoes"]))


def testar_schema_saidas(tmp):
    for op, nome in [("2", "op2"), ("4", "op4"), ("6", "op6"),
                     ("9", "op9")]:
        caminho = tmp / f"{nome}.json"
        if not caminho.exists():
            if op in ("2", "4"):
                r = rodar(op, CASOS / "a1.json", caminho)
            else:
                r = rodar(op, CASOS / "a1_a2.json", caminho)
            if r.returncode != 0:
                check(f"schema JSON: {nome}", False, r.stdout + r.stderr)
                continue
        verificar_schema(nome, caminho)

    # op1 deve manter 'λ' no JSON de saída
    saida = tmp / "op1_schema.json"
    r = rodar("1", CASOS / "multi.json", saida)
    if r.returncode == 0:
        data = json.loads(saida.read_text(encoding="utf-8"))
        simbolos = [t[2] for t in data["transicoes"]]
        check("schema JSON: op1 contém 'λ'", "λ" in simbolos, str(simbolos))



def testar_cadeia(tmp):
    saida = tmp / "cadeia_234.json"
    r = rodar("-c", CASOS / "a1.json", "2,3,4", saida)
    check("cadeia 2,3,4: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return
    a = carregar_saida(saida)
    check("cadeia 2,3,4: sem lambda", not tem_simbolo_lambda(a))
    check("cadeia 2,3,4: 3 estados", len(a["estados"]) == 3,
          str(a["estados"]))
    verificar_linguagem("cadeia 2,3,4: linguagem preservada", a,
                        lambda w: w.endswith("a") or w.endswith("ab"),
                        ["a", "b"])


def testar_cadeia_binaria(tmp):
    saida = tmp / "cadeia_236.json"
    r = rodar("-c", CASOS / "a1_a2.json", "2,3,6", saida)
    check("cadeia 2,3,6: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return
    a = carregar_saida(saida)
    check("cadeia 2,3,6: AFD completo", eh_completo(a))
    l1 = lambda w: w.endswith("a") or w.endswith("ab")
    l2 = lambda w: w.endswith("b")
    verificar_linguagem("cadeia 2,3,6: união", a,
                        lambda w: l1(w) or l2(w), ["a", "b"])


def testar_cadeia_erro():
    r = rodar("-c", CASOS / "a1.json", "2,6")
    check("cadeia 2,6: erro cita automato2",
          r.returncode != 0 and "automato2" in (r.stdout + r.stderr),
          (r.stdout + r.stderr).strip())


def testar_menu_sequencial(tmp):
    entrada = str(CASOS / "a1.json")
    roteiro = f"{entrada}\n2\n3\n4\n0\n"
    r = subprocess.run(
        [str(BIN)], cwd=tmp, input=roteiro,
        capture_output=True, text=True, timeout=60,
    )
    saida = r.stdout + r.stderr
    check("menu: lê o JSON uma única vez",
          r.returncode == 0 and r.stdout.count("Nome do arquivo JSON") == 1,
          saida[-500:])
    check("menu: converte em sequência sem recarregar",
          all(t in r.stdout for t in [
              "AFN resultante (sem lambda)",
              "AFD resultante",
              "AFD minimizado",
          ]),
          saida[-500:])



def testar_entradas_usuario(tmp):
    print("\n== entradas do usuário ==")

    # --- arquivo com automato1 + automato2 (AFDs parciais e disjuntos) ---
    entrada = CASOS / "usuario_binario.json"
    a1 = carregar_automato(entrada, "automato1")
    a2 = carregar_automato(entrada, "automato2")

    casos = [
        ("6", "união", lambda w: aceita(a1, w) or aceita(a2, w)),
        ("7", "interseção", lambda w: aceita(a1, w) and aceita(a2, w)),
        ("8", "diferença", lambda w: aceita(a1, w) and not aceita(a2, w)),
    ]
    for op, nome, esperado in casos:
        saida = tmp / f"usuario_op{op}.json"
        r = rodar(op, entrada, saida)
        check(f"usuário binário op{op}: executa", r.returncode == 0,
              r.stdout + r.stderr)
        if r.returncode != 0:
            continue
        a = carregar_saida(saida)
        check(f"usuário binário op{op}: determinístico", eh_deterministico(a))
        check(f"usuário binário op{op}: completo", eh_completo(a))
        verificar_linguagem(f"usuário binário op{op}: {nome}", a, esperado,
                            ["a", "b"], 6)

    saida = tmp / "usuario_op9.json"
    r = rodar("9", entrada, saida)
    check("usuário binário op9: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode == 0:
        a = carregar_saida(saida)
        check("usuário binário op9: determinístico", eh_deterministico(a))
        check("usuário binário op9: completo", eh_completo(a))
        verificar_linguagem("usuário binário op9: complemento de a1", a,
                            lambda w: not aceita(a1, w), ["a", "b"], 6)

    # --- arquivo com automato2: {} e palavras_teste ---
    entrada2 = CASOS / "usuario_palavras.json"
    r = rodar("5", entrada2, "abab,ab,abb,bbb")
    check("usuário palavras op5: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode == 0:
        obtidos = {}
        for linha in r.stdout.splitlines():
            if " -> " in linha:
                p, res = linha.split(" -> ", 1)
                obtidos[p] = res.strip()
        esperado = {"abab": "ACEITA", "ab": "ACEITA",
                    "abb": "REJEITA", "bbb": "REJEITA"}
        check("usuário palavras op5: palavras_teste", obtidos == esperado,
              str(obtidos))

    out2 = tmp / "usuario_p2.json"
    r = rodar("2", entrada2, out2)
    check("usuário palavras op2: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode == 0:
        a = carregar_saida(out2)
        check("usuário palavras op2: sem lambda",
              not any(s == "λ" for _, _, s in a["transicoes"]))
        verificar_linguagem("usuário palavras op2: linguagem de A1", a,
                            lambda w: w.endswith("a") or w.endswith("ab"),
                            ["a", "b"], 5)

        out3 = tmp / "usuario_p3.json"
        r = rodar("3", out2, out3)
        check("usuário palavras op3: executa", r.returncode == 0,
              r.stdout + r.stderr)
        if r.returncode == 0:
            a3 = carregar_saida(out3)
            check("usuário palavras op3: determinístico",
                  eh_deterministico(a3))
            verificar_linguagem("usuário palavras op3: linguagem preservada",
                                a3,
                                lambda w: w.endswith("a") or w.endswith("ab"),
                                ["a", "b"], 5)

    # o fixture histórico `empty_a2.json` também tem automato2: {}
    r = rodar("4", CASOS / "empty_a2.json", tmp / "empty_a2_min.json")
    check("parse: automato2 vazio é tratado como ausente",
          r.returncode == 0, r.stdout + r.stderr)

    # automato2 vazio = ausente: operação binária deve citar automato2
    r = rodar("6", entrada2)
    check("usuário palavras op6: erro cita automato2",
          r.returncode != 0 and "automato2" in (r.stdout + r.stderr),
          (r.stdout + r.stderr).strip())


def main():
    if not BIN.exists():
        print(f"Binário não encontrado: {BIN}. Rode 'make' antes.")
        return 2

    testar_parser()

    with tempfile.TemporaryDirectory(prefix="lfa_testes_") as td:
        tmp = Path(td)
        testar_operacao_1(tmp)
        testar_operacao_2(tmp)
        testar_operacao_3(tmp)
        testar_operacao_4(tmp)
        testar_operacao_5()
        testar_binarias(tmp)
        testar_alfabetos_diferentes(tmp)
        testar_cadeia(tmp)
        testar_cadeia_binaria(tmp)
        testar_cadeia_erro()
        testar_virgula(tmp)
        testar_entradas_usuario(tmp)
        testar_menu_sequencial(tmp)
        testar_complemento(tmp)
        testar_schema_saidas(tmp)

    print()
    if falhas:
        print(f"{len(falhas)} de {total} testes falharam.")
        return 1
    print(f"Todos os {total} testes passaram.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
