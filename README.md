# Kora — linguagem e compilador `kc`

Trabalho 2 de **Compiladores** — Universidade Veiga de Almeida (UVA), Ciência da Computação.
Professor: Miguel.

| Integrante | Matrícula |
|---|---|
| João Moraes Pereira Teixeira | 1240119059 |
| Daniel Dantas Duarte | 1240109771 |
| Weyglison Dirlan de Sousa Pires | 1240106936 |
| Reymerson Silva Pimenta | 1240106466 |

**Kora** é uma linguagem imperativa simples, inspirada em **Python** e **JavaScript/TypeScript**, com
**tipagem estática**. O compilador **kc** foi feito em **C**, com **FLEX** (análise léxica) e
**BISON** (análise sintática). Depois da análise semântica, um interpretador executa os programas válidos.

```kora
# fatorial em Kora
let n: int = input("Digite n: ");
let fat: int = 1;
for i in range(1, n + 1) {
    fat = fat * i;
}
print("{n}! = {fat}");
```

## Requisitos

Linux ou WSL (Ubuntu):

```bash
sudo apt update
sudo apt install -y build-essential flex bison make git
```

## Compilar e executar

```bash
make                         # gera o executável ./kc
./kc exemplos/demo.kr        # analisa e executa
./kc --check  arquivo.kr     # só analisa (léxico, sintático e semântico)
./kc --tokens arquivo.kr     # lista os tokens
./kc --tabela arquivo.kr     # mostra a tabela de símbolos
./kc --ast    arquivo.kr     # mostra a árvore sintática
make test                    # roda os 24 testes automatizados
make clean                   # apaga os arquivos gerados
```

## Estrutura

```
src/kora.l        analisador léxico (FLEX)
src/kora.y        analisador sintático (BISON) + construção da AST
src/main.c        programa principal (driver)
src/ast.c/.h      árvore sintática abstrata
src/symtab.c/.h   tabela de símbolos (pilha de escopos com tabelas hash)
src/semantic.c/.h análise semântica (declarações, escopo e tipos)
src/interp.c/.h   interpretador da AST
src/errors.c/.h   mensagens de erro padronizadas
tests/            programas de teste (válidos e com erros) + saídas esperadas
exemplos/         programa de demonstração
docs/             documentação e script de evidências
```

## Resumo da linguagem

| Recurso | Sintaxe |
|---|---|
| Tipos | `int`, `double`, `string`, `bool` |
| Declaração | `let idade: int = 20;` |
| Atribuição | `idade = idade + 1;` |
| Aritméticos | `+ - * / %` |
| Relacionais | `== != < <= > >=` e `x between 1 and 10` |
| Lógicos | `and`, `or`, `not`, `true`, `false` |
| Condicional | `if cond { } else if cond { } else { }` |
| Repetição | `while cond { }`, `for i in range(1, 11) { }`, `repeat 3 { }` |
| Entrada | `let n: int = input("Mensagem: ");` |
| Saída | `print("Total: ", t);` ou `print("Total: {t}");` |
| Comentários | `# ...` ou `// ...` |
