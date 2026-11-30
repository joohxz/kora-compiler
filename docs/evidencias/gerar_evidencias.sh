#!/usr/bin/env bash
# Gera os logs de evidência em docs/evidencias/ (rode a partir da raiz do projeto).
cd "$(dirname "$0")/../.." || exit 1
D=docs/evidencias
{
  echo "\$ make clean && make"; make clean && make 2>&1
} > $D/01_compilacao.log 2>&1
{ echo "\$ ./kc exemplos/demo.kr"; ./kc exemplos/demo.kr 2>&1; } > $D/02_execucao_demo.log
{ echo "\$ ./kc --tokens exemplos/demo.kr"; ./kc --tokens exemplos/demo.kr 2>&1; } > $D/03_tokens.log
{ echo "\$ ./kc --tabela exemplos/demo.kr"; ./kc --tabela exemplos/demo.kr 2>&1; } > $D/04_tabela_simbolos.log
{ echo "\$ ./kc --ast exemplos/demo.kr"; ./kc --ast exemplos/demo.kr 2>&1; } > $D/05_ast.log
{ echo "\$ make test"; bash tests/run_tests.sh 2>&1; } > $D/06_testes.log
cp tests/resultado_testes.log $D/07_saida_de_todos_os_testes.log
echo "Evidências geradas em $D/:"; ls -1 $D/*.log
