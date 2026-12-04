#ifndef SEGUNDOPLANO_H
#define SEGUNDOPLANO_H

#define MAXNAME 512

#define TP_FINISHED 1
#define TP_STOPPED 2
#define TP_SIGNALED 3
#define TP_ACTIVE 4



typedef pPos *struct pNode;

struct pNode {
    pid_t pid; //int
    time_t fecha;
    int status;
    char *commandLine;
    //la prioridad no se guarda que es variable
    pPos next;
};


void listarSegundoPlano();
void aniadirSegundoPlano();

