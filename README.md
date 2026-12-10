# enseash — Ensea in the Shell

TP de synthèse de Programmation système, 2ᵉ année, Majeure Informatique (ENSEA).

**Hugo MATHOUX et Samuel GOMRI**

Objectif : réaliser un micro shell, `enseash`, qui lance des commandes et affiche leur code de sortie et leur temps d'exécution.

## Compilation et exécution

```bash
make              # compile un exécutable par question (enseash_q1, enseash_q2, ...)
./enseash_q1
make clean
```

## Organisation du dépôt

- Un fichier source par question : `enseash_qN.c` reprend le fichier de la question précédente et ajoute la nouvelle fonctionnalité.
- Un commit à la fin de chaque question.
- Le `Makefile` est celui fourni en TD : il compile chaque `.c` du dossier en un exécutable du même nom.

Règles suivies dans tout le code (consignes du sujet) :

- code en anglais (noms et commentaires) ;
- pas de `printf` : affichage uniquement avec `write` ;
- pas de `system` ;
- fonctions `strn…` pour les chaînes ;
- constantes nommées (`#define`), pas de nombres « magiques » ;
- vérification du retour de chaque appel système.

## Question 1 — Message d'accueil et prompt

```
$ ./enseash_q1
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash %
```

- Le message d'accueil et le prompt sont des constantes (`WELCOME_MESSAGE`, `PROMPT`).
- `write_message()` écrit une chaîne sur un descripteur avec `write`. La longueur est calculée par `strnlen`, bornée par `MAX_MESSAGE_SIZE`.
- `write` peut écrire moins d'octets que demandé, donc `write_message()` boucle jusqu'à ce que tout soit écrit.
- En cas d'erreur (`-1`), on affiche la cause avec `perror` et on quitte avec `EXIT_FAILURE`. Test : `./enseash_q1 >&-` (sortie standard fermée) affiche `write: Bad file descriptor`.
- À cette question, le programme s'arrête juste après le prompt. La lecture des commandes arrive à la question 2.

## Question 2 — Exécution de la commande saisie (REPL)

```
$ ./enseash_q2
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash % date
Thu Dec 10 09:10:47 CET 2026
enseash % hostname
Hugo
enseash % notacommand
notacommand: No such file or directory
enseash %
```

- **a) Lecture** : `read_command()` lit l'entrée standard avec `read`, dans un tampon de `MAX_COMMAND_SIZE` octets. On garde une place pour le `'\0'` final, puis on enlève le `'\n'` laissé par la touche Entrée.
- **b) Exécution** : `execute_command()` fait un `fork`. Le fils remplace son code par la commande avec `execlp`, qui cherche l'exécutable dans le `PATH`. Le père attend la fin du fils avec `waitpid`. Si `execlp` échoue, il revient : le fils affiche alors l'erreur avec `perror` puis se termine avec `exit`. Sans cet `exit`, le fils continuerait en tant que second shell.
- **c) Retour au prompt** : tout se passe dans une boucle `while` qui réaffiche le prompt après chaque commande. Une ligne vide redonne directement le prompt.
- Si `read` renvoie 0 (fin de l'entrée), la boucle s'arrête pour ne pas tourner à l'infini. La commande `exit` et le message de sortie arrivent à la question 3.
- Limite : `read` renvoie ce qui est disponible à ce moment-là. Au clavier, c'est une ligne à la fois. Si plusieurs lignes arrivent en même temps dans un tube (`printf "date\nls\n" | ./enseash_q2`), elles sont lues comme une seule commande.
