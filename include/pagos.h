#ifndef PAGOS_H
#define PAGOS_H

void modulo_pagos(void);

// Registra un cobro (usado por el modulo de Espacios al dar salida a un vehiculo
// y por el propio modulo de Pagos al capturar un cobro manual).
void pagos_registrar(const char *placa, const char *concepto, double monto);

// Suma de todos los cobros registrados (para el modulo de Reportes).
double pagos_total_recaudado(void);

int pagos_total(void);

#endif
