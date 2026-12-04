#ifndef CADENAS_H
#define CADENAS_H

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define MAX 1024

//Registro de cadenas reservadas cuando modifico entorno para poder hacer frees de mallocs
struct CADENASRESERVADAS {
   char *cadenas[MAX];
   int n;
};

void registrarCadena (char *c);
void vaciarCadenasSueltas(void); //se llama al salir del shell
/*no se puede implementar en el main porque se llama desde start.c*/


#endif