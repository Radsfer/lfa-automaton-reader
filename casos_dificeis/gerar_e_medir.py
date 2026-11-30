import json
import subprocess
import time
from pathlib import Path

BASE = Path(__file__).resolve().parent
BIN = BASE.parent / "src" / "automatos"


def nfa_nth_from_end(n):
    estados = [f"q{i}" for i in range(n + 1)]
    trans = [
        ["q0", "q0", "0"],
        ["q0", "q0", "1"],
        ["q0", "q1", "1"],
    ]
    for i in range(1, n):
        trans.append([f"q{i}", f"q{i+1}", "0"])
        trans.append([f"q{i}", f"q{i+1}", "1"])
    return {
        "automato1": {
            "descricao": f"NFA: o {n}-esimo simbolo da direita e 1",
            "alfabeto": ["0", "1"],
            "estados": estados,
            "estados_iniciais": ["q0"],
            "estados_finais": [f"q{n}"],
            "transicoes": trans,
        }
    }


def produto(n):
    a1 = {
        "descricao": "contador de a modulo n",
        "alfabeto": ["a", "b"],
        "estados": [f"A{i}" for i in range(n)],
        "estados_iniciais": ["A0"],
        "estados_finais": ["A0"],
        "transicoes": [],
    }
    a2 = {
        "descricao": "contador de b modulo n",
        "alfabeto": ["a", "b"],
        "estados": [f"B{i}" for i in range(n)],
        "estados_iniciais": ["B0"],
        "estados_finais": ["B0"],
        "transicoes": [],
    }
    for i in range(n):
        a1["transicoes"].append([f"A{i}", f"A{(i+1)%n}", "a"])
        a1["transicoes"].append([f"A{i}", f"A{i}", "b"])
        a2["transicoes"].append([f"B{i}", f"B{i}", "a"])
        a2["transicoes"].append([f"B{i}", f"B{(i+1)%n}", "b"])
    return {"automato1": a1, "automato2": a2}


def minimizacao(n):
    estados = [f"S{i}" for i in range(n)]
    trans = []
    for i in range(n):
        trans.append([f"S{i}", f"S{(i+1)%n}", "a"])
        trans.append([f"S{i}", f"S{i}", "b"])
    return {
        "automato1": {
            "descricao": "DFA ciclico para minimizacao",
            "alfabeto": ["a", "b"],
            "estados": estados,
            "estados_iniciais": ["S0"],
            "estados_finais": ["S0"],
            "transicoes": trans,
        }
    }


def rodar(nome, op, data, timeout):
    ent = BASE / f"{nome}.json"
    sai = BASE / f"{nome}_saida.json"
    ent.write_text(json.dumps(data), encoding="utf-8")
    t0 = time.perf_counter()
    try:
        r = subprocess.run([str(BIN), op, str(ent), str(sai)],
                           capture_output=True, text=True, timeout=timeout)
        dt = time.perf_counter() - t0
        if r.returncode != 0:
            return nome, "erro", dt, (r.stdout + r.stderr)[-300:], 0, 0
        d = json.loads(sai.read_text(encoding="utf-8"))
        return nome, "ok", dt, "", len(d["estados"]), sai.stat().st_size
    except subprocess.TimeoutExpired:
        return nome, "timeout", timeout, "", 0, 0


if __name__ == "__main__":
    print("== NFA -> AFD (n-esimo simbolo da direita) ==")
    for n in [8, 10, 12, 14, 15]:
        nome, status, dt, msg, est, size = rodar(
            f"nfa_{n}", "3", nfa_nth_from_end(n), 90)
        print(f"n={n}: {status} t={dt:.2f}s estados={est} saida={size}B {msg}")

    print("\n== Produto cartesiano n x n ==")
    for n in [50, 100, 150]:
        nome, status, dt, msg, est, size = rodar(
            f"prod_{n}", "6", produto(n), 90)
        print(f"n={n}: {status} t={dt:.2f}s estados={est} saida={size}B {msg}")

    print("\n== Minimizacao ==")
    for n in [1000, 3000, 5000]:
        nome, status, dt, msg, est, size = rodar(
            f"min_{n}", "4", minimizacao(n), 90)
        print(f"n={n}: {status} t={dt:.2f}s estados={est} saida={size}B {msg}")
