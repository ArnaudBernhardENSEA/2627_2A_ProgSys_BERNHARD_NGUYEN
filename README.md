# 2627_2A_ProgSys_BERNHARD_NGUYEN
Ce dépôt GitHub servira de compte rendu sur notre TP de programmation système permettant de réaliser un micro shell, affichant les codes de sortie et les temps d’exécution des programmes lancés.

La première étape est de créer le minishell en question avec pour l'instant un message d'accueil suivi d'un prompt simple, comme par exemple celui donné dans l'énoncé du TP que nous allons reproduire.

Après création du fichier enseash.c et l'exécution de ce fichier pour la question 1, malgré quelque petites erreurs au début surtout syntaxique, on constate que le shell a bien été créé : 

<img width="810" height="136" alt="Capture d’écran du 2026-12-11 09-10-50" src="https://github.com/user-attachments/assets/0227965e-ede5-461c-9311-28e33ebcdb76" />

Pour la question 2, on nous demande de parametrer ce shell pour qu'il puisse adopter une méthode REPL (read-eval-print loop). Pour se faire on va, tout d'abord et en s'inspirtant du code précédent lui permettre de lire la commande suivante, de duppliquer le processus à l'aide d'un fork et grâce au fok revenir au prompt.
Après codage, on constate que notre code fonctionne bien, malgré quelques erreurs au niveau de l'écriture du fork.
<img width="818" height="266" alt="Capture d’écran du 2026-12-11 10-13-57" src="https://github.com/user-attachments/assets/dfc1a99c-0cbc-4f6a-941f-81db4cd694c2" />

