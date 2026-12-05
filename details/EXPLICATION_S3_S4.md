# Sections 3 et 4 : Client et Fournisseur, expliqués simplement

> Pour lire ce fichier mis en forme dans VS Code : `Ctrl+Shift+V`.
> Code concerné : [tp2.c](tp2.c), lignes 185 à 286.

Pour chaque fonction : **ce qu'elle prend**, **ce qu'elle rend**, **ce qu'elle fait**, **pourquoi**.

---

## 0. Ce qu'il faut avoir en tête avant tout

Il y a **3 façons de se passer des informations** entre processus. Chacune est une « boîte » :

```
Client ──(Qcmd : boîte aux lettres)──► Magasinier
Client ◄──(tube : tuyau à sens unique)── Magasinier
Fournisseur ──(tampon : étagère de 3 cases)──► Magasinier
```

- **Qcmd** = la boîte aux lettres où le Client dépose ses commandes. Le Magasinier la relève.
- **tube** = un tuyau. Le Magasinier y glisse « la pièce de la commande X est prête ». Le Client la voit sortir de l'autre côté.
- **tampon** = une étagère de **M = 3 cases**. Le Fournisseur y pose le numéro du véhicule qu'il a trouvé. Le Magasinier vient le prendre.

**Le Fournisseur n'utilise PAS de messages.** Il ne parle ni à Qcmd ni au tube. Il ne parle jamais au Client : il parle seulement au Magasinier, **à travers le tampon**.
C'est ça, la phrase du prof : *« créé par le Magasinier, ne parle jamais au Client, parle au Magasinier via le tampon, bloqué sinon »*.

Les messages (Qcmd) ne concernent que le **Client** et le **Magasinier**.

### Une commande, c'est quoi ?

C'est 3 nombres, rangés dans une structure `commande_t` :

```c
num_client   // qui commande      (0 à 19)
type_v       // quel véhicule     (0 à 3)
num_piece    // quelle pièce      (0 à 4)
```

Dans le code, la variable `mess` (pour « message ») est **une commande**. Le nom `mess` est juste un nom, comme `x`.
`commande_t mess;` veut dire : « je me crée une variable qui contient une commande ».

---

# SECTION 3 : utilitaires + Client

« Utilitaires » = **petits outils** dont le Client (et le Fournisseur) ont besoin. Ce ne sont pas des processus, juste des fonctions pratiques.

---

## `Agenerer()` : pile ou face

| | |
|---|---|
| Prend | rien |
| Rend | 0 ou 1, au hasard |
| Fait | `rand() % 2` : un nombre aléatoire, divisé par 2, on garde le reste (0 ou 1) |

**Pourquoi ?** Pour **simuler le hasard**.
- Dans le **Client** : « est-ce que j'envoie une commande à ce tour ? » (1 = oui, 0 = pas cette fois).
- Dans le **Fournisseur** : « est-ce que j'ai trouvé le véhicule ? » (1 = oui, 0 = pas encore).

Le nom `Agenerer` vient du prof : ça veut dire « **A**-t-il **généré** ? », donc « le hasard a-t-il dit oui ? ».

---

## `fin_Fich(f)` : est-ce qu'on a fini de lire le fichier ?

| | |
|---|---|
| Prend | le fichier `f` |
| Rend | **1** si le fichier est fini, **0** s'il reste des commandes |

**Le problème :** pour savoir s'il reste quelque chose à lire, il faut essayer de lire. Mais si on lit, on « consomme » le caractère. Et ensuite la vraie lecture de la commande serait décalée.

**La solution, en 3 gestes :**
1. `fgetc(f)` : je lis **un** caractère.
2. Si c'est `EOF` (= « End Of File », plus rien) → je rends **1** (fini).
3. Sinon → `ungetc(c, f)` : **je remets le caractère dans le fichier**, comme si je n'avais jamais lu. Je rends **0** (il reste des commandes).

**L'image :** tu soulèves la première page d'un livre pour voir s'il reste des pages, puis tu la reposes. Tu as regardé, tu n'as rien changé.

---

## `lire_Fich(f, mess)` : lire la commande suivante

| | |
|---|---|
| Prend | le fichier `f` + l'**adresse** de la variable où ranger la commande |
| Rend | 1 si une commande a bien été lue |
| Fait | lit la commande suivante dans le fichier et la range dans `mess` |

Comment ça marche :
- `Fich` a été écrit par `creer_fich.c` en **binaire** : chaque commande = 3 entiers = 12 octets, l'une derrière l'autre.
- `fread(mess, sizeof(commande_t), 1, f)` veut dire : « lis **1 bloc** de la taille d'une commande (12 octets) et mets-le dans `mess` ».
- `fread` rend le nombre de blocs lus. Si c'est 1, c'est réussi. D'où `== 1`.

**Pourquoi une adresse (`commande_t *mess`) ?** Une fonction qui reçoit une simple variable travaille sur une **copie** : l'original n'est pas modifié. Pour que la fonction **remplisse ta variable**, il faut lui donner son adresse (« voilà où ranger »). C'est pour ça que l'appel s'écrit `lire_Fich(f, &mess)`. Le `&` veut dire « l'adresse de ».

Le fichier garde en mémoire **où il en est** : chaque `fread` avance. Le prochain appel lit donc la commande d'après.

---

## `attendre(delai_ms)` : une pause

| | |
|---|---|
| Prend | un nombre de millisecondes |
| Rend | rien |
| Fait | `usleep` : le processus dort ce temps-là |

⚠️ **Ne pas confondre** (c'est ce que tu avais mélangé) :

- `attendre` = **juste une pause** de 200 ms entre deux tentatives du Fournisseur pour trouver son véhicule. Aucun rapport avec les sémaphores.
- L'attente du **4ᵉ fournisseur** quand le tampon est plein, c'est `P(nvide)` : c'est un **sémaphore**, pas `attendre`.

---

## `Afficher_Satisfaire(mess)` : écrire « satisfait »

| | |
|---|---|
| Prend | la commande qui vient de revenir |
| Rend | rien |
| Fait | affiche `client X, piece Y du vehicule Z satisfait` |

**À quel moment ?** Chaque fois que le Client **sort une commande du tube** (voir la boucle ci-dessous). Une commande qui sort du tube = « ta pièce est arrivée, on te la donne ». Le Client affiche alors « satisfait ». Il ne garde rien en mémoire.

---

## `Client()` : le processus Client

Le Client est **un seul processus** qui représente les 20 clients. Il fait 2 choses en boucle :
1. **envoyer** des commandes au Magasinier (dans Qcmd),
2. **recevoir** les pièces qui reviennent (par le tube) et afficher « satisfait ».

### Le début : la préparation

```c
commande_t mess;       // une commande, pour lire / recevoir
int nb_cmd   = 0;      // compteur
int envoye_f = 0;      // drapeau
FILE *f;               // le fichier Fich
```

- **`nb_cmd`** = « combien de commandes j'ai **envoyées** dont la pièce n'est **pas encore revenue** ».
  - J'envoie une commande → `nb_cmd + 1`.
  - Une pièce revient → `nb_cmd - 1`.
  - Quand `nb_cmd == 0` : tout ce que j'ai envoyé est revenu. (Au début c'est 0 parce que je n'ai rien envoyé.)
- **`envoye_f`** = un **drapeau** (0 = non, 1 = oui) : « ai-je déjà envoyé le message de **fin** ? ». Il sert à n'envoyer ce message qu'**une seule fois**.

```c
srand(getpid());
```
- `getpid()` = le numéro du processus (chaque processus a le sien).
- `srand(...)` = « initialise le hasard avec ce numéro ».
- **Pourquoi ?** Quand on fait `fork()`, le fils est une copie du père, **y compris le générateur de hasard**. Sans `srand(getpid())`, tous les processus tireraient **les mêmes** pile/face. Avec le numéro de processus, chacun a une suite différente.

```c
close(tube[1]);
fcntl(tube[0], F_SETFL, O_NONBLOCK);
```
- Le tube a **2 bouts** : `tube[0]` pour **lire**, `tube[1]` pour **écrire**.
- Le Client ne fait que lire → il **ferme le bout d'écriture** (`tube[1]`), il n'en a pas besoin.
- `O_NONBLOCK` = **lecture sans attendre** : si le tube est vide, `read` rend tout de suite « rien » au lieu de bloquer.
- **Pourquoi sans attendre ?** Si le Client attendait devant le tube vide, il ne pourrait plus **envoyer** de nouvelles commandes. Le Magasinier attendrait des commandes, le Client attendrait des pièces : **blocage total**. Donc le Client regarde dans le tube, et si c'est vide, il continue son travail.

```c
f = fopen(FICH, "rb");
```
- J'ouvre `Fich` en lecture binaire (`r` = read, `b` = binaire). Si ça rate, on affiche l'erreur et on s'arrête.

### La boucle principale

```c
while (!fin_Fich(f) || nb_cmd != 0) {
```
Se lit : « **tant qu'il reste des commandes à envoyer, OU des pièces qui n'ont pas encore été livrées** ». Le `||` veut dire « ou ». Le Client s'arrête seulement quand les deux sont finis.

À chaque tour, il fait **deux parties** :

**Partie 1 : envoyer**
```c
if (!fin_Fich(f)) {              // il reste des commandes dans le fichier
    if (Agenerer()) {            // pile ou face : est-ce que j'envoie maintenant ?
        lire_Fich(f, &mess);     // je lis la commande suivante
        envoyer_Qcmd(mess);      // je dépose la commande dans la boîte aux lettres
        nb_cmd++;                // une pièce de plus à attendre
    }
} else if (envoye_f == 0) {      // fichier fini ET fin pas encore annoncée
    mess.type_v = -1;            // -1 = fin d'envoi (comme sur le slide)
    envoyer_Qcmd(mess);          // « j'ai fini d'envoyer »
    envoye_f = 1;                // plus jamais
}
```
- Le `-1` est un **code spécial** : « je n'ai plus rien à vous envoyer ». Le Magasinier en a besoin pour savoir quand s'arrêter (il ne peut pas deviner).
- Le Client **ne stocke rien** : il lit une commande dans le fichier et l'envoie tout de suite.

**Partie 2 : recevoir (sans attendre)**
```c
if (recu_tube(&mess)) {          // y a-t-il une pièce qui est revenue ?
    Afficher_Satisfaire(mess);   // oui : j'écris « satisfait »
    nb_cmd--;                    // une pièce de moins à attendre
}
```
- `recu_tube` regarde dans le tube **sans attendre**. Elle rend 1 si une commande est sortie, 0 si le tube était vide.
- « Pièce reçue » = une commande est sortie du tube = **le Magasinier a livré la pièce à ce client**.

### La fin

`fclose(f)` ferme le fichier, `exit(0)` termine le processus (« j'ai bien fini »).

### Petit film (3 tours de boucle)

```
Tour 1 : pile → lit (0,0,0), l'envoie. nb_cmd = 1.   Tube vide → rien.
Tour 2 : face → n'envoie rien.                       Tube vide → rien.
Tour 3 : pile → lit (1,0,1), l'envoie. nb_cmd = 2.   Tube : une pièce sort ! → "satisfait", nb_cmd = 1.
...
Fichier fini → il envoie le -1 (une seule fois), puis attend que nb_cmd retombe à 0.
```

---

# SECTION 4 : Fournisseur

Un **Fournisseur** est créé **par le Magasinier** à chaque fois qu'un véhicule est complet (4 véhicules → 4 Fournisseurs). Son travail : **« trouver » le véhicule, puis le déposer dans le tampon**.

## `Fournisseur(i)`

| | |
|---|---|
| Prend | `i` = le numéro du véhicule qu'on lui demande d'aller chercher |
| Rend | rien (il se termine avec `exit(0)`) |

### Étape 1 : « je cherche le véhicule » (hasard + pause)

```c
int delai = 200;                       // 200 millisecondes entre deux essais
srand(getpid());                       // même raison que pour le Client

while (!Agenerer()) {                  // tant que pile ou face donne 0 = « pas trouvé »
    printf("... vehicule pas encore trouve, je reessaie\n");
    attendre(delai);                   // je fais une pause, puis je réessaie
}
printf("... vehicule trouve, j'attends une place\n");
```

- `!Agenerer()` : le `!` veut dire « pas ». Donc « tant que le hasard répond **non** ».
- **Pourquoi on appelle `Agenerer` ici ?** Pour **simuler le temps qu'il faut pour trouver un véhicule** : parfois c'est tout de suite, parfois il faut plusieurs essais. Sans ça, tous les véhicules arriveraient instantanément et on ne verrait rien de l'attente.
- Quand `Agenerer()` donne 1 → véhicule trouvé, on sort de la boucle.

### Étape 2 : « j'attends une place » : `P(nvide)`

```c
P(nvide);                              // bloque si le tampon est plein
```
- Le tampon a **3 cases**. `nvide` = « **n**ombre de cases **vide**s ». Au départ il vaut **M = 3**.
- `P(nvide)` = « je **prends une case libre** ». Si `nvide` vaut 0 (**toutes les cases sont pleines**), le Fournisseur **s'endort** et attend.
- **Pourquoi attendre ?** Un véhicule ne peut pas être posé sur une étagère pleine. Il faut qu'une case se libère.
- **C'est le cas du 4ᵉ fournisseur** : 3 véhicules sont posés, le tampon est plein, le 4ᵉ dort sur `P(nvide)`. Il se réveille quand le Magasinier prend un véhicule et fait `V(nvide)` (= « une case est libre »).

### Étape 3 : poser le véhicule : `mutexf`

```c
P(mutexf);                             // je prends la clé
tampon->Tv[tampon->q] = i;             // je pose le numéro du véhicule dans la case q
tampon->q = (tampon->q + 1) % M;       // la prochaine case sera la suivante (0,1,2,0,1,2...)
V(mutexf);                             // je rends la clé
```
- `mutexf` = **une clé** (verrou). Une seule personne à la fois peut la tenir.
- **Pourquoi ?** Plusieurs Fournisseurs peuvent arriver **en même temps**. Sans clé, deux d'entre eux liraient le même `q` et **écriraient dans la même case** : l'un écraserait l'autre.
- `% M` = le reste de la division par 3 : la case suivante après la 2 est la 0. L'étagère est **circulaire**.
- `Tv` = le tableau des cases. `tampon->` veut dire « dans la mémoire partagée du tampon ».

### Étape 4 : prévenir « il y a un véhicule de plus » : `mutex`

```c
P(mutex);
tampon->cpt++;                         // cpt = nombre de véhicules posés
V(mutex);
```
- `cpt` = « combien de véhicules sont sur l'étagère ». Le Magasinier le lit pour savoir s'il y a quelque chose à prendre.
- `mutex` = une autre clé, qui protège **`cpt`**. Pourquoi ? `cpt++` paraît une seule action mais c'est en vrai 3 gestes (lire, ajouter 1, réécrire). Si le Fournisseur et le Magasinier (qui fait `cpt--`) le font **en même temps**, une des modifications peut être **perdue**. Exemple : cpt = 1, les deux lisent 1, l'un écrit 2, l'autre écrit 0 → faux.
- **Pourquoi `cpt` n'est pas un sémaphore ?** Pour que le **Magasinier ne se bloque jamais** : il regarde simplement `cpt`, et si c'est 0 il continue autre chose (lire les commandes). S'il attendait un sémaphore, il raterait les nouvelles commandes.

### Étape 5 : fin

```c
printf("... vehicule depose dans le tampon\n");
exit(0);                               // mission accomplie, le processus se termine
```

---

## Les 3 sémaphores en une phrase chacun

| Nom | Départ | Rôle |
|---|---|---|
| `nvide` | M (3) | compte les **cases vides**. À 0 → le tampon est plein → le Fournisseur attend |
| `mutexf` | 1 | une clé : **une seule écriture** dans `Tv` à la fois |
| `mutex` | 1 | une clé : **une seule modification** de `cpt` à la fois |

**P** = « je prends un jeton, et j'attends s'il n'y en a plus ».
**V** = « je rends un jeton ».

Un **mutex** est un sémaphore qui ne vaut que 0 ou 1 : c'est une clé (il y en a une seule). `nvide`, lui, peut valoir 0, 1, 2 ou 3 : c'est un compteur de places.

---

## À retenir pour l'oral

**Client :**
- Un seul processus pour les 20 clients.
- Il envoie dans **Qcmd** et il reçoit par le **tube**.
- Il ne garde rien en mémoire, il **affiche** seulement.
- Il lit le tube **sans attendre** pour ne pas se bloquer (sinon il ne pourrait plus envoyer).
- `-1` = « fin d'envoi ». `nb_cmd` = commandes envoyées pas encore revenues.
- Il s'arrête quand **tout est envoyé ET tout est revenu**.

**Fournisseur :**
- Créé par le Magasinier. Ne parle **jamais** au Client. Parle au Magasinier **via le tampon**.
- Trouve le véhicule (pile ou face + pauses), puis `P(nvide)` : bloqué si le tampon est plein.
- `mutexf` protège l'écriture dans `Tv`, `mutex` protège `cpt`.
- `cpt` n'est pas un sémaphore : le Magasinier ne se bloque jamais.

## Questions que le prof peut poser

1. **Pourquoi lire le tube sans attendre ?** → Sinon le Client reste bloqué devant un tube vide et ne peut plus envoyer ses commandes : blocage.
2. **Pourquoi `ungetc` ?** → On a lu un caractère juste pour tester s'il y en a un ; on le remet pour ne pas décaler la lecture de la commande.
3. **Pourquoi `srand(getpid())` ?** → Après `fork` tous les processus ont le même générateur ; sans ça ils tireraient les mêmes pile/face.
4. **Que se passe-t-il quand le tampon est plein ?** → `nvide` = 0, `P(nvide)` bloque le Fournisseur jusqu'à ce que le Magasinier fasse `V(nvide)`.
5. **Pourquoi deux clés (`mutex` et `mutexf`) ?** → Elles protègent deux choses différentes : `Tv[q]`/`q` d'un côté, `cpt` de l'autre.
6. **Pourquoi `cpt` n'est pas un sémaphore ?** → Pour que le Magasinier ne se bloque jamais.
