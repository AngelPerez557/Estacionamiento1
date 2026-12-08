#ifndef AUDITORIA_H
#define AUDITORIA_H

// Registra un evento en la bitacora del sistema (auditoria.log).
// "usuario" puede ser NULL o vacio si aun no hay sesion iniciada.
void auditoria_registrar(const char *usuario, const char *accion);

// Muestra el listado de la bitacora dentro de una ventana ncurses.
void modulo_auditoria(void);

#endif
