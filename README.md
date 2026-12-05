# TP2 Systèmes d'Exploitation — Vente de pièces détachées d'occasion

> 💡 Pour lire ce fichier mis en forme dans VS Code : `Ctrl + Shift + V`.

USTHB, M1 IV, 26/27 — **échéance : 8 décembre 2026**

Simulation d'un magasin de pièces détachées avec des processus Unix (Client, Magasinier, Fournisseur)
qui communiquent par file de messages, tube et mémoire partagée, synchronisés par sémaphores.

## Fichiers

- `tp2.c` : tout le programme
- `creer_fich.c` : génère le fichier `Fich` (les 20 commandes)
- [EXPLICATION.md](details/EXPLICATION.md) : le projet expliqué, et toutes les commandes pour compiler, lancer et tester
- [PSEUDO_CODE_PROF.md](details/PSEUDO_CODE_PROF.md) : les slides du prof, transcrits
- [TODO.md](details/TODO.md) : les tâches, par phases

## Compiler et lancer

```bash
gcc creer_fich.c -o creer_fich && ./creer_fich     # génère Fich (une seule fois)
gcc -Wall -Wextra -g tp2.c -o tp2                  # compile
./tp2                                              # lance

ipcs                                               # doit être vide après l'exécution
ipcrm -a                                           # si ça a planté : supprime les ressources oubliées
```

## Git

- `git pull` avant de commencer, `git commit` + `git push` dès qu'une fonction marche.
- Chacun modifie **uniquement sa section** de `tp2.c`. Ne pas toucher à la section 1 sans prévenir.
