/*
 * main.c - Programa principal (driver) do compilador kc.
 *
 * Uso:
 *   kc arquivo.kr            analisa e, se não houver erros, executa
 *   kc --check  arquivo.kr   apenas analisa (léxico, sintático e semântico)
 *   kc --tokens arquivo.kr   lista os tokens reconhecidos pelo FLEX
 *   kc --tabela arquivo.kr   analisa e imprime a tabela de símbolos
 *   kc --ast    arquivo.kr   analisa e imprime a árvore sintática abstrata
 *
 * Fluxo:  FLEX (tokens) -> BISON (sintaxe + AST) -> semântica (tabela de
 *         símbolos) -> interpretador.  Cada fase só começa se a anterior
 *         permitir; o programa só é executado se não houver nenhum erro.
 *
 * Códigos de saída: 0 = sucesso, 1 = erros de compilação,
 *                   2 = erro de execução, 3 = uso incorreto.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "errors.h"
#include "symtab.h"
#include "semantic.h"
#include "interp.h"
#include "kora.tab.h"

extern FILE *yyin;
extern No *raiz;
int yylex(void);

static void uso(const char *prog) {
    fprintf(stderr,
        "kc - compilador da linguagem Kora\n\n"
        "Uso: %s [opção] arquivo.kr\n\n"
        "Opções:\n"
        "  (nenhuma)   analisa e executa o programa\n"
        "  --check     apenas analisa (léxico, sintático e semântico)\n"
        "  --tokens    lista os tokens reconhecidos\n"
        "  --tabela    analisa e imprime a tabela de símbolos\n"
        "  --ast       analisa e imprime a árvore sintática abstrata\n"
        "  --help      mostra esta ajuda\n", prog);
}

/* Nome legível de cada token, para a opção --tokens. */
static const char *nome_token(int t) {
    switch (t) {
        case T_ID: return "IDENTIFICADOR";       case T_LIT_INT: return "NUM_INTEIRO";
        case T_LIT_DOUBLE: return "NUM_DECIMAL"; case T_LIT_STRING: return "TEXTO";
        case T_LET: return "LET";       case T_INT: return "TIPO_INT";     case T_DOUBLE: return "TIPO_DOUBLE";
        case T_STRING: return "TIPO_STRING"; case T_BOOL: return "TIPO_BOOL";
        case T_IF: return "IF";         case T_ELSE: return "ELSE";        case T_WHILE: return "WHILE";
        case T_FOR: return "FOR";       case T_IN: return "IN";            case T_RANGE: return "RANGE";
        case T_REPEAT: return "REPEAT"; case T_BETWEEN: return "BETWEEN";  case T_AND: return "AND";
        case T_OR: return "OR";         case T_NOT: return "NOT";          case T_PRINT: return "PRINT";
        case T_INPUT: return "INPUT";   case T_TRUE: return "TRUE";        case T_FALSE: return "FALSE";
        case T_IGUAL: return "IGUAL";   case T_DIF: return "DIFERENTE";
        case T_MENORIG: return "MENOR_IGUAL"; case T_MAIORIG: return "MAIOR_IGUAL";
        case '+': return "MAIS";  case '-': return "MENOS"; case '*': return "VEZES"; case '/': return "DIVIDE";
        case '%': return "RESTO"; case '=': return "ATRIBUI"; case '<': return "MENOR"; case '>': return "MAIOR";
        case '(': return "ABRE_PAR"; case ')': return "FECHA_PAR"; case '{': return "ABRE_CHAVE";
        case '}': return "FECHA_CHAVE"; case ':': return "DOIS_PONTOS"; case ';': return "PONTO_VIRGULA";
        case ',': return "VIRGULA";
        default: return "?";
    }
}

static int listar_tokens(void) {
    int t, n = 0;
    printf("POSIÇÃO  TOKEN            LEXEMA / VALOR\n");
    printf("-------- ---------------- ------------------------\n");
    while ((t = yylex()) != 0) {
        char pos[32];
        snprintf(pos, sizeof pos, "%d:%d", yylloc.first_line, yylloc.first_column);
        printf("%-9s%-17s", pos, nome_token(t));
        switch (t) {
            case T_ID:         printf("%s", yylval.str); free(yylval.str); break;
            case T_LIT_INT:    printf("%ld", yylval.inteiro); break;
            case T_LIT_DOUBLE: printf("%g", yylval.real); break;
            case T_LIT_STRING: printf("\"%s\"", yylval.str); free(yylval.str); break;
            default: break;
        }
        printf("\n");
        n++;
    }
    printf("\nTotal: %d token(s), %d erro(s) léxico(s).\n", n, total_erros_lexicos());
    return total_erros_lexicos() ? 1 : 0;
}

int main(int argc, char **argv) {
    int modo_check = 0, modo_tokens = 0, modo_tabela = 0, modo_ast = 0;
    const char *arquivo = NULL;

    for (int i = 1; i < argc; i++) {
        if      (strcmp(argv[i], "--check")  == 0) modo_check = 1;
        else if (strcmp(argv[i], "--tokens") == 0) modo_tokens = 1;
        else if (strcmp(argv[i], "--tabela") == 0) modo_tabela = 1;
        else if (strcmp(argv[i], "--ast")    == 0) modo_ast = 1;
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) { uso(argv[0]); return 0; }
        else if (argv[i][0] == '-') { fprintf(stderr, "opção desconhecida: %s\n\n", argv[i]); uso(argv[0]); return 3; }
        else arquivo = argv[i];
    }
    if (!arquivo) { uso(argv[0]); return 3; }

    yyin = fopen(arquivo, "r");
    if (!yyin) { fprintf(stderr, "kc: não foi possível abrir '%s'\n", arquivo); return 3; }
    erros_iniciar(arquivo);

    /* Opção --tokens: só a análise léxica. */
    if (modo_tokens) {
        int r = listar_tokens();
        fclose(yyin);
        return r;
    }

    /* 1) e 2) Análise léxica + sintática (o BISON chama o FLEX) e construção da AST. */
    int r = yyparse();
    fclose(yyin);
    if (r != 0 || total_erros_sintaticos() > 0 || !raiz) {
        imprimir_resumo_falha();
        ast_liberar(raiz);
        return 1;
    }

    /* 3) Análise semântica com a tabela de símbolos. */
    ts_iniciar(modo_tabela);
    analisar_semantica(raiz);
    ts_liberar();

    if (modo_ast)    ast_imprimir(raiz, stdout);
    if (modo_tabela) ts_imprimir_historico(stdout);

    if (total_erros() > 0) {
        imprimir_resumo_falha();
        ast_liberar(raiz);
        return 1;
    }

    if (modo_check || modo_tabela || modo_ast) {
        printf("\nAnálise concluída: nenhum erro encontrado, %d aviso(s).\n", total_avisos());
        ast_liberar(raiz);
        return 0;
    }

    /* 4) Execução. */
    executar(raiz);
    ast_liberar(raiz);
    return 0;
}
