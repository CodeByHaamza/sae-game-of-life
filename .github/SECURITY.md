# Sécurité

Une faille se signale en privé, par l'onglet
[Security → Report a vulnerability](https://github.com/CodeByHaamza/sae-game-of-life/security/advisories/new).

## Ce que le projet garantit

- Un fichier de motif est refusé s'il est mal formé ou démesuré, sans lecture hors limites : les tests tournent sous AddressSanitizer et UndefinedBehaviorSanitizer.
- L'image Docker lance le programme sans droits d'administration.

## Ce qu'il ne garantit pas

- Le projet n'ouvre aucune connexion et n'écrit aucun fichier : il n'y a pas d'autre promesse à tenir.
