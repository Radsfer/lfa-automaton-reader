#!/usr/bin/env python3
"""Testes específicos do porte C: opção 5 com terminal e arquivo TXT."""
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

AQUI = Path(__file__).resolve().parent
RAIZ = AQUI.parent
BIN = Path(os.environ.get("AUTOMATOS_BIN", str(RAIZ / "src" / "automatos")))
ENTRADA = AQUI / "casos_srs" / "usuario_palavras.json"
ENTRADA_BIN = AQUI / "casos_srs" / "usuario_binario.json"
ENTRADA_DESC = AQUI / "casos_srs" / "descricao.json"
ENTRADA_A1 = AQUI / "casos_srs" / "a1.json"
ENTRADA_AFN = AQUI / "casos_srs" / "afn.json"
ENTRADA_SEM_FINAIS = AQUI / "casos_srs" / "sem_finais.json"
ENTRADA_SEM_TRANSICOES = AQUI / "casos_srs" / "sem_transicoes.json"
ENTRADA_UMA_LINHA = AQUI / "casos_srs" / "uma_linha.json"
ENTRADA_LINHAS = AQUI / "casos_srs" / "linhas_quebradas.json"

total = 0
falhas = 0


def check(nome, cond, extra=""):
    global total, falhas
    total += 1
    if cond:
        print(f"OK     {nome}")
    else:
        falhas += 1
        print(f"FALHOU {nome}" + (f": {extra}" if extra else ""))


def rodar(args, entrada=None):
    return subprocess.run([str(BIN)] + args, input=entrada,
                          text=True, capture_output=True)


def testar_cli_arquivo(tmp):
    palavras = tmp / "palavras.txt"
    palavras.write_text("abab\nab\nabb\nbbb\n", encoding="utf-8")

    r = rodar(["5", str(ENTRADA), str(palavras)])
    check("op5 CLI: caminho TXT executa", r.returncode == 0,
          r.stdout + r.stderr)
    for linha in ["1: 'abab' -> ACEITA", "2: 'ab' -> ACEITA",
                  "3: 'abb' -> REJEITA", "4: 'bbb' -> REJEITA"]:
        check(f"op5 CLI: {linha}", linha in r.stdout, r.stdout)

    r = rodar(["5", str(ENTRADA), "@" + str(palavras)])
    check("op5 CLI: @arquivo.txt executa", r.returncode == 0,
          r.stdout + r.stderr)
    check("op5 CLI: @arquivo.txt lê as 4 palavras",
          "1: 'abab' -> ACEITA" in r.stdout and
          "4: 'bbb' -> REJEITA" in r.stdout, r.stdout)


def testar_menu_terminal():
    entrada = (f"{ENTRADA}\n5\n1\nabab\nabb\nsair\n0\n")
    r = rodar([], entrada)
    check("op5 menu: modo terminal executa", r.returncode == 0,
          r.stdout + r.stderr)
    check("op5 menu: terminal aceita abab",
          "Resultado: ACEITA" in r.stdout, r.stdout)
    check("op5 menu: terminal rejeita abb",
          "Resultado: REJEITA" in r.stdout, r.stdout)


def testar_menu_txt(tmp):
    palavras = tmp / "palavras_menu.txt"
    palavras.write_text("abab\nab\nabb\nbbb\n", encoding="utf-8")
    entrada = (f"{ENTRADA}\n5\n2\n{palavras}\n0\n")
    r = rodar([], entrada)
    check("op5 menu: modo TXT executa", r.returncode == 0,
          r.stdout + r.stderr)
    check("op5 menu: TXT linha 1 ACEITA",
          "1: 'abab' -> ACEITA" in r.stdout, r.stdout)
    check("op5 menu: TXT linha 3 REJEITA",
          "3: 'abb' -> REJEITA" in r.stdout, r.stdout)


def testar_exportacao(tmp):
    ambos = tmp / "export_both.txt"
    r = rodar(["-e", str(ENTRADA_BIN), str(ambos)])
    check("exportar -e com 2 AFs executa", r.returncode == 0,
          r.stdout + r.stderr)
    if ambos.exists():
        txt = ambos.read_text(encoding="utf-8")
        check("exportar -e com 2 AFs gera TXT com AUTOMATO 1",
              "AUTOMATO 1" in txt and "AUTOMATO 2" in txt, txt[:200])

    um = tmp / "export_one.txt"
    r = rodar(["-e", str(ENTRADA), str(um)])
    check("exportar -e com 1 AF executa", r.returncode == 0,
          r.stdout + r.stderr)
    if um.exists():
        txt = um.read_text(encoding="utf-8")
        check("exportar -e com 1 AF gera uma seção",
              "AF(s) exportado(s)" in txt and "AUTOMATO 2" not in txt,
              txt[:200])

    menu_saida = tmp / "export_menu.txt"
    entrada_menu = (f"{ENTRADA_BIN}\nE\n1\n{menu_saida}\n0\n")
    r = rodar([], entrada_menu)
    check("exportar menu E executa", r.returncode == 0,
          r.stdout + r.stderr)
    if menu_saida.exists():
        txt = menu_saida.read_text(encoding="utf-8")
        check("exportar menu E grava somente o resultante",
              "AF(s) exportado(s)" in txt and "AUTOMATO 2" not in txt,
              txt[:300])

    originais = tmp / "export_originais_resultado.txt"
    entrada_originais = (f"{ENTRADA_BIN}\nE\n3\n{originais}\n0\n")
    r = rodar([], entrada_originais)
    ok3 = r.returncode == 0 and originais.exists()
    if ok3:
        txt = originais.read_text(encoding="utf-8")
        ok3 = ("AUTOMATO 1 — original" in txt and
               "AUTOMATO 2 — original" in txt and
               "RESULTADO — automato1 atual" in txt)
    check("exportar menu E grava originais + resultado", ok3,
          r.stdout + r.stderr)


def testar_descricao(tmp):
    saida = tmp / "descricao_export.txt"
    r = rodar(["-e", str(ENTRADA_DESC), str(saida)])
    check("descricao: -e executa", r.returncode == 0, r.stdout + r.stderr)
    if saida.exists():
        txt = saida.read_text(encoding="utf-8")
        check("descricao: exportação TXT preserva as duas mensagens",
              "Descrição: AFN-lambda do exemplo A1" in txt and
              "Descrição: AFD do exemplo A2" in txt, txt[:300])

    resultado = tmp / "descricao_resultado.txt"
    r = rodar(["4", str(ENTRADA_DESC), str(resultado)])
    check("descricao: operação 4 com saída TXT executa", r.returncode == 0,
          r.stdout + r.stderr)
    if resultado.exists():
        txt = resultado.read_text(encoding="utf-8")
        check("descricao: resultado TXT imprime a descrição",
              "Descrição: AFN-lambda do exemplo A1" in txt, txt[:300])
    check("descricao: resultado também imprime no console",
          "Descrição: AFN-lambda do exemplo A1" in r.stdout, r.stdout)


def testar_casos_limite(tmp):
    # AFD sem finais: linguagem vazia, mas válido.
    resultado = tmp / "sem_finais_min.json"
    r = rodar(["4", str(ENTRADA_SEM_FINAIS), str(resultado)])
    check("caso limite: AFD sem finais minimiza", r.returncode == 0,
          r.stdout + r.stderr)

    r = rodar(["5", str(ENTRADA_SEM_FINAIS), "λ,a,b,ab"])
    check("caso limite: AFD sem finais rejeita tudo",
          r.returncode == 0 and "ACEITA" not in r.stdout and
          r.stdout.count("REJEITA") == 4, r.stdout + r.stderr)

    comp = tmp / "sem_finais_comp.json"
    r = rodar(["9", str(ENTRADA_SEM_FINAIS), str(comp)])
    check("caso limite: complemento de linguagem vazia executa",
          r.returncode == 0, r.stdout + r.stderr)
    if comp.exists():
        r = rodar(["5", str(comp), "λ,a,b,ab"])
        check("caso limite: complemento de vazio aceita tudo",
              r.returncode == 0 and "REJEITA" not in r.stdout and
              r.stdout.count("ACEITA") == 4, r.stdout + r.stderr)

    r = rodar(["4", str(ENTRADA_SEM_TRANSICOES), str(tmp / "sem_transicoes_min.json")])
    check("caso limite: autômato sem transições minimiza",
          r.returncode == 0, r.stdout + r.stderr)

    r = rodar(["4", str(ENTRADA_UMA_LINHA), str(tmp / "uma_linha_min.json")])
    check("caso limite: JSON em uma linha é lido e opera",
          r.returncode == 0, r.stdout + r.stderr)

    r = rodar(["4", str(ENTRADA_LINHAS), str(tmp / "linhas_min.json")])
    check("caso limite: JSON com quebras estranhas é lido e opera",
          r.returncode == 0, r.stdout + r.stderr)

    # Operações que devem falhar de forma controlada.
    r = rodar(["1", str(ENTRADA_A1), str(tmp / "erro1.json")])
    check("erro: operação 1 com 1 inicial falha",
          r.returncode != 0 and "1 estado" in (r.stdout + r.stderr),
          r.stdout + r.stderr)

    saida_op2 = tmp / "op2_sem_lambda.json"
    r = rodar(["2", str(ENTRADA_AFN), str(saida_op2)])
    ok_op2 = r.returncode == 0
    if ok_op2:
        d = json.loads(saida_op2.read_text(encoding="utf-8"))
        if "automato1" in d:
            d = d["automato1"]
        ok_op2 = not any(t[2] == "λ" for t in d["transicoes"])
    check("operação 2 sem lambda: identidade sem λ", ok_op2,
          r.stdout + r.stderr)

    r = rodar(["3", str(ENTRADA_A1), str(tmp / "erro3.json")])
    check("erro: operação 3 com lambda falha",
          r.returncode != 0 and "λ" in (r.stdout + r.stderr),
          r.stdout + r.stderr)

    r = rodar(["6", str(ENTRADA)])
    check("erro: operação 6 sem automato2 falha",
          r.returncode != 0 and "automato2" in (r.stdout + r.stderr),
          r.stdout + r.stderr)

def testar_menu_preload(tmp):
    palavras = tmp / "palavras_preload.txt"
    palavras.write_text("λ\na\nab\nb\n", encoding="utf-8")
    r = rodar(["--menu", str(ENTRADA), str(palavras)], entrada="0\n")
    check("--menu: carrega e testa TXT", r.returncode == 0,
          r.stdout + r.stderr)
    check("--menu: mostra palavra vazia como λ",
          "1: 'λ' -> REJEITA" in r.stdout, r.stdout)
    check("--menu: entra no menu depois do teste",
          "Escolha uma opção:" in r.stdout, r.stdout)


def main():
    print("== Opção 5: terminal e arquivo TXT (específico do C) ==")
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        testar_cli_arquivo(tmp)
        testar_menu_terminal()
        testar_menu_txt(tmp)
        testar_exportacao(tmp)
        testar_descricao(tmp)
        testar_casos_limite(tmp)
        testar_menu_preload(tmp)
    print()
    if falhas == 0:
        print(f"Todos os {total} testes extras do C passaram.")
        return 0
    print(f"{falhas} de {total} testes extras falharam.")
    return 1


if __name__ == "__main__":
    sys.exit(main())
