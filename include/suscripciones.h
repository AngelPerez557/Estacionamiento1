#ifndef SUSCRIPCIONES_H
#define SUSCRIPCIONES_H

void modulo_suscripciones(void);

int suscripciones_total(void);

typedef struct {
    char identidad[20];
    char nombre[36];
    char tipo[12];
    char fecha_inicio[12];
    char fecha_fin[12];
} SuscripcionResumen;

// Copia hasta "max" suscripciones registradas en "destino" y devuelve cuantas copio.
// Usado por el modulo de Pagos para ofrecer un buscador de suscripciones a cobrar.
int suscripciones_listar(SuscripcionResumen *destino, int max);

#endif
