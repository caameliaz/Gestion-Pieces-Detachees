# TODO — TP2 (échéance **8 décembre 2026**)

> 💡 **Pour lire ce fichier mis en forme (et pas en code source) dans VS Code : `Ctrl + Shift + V`**
> (ou l'icône de prévisualisation en haut à droite de l'onglet). Sur GitHub, il s'affiche déjà bien.

À lire avant : [README.md](README.md), [EXPLICATION.md](EXPLICATION.md), [PSEUDO_CODE_PROF.md](PSEUDO_CODE_PROF.md).
Règle : on suit le prof (pseudo-code, noms de fonctions et de variables des slides).

Légende : 🟢 peut démarrer tout de suite · 🔴 doit attendre (la dépendance est indiquée) · ✅ fait

Pour chaque fonction ci-dessous :
- **Prend / rend** : ses paramètres et ce qu'elle retourne (c'est le prototype de la Section 1 de `tp2.c`, qui ne change pas)
- **Dans le magasin** : ce qu'elle représente
- **Fait** : ce qu'elle doit faire, point par point
- **Appelée par / Appelle** : qui l'utilise, et ce qu'elle utilise

---

## Vue d'ensemble : qui attend quoi

```
PHASE 0   Préparation (tous)
             │
             ▼
PHASE 1   ┌─ 1A  IPC (Section 2) ─────────────────┐
(en       ├─ 1B  Utilitaires + Client (Section 3) ┤
parallèle)├─ 1C  Fournisseur (Section 4) ─────────┤
          └─ 1D  Magasinier : fonctions locales ──┘
             │       (écrire en parallèle ; tester en vrai = attendre 1A)
             ▼
PHASE 2   2A  Boucle du Magasinier        (attend 1D)
             │
             ▼
PHASE 3   3A  Client + Magasinier         (attend 1A, 1B, 2A)
             │
             ▼
          3B  + Fournisseurs              (attend 3A et 1C)
             │
             ▼
PHASE 4   Tests finaux
             │
             ▼
PHASE 5   Rendu
```

---

## PHASE 0 — Préparation (tous) · jusqu'au 28 nov

- ✅ Repo, `tp2.c` en 5 sections avec les noms et le pseudo-code du prof
- ✅ Constantes, structures et prototypes de **toutes** les fonctions (Section 1)
- ✅ `main` complet : crée les ressources, `fork` Client puis Magasinier, `wait` ×2, détruit tout
- ✅ `creer_fich.c` (20 commandes du slide 12)
- ✅ `Afficher_Satisfaire` (déjà écrite)
- ✅ Le squelette compile sans warning
- 🟢 Tout le monde clone le repo, lit les 3 docs et compile le squelette
- 🟢 Se répartir les tâches 1A, 1B, 1C, 1D
- 🟢 Générer `Fich` : `gcc creer_fich.c -o creer_fich && ./creer_fich`

---

## PHASE 1 — Tâches parallèles · du 28 nov au 1er déc

Les 4 tâches sont **indépendantes** : on peut toutes les écrire en même temps, chacune dans sa section de `tp2.c`.
Seuls les tests « en vrai » demandent que 1A soit finie.

---

### 🟢 1A — IPC et synchronisation (Section 2 de `tp2.c`)

> **Dans le magasin :** on installe la boîte aux lettres, le tuyau, le quai de livraison et les feux rouges, et on sait les démonter à la fermeture.
> C'est la tâche dont les autres dépendent pour **tester**. **Seul ce bloc de code appelle `semget`, `msgget`, `shmget`, `pipe`...**
> Variables globales utilisées (déclarées en Section 1) : `semid`, `Qcmd`, `shmid`, `tampon`, `tube[2]`.

**`void Creer_et_initialiser_semaphores(void)`**
- *Dans le magasin :* installer les 3 feux rouges au quai.
- Fait : `semid = semget(IPC_PRIVATE, NB_SEM, IPC_CREAT | 0666)` ; puis `semctl(..., SETVAL, ...)` : `nvide` = **M**, `mutex` = 1, `mutexf` = 1.
- Appelée par : `main`. Appelle : `semget`, `semctl`.
- Piège : sous Linux, il faut déclarer soi-même `union semun { int val; ... }` pour `semctl`. Tester les retours (`-1` → `perror` + `exit`).

**`void Creer_files_messages(void)`**
- *Dans le magasin :* installer la boîte aux lettres `Qcmd`.
- Fait : `Qcmd = msgget(IPC_PRIVATE, IPC_CREAT | 0666)`.

**`void Creer_et_attacher_tampon_et_cpt(void)`**
- *Dans le magasin :* construire le quai de 3 places avec son tableau d'affichage `cpt`.
- Fait : `shmid = shmget(IPC_PRIVATE, sizeof(tampon_t), IPC_CREAT | 0666)` ; `tampon = shmat(shmid, NULL, 0)` ; puis `tampon->cpt = 0` et `tampon->q = 0`.
- Après ça, tout processus créé par `fork` voit `tampon->Tv[]`, `tampon->cpt` et `tampon->q`.

**`void Creer_tube(void)`**
- *Dans le magasin :* poser le tuyau Magasinier → Client.
- Fait : `pipe(tube)`. `tube[0]` = bout de lecture, `tube[1]` = bout d'écriture.

**`void Detruire_semaphores(void)`, `Detruire_files_messages(void)`, `Detruire_tampon_et_cpt(void)`, `Detruire_tube(void)`**
- *Dans le magasin :* tout démonter à la fermeture.
- Fait : `semctl(semid, 0, IPC_RMID)` / `msgctl(Qcmd, IPC_RMID, NULL)` / `shmdt(tampon)` puis `shmctl(shmid, IPC_RMID, NULL)` / `close(tube[0])` et `close(tube[1])`.
- Appelées par : `main`, à la fin. Sans elles, les ressources restent dans le système.

**`void P(int sem)`**
- *Dans le magasin :* « je prends un jeton au feu rouge `sem` ; s'il n'y en a plus, j'attends ».
- Prend : le numéro du sémaphore (`nvide`, `mutex` ou `mutexf`). Rend : rien.
- Fait : `struct sembuf op = { sem, -1, 0 }; semop(semid, &op, 1);`
- Appelée par : Fournisseur, Magasinier.

**`void V(int sem)`**
- *Dans le magasin :* « je rends un jeton ».
- Fait : pareil que `P` avec `+1`.

**`void envoyer_Qcmd(commande_t mess)`**
- *Dans le magasin :* le Client glisse une commande dans la boîte aux lettres.
- Prend : une commande (3 entiers). Rend : rien.
- Fait : remplir un `message_t m` avec `m.mtype = 1` et `m.cmd = mess`, puis `msgsnd(Qcmd, &m, TAILLE_MSG, 0)`.
- Appelée par : Client (commande normale, et le `-1` de fin).

**`int recu_Qcmd(commande_t *mess)`**
- *Dans le magasin :* le Magasinier jette un œil à la boîte aux lettres **sans attendre devant**.
- Prend : l'adresse où ranger la commande. Rend : **1** s'il y avait une commande (rangée dans `*mess`), **0** sinon.
- Fait : `msgrcv(Qcmd, &m, TAILLE_MSG, 0, IPC_NOWAIT)`. Retour `!= -1` → `*mess = m.cmd` et `return 1`. Retour `-1` avec `errno == ENOMSG` → `return 0`. Autre erreur → `perror` + `exit`.
- Appelée par : Magasinier.
- **Piège : `IPC_NOWAIT` est obligatoire.** Sinon le Magasinier se bloque et ne surveille plus le tampon.

**`void envoyer_tube(commande_t mess)`**
- *Dans le magasin :* le Magasinier glisse une pièce dans le tuyau, vers le client.
- Fait : `write(tube[1], &mess, sizeof(commande_t))`.
- Appelée par : `Satisfaire_requetes` (Magasinier).

**`int recu_tube(commande_t *mess)`**
- *Dans le magasin :* le Client regarde dans le tuyau **sans attendre**.
- Rend : **1** si une pièce est arrivée (rangée dans `*mess`), **0** sinon.
- Fait : `read(tube[0], mess, sizeof(commande_t))`. Retour égal à `sizeof(commande_t)` → `return 1`. Retour `-1` avec `errno == EAGAIN` → `return 0`.
- Appelée par : Client. Elle suppose que le Client a mis `tube[0]` en `O_NONBLOCK` (c'est la tâche 1B).

**Fait quand :** un petit `main` de test appelle les 4 `Creer_*` puis les 4 `Detruire_*`, et `ipcs` n'affiche plus rien.

---

### 🟢 1B — Utilitaires + Client (Section 3 de `tp2.c`)

> **Dans le magasin :** les petits outils de tout le monde (pile ou face, lire le carnet, faire une pause), puis le rôle du client.
> **À faire en premier : les 4 petites fonctions utilitaires** (10 minutes), parce que 1C (Fournisseur) en a besoin.

**`int Agenerer(void)`**
- *Dans le magasin :* un pile ou face.
- Rend : **0 ou 1** au hasard. Fait : `rand() % 2`.
- Appelée par : Client (« j'envoie ce tour-ci ? »), Fournisseur (« j'ai trouvé le véhicule ? »).
- **Piège :** chaque processus doit faire `srand(getpid())` **une fois au début**, sinon les processus créés par `fork` tirent exactement les mêmes « hasards ».

**`int fin_Fich(FILE *f)`**
- *Dans le magasin :* « reste-t-il des commandes dans le carnet ? »
- Rend : **1** si on est à la fin de `Fich`, **0** sinon.
- Fait : `c = fgetc(f)` ; si `c == EOF` → `return 1` ; sinon `ungetc(c, f)` pour remettre le caractère, puis `return 0`.

**`int lire_Fich(FILE *f, commande_t *mess)`**
- *Dans le magasin :* lire la ligne suivante du carnet.
- Rend : 1 si une commande a été lue. Fait : `fread(mess, sizeof(commande_t), 1, f) == 1`.

**`void attendre(int delai_ms)`**
- *Dans le magasin :* une petite pause.
- Fait : `usleep(delai_ms * 1000)`.

**`void Afficher_Satisfaire(commande_t mess)`** — ✅ déjà écrite : affiche « client X, pièce Y du véhicule Z satisfait ».

**`void Client(void)`** — voir le pseudo-code du prof ([PSEUDO_CODE_PROF.md](PSEUDO_CODE_PROF.md)) et la structure `Client` du slide.
- *Dans le magasin :* le Client représente les 20 clients. Il feuillette le carnet `Fich`, et à chaque tour : (1) pile ou face pour décider d'envoyer la prochaine commande dans la boîte aux lettres ; (2) un coup d'œil dans le tuyau pour voir si une pièce est revenue.
- Variables locales : `commande_t mess`, `int nb_cmd = 0` (commandes envoyées dont la pièce n'est pas revenue), `int envoye_f = 0` (message de fin déjà envoyé ?), `FILE *f`.
- Fait, dans l'ordre :
  1. `srand(getpid())`
  2. `close(tube[1])` : le Client ne fait que **lire** le tube
  3. `fcntl(tube[0], F_SETFL, O_NONBLOCK)` : lecture non bloquante
  4. `f = fopen(FICH, "rb")`
  5. Boucle **tant que** `non fin_Fich(f)` **ou** `nb_cmd != 0` :
     - si `non fin_Fich(f)` : si `Agenerer()` → `lire_Fich(f, &mess)`, `envoyer_Qcmd(mess)`, **`nb_cmd++`** (le prof : « quand j'envoie la commande, plus un ») ;
     - sinon (le fichier est fini) : si `envoye_f == 0` → `mess.type_v = -1`, `envoyer_Qcmd(mess)`, `envoye_f = 1` (message « j'ai fini d'envoyer », **une seule fois**) ;
     - si `recu_tube(&mess)` → `Afficher_Satisfaire(mess)` et **`nb_cmd--`**.
  6. `fclose(f)` puis `exit(0)`
- Appelée par : `main` (dans le premier `fork`). Appelle : `Agenerer`, `fin_Fich`, `lire_Fich`, `envoyer_Qcmd`, `recu_tube`, `Afficher_Satisfaire`.
- Le Client **n'enregistre rien localement** : il affiche seulement.
- `printf` à ajouter : commande envoyée (client, véhicule, pièce), fin d'envoi, « satisfait ».
- 🔴 **Test réel :** attend 1A (il faut `Qcmd` et le tube). En attendant, tester `fin_Fich`/`lire_Fich` en lisant `Fich` et en affichant les 20 lignes.

**Fait quand :** avec `Qcmd` et le tube créés, le Client envoie les 20 commandes (au hasard dans le temps), puis un message `type_v = -1`.

---

### 🟢 1C — Fournisseur (Section 4 de `tp2.c`)

> **Dans le magasin :** un livreur. Il est créé pour **un seul véhicule**. Il le cherche, le pose sur le quai, et s'en va.

**`void Fournisseur(int i)`**
- Prend : `i` = **numéro du véhicule commandé** (0 à 3). Rend : rien (finit par `exit(0)`).
- *Dans le magasin :* le livreur cherche le véhicule `i` (quelques tentatives), attend une place libre au quai, pose le véhicule, met à jour le tableau d'affichage, repart.
- Variable locale : `delai` (valeur de votre choix : quelques centaines de ms, le prof écrit `Delai := ...`).
- Fait, dans l'ordre (slide du Fournisseur) :
  1. `srand(getpid())`
  2. **Tant que** `non Agenerer()` : `printf("tentative ratée")` puis `attendre(delai)`
  3. `P(nvide)` : attendre une case libre dans le tampon. **S'il n'y en a pas (3 véhicules déjà posés), le fournisseur reste bloqué ici : c'est voulu.**
  4. `P(mutexf)` ; `tampon->Tv[tampon->q] = i` ; `tampon->q = (tampon->q + 1) % M` ; `V(mutexf)` (un seul fournisseur à la fois écrit dans le tampon)
  5. `P(mutex)` ; `tampon->cpt++` ; `V(mutex)` (le tableau d'affichage `cpt` annonce un véhicule de plus)
  6. `printf("véhicule i déposé")` puis `exit(0)` (« mission accomplie »)
- Appelée par : `Creer_Fournisseur` (tâche 1D), dans le processus fils. Appelle : `Agenerer`, `attendre`, `P`, `V`.
- **Piège :** ne pas oublier `exit(0)` : sinon le fils continuerait la boucle du Magasinier.
- 🔴 **Test réel :** attend 1A (sémaphores et tampon) et les utilitaires de 1B. Test : sans Magasinier, lancer 4 fournisseurs d'affilée (`Fournisseur(0)` à `Fournisseur(3)` dans 4 `fork`). Les 3 premiers déposent, **le 4ᵉ reste bloqué** sur `P(nvide)`.

**Fait quand :** les 3 premiers fournisseurs finissent et le 4ᵉ attend, avec des `printf` clairs.

---

### 🟢 1D — Magasinier : structures et fonctions locales (Section 5 de `tp2.c`)

> **Dans le magasin :** le carnet du magasinier. Il n'a aucun stock, il note qui veut quoi et repère quand un véhicule entier est commandé.
> Ces fonctions n'utilisent **aucune** ressource IPC sauf `Satisfaire_requetes` (tube) et `Creer_Fournisseur` (fork) : elles se testent seules.

**Structures locales (déjà déclarées, à vous de les utiliser)**
- `matrice[Nv][Np]` : `matrice[v][p] = 1` si la pièce `p` du véhicule `v` a été commandée. Au départ : tout à 0.
- `liste[Nv][Np]` et `nb_liste[Nv]` : pour chaque type de véhicule, les commandes `(num_client, num_piece)` **dans l'ordre d'arrivée**. C'est notre choix d'implémentation : le prof exige seulement l'ordre d'arrivée.

**`void Enregistrer_cmd(commande_t mess)`**
- *Dans le magasin :* le magasinier note la commande dans son carnet.
- Fait : `matrice[mess.type_v][mess.num_piece] = 1` ; puis il range `mess` à la suite de `liste[mess.type_v]` (à l'indice `nb_liste[mess.type_v]`, puis `nb_liste[mess.type_v]++`).
- Appelée par : `Magasinier`. Appelle : rien.

**`int Verifier_vehicule(void)`**
- *Dans le magasin :* « un véhicule entier est-il maintenant commandé ? »
- Rend : le **numéro du véhicule complet**, ou **-1** s'il n'y en a pas.
- Fait : parcourt les lignes de `matrice`. Si une ligne est **entièrement à 1** : la remet à 0 (« lancer commande du véhicule 0 » : slide des structures locales) et retourne son numéro. Sinon retourne -1.
- Appelée par : `Magasinier`, juste après `Enregistrer_cmd`.

**`void Creer_Fournisseur(int i)`** (le « Créer(Fournisseur(...)) » du prof)
- Prend : `i` = numéro du véhicule à commander.
- *Dans le magasin :* le magasinier appelle un livreur et **ne l'attend pas**.
- Fait : `fork()` ; dans le **fils** : `Fournisseur(i)` (qui fait `exit(0)`). Le **père** continue immédiatement.
- Appelée par : `Magasinier`. Appelle : `fork`, `Fournisseur`.

**`void Satisfaire_requetes(int type_v)`**
- Prend : le type de véhicule qui vient d'être livré.
- *Dans le magasin :* le magasinier démonte le véhicule et envoie chacune des 5 pièces à son client, **dans l'ordre où les clients ont commandé**.
- Fait : pour `k` de 0 à `Np-1` : prépare `(liste[type_v][k].num_client, type_v, liste[type_v][k].num_piece)` et appelle `envoyer_tube(...)` ; `printf` des pièces envoyées. Puis `nb_liste[type_v] = 0` (la liste est vidée).
- Appelée par : `Magasinier` (boucle). Appelle : `envoyer_tube` (tâche 1A).

- **Test sans IPC :** un petit `main` de test qui appelle `Enregistrer_cmd` avec les 20 commandes de `Fich` écrites en dur, dans l'ordre, et affiche ce que rend `Verifier_vehicule` après chacune. Attendu : **-1** sauf après la commande du client **6** (→ 0), **11** (→ 1), **15** (→ 2), **19** (→ 3).

**Fait quand :** le test donne exactement 0, 1, 2, 3 aux clients 6, 11, 15 et 19, et que `Satisfaire_requetes` envoie les 5 pièces d'un type dans l'ordre d'arrivée.

---

## PHASE 2 — Boucle du Magasinier · du 1er au 3 déc

### 🔴 2A — `Magasinier()` (attend 1D ; pour le tester en vrai, attend aussi 1A)

**`void Magasinier(void)`**
- *Dans le magasin :* le magasinier fait la boucle de sa journée. **À chaque tour, deux choses, sans jamais rester planté** : (1) regarder la boîte aux lettres ; (2) regarder le tableau `cpt` pour voir si un véhicule est arrivé au quai.
- Variables locales : `commande_t mess` ; `int num_v_atteint = -1` ; `int type_v` ; `int t = 0` (où il prend les véhicules dans le tampon) ; `int fin_cmd_p = 0` (le Client a fini d'envoyer) ; `int nb_cmd = 0` (véhicules commandés pas encore livrés).
- Fait, dans l'ordre (**copier le pseudo-code du slide**, voir [PSEUDO_CODE_PROF.md](PSEUDO_CODE_PROF.md), section 3) :
  1. `close(tube[0])` : le Magasinier ne fait qu'**écrire** dans le tube
  2. **Répéter** :
     - **Partie « boîte aux lettres »** : si `non fin_cmd_p` et `recu_Qcmd(&mess)` :
       - si `mess.type_v != -1` : `Enregistrer_cmd(mess)` ; `num_v_atteint = Verifier_vehicule()` ; si `num_v_atteint != -1` : `Creer_Fournisseur(mess.type_v)` ; `nb_cmd++` ; `num_v_atteint = -1` (**-1, pas 0**)
       - sinon : `fin_cmd_p = 1`
     - **Partie « quai »** : `P(mutex)` ; si `tampon->cpt != 0` : `V(mutex)` ; `type_v = tampon->Tv[t]` ; `t = (t+1) % M` ; `P(mutex)` ; `tampon->cpt--` ; `V(mutex)` ; `V(nvide)` ; `nb_cmd--` ; `Satisfaire_requetes(type_v)` ; **sinon** `V(mutex)`
  3. **Jusqu'à** `fin_cmd_p` **et** `nb_cmd == 0`
  4. `exit(0)`
- Appelée par : `main` (dans le deuxième `fork`). Appelle : `recu_Qcmd`, `Enregistrer_cmd`, `Verifier_vehicule`, `Creer_Fournisseur`, `P`, `V`, `Satisfaire_requetes`.
- Pourquoi `cpt` ? Pour que le Magasinier **regarde** s'il y a un véhicule sans attendre une livraison : s'il restait bloqué, il ne verrait plus arriver les commandes des clients.
- `printf` à ajouter : commande reçue et enregistrée, véhicule atteint, fournisseur créé, véhicule pris dans le tampon, pièces envoyées dans le tube.
- **Pièges :** `IPC_NOWAIT` (déjà dans `recu_Qcmd`) ; ne pas oublier `V(nvide)` quand il libère une case, sinon le 4ᵉ fournisseur reste bloqué pour toujours ; fournisseurs créés dans l'ordre 0, 1, 2, 3.

**Fait quand :** la boucle suit mot pour mot le slide du prof.

---

## PHASE 3 — Intégration · du 3 au 5 déc

### 🔴 3A — Client + Magasinier seuls (attend 1A, 1B, 2A)
- [ ] Lancer `./tp2` en laissant `Creer_Fournisseur` simuler la livraison (par exemple en déposant directement le numéro du véhicule dans le tampon, sans fork)
- [ ] Vérifier que le Client reçoit des « satisfait » dans l'ordre des véhicules complets

### 🔴 3B — On ajoute les vrais Fournisseurs (attend 3A et 1C)
- [ ] Remettre le vrai `fork` dans `Creer_Fournisseur`
- [ ] Vérifier qu'ils sont créés dans l'ordre 0, 1, 2, 3
- [ ] Vérifier le cas du tampon plein (M=3, 4 fournisseurs) : le 4ᵉ attend puis finit quand le Magasinier libère une case

---

## PHASE 4 — Tests finaux · du 5 au 6 déc (🔴 attend toute la phase 3)

- [ ] 20 messages « satisfait » côté Client
- [ ] Aucun blocage, le programme se termine tout seul
- [ ] `ipcs` vide à la fin (sinon : `ipcrm -a`)
- [ ] Lancé 10 fois de suite (le hasard change l'ordre d'arrivée)
- [ ] L'interface textuelle est claire : chaque `printf` indique **quel processus parle** et **ce qu'il fait** (obligatoire dans l'énoncé)

---

## PHASE 5 — Rendu · 7 et 8 déc (🔴 attend la phase 4)

### Code (🔴 attend la phase 4)
- [ ] Nettoyer les `printf`, retirer les `(void)...` devenus inutiles
- [ ] Relire **point par point par rapport aux slides du prof**
- [ ] Commenter le code : chaque fonction a un commentaire d'une ligne qui dit ce qu'elle fait (en vocabulaire du prof)

### Perfectionner les explications (peut démarrer dès la phase 4, en parallèle des derniers tests)
- [ ] Relire [EXPLICATION.md](EXPLICATION.md) avec le code final sous les yeux : corriger tout ce qui ne correspond plus
  (noms de fonctions, ordre des étapes, `printf` réellement affichés)
- [ ] Ajouter dans [EXPLICATION.md](EXPLICATION.md) **un exemple de sortie réelle** du programme (copier-coller d'une exécution) et l'expliquer ligne par ligne
- [ ] Vérifier que [PSEUDO_CODE_PROF.md](PSEUDO_CODE_PROF.md) et `tp2.c` disent exactement la même chose
- [ ] Mettre à jour le [README.md](README.md) : commandes de compilation et de lancement testées une dernière fois sur une machine propre
- [ ] Faire relire les docs par quelqu'un qui n'a pas codé la partie : s'il ne comprend pas, on réécrit
- [ ] Chaque membre sait expliquer **tout** le projet à l'oral (pas seulement sa partie) : s'entraîner avec le schéma et le « film » de l'exécution
- [ ] Si le prof demande un compte rendu : le tirer de [EXPLICATION.md](EXPLICATION.md) (image du magasin, schéma, film, sémaphores)

### Rendu
- [ ] Rendre avant le **8 décembre 2026**

---

## Points déjà tranchés (inutile de les redemander)

- **`nvide` démarre à M.** `nvide` compte les cases vides du tampon, et au départ il est entièrement vide : il y a donc M cases vides.
  Le pseudo-code du Magasinier écrit `nvide := M`, et la définition du prof (« nombre de cases vides pour les fournisseurs ») donne la même valeur.
  Avec 0, le premier `P(nvide)` d'un fournisseur bloquerait pour toujours, puisque le Magasinier ne fait `V(nvide)` que s'il lit un véhicule dans le tampon.
  Le slide « Paramètres », qui écrit 0, est sans doute une coquille. On code avec M sans attendre la réponse du prof.
- **`mess.type_v` ou `num_v_atteint` pour `Fournisseur(...)` : c'est le même numéro.** `Verifier_vehicule()` est appelé juste après `Enregistrer_cmd(mess)`,
  donc seule la ligne modifiée par cette commande peut être devenue pleine : celle de `mess.type_v`. On suit le slide de la version finale : `Creer_Fournisseur(mess.type_v)`.
  (Écrire `num_v_atteint` donnerait exactement le même résultat.)

## Questions à poser au prof (à faire dès que possible, ça ne bloque pas la phase 1)

- Format du rendu : code seul, ou code + compte rendu ?
- `Créer_et_attacher_tampon_et_cpt` prend `(Tv, cpt)` dans sa définition et `(Tv, cpt, q)` dans le `main`. On met bien `q` en mémoire partagée (« commun à tous les fournisseurs ») ?
