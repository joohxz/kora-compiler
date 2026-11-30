#!/usr/bin/env bash
#
# run_tests.sh - Testes automatizados do compilador kc.
#
# Para cada arquivo tests/<categoria>/<nome>.kr:
#   - executa ./kc <nome>.kr, usando <nome>.in como entrada (se existir);
#   - junta a saída (stdout + stderr) e o código de saída;
#   - compara com <nome>.esperado.
#
# Uso:
#   bash tests/run_tests.sh            executa e compara
#   bash tests/run_tests.sh --gerar    (re)gera os arquivos .esperado
#   bash tests/run_tests.sh --mostrar  executa e mostra a saída de cada teste
#
cd "$(dirname "$0")/.." || exit 1

MODO="${1:-}"
VERDE=$'\e[32m'; VERMELHO=$'\e[31m'; NEGRITO=$'\e[1m'; NORMAL=$'\e[0m'
[ -t 1 ] || { VERDE=""; VERMELHO=""; NEGRITO=""; NORMAL=""; }

if [ ! -x ./kc ]; then
    echo "Executável ./kc não encontrado. Rode 'make' primeiro."
    exit 1
fi

ok=0; falhas=0
LOG="tests/resultado_testes.log"
: > "$LOG"

for categoria in validos erros_lexicos erros_sintaticos erros_semanticos erros_execucao; do
    echo "${NEGRITO}== $categoria ==${NORMAL}"
    for arq in tests/$categoria/*.kr; do
        [ -e "$arq" ] || continue
        base="${arq%.kr}"
        entrada="/dev/null"
        [ -f "$base.in" ] && entrada="$base.in"

        saida=$(timeout 5 ./kc "$arq" < "$entrada" 2>&1; echo "[código de saída: $?]")

        {
            echo "\$ ./kc $arq$( [ "$entrada" != /dev/null ] && echo " < $entrada")"
            echo "$saida"
            echo
        } >> "$LOG"

        if [ "$MODO" = "--gerar" ]; then
            echo "$saida" > "$base.esperado"
            echo "  gerado   $base.esperado"
            continue
        fi

        if [ -f "$base.esperado" ] && [ "$saida" = "$(cat "$base.esperado")" ]; then
            echo "  ${VERDE}OK${NORMAL}       $(basename "$arq")"
            ok=$((ok + 1))
        else
            echo "  ${VERMELHO}FALHOU${NORMAL}   $(basename "$arq")"
            falhas=$((falhas + 1))
            if [ -f "$base.esperado" ]; then
                diff <(echo "$saida") "$base.esperado" | head -10 | sed 's/^/           /'
            fi
        fi
        if [ "$MODO" = "--mostrar" ]; then
            echo "$saida" | sed 's/^/           | /'
        fi
    done
done

[ "$MODO" = "--gerar" ] && exit 0

echo
echo "${NEGRITO}Resultado: $ok teste(s) OK, $falhas falha(s).${NORMAL}  (log completo em $LOG)"
[ "$falhas" -eq 0 ]
