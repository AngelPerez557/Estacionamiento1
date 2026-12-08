CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
LDFLAGS = -lncurses

SRC = src/main.c src/menu.c src/clientes.c src/usuarios.c src/auditoria.c \
      src/ui.c src/configuracion.c src/espacios.c src/suscripciones.c \
      src/pagos.c src/reportes.c src/horario.c
TARGET = parqueo

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS) -lm

clean:
	rm -f $(TARGET)