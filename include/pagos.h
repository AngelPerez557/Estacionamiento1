#ifndef PAGOS_H
#define PAGOS_H

// Listado de pagos de suscripciones. Ctrl+N busca una suscripcion y le
// registra un pago.
void modulo_pagos(void);

// Suma de todos los cobros registrados (para el modulo de Reportes).
double pagos_total_recaudado(void);

int pagos_total(void);

// Ingresos de un periodo: suma los cobros con fecha >= "desde" (AAAA-MM-DD).
// "desde" vacio = todo el historico. Separa suscripciones de casuales.
typedef struct {
    double suscripciones;
    double casuales;
    int cobros;
} ResumenIngresos;

ResumenIngresos pagos_resumen_desde(const char *desde);

// Registra un cobro (lo usa Espacios para los clientes casuales).
// Devuelve 1 si se guardo, 0 si se alcanzo el limite de pagos.
int pagos_registrar(const char *identidad, const char *nombre, const char *tipo, double monto);

#endif
