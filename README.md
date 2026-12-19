# 2627_2A_ProgSys_BERNHARD_NGUYEN
TP de Synthèse — Ensea in the Shell (enseash)
Auteurs : Arnaud Bernhard & Raphael Nguyen
Formation : ENSEA — 2e année, Majeure Informatique
Module : Programmation Système

Introduction et cadre technique
Dans ce TP de synthèse, on cherche à concevoir et implémenter un micro-shell en langage C, nommé enseash, capable de lancer des programmes, de gérer les redirections d'entrées/sorties et d'afficher dans son prompt des informations sur l'exécution de chaque commande (code de retour, signal d'arrêt et temps d'exécution).
Pour respecter les contraintes imposées par le sujet et garantir un comportement fiable autour des appels système, on s'interdit l'utilisation de printf (qui utilise un tampon mémoire entrant en conflit avec les appels bas niveau) ainsi que de system. Tous les échanges avec le terminal passent donc par read et write sur les descripteurs standards (STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO), tandis que le formatage en mémoire repose sur snprintf. De même, on manipule les chaînes exclusivement avec les fonctions bornées de <string.h> (strnlen, strncmp), on définit toutes les tailles de buffers et constantes via des #define pour éviter les nombres magiques, et l'ensemble du code (variables, fonctions et commentaires) est rédigé en anglais.
Pour compiler et lancer le programme avec les avertissements activés, on utilise les commandes suivantes :
gcc -Wall -Wextra -o enseash enseash.c
./enseash

1. Mise en place du shell et boucle REPL (Questions 1 à 3)
Dans cette première partie, on construit la structure de base du micro-shell : l'affichage d'un message d'accueil, la mise en place d'une boucle Read-Eval-Print Loop (REPL) permettant d'enchaîner des commandes simples, puis la gestion propre de la fermeture du shell.
a) Affichage du message d'accueil et du prompt simple (Question 1)
On commence par écrire une fonction dédiée display_message(int fd, const char *message) qui calcule la longueur de la chaîne avec strnlen puis l'envoie directement sur le descripteur souhaité via write. Au lancement du programme, on affiche ainsi le message de bienvenue suivi du prompt enseash % .
<img width="810" height="136" alt="Capture d’écran du 2026-12-11 09-10-50" src="https://github.com/user-attachments/assets/0227965e-ede5-461c-9311-28e33ebcdb76" />
Figure 1. Affichage initial du message d'accueil et du prompt enseash % 

b) Lecture et exécution d'une commande simple (Question 2)
Pour rendre le shell interactif, on place la lecture et l'exécution dans une boucle infinie while (1). La fonction read_command lit l'entrée clavier avec read(STDIN_FILENO, ...), puis remplace le caractère de retour à la ligne (\n) par un caractère nul ('\0') afin d'obtenir une chaîne C valide. Si l'utilisateur appuie simplement sur Entrée, la commande vide est ignorée et le prompt est réaffiché.
Pour exécuter le programme demandé sans interrompre le shell lui-même, on utilise le mécanisme fork() / exec() / wait() dans la fonction execute_command :
fork() crée un processus fils identique au shell père.
Dans le processus fils (pid == 0), on appelle execlp(command, command, (char *)NULL) qui cherche l'exécutable dans le PATH et remplace l'image mémoire du fils par ce programme. En cas d'échec (commande introuvable), on affiche un message d'erreur sur STDERR_FILENO et on termine immédiatement le fils avec exit(EXIT_FAILURE) afin qu'il ne poursuive pas la boucle du shell.
Dans le processus père (pid > 0), wait() met le shell en attente jusqu'à la fin de l'exécution du fils avant de réafficher le prompt.
<img width="818" height="266" alt="Capture d’écran du 2026-12-11 10-13-57" src="https://github.com/user-attachments/assets/dfc1a99c-0cbc-4f6a-941f-81db4cd694c2" />
Figure 2. Exécution de commandes simples sans arguments dans la boucle REPL
c) Gestion de la sortie du shell (Question 3)
On ajoute ensuite deux moyens de quitter enseash proprement en affichant Bye bye... :
La commande interne exit : avant de lancer un fork(), on compare la commande saisie à "exit" à l'aide de strncmp. Si elle correspond, on affiche le message de fin et on sort de la boucle.
Le raccourci Ctrl+D (EOF) : lorsqu'il est pressé sur une ligne vide, read() renvoie 0. On détecte ce retour, on affiche un saut de ligne suivi de Bye bye..., puis on quitte le programme avec EXIT_SUCCESS.

<img width="806" height="345" alt="Capture d’écran du 2026-12-19 22-03-05" src="https://github.com/user-attachments/assets/38e56989-9e72-4c62-9dbd-f262ab9023e9" />

Figure 3. Fermeture propre du shell via la commande exit et le signal de fin de fichier Ctrl+D

2. Suivi de l'exécution : statut et temps (Questions 4 et 5)
Dans cette deuxième partie, on enrichit le prompt pour qu'il rende compte de la manière dont s'est terminée la commande précédente ainsi que de sa durée d'exécution.
a) Affichage du code de retour ou du signal (Question 4)
Au lieu d'ignorer le statut de fin du fils avec wait(NULL), on passe l'adresse d'un entier status à wait(&status). On analyse ensuite cette valeur dans display_prompt grâce aux macros de <sys/wait.h> :
Si WIFEXITED(status) est vrai, le programme s'est terminé normalement et on extrait son code de retour via WEXITSTATUS(status) pour afficher enseash [exit:X] % .
Si WIFSIGNALED(status) est vrai, le processus a été interrompu par un signal et on récupère son numéro via WTERMSIG(status) pour afficher enseash [sign:X] % .
Un booléen has_status permet de conserver le prompt simple enseash %  au tout premier tour, avant qu'une commande n'ait été exécutée. Pour tester le cas d'un signal, on a lancé cat dans enseash puis envoyé kill -9 depuis un second terminal, ce qui a bien affiché [sign:9].

<img width="806" height="345" alt="Capture d’écran du 2026-12-19 22-10-07" src="https://github.com/user-attachments/assets/3adbd3eb-4d01-4988-a1d5-434ab3c9568b" />

Figure 4. Affichage du code de retour (exit:0, exit:1) et du signal d'arrêt (sign:9) dans le prompt
b) Mesure du temps d'exécution (Question 5)
Pour mesurer le temps d'exécution de chaque commande, on utilise l'appel système clock_gettime avec l'horloge CLOCK_MONOTONIC (choisie car elle n'est pas affectée par les ajustements de l'heure système). On relève un premier instant start_time juste avant le fork(), puis un second instant end_time juste après le retour de wait() dans le père.
La durée en millisecondes est ensuite calculée dans compute_elapsed_ms à partir des champs tv_sec (secondes) et tv_nsec (nanosecondes) de struct timespec :
$$\text{durée (ms)} = (\text{end.tv\_sec} - \text{start.tv\_sec}) \times 1000 + \frac{\text{end.tv\_nsec} - \text{start.tv\_nsec}}{1\,000\,000}$$
En testant avec une commande comme sleep 2 (une fois les arguments gérés) ou cat interrompu après quelques secondes, on vérifie que la durée affichée dans le prompt (par exemple enseash [exit:0|2001ms] % ) correspond bien au temps réel écoulé.

<img width="815" height="196" alt="Capture d’écran du 2026-12-19 22-12-47" src="https://github.com/user-attachments/assets/c91f4f45-3b8a-405b-b079-3b0dbda18458" />

Figure 5. Mesure et affichage du temps d'exécution en millisecondes dans le prompt

3. Commandes complexes et redirections (Questions 6 et 7)
Dans cette dernière partie, on étend l'analyseur de ligne de commande afin de prendre en charge les arguments ainsi que les redirections de l'entrée et de la sortie standards.
a) Exécution de commandes avec arguments (Question 6)
Jusqu'ici, la ligne saisie était passée d'un seul bloc à execlp, ce qui empêchait d'utiliser des options comme hostname -i ou ls -la. On a donc introduit une fonction parse_command qui découpe la chaîne sur les espaces et les tabulations à l'aide de strtok, afin de construire un tableau argv[] terminé par NULL. On remplace alors execlp par execvp(argv[0], argv), qui accepte directement ce tableau d'arguments tout en continuant de rechercher l'exécutable dans le PATH.

<img width="813" height="402" alt="Capture d’écran du 2026-12-19 22-16-26" src="https://github.com/user-attachments/assets/db290d5c-b93b-41f3-95c3-4d907aa0b5f2" />

Figure 6. Exécution de commandes comportant un ou plusieurs arguments
b) Redirections vers stdin et stdout (Question 7)
Pour gérer les opérateurs < et >, on complète parse_command afin d'extraire les noms des fichiers d'entrée (input_file) et de sortie (output_file) sans les inclure dans argv[].
Les redirections sont appliquées uniquement dans le processus fils (après fork() et avant execvp()) via la fonction apply_redirections, ce qui garantit que les descripteurs du shell père restent intacts :
Pour <, on ouvre le fichier en lecture seule (O_RDONLY) avec open(), on le duplique sur STDIN_FILENO avec dup2(), puis on ferme le descripteur temporaire.
Pour >, on ouvre le fichier en écriture (O_WRONLY | O_CREAT | O_TRUNC, permissions 0644), on le duplique sur STDOUT_FILENO avec dup2(), puis on ferme le descripteur temporaire.
On a validé ce fonctionnement en redirigeant la sortie de ls vers un fichier (ls > filelist.txt), puis en comptant ses lignes en redirigeant l'entrée de wc -l (wc -l < filelist.txt).

<img width="815" height="295" alt="Capture d’écran du 2026-12-19 22-20-58" src="https://github.com/user-attachments/assets/9e0e82df-17db-49fa-bfe0-26be6457e1ea" />

Figure 7. Validation des redirections de sortie (>) et d'entrée (<)

4. Bilan et tableau récapitulatif
## Bilan et tableau récapitulatif

Le tableau ci-dessous résume l'ensemble des fonctionnalités implémentées dans `enseash` ainsi que les principaux appels système et fonctions utilisés pour chacune d'elles :

| Étape | Fonctionnalité réalisée | Appels système / Fonctions clés |
| :--- | :--- | :--- |
| **Q1** | Message d'accueil et prompt | `write`, `strnlen`, `STDOUT_FILENO` |
| **Q2** | Boucle REPL et commandes simples | `read`, `fork`, `execlp`, `wait` |
| **Q3** | Sortie propre (`exit` et `Ctrl+D`) | `strncmp`, détection `read() == 0` |
| **Q4** | Code de retour et signal dans le prompt | `wait(&status)`, `WIFEXITED`, `WIFSIGNALED`, `snprintf` |
| **Q5** | Mesure du temps d'exécution | `clock_gettime(CLOCK_MONOTONIC, ...)` |
| **Q6** | Commandes avec arguments | `strtok`, `execvp` |
| **Q7** | Redirections `<` et `>` | `open`, `dup2`, `close` |
Ce TP nous a permis de mettre en pratique les mécanismes fondamentaux de la programmation système sous Linux : création et synchronisation de processus, manipulation directe des descripteurs de fichiers et mesure précise du temps d'exécution. Pour prolonger ce travail, les prochaines étapes consistent à ajouter la gestion des pipes (|) entre deux processus (Question 8) ainsi que l'exécution de tâches en arrière-plan (&) avec un wait non-bloquant et wait4 (Question 9).




