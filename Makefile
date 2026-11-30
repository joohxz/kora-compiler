# Makefile do compilador kc (linguagem Kora)
#
#   make          gera o executável ./kc
#   make test     executa todos os testes automatizados
#   make clean    apaga os arquivos gerados
#
# Ordem de geração: o BISON roda antes do FLEX, porque o kora.l inclui
# o arquivo kora.tab.h (códigos dos tokens) gerado pelo BISON.

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -g -Isrc -Ibuild -D_POSIX_C_SOURCE=200809L
GENFLAGS = $(CFLAGS) -Wno-unused-function -Wno-sign-compare -Wno-unused-parameter
BUILD   = build
SRC     = src

OBJS = $(BUILD)/kora.tab.o $(BUILD)/lex.yy.o $(BUILD)/ast.o $(BUILD)/symtab.o \
       $(BUILD)/semantic.o $(BUILD)/interp.o $(BUILD)/errors.o $(BUILD)/main.o

HEADERS = $(wildcard $(SRC)/*.h) $(BUILD)/kora.tab.h

all: kc

kc: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# 1) BISON: gera o parser (kora.tab.c) e o cabeçalho de tokens (kora.tab.h)
$(BUILD)/kora.tab.c $(BUILD)/kora.tab.h: $(SRC)/kora.y | $(BUILD)
	bison -d -Wall -o $(BUILD)/kora.tab.c $(SRC)/kora.y

# 2) FLEX: gera o analisador léxico (lex.yy.c)
$(BUILD)/lex.yy.c: $(SRC)/kora.l $(BUILD)/kora.tab.h | $(BUILD)
	flex -o $@ $(SRC)/kora.l

# Código gerado pelas ferramentas
$(BUILD)/kora.tab.o: $(BUILD)/kora.tab.c $(HEADERS)
	$(CC) $(GENFLAGS) -c -o $@ $<

$(BUILD)/lex.yy.o: $(BUILD)/lex.yy.c $(HEADERS)
	$(CC) $(GENFLAGS) -c -o $@ $<

# Módulos escritos à mão
$(BUILD)/%.o: $(SRC)/%.c $(HEADERS)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

test: kc
	@bash tests/run_tests.sh

clean:
	rm -rf $(BUILD) kc

.PHONY: all test clean
