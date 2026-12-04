#include "cadenas.h"

static struct CADENASRESERVADAS C = {{NULL}, 0}; //inicializado vacío

void registrarCadena (char *c) {
   if (C.n < MAX)
      C.cadenas[C.n++] = c;
} ESTO VA EN OTRO ARCHIVO JDOER

void vaciarCadenasSueltas(void) {
   int i;
   for (i=0; i<C.n; i++) 
      free(C.cadenas[i]);
   C.n = 0; //realmente solo se va a llamar al salir del shell para hacer los frees, pero así es más "limpio"
}
