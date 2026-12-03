#ifndef USUARIOS_H
#define USUARIOS_H

// Pantalla de inicio de sesion. Devuelve 1 si el acceso fue concedido.
int login_usuario(void);

// Listado de usuarios del sistema. Ctrl+N agrega uno nuevo.
void modulo_usuarios(void);

// Nombre del usuario con sesion activa (cadena vacia si no hay sesion).
const char *usuario_actual(void);

// Cantidad de usuarios registrados en el sistema.
int usuarios_total(void);

#endif
