# Pseudo-code du prof (transcription des slides)

> 💡 **Pour lire ce fichier mis en forme (et pas en code source) dans VS Code : `Ctrl + Shift + V`**
> (ou l'icône de prévisualisation en haut à droite de l'onglet). Sur GitHub, il s'affiche déjà bien.

Référence **officielle** pour toute l'équipe. En cas de doute sur le comportement d'un processus, c'est ici qu'on regarde.
Transcrit à partir des slides du prof : « Structure générale minimale du programme », « Structures locales au niveau du
processus magasinier » et « Raffinement des comportements des différents processus ».

Dans `tp2.c`, les noms sont les mêmes, sans accents (le C n'en accepte pas) : `Créer_tube` devient `Creer_tube`, etc.

---

## 1. Structure générale minimale du programme

```
int N=20; Nv=4; Np=5; M=3;

void Créer_et_initialiser_sémaphores(nvide, mutex, mutexf) {....}
void Créer_files_messages(Qcmd) {......}
void Créer_et_attacher_tampon_et_cpt(Tv, cpt) {........}
void Créer_tube(tube) {........}

void Client()  {.....  exit(0);}
void Magasinier() {......  exit(0)}
void Fournisseur(integer i) {......  exit(0)}

void Detruire_sémaphores(nvide, mutex, mutexf) {......}
void Detruire_files_messages(Qcmd) {......}
void Detruire_tampon_et_cpt(Tv, cpt) {.........}
void Detruire_tube(tube);
```

```
main()
{
  Créer_et_initialiser_sémaphores(nvide, mutex, mutexf)
  Créer_files_messages(Qcmd);
  Créer_et_attacher_tampon_et_cpt(Tv, cpt, q);
  Créer_tube(tube);

  id = fork();
  if (id == 0) Client();
  id = fork();
  if (id == 0) Magasinier();
  wait(0); wait(0);

  Detruire_sémaphores(nvide, mutex, mutexf);
  Detruire_files_messages(Qcmd);
  Detruire_tampon_et_cpt(Tv, cpt);
  Detruire_tube(tube);
}
```

Remarques :
- Dans les slides, `Créer_et_attacher_tampon_et_cpt` prend `(Tv, cpt)` dans sa définition et `(Tv, cpt, q)` dans le `main`.
  Le slide du Fournisseur dit que `q` est **« commun à tous les fournisseurs »** : il est donc en mémoire partagée avec `Tv` et `cpt`.
- Dans `tp2.c`, les identifiants sont des variables globales (`semid`, `Qcmd`, `shmid`, `tampon`, `tube`) au lieu d'être passés en paramètres.
  Les trois sémaphores `nvide`, `mutex`, `mutexf` sont les numéros 0, 1, 2 d'un même jeu de sémaphores.

---

## 2. Processus Fournisseur

```
semaphore mutexf := 1;   // pour l'accès séquentiel des fournisseurs au niveau du tampon
entier q := 0;           // pointeur de dépôt dans le tampon commun à tous les fournisseurs

Processus Fournisseur(i : entier), où i est le numéro du véhicule commandé
entier Delai := ...;

Début
  Tant que non Agenerer() Faire attendre(delai) Fait;
  P(nvide);
  P(mutexf); Tv[q] := i; q := (q+1) Mod M; V(mutexf);
  P(mutex); cpt := cpt+1; V(mutex)
Fin.
```

---

## 3. Processus Magasinier (version finale, avec `cpt`, `mutex` et `nvide`)

```
Var cpt := 0;   // nombre d'articles dans le tampon, évite au magasinier de se bloquer
                // s'il n'y a pas de réception de véhicule.
Semaphores mutex := 1; nvide := M;

Processus Magasinier()
  mess : (num_client, type_v, num_piece);
  entier num_v_atteint := -1;   // numéro du véhicule à commander ou 0
  entier type_v;
  entier t := 0;                // pointeur de prélèvement dans le tampon
  booleen fin_cmd_p := faux;    // positionnée à vrai si le client a fini de lui envoyer
                                // des commandes de pièces
  entier nb_cmd := 0;           // nombre de véhicules commandés par le magasinier et
                                // non encore satisfaits par les fournisseurs
Début
Répéter
  Si non fin_cmd_p
    Alors Si recu(Qcmd, mess)
      Alors Si (mess.type_v <> -1)          // non fin de commandes de pièces
        Alors Enregistrer_cmd(mess); num_v_atteint := Verifier_vehicule();
              Si (num_v_atteint <> -1)
                Alors Créer(Fournisseur(mess.type_v)); nb_cmd := nb_cmd+1;
                      num_v_atteint := -1;
              Fsi
        Sinon fin_cmd_p := vrai
      Fsi
    Fsi
  Fsi;
  P(mutex);
  Si (cpt <> 0)
    Alors V(mutex); type_v := Tv[t]; t := (t+1) mod M;
          P(mutex); cpt := cpt-1; V(mutex); V(nvide);
          nb_cmd := nb_cmd-1; Satisfaire_requetes(type_v);
    Sinon V(mutex)
  Fsi
Jusqu'à (fin_cmd_p et (nb_cmd = 0))
Fin.
```

### Ancienne version (sans `cpt`)

Le prof a aussi un slide plus ancien, **sans synchronisation** : il teste `Si non vide(Tv)` à la place de `P(mutex); Si (cpt<>0) ...`.
**Il ne faut pas l'utiliser** : c'est la version avec `cpt` ci-dessus qui est la bonne. Dans l'ancien slide, le fournisseur est créé
avec `Fournisseur(num_v_atteint)` ; dans la version finale, avec `Fournisseur(mess.type_v)`. C'est **le même numéro** : `Verifier_vehicule()` est appelé juste après `Enregistrer_cmd(mess)`, donc seule la ligne de la
matrice `Tverif` modifiée par cette commande peut être devenue pleine, et c'est celle de `mess.type_v`. Écrire l'un ou l'autre donne le même résultat ;
on suit le slide de la version finale (`mess.type_v`).

---

## 4. Structures locales du Magasinier

Le slide donne un exemple avec N=20, Nv=4, Np=5 et le contenu de `Fich` :

```
(0,0,0) (1,0,1) (2,0,2) (3,1,0) (4,2,1)
(5,0,3) (6,0,4) (7,1,1) (8,1,2) (9,1,3)
(10,2,0) (11,1,4) (12,2,2) (13,2,3) (14,3,0)
(15,2,4) (16,3,1) (17,3,2) (18,3,3) (19,3,4)
```

Le slide définit **deux structures** :

- **`Tcmd`** : une **table de listes**, une liste par type de véhicule (`Tcmd[0]` … `Tcmd[Nv-1]`). Chaque maillon contient
  `num_client | num_piece | svt`. On y range les **commandes non satisfaites, dans l'ordre d'arrivée**.
- **`Tverif`** : un **tableau [0..Nv-1, 0..Np-1] d'entiers**. `Tverif[v][p]` = **nombre d'instances** de la pièce `p` du véhicule `v`
  commandées et pas encore couvertes par une commande de véhicule. C'est un **compteur**, pas un 0/1.

Quand une commande `(num_client, type_v, num_piece)` arrive (`Enregistrer_cmd`) : on ajoute un maillon **à la fin** de `Tcmd[type_v]`
et on fait **+1** dans `Tverif[type_v][num_piece]`.

Exemple du slide, après les commandes 0 à 5 :

```
      0 1 2 3 4
  0   1 1 1 1 0      <- véhicule 0 : manque encore la pièce 4
  1   1 0 0 0 0
  2   0 1 0 0 0
  3   0 0 0 0 0
```

La commande 6 `(6,0,4)` arrive : la ligne 0 devient `1 1 1 1 1`, donc **complète** → on « lance la commande du véhicule 0 »
et on fait **-1 sur toute la ligne 0** (`Verifier_vehicule`). Ici toutes les cases valaient 1, donc elles passent à 0 :

```
      0 1 2 3 4
  0   0 0 0 0 0
  1   1 0 0 0 0
  2   0 1 0 0 0
  3   0 0 0 0 0
```

**Pourquoi -1 et pas remise à 0 ?** (vidéo, ~1:26) Si on laissait les 1, à la vérification suivante on recommanderait un véhicule déjà
commandé. Si on remettait à 0, on perdrait les pièces demandées en plus : une case à 3 doit passer à 2, pas à 0.

`Verifier_vehicule` rend le numéro de la ligne complète, ou **-1** s'il n'y en a pas (pas 0 : 0 est un vrai numéro de véhicule).

### `Satisfaire_requetes(type_v)` (vidéo, ~1:28 à 1:31)

Un véhicule donne **une pièce de chaque** (Np pièces). On prend un tableau `tab[Np]` **initialisé à 1**, puis on parcourt la liste
`Tcmd[type_v]` depuis le début :

- `tab[num_piece] = 1` : on met 0, on envoie la pièce au client dans le tube, et on **retire le maillon** de la liste ;
- `tab[num_piece] = 0` : la pièce a déjà été donnée à un client arrivé avant. On **laisse le maillon**, il attendra le prochain véhicule.

---

## 5. Précisions données à l'oral par le prof

- `nvide` = nombre de cases vides du tampon : il démarre à **M** (au départ le tampon est entièrement vide). Avec 0, le premier
  `P(nvide)` d'un fournisseur bloquerait pour toujours. Un slide « Paramètres » écrit 0 : c'est sans doute une coquille.
- Le client **n'enregistre rien localement** : il affiche seulement « satisfait ».
- Côté Client : à l'envoi d'une commande, `nb_cmd := nb_cmd + 1` (le slide du Client ne l'affiche pas, le prof le dit).
- À la fin de `Fich`, le Client envoie une commande avec `type_v = -1` pour dire « j'ai fini d'envoyer ».
- Après `Créer(Fournisseur(...))`, le slide écrit `num_v_atteint := 0` : le prof corrige à l'oral (vidéo, ~57:10) → **-1**.
- `Agenerer()` rend 0 ou 1 au hasard.
