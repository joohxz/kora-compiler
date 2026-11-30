/*
 * semantic.h - Análise semântica: declarações, escopo e tipos.
 */
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Percorre a AST verificando as regras semânticas. Devolve o nº de erros. */
int analisar_semantica(No *raiz);

#endif
