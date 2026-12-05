/*
 * AUTORES:
 * Africa Fernandez Loira (africa.fernandez)
 * Zoe Permuy Lobelos (zoe.permuy)
 *
 */
 
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>


#include "start.h"
#include "memoria.h"
#include "cadenas.h"
#include "segundoplano.h"


#define MAXENTRADA 2048

#define MAXVAR 1024
 

extern char **environ; //variable externa environ

char ***puntero3main;
//puntero al tercer argumento de main para no modificar la firma de todas las funciones del shell



struct COMANDO{
  char * nombre;
  void (*funcion)(char**);
  char * help;
};

/* PRACTICA 3: SHOWENV */
void MuestraEntorno (char **entorno, char * nombre_entorno) //entorno.c
{
   int i=0;

   while (entorno[i]!=NULL) {
      printf ("%p->%s[%d]=(%p) %s\n", &entorno[i],
      nombre_entorno, i,entorno[i],entorno[i]);
      i++;
   }
}

void Cmd_showenv (char *arg[])
{
   if (arg[0] ==NULL) { //sin argumentos usa el tercer argumento de main
      char **ent = *puntero3main; 
      MuestraEntorno(ent, "main arg3");

   } else if (!strcmp(arg[0], "-environ")) { //usando var. externa environ
      MuestraEntorno(environ, "environ");

   } else if (!strcmp(arg[0], "-addr")) {
      printf("environ:  \t%p (almacenado en %p)\n", environ, &environ);
      printf("main arg3:\t%p (almacenado en %p)\n", *puntero3main, puntero3main);
   } else 
      printf("Uso: showenv [-environ|-addr]\n");
}


/* PRACTICA 3: SHOWVAR */
int BuscarVariable (char * var, char *e[])  /*busca una variable en el entorno que se le pasa como parametro*/
{                                           /*devuelve la posicion de la variable en el entorno, -1 si no existe*/
  int pos=0;
  char aux[MAXVAR];
  
  strcpy (aux,var);
  strcat (aux,"=");
  
  while (e[pos]!=NULL)
    if (!strncmp(e[pos],aux,strlen(aux)))
      return (pos);
    else 
      pos++;
  errno=ENOENT;   /*no hay tal variable -> ESTO SIRVE LUEGO EN CHANGEVAR!*/
  return(-1);
}

void Cmd_showvar(char *arg[]) {
   int i;
   char **ent = *puntero3main;
   char *valor; //Salida de getenv
   
   if (arg[0] == NULL) { //sin argumentos hace showenv con el tercer arg de main
      Cmd_showenv(arg);
      return;
   }

   //1: 3er arg main
   if ((i = BuscarVariable(arg[0], ent))!=-1)
      printf("Con arg3 main %s(%p) @%p\n", ent[i], ent[i], &ent[i]);
   
   //2: environ
   if ((i = BuscarVariable(arg[0], environ))!=-1)
      printf("  Con environ %s(%p) @%p\n", environ[i], environ[i], &environ[i]);

   //3: con funcion libreria putenv -> getenv
   if ((valor = getenv(arg[0])) != NULL)
      printf("   Con getenv %s(%p)\n", valor, valor);
}


/* PRACTICA 3: CHANGEVAR */

int CambiarVariable(char * var, char * valor, char *e[]) /*cambia una variable en el entorno que se le pasa como parametro*/
{                                                        /*lo hace directamente, no usa putenv*/
  int pos;
  char *aux;
   
  if ((pos=BuscarVariable(var,e))==-1)
    return(-1);
 
  if ((aux=(char *)malloc(strlen(var)+strlen(valor)+2))==NULL)
	return -1;
  strcpy(aux,var);
  strcat(aux,"=");
  strcat(aux,valor);
  registrarCadena(aux); //hay que liberarlo al salir del shell
  e[pos]=aux;
  return (pos);
}

void Cmd_changevar(char *arg[]) {
   if (!(arg[0] == NULL || arg[1]==NULL || arg[2]==NULL)) {
      char **ent = *puntero3main;
      char *s;

      if (!strcmp(arg[0], "-a")) { //3er argumento de main
         if (CambiarVariable(arg[1], arg[2], ent) == -1) {
            perror("Imposible cambiar variable");
         }
         return;
      } else if (!strcmp(arg[0], "-e")) { //environ
         if (CambiarVariable(arg[1], arg[2], environ) == -1) {
            perror("Imposible cambiar variable");
         }
         return;
      } else if (!strcmp(arg[0], "-p")) { //putenv
         s = malloc(strlen(arg[1]) + strlen(arg[2])+2);
         if (s==NULL) { //falla malloc
            perror("Imposible cambiar variable");
            return;
         }
         sprintf(s, "%s=%s", arg[1], arg[2]); //putenv recibe un string en este formato
         if (putenv(s)!=0) {
            perror("Imposible cambiar variable");
            free(s);
         } else 
            registrarCadena(s);
         return;
      }
   }

   //Si no ha hecho el retorno, es que faltan argumentos o son incorrectos
   printf("Uso: changevar [-a|-e|-p] var valor\n");
}


/* EJEC */
void Cmd_ejec(char *arg[]) {
   int nv = 0, i;
   char **env = environ;

   //buscar a que altura de la entrada esta el ejecutable
   while (arg[nv] != NULL && BuscarVariable(arg[nv], environ) != -1)
      nv++;

   if (nv>0) { //si el usuario metio variables de entorno
      char *cogerVariables[nv+1];
      for(i=0; i<nv; i++) {
         cogerVariables[i] = environ[BuscarVariable(arg[i], environ)];
      }
      cogerVariables[nv] = NULL;
      env = cogerVariables;

   } else
      env = environ; //si no, se pasa environ completo

   //llamada a execve
   if (execve(Ejecutable(arg[nv]), arg+nv, env)==-1)
      perror("Imposible ejecutar");
}


/* EJECPRI */
void Cmd_ejecpri (char *arg[]) {
   if(arg[0]==NULL) {
      return; //shell de referencia no hace nada
   }

   if (setpriority(PRIO_PROCESS, 0, atoi(arg[0])) ==-1) {
      perror("Imposible cambiar prioridad");
      perror("Imposible ejecutar");
      return;
   }
   Cmd_ejec(arg+1);
}

/* PPLANO Y SPLANO */

void Proceso (char *tr[], int splano, int darPrio, int prio)
{
   pid_t pid;

   if ((pid=fork())==-1){
      perror ("Imposible crear proceso");
      return;
      }

   if (pid==0){  /*proceso hijo*/
      if (darPrio && setpriority(PRIO_PROCESS, 0, prio) ==-1) {
         perror("Imposible cambiar prioridad");
         perror("No ejecutado");
      }
      else
         Cmd_ejec (tr);
      vaciar2Plano(); //si llega aqui es que el hijo ha fallado
      vaciarCadenasSueltas();
      vaciarMemoria();
      PathClear();
      exit(255); /*por si falla exec o la prioridad*/
   
   }
    /* PADRE */
   if (splano)  {
      if(aniadir2Plano(pid, tr) == -1)
            perror("Imposible anadir proceso a la lista");
    } else
      waitpid(pid,NULL,0);
}


void Cmd_splano (char *arg[])
{
  Proceso (arg,1,0,0);
}
void Cmd_pplano (char *arg[])
{
  Proceso(arg,0,0,0);
}
void Cmd_pplanopri (char *arg[]) {
   if (arg[0] == NULL)
      return;
   Proceso(arg+1, 0, 1, atoi(arg[0]));
}
void Cmd_splanopri(char *arg[]) {
   if(arg[0]== NULL) 
      return;
   Proceso(arg+1, 1,1, atoi(arg[0]));
}

/**************************SHELL**************************/


void Cmd_help (char *arg[]);

static struct COMANDO C[]={
   {"fin",Cmd_fin, "\tTermina la ejecucion del shell"},
   {"exit",Cmd_fin, "\tTermina la ejecucion del shell"},
   {"quit",Cmd_fin, "\tTermina la ejecucion del shell"},
   {"bye",Cmd_fin, "\tTermina la ejecucion del shell"},
   {"pid",Cmd_pid, "[-p]\tMuestra el pid del shell o de su proceso padre"},
   {"pwd", Cmd_pwd, "\tMuestra el directorio actual del shell"},
   {"chdir",Cmd_chdir, "[dir]\tCambia (o muestra) el directorio actual del shell"},
   {"authors",Cmd_autores, "[-n|-l]\tMuestra los nombres y/o logins de los autores"},
   {"path",Cmd_path, "[-add|-del|-clear|-path]..\tManipula o muestra la ruta de busqueda del shell (path)\n"
      "\t-add dir: aniade dir a la ruta de busqueda\n"
      "\t-del dir: elimina dir de la ruta de busqueda\n"
      "\t-clear: vacia la ruta de busqueda\n"
      "\t-path: importa el PATH en la ruta de busqueda\n"
      "\t-show: imprime por pantalla el contenido de PATH\n"
      "\t-clear: borra el contenido de PATH"},
   {"importpath",Cmd_importpath, "\tImporta el PATH en la ruta de busqueda"},
   {"where",Cmd_where, "file\tDice en que directorio esta el fichero file"},
   {"date", Cmd_date, "[-d|-t]\tMuestra la fecha y/o la hora actual"},
   {"sysinfo", Cmd_sysinfo, "\tMuestra informacion de la maquina donde corre el shell"},
   {"help", Cmd_help, "[cmd]\tLista todos los comandos disponibles o da informacion sobre el comando cmd"},
   {"open", Cmd_open, "[file m1 m2]\tAbre el fichero fich y lo añade a la lista de ficheros abiertos del shell\n"
      "\tm1, m2.. es el modo de apertura (or bit a bit de los siguientes)\n"
      "\tcr: O_CREAT\tap: O_APPEND\n"
      "\tex: O_EXCL\tro: O_RDONLY\n"
      "\trw: O_RDWR\two: O_WRONLY\n"
      "\ttr: O_TRUNC"},
   {"close", Cmd_close, "df [-f]\tCierra el descriptor df y lo elimina de la lista de ficheros abiertos\n"
      "\t-f: cierra el descriptor aunque corresponda a un mapeo activo"},
   {"dup", Cmd_dup, "df\tDuplica el descriptor de fichero df y aniade una nueva entrada a la lista ficheros abiertos"},
   {"lseek", Cmd_lseek, "df off ref\tPosiciona el offset en df en off. ref es la referencia:\n"
      "\tSEEK_SET principio fichero\n"
      "\tSEEK_CUR posicion actual\n"
      "\tSEEK_END final del fichero"},
   {"listopen", Cmd_listopen, "Muestra la lista de ficheros abiertos"},
   {"readstr", Cmd_readstr, "df cont\tLee cont bytes del fichero con descriptor df y los muestra en pantalla"},
   {"writestr", Cmd_writestr, "df string\tEscribe el string string en el fichero descrito por df"},
   {"makefile", Cmd_makefile, "[name]\tCrea un fichero de nombre name"},
   {"makedir", Cmd_makedir, "[name]\tCrea un directorio de nombre name"},
   {"delete", Cmd_delete, "[name1 name2 ..]\tBorra ficheros o directorios vacios"},
   {"deltree", Cmd_deltree, "[name1 name2 ..]\tBorra ficheros o directorios no vacios recursivamente"},
   {"listfile", Cmd_listfile, "[-long][-link][-acc] n1 n2 ..\tLista ficheros;\n"
      "\t-long: listado largo\n"
      "\t-acc: accesstime\n"
      "\t-link: si es enlace simbolico, el path contenido"},
   {"list", Cmd_list, "[-reca][-recb][-hid][-long][-link][-acc] n1 n2 ..\t Lista contenidos de directorios\n"
      "\t-long: listado largo\n"
      "\t-hid: incluye los ficheros ocultos\n"
      "\t-recb: recursivo (antes)\n"
      "\t-reca: recursivo (despues)\n"
      "\t-acc: accesstime\n"
      "\t-link: si es enlace simbolico, el path contenido"},
   {"allocate", Cmd_allocate, "[-malloc][-shared][-createshared][-mmap] tam\tReserva bloques de memoria"},
   {"deallocate", Cmd_deallocate, "[-malloc][-shared][-mmap][-delkey][addr]\tLibera bloques de memoria"},
   {"memfill", Cmd_memfill, "addr cont hcode\tRellena cont bytes de memoria con el valor hcode"},
   {"memdump", Cmd_memdump, "addr cont\tMuestra cont bytes de memoria en caracteres y valores hexadecimales"},
   {"i-o", Cmd_io, "[read|write] [-o] fiche addr cont\n"
      "\tread fich addr cont: Lee cont bytes desde fich a addr\n"
      "\twrite [-o] fich addr cont: Escribe cont bytes desde addr a fich. -o para sobreescribir"},
   {"memory", Cmd_memory, "[-blocks|-funcs|-vars|-all|-pmap] ..\tMuestra muestra detalles de la memoria del proceso\n"
      "\t-blocks: los bloques de memoria asignados\n"
      "\t-funcs: las direcciones de las funciones\n"
      "\t-vars: las direcciones de las variables\n"
      "\t-all: todo\n"
      "\t-pmap: muestra la salida del comando pmap(o similar)"},
   {"read", Cmd_read, "df addr cont\tTransfiere cont bytes del fichero descrito por df a la direccion addr"},
   {"write", Cmd_write,"df addr cont\tTransfiere cont bytes desde la direccion addr al fichero descrito por df"},
   {"recurse", Cmd_recurse, "[n]\tInvoca a la funcion recursiva n veces"},
   {"getuid", Cmd_getuid, "\tMuestra las credenciales del proceso que ejecuta el shell"},
   {"setuid", Cmd_setuid, "[-l] id \tCambia las credenciales del proceso que ejecuta el shell\n"
      "\tid: establece la credencial al valor numerico id\n"
      "\t-l id: establece la credencial a login id"},
   {"prio", Cmd_prio, "[pid] [valor]\tMuestra o cambia la prioridad del proceso pid a valor"},
   {"showenv", Cmd_showenv, "[-environ|-addr]\tMuestra el entorno del proceso\n"
        "\t-environ: accede usando environ (en lugar del tercer arg de main)\n"
        "\t-addr: muestra el valor y donde se almacenan environ y el 3er arg main"},
   {"showvar", Cmd_showvar, "var\tMuestra el valor y las direcciones de la variable de entorno var"},
   {"changevar", Cmd_changevar, "[-a|-e|-p] var valor\tCambia el valor de una variable de entorno\n"
        "\t-a: accede por el tercer arg de main\n"
        "\t-e: accede mediante environ\n"
        "\t-p: accede mediante putenv"},
   {"fork", Cmd_fork, "\tEl shell hace fork y queda en espera hasta que su hijo termine"},
   {"ejec", Cmd_ejec, "VAR1 VAR2 ..prog args....[@pri]   Ejecuta, sin crear proceso,prog con argumentos en un entorno que contiene solo las variables VAR1, VAR2..."},
   {"ejecpri", Cmd_ejecpri, "prio prog args....\t Ejecuta, sin crear proceso, prog con argumentos con la prioridad cambiada a prio"},
   {"pplano", Cmd_pplano, "prog args...\tCrea un proceso que ejecuta en primer plano prog con argumentos"},
   {"pplanopri", Cmd_pplanopri, "prio prog args...\tCrea un proceso que ejecuta en primer plano prog con argumentos con la prioridad cambiada a prio"},
   {"splano", Cmd_splano, "prog args...\tCrea un proceso que ejecuta en segundo plano prog con argumentos"},
   {"splanopri", Cmd_splanopri, "prio prog args...\tCrea un proceso que ejecuta en segundo plano prog con argumentos con la prioridad cambiada a prio"},
   {"jobs", Cmd_jobs, "\tLista los procesos en segundo plano"},
   {"deljobs", Cmd_deljobs, "[-term][-sig]\tElimina los procesos de la lista procesos en sp\n"
        "\t-term: los terminados\n"
        "\t-sig: los terminados por senal"},
   {NULL,NULL},
  };




void Cmd_help (char *arg[])
{
   int i;
   if (arg[0]==NULL) { //Listar posibles comandos
      printf("Cmds disponibles: ");
      for (i=0; C[i].nombre!=NULL; i++) {
         printf("%s ", C[i].nombre);
      }
      printf("\n");
   }

   else {
      for (i=0; C[i].nombre!=NULL; i++) {
         if (!strcmp(C[i].nombre, arg[0])) {
            printf("%s:%s\n", C[i].nombre, C[i].help);
            return;
         }
      }
      printf("%s: no encontrado\n", arg[0]);
   }
}



void DecidirComando (char *tr[])
{
  int i;

  if (tr[0]==NULL) return; /*superfluo, por si cambio otras cosas */
  for (i=0; C[i].nombre!=NULL; i++)
    if (!strcmp(C[i].nombre,tr[0])){
        (*C[i].funcion)(tr+1);
       return;
    }
  Cmd_pplano(tr); /*si no es un comando, es un  ejecutable externo: en primer plano*/
}

int TrocearCadena(char * cadena, char * trozos[])
{
  int i=1;
  if ((trozos[0]=strtok(cadena," \n\t"))==NULL)
      return 0;
  while ((trozos[i]=strtok(NULL," \n\t"))!=NULL)
     i++;
  return i;
}

void ProcesarEntrada(char * entrada)
{
   char *tr[MAXENTRADA/2];
   if (TrocearCadena(entrada,tr)==0) /*no hay nada*/
      return;
   DecidirComando(tr);
}

int  main(int argc, char *argv[], char *ent[])
{
   inicializarListaF();
   inicializarMemoria();
   //*la de procesos se inicializa en el propio codigo que es dinamica

   puntero3main = &ent;

   char entrada[MAXENTRADA];

   if (argv[1]==NULL)
        printf ("Ejecutando con path vacio: %s -p para importar el path\n",argv[0]);
   else if (!strcmp(argv[1],"-p"))
        Cmd_importpath(NULL);

   while (1){
      printf ("-> ");
      fgets(entrada,MAXENTRADA,stdin);
      ProcesarEntrada(entrada);
   }
}
