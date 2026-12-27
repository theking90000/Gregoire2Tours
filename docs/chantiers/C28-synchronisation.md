# C28 — Synchronisation de la sauvegarde

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J6 | C14, C26, C27 |

## Objectif et périmètre

Retrouver sa progression sur les appareils liés. Continuer de jouer et
d'acheter hors ligne. Ne jamais synchroniser les réglages de l'appareil.

## Décisions et interfaces

Réutiliser les quatre règles de C30, décision 9. Relire et fusionner en cas
d'écriture concurrente. Si deux appareils dépensent les mêmes pièces hors
ligne, les deux achats restent acquis et les gains futurs absorbent l'écart.
Le solde disponible reste au minimum à zéro.

## Tâches et critères

- [x] T1 — Fusion et sauvegarde locale protégées, envoi conditionnel et reprise.
- [x] T2 — Vérifier deux appareils, conflit, double dépense et hors ligne.

## Journal

- 2026-12-25 — Périmètre autorisé dans J6. La sauvegarde locale reste prioritaire.

- 2026-12-26 — Démarrage après vérification de C26.
- 2026-12-26 — Le profil utilise les quatre règles de `save::merge`.
  Les anciens compteurs restent en place. Les nouvelles écritures liées
  utilisent les 16 premiers caractères de la clé publique. Les réglages
  et la clé privée restent locaux. Un changement de compte demande
  confirmation avant la fusion.
- 2026-12-26 — Deux appareils temporaires ont partagé un compte avec le
  serveur local. Chacun a dépensé 150 pièces sur les 200 disponibles
  avant la coupure. Après redémarrage, les deux améliorations subsistent,
  le solde disponible vaut zéro puis 15 après un gain de 115. La révocation,
  la séparation des comptes et les réglages locaux ont été vérifiés.
  Les tests ciblés couvrent aussi l'achat intervenant pendant l'envoi,
  une écriture concurrente refusée, une réponse perdue et le rejet d'un
  profil distant abîmé ou de version future.
- 2026-12-26 — Intégration dans `e232187`, avec 51 tests ciblés réussis.
  Le jeu relit les changements distants au démarrage, à la liaison, par
  « Actualiser » et après une modification locale. Les échanges se font
  entre les vols. Pas de scrutation permanente du serveur.
- 2026-12-26 — L’utilisateur confirme que la synchronisation du compte fonctionne
  et valide le résultat.
