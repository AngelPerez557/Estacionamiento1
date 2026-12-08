#ifndef CONFIGURACION_H
#define CONFIGURACION_H

// Pantalla para ver y editar los parametros del sistema.
void modulo_configuracion(void);

// Getters usados por otros modulos (Espacios, Pagos, Reportes).
// Cargan la configuracion desde disco la primera vez que se invocan.
int configuracion_total_espacios(void);
double configuracion_tarifa_hora(void);
const char *configuracion_nombre_sistema(void);

#endif
