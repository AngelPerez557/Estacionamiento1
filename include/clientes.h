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

// Copia hasta "max" clientes registrados en "destino" y devuelve cuantos copio.
// Usado por otros modulos (Suscripciones) para ofrecer un buscador de clientes.
int clientes_listar(ClienteResumen *destino, int max);

#endif
