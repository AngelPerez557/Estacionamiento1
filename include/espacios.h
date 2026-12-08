#ifndef ESPACIOS_H
#define ESPACIOS_H

// Capacidad fisica maxima que admite el sistema (limite de Configuracion).
#define ESPACIOS_MAX 200

// Entradas (solo clientes con suscripcion vigente) y salidas de vehiculos.
void modulo_espacios(void);

int espacios_total(void);
int espacios_ocupados(void);
int espacios_libres(void);

// Numero del espacio ocupado mas alto (0 si no hay ninguno). Configuracion lo
// usa para no reducir la cantidad de espacios dejando vehiculos fuera.
int espacios_ultimo_ocupado(void);

#endif
