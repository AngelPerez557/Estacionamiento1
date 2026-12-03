#ifndef USUARIOS_H
#define USUARIOS_H

// Pantalla de inicio de sesion. Devuelve 1 si el acceso fue concedido.
int login_usuario(void);

// Listado de los usuarios del sistema (son fijos: admin y empleado).
void modulo_usuarios(void);

// Nombre del usuario con sesion activa (cadena vacia si no hay sesion).
const char *usuario_actual(void);

// Cantidad de usuarios del sistema.
int usuarios_total(void);

// Copia hasta "max" nombres de usuario en "destino" y devuelve cuantos copio.
// Usado por el modulo de Horario para ofrecer la lista real de usuarios.
int usuarios_listar(char destino[][21], int max);

#endif
