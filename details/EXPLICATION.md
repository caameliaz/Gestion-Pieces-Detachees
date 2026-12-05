# EXPLICATION — Comment fonctionne le projet, étape par étape

> 💡 **Pour lire ce fichier mis en forme (et pas en code source) dans VS Code : `Ctrl + Shift + V`**
> (ou l'icône de prévisualisation en haut à droite de l'onglet). Sur GitHub, il s'affiche déjà bien.

À lire **avant** de coder. Pour la liste des tâches : [TODO.md](TODO.md).

---

## 1. L'image du magasin

On joue un magasin de pièces d'occasion. Chaque morceau de code est un **personnage** ou un **objet**.

Format : *dans le magasin* → **dans le code**

**Les personnages (les processus) :**
- Les clients (20 en réalité, joués par 1 seul processus) → **Client**
- Le magasinier (il n'a aucun stock) → **Magasinier**
- Les livreurs de véhicules (4 en tout, 1 par véhicule commandé) → **Fournisseur**

**Les objets (la communication) :**
- La boîte aux lettres où les clients déposent leur commande → **Qcmd**, une file de messages
- Le tuyau par lequel le magasinier renvoie les pièces → **tube** (pipe)
- Le quai de livraison de 3 places où les fournisseurs posent les véhicules → **Tv**, le tampon (mémoire partagée, `M = 3`)
- Les feux rouges qui évitent que 2 livreurs se percutent au quai → **les sémaphores** `nvide`, `mutex`, `mutexf`
- Le carnet de commandes de tous les clients → le fichier **`Fich`** (20 lignes)

**Les coulisses :**
- Le directeur qui ouvre et ferme le magasin → **`main`**

---

## 2. Les fichiers du repo

Il n'y a que **deux programmes** :

- **`tp2.c`** : tout le TP, dans un seul fichier (comme le prof). Il est découpé en **5 sections**.
- **`creer_fich.c`** : un petit programme à part qui écrit le fichier `Fich` avec les 20 commandes du slide 12.
  On le lance une fois, puis on n'y touche plus.

### Les 5 sections de `tp2.c`

**Section 1 — Constantes, structures, prototypes (deja fait)**
C'est le **contrat de l'équipe**. Elle contient :
- les constantes `N=20`, `Nv=4`, `Np=5`, `M=3` ;
- la structure d'une **commande** : 3 entiers `{num_client, type_v, num_piece}` (c'est le format dans `Fich`, dans `Qcmd` et dans le tube) ;
- la structure d'un **message** de la file : un `long mtype` (obligatoire, mis à 1) suivi des 3 entiers ;
- la structure de la **mémoire partagée** : `{ Tv[M]; cpt; q; }` ;
- les numéros des sémaphores : `nvide`, `mutex`, `mutexf` ;
- les variables globales d'identifiants : `semid`, `Qcmd`, `shmid`, `tampon`, `tube[2]` ;
- les **prototypes de toutes les fonctions** (leur nom et ce qu'elles prennent/rendent).

Pourquoi les prototypes ? Le Magasinier appelle `envoyer_tube(...)` même si la personne A ne l'a pas encore écrite :
le prototype garantit que la fonction existe et a cette forme. **Chacun code donc en même temps, sans attendre les autres.**
Ne modifiez pas cette section sans prévenir.

**Section 2 — Création, destruction, P et V (tache 1A du TODO)**
Toute la plomberie Unix est ici. **Personne d'autre n'appelle `semget`, `msgget`, etc.**

- `Creer_et_initialiser_semaphores()` : un jeu de 3 sémaphores, `nvide=M`, `mutex=1`, `mutexf=1`
- `Creer_files_messages()` : la file `Qcmd`
- `Creer_et_attacher_tampon_et_cpt()` : mémoire partagée, puis `cpt=0` et `q=0`
- `Creer_tube()` : le tube
- `Detruire_semaphores()`, `Detruire_files_messages()`, `Detruire_tampon_et_cpt()`, `Detruire_tube()`
- `P(sem)` / `V(sem)` : « prendre un jeton » (attend s'il n'y en a plus) / « rendre un jeton »
- `envoyer_Qcmd(mess)` / `recu_Qcmd(&mess)` : poster une commande / en lire une **sans bloquer** (rend 1 si reçue, 0 sinon)
- `envoyer_tube(mess)` / `recu_tube(&mess)` : écrire dans le tube / lire **sans bloquer** (1 ou 0)

**Section 3 — Utilitaires et Client (tache 1B du TODO)**
- `Agenerer()` : rend 0 ou 1 au hasard (pile ou face)
- `fin_Fich(f)` : 1 si fin du fichier, 0 sinon (on lit un caractère avec `fgetc`, puis `ungetc` pour le remettre)
- `lire_Fich(f, &mess)` : lit une commande dans `Fich`
- `attendre(delai)` : pause
- `Afficher_Satisfaire(mess)` : affiche « client X, pièce Y du véhicule Z satisfait »
- `Client()` : le processus Client

**Section 4 — Fournisseur (tache 1C du TODO)**
- `Fournisseur(i)` : livre le véhicule numéro `i`

**Section 5 — Magasinier (tache 1D et 2A du TODO)**
- `Enregistrer_cmd(mess)` : ajoute la commande à la fin de la liste `Tcmd[type_v]` et fait +1 dans `Tverif[type_v][num_piece]`
- `Verifier_vehicule()` : cherche une ligne de `Tverif` sans aucun 0 ; si oui, fait -1 sur toute la ligne et rend son numéro, sinon -1
- `Creer_Fournisseur(i)` : `fork()` d'un fournisseur
- `Satisfaire_requetes(type_v)` : `tab[Np]` à 1, parcourt `Tcmd[type_v]` ; pièce encore dispo → envoi dans le tube et maillon retiré, sinon le maillon reste
- `Magasinier()` : la boucle principale

**`main`** (à la fin du fichier) : crée toutes les ressources, `fork` le Client puis le Magasinier, `wait` deux fois, détruit tout.

---

## 3. Le film : comment ça se passe, étape par étape

### Ouverture du magasin
1. **`main`** crée l'équipement : sémaphores, `Qcmd`, mémoire partagée (`Tv`, `cpt`, `q`), tube.
2. `main` lance (fork) le **Client**, puis le **Magasinier**.
3. `main` attend (`wait`) la fin des deux.

> Pourquoi créer **avant** les `fork` ? Un fils hérite des variables de son père. Client et Magasinier connaissent
> donc déjà `semid`, `Qcmd`, `tampon` et `tube` sans rien se transmettre.

### La journée
4. **Le Client** ouvre `Fich`. À chaque tour de boucle, il tire à pile ou face (`Agenerer()`) :
   - **pile** : il lit la commande suivante, l'envoie dans `Qcmd`, et fait `nb_cmd++` ;
   - **face** : il n'envoie rien ce tour-ci.
   Dans les deux cas, il **regarde dans le tube** si une pièce est revenue, sans attendre.
5. **Le Magasinier** regarde `Qcmd` **sans attendre**. S'il y a une commande :
   - il la note (`Enregistrer_cmd`) : il ajoute la commande à la liste `Tcmd` du véhicule et compte +1 pour cette pièce dans `Tverif` ;
   - il vérifie si **les 5 pièces d'un même véhicule** sont commandées (`Verifier_vehicule`) : si oui, -1 sur toute la ligne de `Tverif`.
6. **Un véhicule est complet** (par exemple le 0, quand arrive la commande du client 6). Le Magasinier crée un **Fournisseur** pour ce
   véhicule (`Creer_Fournisseur`) et **ne l'attend pas** : il continue à lire les commandes.
7. **Le Fournisseur** fait quelques tentatives (au hasard), puis :
   - `P(nvide)` : attend une case libre dans le tampon. **S'il n'y en a plus (tampon plein), il patiente.** Le 4ᵉ fournisseur peut tomber là-dessus ; c'est voulu ;
   - `P(mutexf)`, écrit `Tv[q] = i`, avance `q`, `V(mutexf)` : un seul fournisseur à la fois écrit ;
   - `P(mutex)`, `cpt++`, `V(mutex)` ;
   - `exit(0)` : mission accomplie.
8. **Le Magasinier**, à chaque tour, regarde `cpt` : « y a-t-il un véhicule dans le tampon ? »
   - **non** : il retourne lire `Qcmd` ;
   - **oui** : il lit `Tv[t]`, avance `t`, fait `cpt--` puis `V(nvide)` (la case est libre), puis **démonte le véhicule** (`Satisfaire_requetes`) : il parcourt la liste `Tcmd` dans l'ordre d'arrivée et donne chaque pièce au premier client qui l'a demandée (envoi dans le tube, maillon retiré). Un client qui demande une pièce déjà donnée reste dans la liste pour le prochain véhicule.
9. **Le Client** lit les pièces dans le tube et affiche « client X satisfait ».

> Pourquoi `cpt` ? Le Magasinier ne doit **jamais rester bloqué à attendre une livraison** : il doit continuer à recevoir les commandes en même temps.
> Avec `cpt`, il regarde s'il y a quelque chose **sans se bloquer**.

### Fermeture
10. Quand `Fich` est fini, le Client envoie **une seule fois** une commande spéciale avec `type_v = -1` : « j'ai fini d'envoyer ».
11. Le Magasinier voit ce `-1` (`fin_cmd_p = 1`). Quand **tous** les véhicules commandés ont été livrés (`nb_cmd = 0`), il s'arrête.
12. Le Client s'arrête quand tout est envoyé **et** que tout est revenu (`nb_cmd = 0`).
13. `main` voit que les deux ont fini, **détruit toutes les ressources** et ferme.

### Avec les vraies données de `Fich`
- Véhicule 0 complet quand arrive le client **6** (pièces des clients 0, 1, 2, 5, 6)
- Véhicule 1 complet au client **11** (clients 3, 7, 8, 9, 11)
- Véhicule 2 complet au client **15** (clients 4, 10, 12, 13, 15)
- Véhicule 3 complet au client **19** (clients 14, 16, 17, 18, 19)

Les fournisseurs sont donc créés dans l'ordre **0, 1, 2, 3**, et à la fin on a **20 messages « satisfait »**.

---

## 4. Les trois moyens de communication

- **File de messages `Qcmd`** — Client → Magasinier. Une boîte aux lettres : on dépose, l'autre récupère dans l'ordre. Fonctions Unix : `msgget`, `msgsnd`, `msgrcv`, `msgctl`.
- **tube** — Magasinier → Client. Un tuyau à sens unique. Fonctions : `pipe`, `write`, `read`, `close`.
- **Mémoire partagée** — Fournisseurs ↔ Magasinier. Le tampon de 3 cases que tout le monde voit. Fonctions : `shmget`, `shmat`, `shmdt`, `shmctl`.

### Les 3 sémaphores et `cpt`
- **`nvide`** (départ **M = 3**) : compte les cases libres du tampon. Un fournisseur en prend une avant de déposer, sinon il attend.
- **`mutexf`** (départ 1) : un seul fournisseur écrit dans le tampon à la fois.
- **`mutex`** (départ 1) : protège `cpt` (modifié par les fournisseurs en +1 et par le Magasinier en −1).
- **`cpt`** (départ 0, **pas un sémaphore**) : nombre de véhicules dans le tampon. Le Magasinier le **regarde** sans attendre.

---

## 5. Compiler, lancer et tester

Toutes les commandes se tapent dans le terminal **Ubuntu (WSL)**, dans le dossier du projet : `cd ~/tp/Projet2`.
(Dans VS Code : `Ctrl + ù` ou menu Terminal → Nouveau terminal ; si c'est un PowerShell, choisis « Ubuntu (WSL) » avec la flèche ▾ à côté du `+`.)

### Les 3 commandes de base

```bash
gcc creer_fich.c -o creer_fich && ./creer_fich      # 1) génère le fichier Fich (à faire une fois)
gcc -Wall -Wextra -g tp2.c -o tp2                   # 2) compile le programme
./tp2                                               # 3) lance le programme
```

- `-Wall -Wextra` affiche tous les avertissements : **un avertissement est souvent un vrai bug, ne l'ignore pas**.
- `-g` ajoute les infos de débogage (pour `gdb`).
- `./tp2` doit être lancé **dans le dossier où se trouve `Fich`**, sinon le Client ne trouve pas le fichier.
- Tu dois recompiler (commande 2) **à chaque modification** de `tp2.c`.

### Vérifier qu'il ne reste rien dans le système

```bash
ipcs          # liste les ressources IPC : après une exécution correcte, les 3 listes (Message Queues,
              # Shared Memory, Semaphore Arrays) doivent être VIDES
ipcrm -a      # si le programme a planté ou a été arrêté : supprime les ressources oubliées
```

> Quand on arrête un programme avec `Ctrl + C`, les ressources IPC **restent** dans le système. Fais toujours `ipcrm -a` après,
> sinon le prochain lancement peut se comporter bizarrement.

### Si le programme se bloque

```bash
timeout 30 ./tp2      # le programme est arrêté automatiquement au bout de 30 s
ipcrm -a              # puis on nettoie
```

Un blocage vient presque toujours d'un `P(...)` qui n'a jamais son `V(...)`, ou d'une lecture qui n'est pas non bloquante.
Pour voir les processus encore en vie : `ps aux | grep tp2`, puis `pkill tp2` pour les arrêter.

### Les tests de la phase 4

```bash
./tp2 | tee sortie.txt                      # affiche ET garde la sortie dans sortie.txt
grep -c "satisfait" sortie.txt              # doit afficher 20 (si aucun autre printf ne contient ce mot)
grep -i "fournisseur" sortie.txt            # voir l'ordre de création : 0, 1, 2, 3
ipcs                                        # doit être vide

for i in 1 2 3 4 5 6 7 8 9 10; do           # le lancer 10 fois : le hasard change le déroulement
    timeout 60 ./tp2 | grep -c "satisfait"  # chaque ligne doit afficher 20
done
```

`sortie.txt` est un fichier de test : ne le mets pas sur git.

### Tester une partie seule (phase 1)

Chaque tâche se teste avec **un petit fichier de test à part** : copie `tp2.c` en `test_1a.c` (par exemple), remplace le `main` par
un `main` de test, et compile-le : `gcc -Wall -Wextra -g test_1a.c -o test_1a && ./test_1a`. Exemples de `main` de test :

- **1A (IPC)** : appeler les 4 `Creer_*` puis les 4 `Detruire_*` ; ensuite `ipcs` doit être vide.
- **1B (Client)** : créer `Qcmd` et le tube, lancer `Client()`, puis lire à la main `Qcmd` pour voir les 20 commandes et le `-1` de fin.
- **1C (Fournisseur)** : créer les sémaphores et le tampon, faire 4 `fork` qui appellent `Fournisseur(0)` à `Fournisseur(3)` : les 3 premiers
  déposent, le 4ᵉ reste bloqué (c'est voulu, `Ctrl + C` puis `ipcrm -a`).
- **1D (Magasinier, sans IPC)** : appeler `Enregistrer_cmd` avec les 20 commandes de `Fich` écrites en dur et afficher ce que rend
  `Verifier_vehicule` : **-1** sauf après les clients **6** (→ 0), **11** (→ 1), **15** (→ 2) et **19** (→ 3).

Les fichiers `test_*.c`, `tp2`, `creer_fich` et `Fich` sont des fichiers générés ou de test : ne les commitez pas
(les 3 derniers sont déjà dans le `.gitignore`).

### Déboguer

- Ajouter des `printf` avec le **nom du processus** devant : `printf("[Magasinier] ...\n")`, comme ça on sait qui parle.
- `gdb ./tp2` pour un plantage (`segmentation fault`). Pense à compiler avec `-g`.
- `strace -f ./tp2` montre tous les appels système (`semop`, `msgrcv`...) de **tous** les processus : utile pour voir où ça bloque.

---

## 6. Lexique

- **Processus** : un programme qui tourne ; plusieurs tournent en même temps.
- **`fork()`** : crée une copie du processus. Le fils reçoit 0, le père reçoit le numéro du fils.
- **IPC** : les moyens de communication entre processus (file, tube, mémoire partagée, sémaphores).
- **Bloquant / non bloquant** : bloquant = on attend jusqu'à ce que ça arrive ; non bloquant = on regarde, et si rien n'est là on continue.
- **Sémaphore** : un compteur sécurisé. `P` = prendre (attend si 0), `V` = rendre.
- **Tampon** : petite zone de stockage entre celui qui produit (Fournisseur) et celui qui consomme (Magasinier).
- **Prototype** : la ligne qui annonce une fonction (nom, paramètres, type rendu), placée avant son code.
- **`ipcs` / `ipcrm`** : lister / supprimer les ressources IPC du système.
