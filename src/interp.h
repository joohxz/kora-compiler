/*
 * interp.h - Interpretador da AST (executa programas Kora válidos).
 */
#ifndef INTERP_H
#define INTERP_H

#include "ast.h"

/* Executa o programa. Erros de execução encerram o processo com código 2. */
void executar(No *raiz);

#endif
