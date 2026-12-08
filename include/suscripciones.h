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

// 1 si una fecha de vencimiento (AAAA-MM-DD) es hoy o posterior.
int suscripciones_fecha_vigente(const char *fecha_fin);

// Cantidad de suscripciones vigentes (no vencidas) a la fecha de hoy.
int suscripciones_activas(void);

// Busca la suscripcion vigente de un cliente (la de vencimiento mas lejano).
// Devuelve 1 si tiene una (copiada en "destino" si no es NULL), 0 si no.
int suscripciones_buscar_vigente(const char *identidad, SuscripcionResumen *destino);

// Copia hasta "max" suscripciones registradas en "destino" y devuelve cuantas copio.
// Usado por el modulo de Pagos para ofrecer un buscador de suscripciones a cobrar.
int suscripciones_listar(SuscripcionResumen *destino, int max);

#endif
