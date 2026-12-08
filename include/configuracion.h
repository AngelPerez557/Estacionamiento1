#ifndef CONFIGURACION_H
#define CONFIGURACION_H

// Pantalla para ver y editar los parametros del sistema.
void modulo_configuracion(void);

// Getters usados por otros modulos (Espacios, Pagos, Reportes, Suscripciones).
// Cargan la configuracion desde disco la primera vez que se invocan.
int configuracion_total_espacios(void);
double configuracion_tarifa_hora(void);          // clientes casuales
const char *configuracion_nombre_sistema(void);

// Catalogo de planes de suscripcion (1, 3, 5 y 12 meses) con su precio.
#define TOTAL_PLANES 4
int configuracion_plan_meses(int plan);
const char *configuracion_plan_etiqueta(int plan);
double configuracion_plan_precio(int plan);

#endif
