#ifndef PAGOS_H
#define PAGOS_H

// Listado de pagos de suscripciones. Ctrl+N busca una suscripcion y le
// registra un pago.
void modulo_pagos(void);

// Suma de todos los cobros registrados (para el modulo de Reportes).
double pagos_total_recaudado(void);

int pagos_total(void);

#endif
