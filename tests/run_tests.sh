#!/usr/bin/env bash
# Testes da implementação C, com fixtures locais.
# Uso: ./run_tests.sh   (ou: make test, a partir de c/)
set -u

cd "$(dirname "$0")"

CC="${CC:-gcc}"
CASOS="casos"
CASOS_SRS="casos_srs"

echo "== Compilando o programa =="
if ! (cd .. && make >/dev/null 2>&1); then
  echo "Falha ao compilar o programa (make)."
  exit 1
fi

echo "== Compilando o testador de leitura =="
if ! "$CC" -std=c11 -O2 -Wall -Wextra -Wpedantic \
    -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -I../src \
    ../src/utilidades.c ../src/leitorjson.c testar_leitor.c \
    -o testar_leitor; then
  echo "Falha ao compilar testar_leitor.c"
  exit 1
fi

total=0
falhas=0

ok() {
  total=$((total + 1))
  if ! ./testar_leitor "$CASOS/$1" ok; then
    falhas=$((falhas + 1))
  fi
}

ok_srs() {
  total=$((total + 1))
  if ! ./testar_leitor "$CASOS_SRS/$1" ok; then
    falhas=$((falhas + 1))
  fi
}

ok2_srs() {
  total=$((total + 1))
  if ! ./testar_leitor "$CASOS_SRS/$1" ok2; then
    falhas=$((falhas + 1))
  fi
}

erro() {
  total=$((total + 1))
  if ! ./testar_leitor "$CASOS/$1" erro "$2"; then
    falhas=$((falhas + 1))
  fi
}

erro_srs() {
  total=$((total + 1))
  if ! ./testar_leitor "$CASOS_SRS/$1" erro "$2"; then
    falhas=$((falhas + 1))
  fi
}

echo
echo "== Parser: formatos alternativos (legado/plano) =="
ok afn_pretty.json
ok alfabet0.json
ok afn_minificado.json
ok afn_duas_por_linha.json
ok afn_chaves_embaralhadas.json
ok afne_pretty.json
ok afne_escapado.json
ok afne_epsilon_texto.json
ok transicoes_objeto.json
ok finais_vazio.json
ok bom_utf8.json
ok linha_longa.json

echo
echo "== Parser: formato do SRS (automato1/automato2, estados_iniciais/finais, &) =="
ok_srs a1.json
ok_srs a1_minificado.json
ok2_srs a1_a2.json
ok2_srs a2_first.json
ok_srs multi.json
ok_srs min.json
ok_srs afn.json
ok_srs simbolo_virgula.json
ok_srs estado_virgula.json
ok_srs usuario_palavras.json
ok2_srs usuario_binario.json
ok2_srs descricao.json
ok_srs sem_finais.json
ok_srs sem_transicoes.json
ok_srs uma_linha.json
ok_srs linhas_quebradas.json

echo
echo "== Parser: casos inválidos =="
erro chave_ausente.json "chaves obrigatórias ausentes"
erro estado_inexistente.json "não está na lista de estados"
erro transicao_trocada.json "2ª posição"
erro estado_inicial_vazio.json "nenhum estado inicial"
erro sintaxe_invalida.json "linha 4"
erro virgula_extra.json "esperava uma string"
erro utf16.json "UTF-16"
erro_srs bad_state.json "Q9"
erro_srs bad_symbol.json "não pertence ao alfabeto"
erro_srs no_a1.json "automato1"
erro alfabeto_lambda.json "reservado"
erro chave_duplicada.json "duplicada"
ok_srs empty_a2.json

echo
echo "== Operações (1 a 9) — Python, binário C =="
if ! command -v python3 >/dev/null 2>&1; then
  echo "python3 não encontrado; pulando os testes de operações."
  falhas=$((falhas + 1))
else
  AUTOMATOS_BIN="$(cd .. && pwd)/src/automatos" \
    python3 test_srs.py || falhas=$((falhas + 1))

  if [ -d "ano_passado" ]; then
    echo
    echo "== Autômatos do ano passado (convertidos para o modelo do SRS) =="
    AUTOMATOS_BIN="$(cd .. && pwd)/src/automatos" \
      python3 test_ano_passado.py || falhas=$((falhas + 1))
  fi

  echo
  echo "== Opção 5: terminal e TXT (específico do C) =="
  AUTOMATOS_BIN="$(cd .. && pwd)/src/automatos" \
    python3 test_c_extras.py || falhas=$((falhas + 1))
fi

echo
if [ "$falhas" -eq 0 ]; then
  echo "Testes de leitura: $total/$total OK."
  exit 0
else
  echo "$falhas bloco(s) de teste falharam."
  exit 1
fi
