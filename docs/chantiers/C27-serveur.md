# C27 — Serveur du jeu

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J6 | C30 |

## Objectif et périmètre

Un seul service HTTP pour les appareils, la progression et les scores. Il
tourne localement pour les essais. Pas de déploiement, de partie en temps
réel ni de service séparé par fonctionnalité.

## Décisions et interfaces

Go et un seul fichier SQLite persistant en mode WAL. Les requêtes d'un
appareil prouvent la possession de sa clé. Le client garde la responsabilité
de la fusion du profil. Le serveur borne les entrées, les débits et les
durées de validité. Contrat et exploitation dans `server/`.

## Tâches et critères

- [ ] T1 — Démarrage local, stockage, limites et accès signés des appareils.
- [ ] T2 — Enregistrement conditionnel du profil et classement par compte.
- [ ] T3 — Essais HTTP ciblés, sauvegarde et restauration documentées.

## Journal

- 2026-12-25 — Lancement autonome demandé par Martin. L'API commune est
  réalisée ici avant son raccordement au jeu dans C26 à C29.
