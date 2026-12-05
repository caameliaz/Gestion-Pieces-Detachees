#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <sys/wait.h>

// var globales 
#define N   20
#define Nv   4
#define Np   5
#define M    3
#define FICH "Fich"

//ocmmande 
typedef struct {            
    int num_client;
    int type_v;
    int num_piece;
} commande_t;

//message
typedef struct {            /* message de Qcmd */
    long       mtype;       /* mettre 1 */
    commande_t cmd;
} message_t;
#define TAILLE_MSG  sizeof(commande_t)

// memoire partagee tampon 
typedef struct {          
    int Tv[M];
    int cpt;
    int q;
} tampon_t;

#define NB_SEM  3

// les semaphprs
enum { nvide = 0, mutex = 1, mutexf = 2 };  

// noms des ressources qd elles sont créees 
int       semid;
int       Qcmd;
int       shmid;
tampon_t *tampon;
int       tube[2];


// creer et detr p et v 
union semun {                       
    int              val;
    struct semid_ds *buf;
    unsigned short  *array;
};


void Creer_et_initialiser_semaphores(void)
{
    union semun arg;//boite pour lappel des mutex 

    semid = semget(IPC_PRIVATE, NB_SEM, IPC_CREAT | 0666);
    // si ca flop on affiche erreur et stop 
    if (semid == -1) { perror("semget"); exit(1); }
// rend numero semid , ou -1 si erreeur 
    arg.val = M; //met val m dasn sem nvide                                 
    if (semctl(semid, nvide, SETVAL, arg) == -1)  { perror("semctl nvide");  exit(1); }
    arg.val = 1;//pour mutex et mutexf
    if (semctl(semid, mutex, SETVAL, arg) == -1)  { perror("semctl mutex");  exit(1); }
    if (semctl(semid, mutexf, SETVAL, arg) == -1) { perror("semctl mutexf"); exit(1); }
}

void Creer_files_messages(void)
{
    //cree boite aux lettres , rend son num 
    Qcmd = msgget(IPC_PRIVATE, IPC_CREAT | 0666);
    if (Qcmd == -1) { perror("msgget"); exit(1); }
}

void Creer_et_attacher_tampon_et_cpt(void)
{
    shmid = shmget(IPC_PRIVATE, sizeof(tampon_t), IPC_CREAT | 0666);
    if (shmid == -1) { perror("shmget"); exit(1); }

    tampon = (tampon_t *)shmat(shmid, NULL, 0);
    if (tampon == (tampon_t *)-1) { perror("shmat"); exit(1); }

    tampon->cpt = 0;
    tampon->q   = 0;
}

void Creer_tube(void)
{
    if (pipe(tube) == -1) { perror("pipe"); exit(1); }
}

void Detruire_semaphores(void)
{
    if (semctl(semid, 0, IPC_RMID) == -1) perror("semctl IPC_RMID");
}

void Detruire_files_messages(void)
{
    if (msgctl(Qcmd, IPC_RMID, NULL) == -1) perror("msgctl IPC_RMID");
}

void Detruire_tampon_et_cpt(void)
{
    if (shmdt(tampon) == -1) perror("shmdt");
    if (shmctl(shmid, IPC_RMID, NULL) == -1) perror("shmctl IPC_RMID");
}

void Detruire_tube(void)
{
    close(tube[0]);
    close(tube[1]);
}


void P(int sem)
{
    struct sembuf op;
    op.sem_num = sem;
    op.sem_op  = -1;
    op.sem_flg = 0;
    if (semop(semid, &op, 1) == -1) { perror("semop P"); exit(1); }
}

void V(int sem)
{
    struct sembuf op;
    op.sem_num = sem;
    op.sem_op  = 1;
    op.sem_flg = 0;
    if (semop(semid, &op, 1) == -1) { perror("semop V"); exit(1); }
}

void envoyer_Qcmd(commande_t mess)
{
    message_t m;
    m.mtype = 1;
    m.cmd   = mess;
    if (msgsnd(Qcmd, &m, TAILLE_MSG, 0) == -1) { perror("msgsnd"); exit(1); }
}

int recu_Qcmd(commande_t *mess)
{
    message_t m;
    if (msgrcv(Qcmd, &m, TAILLE_MSG, 0, IPC_NOWAIT) != -1) {
        *mess = m.cmd;
        return 1;
    }
    if (errno == ENOMSG) return 0;                     /* rien dans la file */
    perror("msgrcv");
    exit(1);
}

void envoyer_tube(commande_t mess)
{
    if (write(tube[1], &mess, sizeof(commande_t)) == -1) { perror("write tube"); exit(1); }
}

int recu_tube(commande_t *mess)
{
    ssize_t r = read(tube[0], mess, sizeof(commande_t));
    if (r == (ssize_t)sizeof(commande_t)) return 1;
    if (r == -1 && errno != EAGAIN) { perror("read tube"); exit(1); }
    return 0;                                          /* rien dans le tube */
}




int Agenerer(void)
{
    return rand() % 2; //garde le reste 0 ou 1 
}


int fin_Fich(FILE *f)
{
    int c = fgetc(f);
    if (c == EOF) return 1;//si il reste plus de cmd 
    ungetc(c, f);   //remet caractere dans fichier                     
    return 0;
}

// prend file et adr ou ranger cmd suiv 
int lire_Fich(FILE *f, commande_t *mess)
{
    return fread(mess, sizeof(commande_t), 1, f) == 1;//lis une cmd et met dans mess 
}

// pause entre les tentative s
void attendre(int delai_ms)
{
    usleep(delai_ms * 1000);
}
// qd ke client sort une commande dun tube 
void Afficher_Satisfaire(commande_t mess)
{
    printf("[Client] client %d, piece %d du vehicule %d satisfait\n",
            mess.num_client, mess.num_piece, mess.type_v);
}

void Client(void)
{
    commande_t mess;
    int   nb_cmd   = 0;     //cpt de commandes en suspens
    int   envoye_f = 0;     //drapeau 
    FILE *f;

    srand(getpid());
    close(tube[1]);                         //ferle une partie ecriture du tube 
    fcntl(tube[0], F_SETFL, O_NONBLOCK);    //lecture du tube non bloquante

    f = fopen(FICH, "rb");
    if (f == NULL) { perror("[Client] fopen Fich"); exit(1); }

    while (!fin_Fich(f) || nb_cmd != 0) {
        if (!fin_Fich(f)) {
            if (Agenerer()) {
                lire_Fich(f, &mess);
                envoyer_Qcmd(mess);
                nb_cmd++;
                printf("[Client] commande envoyee : client %d, vehicule %d, piece %d\n",
                       mess.num_client, mess.type_v, mess.num_piece);
            }
        } else if (envoye_f == 0) {
            mess.type_v = -1;               /* -1 = fin d'envoi des commandes */
            envoyer_Qcmd(mess);
            envoye_f = 1;
            printf("[Client] fin d'envoi des commandes\n");
        }

        if (recu_tube(&mess)) {
            Afficher_Satisfaire(mess);
            nb_cmd--;
        }
    }

    fclose(f);
    exit(0);
}



void Fournisseur(int i)
{
    int delai = 200;                        /* en ms */

    srand(getpid());

    while (!Agenerer()) {
        printf("[Fournisseur %d] vehicule pas encore trouve, je reessaie\n", i);
        attendre(delai);
    }
    printf("[Fournisseur %d] vehicule trouve, j'attends une place\n", i);

    P(nvide);                               /* bloque si le tampon est plein */
    P(mutexf);
    tampon->Tv[tampon->q] = i;
    tampon->q = (tampon->q + 1) % M;
    V(mutexf);

    P(mutex);
    tampon->cpt++;
    V(mutex);

    printf("[Fournisseur %d] vehicule depose dans le tampon\n", i);
    exit(0);
}


/* --- Magasinier --- */

typedef struct maillon {            /* un maillon de Tcmd */
    int num_client, num_piece;
    struct maillon *svt;
} maillon_t;

static maillon_t *Tcmd[Nv];         /* une liste de commandes par vehicule */
static int        Tverif[Nv][Np];   /* nombre d'instances de chaque piece  */

void Enregistrer_cmd(commande_t mess)
{
    maillon_t *m = malloc(sizeof(maillon_t));
    maillon_t *cour = Tcmd[mess.type_v];

    m->num_client = mess.num_client;
    m->num_piece  = mess.num_piece;
    m->svt        = NULL;
    if (cour == NULL) Tcmd[mess.type_v] = m;            /* liste vide */
    else {
        while (cour->svt != NULL) cour = cour->svt;     /* on va a la fin */
        cour->svt = m;
    }
    Tverif[mess.type_v][mess.num_piece]++;
}

int Verifier_vehicule(void)
{
    int v, p, complet;

    for (v = 0; v < Nv; v++) {
        complet = 1;
        for (p = 0; p < Np; p++)
            if (Tverif[v][p] == 0) complet = 0;

        if (complet) {
            for (p = 0; p < Np; p++)        /* -1 sur toute la ligne (pas remise a 0) */
                Tverif[v][p]--;
            return v;
        }
    }
    return -1;
}

void Creer_Fournisseur(int i)
{
    pid_t id;

    fflush(stdout);                         /* evite d'afficher deux fois apres le fork */
    id = fork();
    if (id == -1) { perror("fork Fournisseur"); exit(1); }
    if (id == 0) Fournisseur(i);            /* le fils fait exit(0) ; le pere continue */
}

void Satisfaire_requetes(int type_v)
{
    int tab[Np], p;
    maillon_t *cour = Tcmd[type_v], *prec = NULL, *suiv;

    for (p = 0; p < Np; p++) tab[p] = 1;            /* 1 piece de chaque */

    while (cour != NULL) {
        suiv = cour->svt;
        if (tab[cour->num_piece] == 1) {            /* piece dispo : on satisfait */
            commande_t c = { cour->num_client, type_v, cour->num_piece };
            tab[cour->num_piece] = 0;
            envoyer_tube(c);
            printf("[Magasinier] piece %d du vehicule %d envoyee au client %d\n",
                   c.num_piece, c.type_v, c.num_client);
            if (prec == NULL) Tcmd[type_v] = suiv;  /* on retire le maillon */
            else              prec->svt    = suiv;
            free(cour);
        } else prec = cour;                         /* deja donnee : il reste */
        cour = suiv;
    }
}

void Magasinier(void)
{
    commande_t mess;
    int num_v_atteint = -1;     /* vehicule complet a commander, sinon -1 */
    int type_v;
    int t         = 0;          /* ou on prend les vehicules dans le tampon */
    int fin_cmd_p = 0;          /* le Client a fini d'envoyer */
    int nb_cmd    = 0;          /* vehicules commandes et pas encore livres */

    close(tube[0]);             /* le Magasinier ne fait qu'ecrire */

    do {
        /* partie boite aux lettres */
        if (!fin_cmd_p) {
            if (recu_Qcmd(&mess)) {
                if (mess.type_v != -1) {
                    Enregistrer_cmd(mess);
                    printf("[Magasinier] commande recue : client %d, vehicule %d, piece %d\n",
                           mess.num_client, mess.type_v, mess.num_piece);
                    num_v_atteint = Verifier_vehicule();
                    if (num_v_atteint != -1) {
                        printf("[Magasinier] vehicule %d complet, je cree un fournisseur\n",
                               num_v_atteint);
                        Creer_Fournisseur(mess.type_v);
                        nb_cmd++;
                        num_v_atteint = -1;
                    }
                } else {
                    fin_cmd_p = 1;
                    printf("[Magasinier] le Client a fini d'envoyer\n");
                }
            }
        }

        /* partie quai : y a-t-il un vehicule dans le tampon ? */
        P(mutex);
        if (tampon->cpt != 0) {
            V(mutex);
            type_v = tampon->Tv[t];
            t = (t + 1) % M;
            P(mutex);
            tampon->cpt--;
            V(mutex);
            V(nvide);                       /* une case de libre */
            nb_cmd--;
            printf("[Magasinier] vehicule %d pris dans le tampon\n", type_v);
            Satisfaire_requetes(type_v);
        } else {
            V(mutex);
        }
    } while (!(fin_cmd_p && nb_cmd == 0));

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
