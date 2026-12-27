# C27 — Serveur du jeu

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J6 | C30 |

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

- [x] T1 — Démarrage local, stockage, limites et accès signés des appareils.
- [x] T2 — Enregistrement conditionnel du profil et classement par compte.
- [x] T3 — Essais HTTP ciblés, sauvegarde et restauration documentées.

## Journal

- 2026-12-25 — Lancement autonome demandé par l’utilisateur. L'API commune est
  réalisée ici avant son raccordement au jeu dans C26 à C29.
- 2026-12-26 — Serveur et [contrat HTTP](../../server/README.md) dans
  `1c808c5`. Six tests Go, compilation et analyse réussis. Des clients
  WebCrypto ont vérifié la liaison, le refus d'une écriture concurrente,
  le classement, la révocation, la récupération et la suppression du compte.
  Sauvegarde SQLite restaurée localement. Les bornes de plausibilité ne
  détectent pas un résultat inventé qui les respecte. Pas de déploiement
  ni de test en charge.
- 2026-12-26 — Ajout des pseudos et du classement public dans `a33ec64`.
  La table des pseudos est ajoutée au démarrage sur les bases existantes.
  Un en-tête d'identité partiel ne donne pas lieu à un accès anonyme.
  Les huit tests Go passent, dont la migration d'une base existante.
  Voir [le contrat HTTP](../../server/README.md).
- 2026-12-26 — Inscription avec pseudo obligatoire. Le serveur conserve une
  empreinte bcrypt du code de secours à huit chiffres et limite les essais
  dans SQLite par compte. Essais sur bases temporaires avec et sans pseudo
  initial, changement de pseudo, rotation, révocation et blocage vérifié
  après redémarrage.
- 2026-12-26 — Le [workflow Serveur](../../.github/workflows/server.yml)
  compile deux exécutables statiques Linux (amd64 et arm64). Essais avec
  le binaire amd64 de GitHub Actions sur une base temporaire, deux origines
  autorisées et une refusée. Inscription, liaison et récupération sur
  une base migrée vérifiées avec ce binaire. Le [script systemd](../../server/deploy.sh)
  installe la dernière release dans `/usr/local/bin`, avec les données
  sous `/var/lib/greg2`. Installation et redémarrage simulés localement.
  Aucun accès à l'hébergement de l’utilisateur.
