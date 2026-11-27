#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <sys/wait.h>

/* --- Section 1 : contrat (ne pas modifier sans prevenir) --- */

#define N   20
#define Nv   4
#define Np   5
#define M    3
#define FICH "Fich"

typedef struct {            /* une commande (Fich, Qcmd, tube) ; type_v == -1 : fin d'envoi */
    int num_client;
    int type_v;
    int num_piece;
} commande_t;

typedef struct {            /* message de Qcmd */
    long       mtype;       /* mettre 1 */
    commande_t cmd;
} message_t;
#define TAILLE_MSG  sizeof(commande_t)

typedef struct {            /* memoire partagee */
    int Tv[M];
    int cpt;
    int q;
} tampon_t;

#define NB_SEM  3
enum { nvide = 0, mutex = 1, mutexf = 2 };   /* numeros des semaphores */

int       semid;
int       Qcmd;
int       shmid;
tampon_t *tampon;
int       tube[2];

/* Section 2 */
void Creer_et_initialiser_semaphores(void);
void Creer_files_messages(void);
void Creer_et_attacher_tampon_et_cpt(void);
void Creer_tube(void);
void Detruire_semaphores(void);
void Detruire_files_messages(void);
void Detruire_tampon_et_cpt(void);
void Detruire_tube(void);
void P(int sem);
void V(int sem);
void envoyer_Qcmd(commande_t mess);
int  recu_Qcmd(commande_t *mess);      /* non bloquant : 1 si recu, 0 sinon */
void envoyer_tube(commande_t mess);
int  recu_tube(commande_t *mess);      /* non bloquant : 1 si recu, 0 sinon */

/* Section 3 */
int  Agenerer(void);
int  fin_Fich(FILE *f);
int  lire_Fich(FILE *f, commande_t *mess);
void attendre(int delai_ms);
void Afficher_Satisfaire(commande_t mess);
void Client(void);

/* Section 4 */
void Fournisseur(int i);

/* Section 5 */
void Enregistrer_cmd(commande_t mess);
int  Verifier_vehicule(void);
void Creer_Fournisseur(int i);
void Satisfaire_requetes(int type_v);
void Magasinier(void);


/* --- Section 2 : IPC, P et V --- */

void Creer_et_initialiser_semaphores(void) { /* TODO */ }
void Creer_files_messages(void)            { /* TODO */ }
void Creer_et_attacher_tampon_et_cpt(void) { /* TODO */ }
void Creer_tube(void)                      { /* TODO */ }

void Detruire_semaphores(void)             { /* TODO */ }
void Detruire_files_messages(void)         { /* TODO */ }
void Detruire_tampon_et_cpt(void)          { /* TODO */ }
void Detruire_tube(void)                   { /* TODO */ }

void P(int sem)                { (void)sem;  /* TODO */ }
void V(int sem)                { (void)sem;  /* TODO */ }

void envoyer_Qcmd(commande_t mess)   { (void)mess;  /* TODO */ }
int  recu_Qcmd(commande_t *mess)     { (void)mess;  /* TODO */ return 0; }
void envoyer_tube(commande_t mess)   { (void)mess;  /* TODO */ }
int  recu_tube(commande_t *mess)     { (void)mess;  /* TODO */ return 0; }


/* --- Section 3 : utilitaires + Client --- */

int  Agenerer(void)                          { /* TODO */ return 1; }
int  fin_Fich(FILE *f)                       { (void)f;  /* TODO */ return 1; }
int  lire_Fich(FILE *f, commande_t *mess)    { (void)f; (void)mess;  /* TODO */ return 0; }
void attendre(int delai_ms)                  { (void)delai_ms;  /* TODO */ }

void Afficher_Satisfaire(commande_t mess)
{
    printf("[Client] client %d, piece %d du vehicule %d satisfait\n",
           mess.num_client, mess.num_piece, mess.type_v);
}

void Client(void)
{
    /* TODO */
    exit(0);
}


/* --- Section 4 : Fournisseur --- */

void Fournisseur(int i)
{
    (void)i;
    /* TODO */
    exit(0);
}


/* --- Section 5 : Magasinier --- */

static int        matrice[Nv][Np];
static commande_t liste[Nv][Np];
static int        nb_liste[Nv];

void Enregistrer_cmd(commande_t mess)  { (void)mess;  /* TODO */ }
int  Verifier_vehicule(void)           { /* TODO */ return -1; }
void Creer_Fournisseur(int i)          { (void)i;  /* TODO */ }
void Satisfaire_requetes(int type_v)   { (void)type_v;  /* TODO */ }

void Magasinier(void)
{
    (void)matrice; (void)liste; (void)nb_liste;   /* a retirer une fois utilisees */
    /* TODO */
    exit(0);
}


/* --- main --- */

int main(void)
{
    pid_t id;

    Creer_et_initialiser_semaphores();
    Creer_files_messages();
    Creer_et_attacher_tampon_et_cpt();
    Creer_tube();

    id = fork();
    if (id == 0) Client();
    id = fork();
    if (id == 0) Magasinier();
    wait(NULL);
    wait(NULL);

    Detruire_semaphores();
    Detruire_files_messages();
    Detruire_tampon_et_cpt();
    Detruire_tube();

    printf("[main] Fin du programme, ressources detruites.\n");
    return EXIT_SUCCESS;
}
