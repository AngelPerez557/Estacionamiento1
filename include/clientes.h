#ifndef CLIENTES_H
#define CLIENTES_H

void modulo_clientes(void);

// Cantidad de clientes registrados.
int clientes_total(void);

typedef struct {
    char identidad[20];
    char nombre[36];
    char placa[12];
} ClienteResumen;

// Busca un cliente por identidad. Devuelve 1 si existe (y lo copia en
// "destino" si no es NULL), 0 si no existe.
int clientes_buscar(const char *identidad, ClienteResumen *destino);

// Copia hasta "max" clientes ACTIVOS en "destino" y devuelve cuantos copio
// (los desactivados no reciben suscripciones ni entradas nuevas).
// Usado por otros modulos (Suscripciones) para ofrecer un buscador de clientes.
int clientes_listar(ClienteResumen *destino, int max);

#endif
