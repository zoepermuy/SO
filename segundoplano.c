#include "segundoplano.h"

static tLista2plano PROCESOS = NULL; //se inicializa a null

struct SEN {
   char *nombre;
   int senal;
};

static struct SEN sigstrnum[]={   
	{"HUP", SIGHUP},
	{"INT", SIGINT},
	{"QUIT", SIGQUIT},
	{"ILL", SIGILL}, 
	{"TRAP", SIGTRAP},
	{"ABRT", SIGABRT},
	{"IOT", SIGIOT},
	{"BUS", SIGBUS},
	{"FPE", SIGFPE},
	{"KILL", SIGKILL},
	{"USR1", SIGUSR1},
	{"SEGV", SIGSEGV},
	{"USR2", SIGUSR2}, 
	{"PIPE", SIGPIPE},
	{"ALRM", SIGALRM},
	{"TERM", SIGTERM},
	{"CHLD", SIGCHLD},
	{"CONT", SIGCONT},
	{"STOP", SIGSTOP},
	{"TSTP", SIGTSTP}, 
	{"TTIN", SIGTTIN},
	{"TTOU", SIGTTOU},
	{"URG", SIGURG},
	{"XCPU", SIGXCPU},
	{"XFSZ", SIGXFSZ},
	{"VTALRM", SIGVTALRM},
	{"PROF", SIGPROF},
	{"WINCH", SIGWINCH}, 
	{"IO", SIGIO},
	{"SYS", SIGSYS},
/*senales que no hay en todas partes*/
#ifdef SIGPOLL
	{"POLL", SIGPOLL},
#endif
#ifdef SIGPWR
	{"PWR", SIGPWR},
#endif
#ifdef SIGEMT
	{"EMT", SIGEMT},
#endif
#ifdef SIGINFO
	{"INFO", SIGINFO},
#endif
#ifdef SIGSTKFLT
	{"STKFLT", SIGSTKFLT},
#endif
#ifdef SIGCLD
	{"CLD", SIGCLD},
#endif
#ifdef SIGLOST
	{"LOST", SIGLOST},
#endif
#ifdef SIGCANCEL
	{"CANCEL", SIGCANCEL},
#endif
#ifdef SIGTHAW
	{"THAW", SIGTHAW},
#endif
#ifdef SIGFREEZE
	{"FREEZE", SIGFREEZE},
#endif
#ifdef SIGLWP
	{"LWP", SIGLWP},
#endif
#ifdef SIGWAITING
	{"WAITING", SIGWAITING},
#endif
 	{NULL,-1},
	};    /*fin array sigstrnum */


int ValorSenal(char * sen)  /*devuelve el numero de senial a partir del nombre*/ 
{ 
  int i;
  for (i=0; sigstrnum[i].nombre!=NULL; i++)
  	if (!strcmp(sen, sigstrnum[i].nombre))
		return sigstrnum[i].senal;
  return -1;
}


char *NombreSenal(int sen)  /*devuelve el nombre senal a partir de la senal*/ 
{			/* para sitios donde no hay sig2str*/
 int i;
  for (i=0; sigstrnum[i].nombre!=NULL; i++)
  	if (sen==sigstrnum[i].senal)
		return sigstrnum[i].nombre;
 return ("SIGUNKNOWN");
}

void actualizar(pPos p) {
   int estado;
   //El proceso ya ha terminado
   if (p->status == TP_FINISHED || p->status == TP_SIGNALED)
      return;

   if (waitpid(p->pid, &estado, WNOHANG|WUNTRADED|WCONTINUED)!=p->pid)
      return;

   if(WIFEXITED(estado)) { //si terminó normal
      p->status = TP_FINISHED;
      p->value = WEXITSTATUS(estado); //codigo de salida
   } else if (WIFSIGNALED(estado)) { //si lo mató una señal
      p->status = TP_SIGNALED;
      p->value = WTERMSIG(estado); //la señal que lo mató
   } else if (WIFSTOPPED(estado)) { //Si paró
      p->status = TP_STOPPED;
      p->value = WSTOPSIG(estado); //que señal lo paró
   } else if (WIFCONTINUED(estado)) { //si se reanudó
      p->estado = TP_ACTIVE;
      p->value = 0;
   }
}


void listar2Plano(void) {
   struct tm *printFecha;
   struct passwd *usuario;
   char tiempoString[64];
   int prio;

   //Si la lista está vacia ya no entra y no imprime nada
   for (pPos p = PROCESOS; p != NULL; p = p->next) {
      actualizar(p);

      //usuario y fecha imprimibles
      usuario = getpwuid(getuid());
      printFecha = localtime(&p->fecha);
      strftime(tiempoString, 64, "%Y/%m/%d %H:%M:%S", printFecha);

      //OBTENER PRIORIDAD
      //errno = 0; //controlar error porque el retorno de getpriority no basta
      prio = getpriority(PRIO_PROCESS, p->pid);
      /*if (prio== -1 && errno != 0)
         prio=-1; //proceso terminado*/
      //shell referencia: proceso terminado tiene p=-1, que es lo que devuelve getpriority con error

      
      printf("%6d %11s p=%d %s ", p->pid, (usuario==NULL)?"desconocido":usuario->pw_name, prio, tiempoString);

      //IMPRIMIR ESTADO Y VALOR
      switch (p->status) {
         case TP_ACTIVE:
            printf("ACTIVO (%03d)", p->value);
            break;
         case TP_FINISHED:
            printf("TERMINADO (%03d)", p->value);
            break;
         case TP_STOPPED:
            printf("PARADO (%s)", NombreSenal(p->value));
            break;
         case TP_SIGNALED: 
            printf("SENALADO (%s)", NombreSenal(p->value));
            break;
      }
      printf(" %s\n", p->commandLine);
   }
}

void aniadir2Plano(pid_t pid, char *arg[]) {
    pPos n, p;
    size_t buffercomando = 0;
    int i;

    //Reservar espacio para el nodo
    if ((n = malloc(sizeof(struct pNode))) == NULL) {
      perror("Imposible anadir proceso");
      return;
    }

    //Medir el malloc de commandLine y hacerlo
    for (i = 0; arg[i] != NULL; i++)
      buffercomando += strlen(arg[i]) + 1;
    if ((n->commandLine = malloc(buffercomando)) == NULL) {
      perror("Imposible anadir proceso");
      free(n);
      return;
    }

    n->commandLine[0] = '\0'; //para que strcat empiece por el prinicpio (por si hay basura en la reserva del malloc)
    for (i = 0; arg[i] != NULL; i++) {
      if (i > 0) //para que no ponga un espacio inicial
         strcat(n->commandLine, " "); //juntar los elementos del array arg[]
      strcat(n->commandLine, arg[i]);
    }
    n->pid = pid;
    n->fecha = time(NULL);
    n->status = TP_ACTIVE;
    n->value = 0;
    n->next = NULL;

    //conectar el nodo
    if (PROCESOS == NULL)
      PROCESOS = n;
    else {
      for (p = PROCESOS; p->next != NULL; p = p->next);
      p->next = n;
    }
}

void vaciarSegundoPlano(void) {
    pPos p;
    while (lista != NULL) {
        p = lista;
        lista = p->next;
        free(p->commandLine);
        free(p);
    }
}


void borrar2Plano(int estado) {
   pPos p = PROCESOS, auxprev = NULL, auxnext;
   while (p!=NULL) {
      actualizar(p); //porque miro el estado
      auxnext = p->next;
      if (p->status == estado) {
         if (auxprev == NULL) //si es el primer elemento
            PROCESOS = auxnext; //el nuevo primero es el segundo
         else
            auxprev->next = auxnext;
         free(p->commandLine);
         free(p);
      } else
         auxprev = p;
      p = auxnext;
   }
}