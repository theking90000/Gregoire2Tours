# C28 — Synchronisation de la sauvegarde

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J6 | C14, C26, C27 |

## Objectif et périmètre

Retrouver sa progression sur les appareils liés. Continuer de jouer et
d'acheter hors ligne. Ne jamais synchroniser les réglages de l'appareil.

## Décisions et interfaces

Réutiliser les quatre règles de C30, décision 9. Relire et fusionner en cas
d'écriture concurrente. Si deux appareils dépensent les mêmes pièces hors
ligne, les deux achats restent acquis et les gains futurs absorbent l'écart.
Le solde disponible reste au minimum à zéro.

## Tâches et critères

- [ ] T1 — Fusion et sauvegarde locale protégées, envoi conditionnel et reprise.
- [ ] T2 — Vérifier deux appareils, conflit, double dépense et hors ligne.

## Journal

- 2026-12-25 — Périmètre autorisé dans J6. La sauvegarde locale reste prioritaire.

- 2026-12-26 — Démarrage après vérification de C26.
