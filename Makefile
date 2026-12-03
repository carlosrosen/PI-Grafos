# Compilador que será utilizado
CC = gcc

# Opções de compilação
# -Wall: ativa avisos importantes
# -Wextra: ativa avisos adicionais
# -std=c11: utiliza o padrão C11
CFLAGS = -Wall -Wextra -std=c11 -I include/ -lm

# Nome do arquivo executável que será gerado
TARGET = run.out

# Arquivos .c que serão compilados
SRC = src/*.c
LIBS = src/libs/*.c

# Alvo padrão
all: compile run

compile:
	$(CC) $(CFLAGS) $(SRC) $(LIBS) -o $(TARGET)

# Roda o arquivo compilado
run: $(TARGET)
	./$(TARGET)

# Remove os arquivos executáveis
clean:
	rm -f *.dot $(TARGET)
