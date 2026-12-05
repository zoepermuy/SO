#ifndef SEGUNDOPLANO_H
#define SEGUNDOPLANO_H

#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/resource.h>
#include <pwd.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>

#define _GNU_SOURCE



#define MAXNAME 512

#define TP_FINISHED 1
#define TP_STOPPED 2
#define TP_SIGNALED 3
#define TP_ACTIVE 4



typedef struct pNode* pPos;

struct pNode {
    pid_t pid; //int
    time_t fecha;
    int status; //los tipos TP_tatata de arriba
    int value; //valor de retorno o señal, vinculado a status
    char *commandLine;
    //la prioridad no se guarda que es variable
    pPos next;
};

typedef pPos tLista2Plano;

void listar2Plano(void);
int aniadir2Plano(pid_t pid, char *arg[]);
void vaciar2Plano(void);
void borrar2Plano(int estado);


#endif