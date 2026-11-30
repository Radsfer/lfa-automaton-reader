#!/usr/bin/env python3
"""Testa os autômatos da pasta local `ano_passado/` no modelo do SRS.

O programa C aceita apenas o formato do SRS (e o formato plano/legado). Este script NÃO adiciona suporte a formato antigo no produto:
ele lê os arquivos antigos, converte os autômatos para o modelo do SRS em um
diretório temporário e roda as operações do programa.

Os arquivos antigos usam:
  - estadoInicial / estado_inicial
  - estadosFinais / estados_finais
  - transicoes como mapa {origem: {simbolo: destino ou [destinos]}}
  - lambda como "" (string vazia)
  - alguns arquivos têm dois objetos JSON em sequência
"""

import json
import subprocess
import sys
import tempfile
from pathlib import Path
import os

BASE = Path(__file__).resolve().parent
RAIZ = BASE.parent
PROJETO = RAIZ.parent
BIN = Path(os.environ.get("AUTOMATOS_BIN", str(RAIZ / "src" / "automatos")))
PASTA = BASE / "ano_passado"

sys.path.insert(0, str(BASE))
from test_srs import (  # noqa: E402
    aceita,
    palavras,
    tabela,
    eh_deterministico,
    eh_completo,
    alcancaveis,
    carregar_saida,
)

total = 0
falhas = []


def check(nome, condicao, detalhe=""):
    global total
    total += 1
    if condicao:
        print(f"OK     {nome}")
    else:
        print(f"FALHOU {nome}" + (f": {detalhe}" if detalhe else ""))
        falhas.append(nome)


def _objetos(texto):
    dec = json.JSONDecoder()
    i = 0
    n = len(texto)
    objs = []
    while True:
        while i < n and texto[i] in " \t\r\n,":
            i += 1
        if i >= n:
            break
        obj, i = dec.raw_decode(texto, i)
        objs.append(obj)
    return objs


def _fragmentos(texto):
    """Lê uma sequência de 'chave': valor sem as chaves externas {}."""
    dec = json.JSONDecoder()
    i = 0
    n = len(texto)
    out = {}
    while True:
        while i < n and texto[i] in " \t\r\n,":
            i += 1
        if i >= n:
            break
        chave, i = dec.raw_decode(texto, i)
        while i < n and texto[i] in " \t\r\n":
            i += 1
        if i >= n or texto[i] != ":":
            raise ValueError(f"esperava ':' depois de {chave!r}")
        i += 1
        while i < n and texto[i] in " \t\r\n":
            i += 1
        valor, i = dec.raw_decode(texto, i)
        out[chave] = valor
    return out


def ler_antigo(caminho):
    texto = Path(caminho).read_text(encoding="utf-8")
    if texto.lstrip().startswith("{"):
        return _objetos(texto)
    return [_fragmentos(texto)]


def normalizar(a):
    if "payload" in a:
        a = a["payload"]

    inits = a.get(
        "estadoInicial",
        a.get("estado_inicial", a.get("estados_iniciais", a.get("estadosI", []))),
    )
    if isinstance(inits, str):
        inits = [inits]

    finals = a.get("estadosFinais", a.get("estados_finais", a.get("estadosF", [])))
    if isinstance(finals, str):
        finals = [finals]

    trans = []
    t = a["transicoes"]
    if isinstance(t, list):
        for item in t:
            if isinstance(item, dict):
                trans.append((item["origem"], item["destino"],
                              item.get("simbolo", "")))
            else:
                trans.append(tuple(item))
    elif isinstance(t, dict):
        for origem, mapa in t.items():
            if not isinstance(mapa, dict):
                continue
            for simbolo, destinos in mapa.items():
                if not destinos:
                    continue
                if isinstance(destinos, str):
                    destinos = [destinos]
                for destino in destinos:
                    trans.append((origem, destino, "λ" if simbolo == "" else simbolo))

    trans = [
        (o, d, "λ" if s in ("", "&", "λ", "ε", "epsilon", "eps", "lambda") else s)
        for o, d, s in trans
    ]

    return {
        "alfabeto": list(a["alfabeto"]),
        "estados": list(a["estados"]),
        "iniciais": list(inits),
        "finais": list(finals),
        "transicoes": trans,
    }


def salvar_srs(caminho, a):
    dados = {
        "alfabeto": a["alfabeto"],
        "estados": a["estados"],
        "estados_iniciais": a["iniciais"],
        "estados_finais": a["finais"],
        "transicoes": [list(t) for t in a["transicoes"]],
    }
    Path(caminho).write_text(
        json.dumps({"automato1": dados}, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )


def rodar(op, entrada, saida=None):
    args = [str(BIN), str(op), str(entrada)]
    if saida is not None:
        args.append(str(saida))
    return subprocess.run(args, capture_output=True, text=True, timeout=60)


def comparar(nome, a, b, alfabeto, limite):
    for w in palavras(alfabeto, limite):
        x = aceita(a, w)
        y = aceita(b, w)
        if x != y:
            check(nome, False, f"palavra {w!r}: {x} != {y}")
            return
    check(nome, True)



def destino(a, estado, simbolo):
    ds = tabela(a).get((estado, simbolo), set())
    if len(ds) != 1:
        return None
    return next(iter(ds))


def isomorfos(a, b):
    """Mesma estrutura a menos de renomeação de estados (AFDs)."""
    if len(a["estados"]) != len(b["estados"]):
        return False, f"nº de estados {len(a['estados'])} x {len(b['estados'])}"
    if len(a["iniciais"]) != 1 or len(b["iniciais"]) != 1:
        return False, "mais de um estado inicial"
    if not eh_deterministico(a) or not eh_deterministico(b):
        return False, "autômato não determinístico"
    if set(a["alfabeto"]) != set(b["alfabeto"]):
        return False, "alfabetos diferentes"

    ma, mb = {}, {}
    ia, ib = a["iniciais"][0], b["iniciais"][0]
    ma[ia] = ib
    mb[ib] = ia
    fila = [(ia, ib)]
    while fila:
        x, y = fila.pop()
        if (x in a["finais"]) != (y in b["finais"]):
            return False, f"final {x}/{y}"
        for c in a["alfabeto"]:
            dx = destino(a, x, c)
            dy = destino(b, y, c)
            if (dx is None) != (dy is None):
                return False, f"transição {x} --{c}--> {dx} x {y} --{c}--> {dy}"
            if dx is None:
                continue
            if dx in ma:
                if ma[dx] != dy:
                    return False, f"mapeamento inconsistente para {dx}"
            else:
                if dy in mb:
                    return False, f"colisão em {dy}"
                ma[dx] = dy
                mb[dy] = dx
                fila.append((dx, dy))
    if len(ma) != len(a["estados"]) or len(mb) != len(b["estados"]):
        return False, "nem todos os estados foram cobertos"
    return True, ma


def testar_multi(tmp):
    print("\n== multi.json (multiestado inicial) ==")
    objs = ler_antigo(PASTA / "multi.json")
    a = normalizar(objs[0])
    print(f"  convertido: {len(a['estados'])} estados, "
          f"{len(a['iniciais'])} inicial(is), "
          f"{len(a['transicoes'])} triplas")

    entrada = tmp / "multi_srs.json"
    salvar_srs(entrada, a)

    out1 = tmp / "multi_op1.json"
    r = rodar(1, entrada, out1)
    check("multi op1: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return

    a1 = carregar_saida(out1)
    check("multi op1: exatamente 1 inicial", len(a1["iniciais"]) == 1)
    inicial = a1["iniciais"][0]
    trans = tabela(a1)
    check("multi op1: 'λ' para q0 e q1",
          trans.get((inicial, "λ"), set()) == {"q0", "q1"})
    comparar("multi op1: linguagem preservada", a1, a, ["a", "b"], 5)

    out2 = tmp / "multi_op2.json"
    r = rodar(2, out1, out2)
    check("multi op2: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode == 0:
        a2 = carregar_saida(out2)
        check("multi op2: sem 'λ'",
              not any(s == "λ" for _, _, s in a2["transicoes"]))
        comparar("multi op2: linguagem preservada", a2, a, ["a", "b"], 5)

        out3 = tmp / "multi_op3.json"
        r = rodar(3, out2, out3)
        check("multi op3: executa", r.returncode == 0, r.stdout + r.stderr)
        if r.returncode == 0:
            a3 = carregar_saida(out3)
            check("multi op3: determinístico", eh_deterministico(a3))
            check("multi op3: completo", eh_completo(a3))
            comparar("multi op3: linguagem preservada", a3, a, ["a", "b"], 5)

            out4 = tmp / "multi_op4.json"
            r = rodar(4, out3, out4)
            check("multi op4: executa", r.returncode == 0, r.stdout + r.stderr)
            if r.returncode == 0:
                a4 = carregar_saida(out4)
                comparar("multi op4: linguagem preservada", a4, a, ["a", "b"], 5)
                print(f"  minimizado: {len(a4['estados'])} estados")

    r = rodar(5, entrada, "b,ab,a,ba,bb")
    check("multi op5: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode == 0:
        obtidos = {}
        for linha in r.stdout.splitlines():
            if " -> " in linha:
                p, res = linha.split(" -> ", 1)
                obtidos[p] = res.strip()
        esperado = {"b": "ACEITA", "ab": "ACEITA",
                    "a": "REJEITA", "ba": "REJEITA", "bb": "REJEITA"}
        check("multi op5: b/ab aceitas e a/ba/bb rejeitadas",
              obtidos == esperado, str(obtidos))


def testar_afn_toafd(tmp):
    print("\n== afn-toafd.json (AFN -> AFD) ==")
    objs = ler_antigo(PASTA / "afn-toafd.json")
    entrada = normalizar(objs[0])
    esperado = normalizar(objs[1])
    print(f"  entrada: {len(entrada['estados'])} estados, "
          f"{len(entrada['transicoes'])} triplas")
    print(f"  esperado: {len(esperado['estados'])} estados")

    inp = tmp / "afn_toafd_in.json"
    salvar_srs(inp, entrada)
    out = tmp / "afn_toafd_out.json"
    r = rodar(3, inp, out)
    check("afn-toafd op3: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return

    a = carregar_saida(out)
    check("afn-toafd: resultado determinístico", eh_deterministico(a))
    check("afn-toafd: resultado completo", eh_completo(a))
    check("afn-toafd: 3 estados", len(a["estados"]) == 3, str(a["estados"]))
    comparar("afn-toafd: linguagem = AFN de entrada", a, entrada, ["0", "1"], 6)
    comparar("afn-toafd: linguagem = AFD esperado", a, esperado, ["0", "1"], 6)
    ok, mapa = isomorfos(a, esperado)
    check("afn-toafd: isomorfo ao AFD esperado", ok, str(mapa))
    if ok:
        print(f"  mapeamento de estados: {mapa}")


def testar_lambda(tmp):
    print("\n== lambda-toafn.json (AFN-lambda -> AFN) ==")
    objs = ler_antigo(PASTA / "lambda-toafn.json")
    entrada = normalizar(objs[0])
    esperado = normalizar(objs[1])
    print(f"  entrada: {len(entrada['estados'])} estados, "
          f"{len(entrada['transicoes'])} triplas")
    print(f"  esperado: finais={esperado['finais']}")

    inp = tmp / "lambda_in.json"
    salvar_srs(inp, entrada)
    out = tmp / "lambda_out.json"
    r = rodar(2, inp, out)
    check("lambda op2: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode != 0:
        return

    a = carregar_saida(out)
    check("lambda op2: sem 'λ'",
          not any(s == "λ" for _, _, s in a["transicoes"]))
    print(f"  resultado: finais={a['finais']}")
    comparar("lambda op2: linguagem = AFN-lambda de entrada",
             a, entrada, ["0", "1", "2"], 4)
    comparar("lambda op2: linguagem = AFN esperado",
             a, esperado, ["0", "1", "2"], 4)
    check("lambda op2: transições iguais ao AFN esperado",
          sorted(a["transicoes"]) == sorted(esperado["transicoes"]))
    check("lambda op2: finais do esperado contidos nos nossos",
          set(esperado["finais"]) <= set(a["finais"]))
    print(f"  finais: nosso={sorted(a['finais'])} "
          f"esperado={sorted(esperado['finais'])}")

    out2 = tmp / "lambda_op3.json"
    r = rodar(3, out, out2)
    check("lambda op3: executa", r.returncode == 0, r.stdout + r.stderr)
    if r.returncode == 0:
        a2 = carregar_saida(out2)
        check("lambda op3: determinístico", eh_deterministico(a2))
        check("lambda op3: completo", eh_completo(a2))
        comparar("lambda op3: linguagem preservada", a2, entrada,
                 ["0", "1", "2"], 4)


def testar_minimizado(tmp):
    print("\n== afn-minimizado.json (aluno x professor) ==")
    objs = ler_antigo(PASTA / "afn-minimizado.json")
    dados = objs[0]
    aluno = normalizar(dados["automato"])
    professor = normalizar(dados["automatoProfessor"])
    print(f"  aluno: {len(aluno['estados'])} estados; "
          f"professor: {len(professor['estados'])} estados")

    comparar("minimizado: linguagem aluno x professor",
             aluno, professor, ["0", "1"], 6)

    inp = tmp / "min_aluno.json"
    salvar_srs(inp, aluno)
    out = tmp / "min_aluno_min.json"
    r = rodar(4, inp, out)
    check("minimizado aluno op4: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode != 0:
        return

    a = carregar_saida(out)
    check("minimizado aluno: 4 estados", len(a["estados"]) == 4,
          str(a["estados"]))
    check("minimizado aluno: todos alcançáveis",
          alcancaveis(a) == set(a["estados"]))
    comparar("minimizado aluno: linguagem preservada", a, aluno, ["0", "1"], 6)
    comparar("minimizado aluno: linguagem = professor", a, professor,
             ["0", "1"], 6)
    ok, mapa = isomorfos(a, professor)
    check("minimizado aluno: isomorfo ao automatoProfessor", ok, str(mapa))
    if ok:
        print(f"  mapeamento de estados: {mapa}")
    print(f"  aluno minimizado por nós: {len(a['estados'])} estados")

    inp2 = tmp / "min_prof.json"
    salvar_srs(inp2, professor)
    out2 = tmp / "min_prof_min.json"
    r = rodar(4, inp2, out2)
    check("minimizado professor op4: executa", r.returncode == 0,
          r.stdout + r.stderr)
    if r.returncode == 0:
        b = carregar_saida(out2)
        check("minimizado professor: 4 estados", len(b["estados"]) == 4,
              str(b["estados"]))
        comparar("minimizado professor: linguagem preservada",
                 b, professor, ["0", "1"], 6)


def main():
    if not BIN.exists():
        print(f"Binário não encontrado: {BIN}. Rode 'make' antes.")
        return 2

    if not PASTA.is_dir():
        print(f"Pasta não encontrada: {PASTA}; nada a testar.")
        return 0

    print("Convertendo e testando os autômatos de tests/ano_passado")
    with tempfile.TemporaryDirectory(prefix="lfa_ano_passado_") as td:
        tmp = Path(td)
        testar_multi(tmp)
        testar_afn_toafd(tmp)
        testar_lambda(tmp)
        testar_minimizado(tmp)

    print()
    if falhas:
        print(f"{len(falhas)} de {total} verificações falharam.")
        return 1
    print(f"Todos os {total} testes passaram.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
