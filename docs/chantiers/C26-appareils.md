# C26 — Comptes et appareils

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J6 | C30, C27 |

## Objectif et périmètre

Créer un compte sans e-mail ni mot de passe depuis le jeu, lier un autre
appareil et récupérer l'accès après perte. Le jeu reste local par défaut.

## Décisions et interfaces

Une paire de clés par appareil. La clé privée ne sort pas de l'appareil.
Un code court permet la liaison et un code de secours permet la récupération.
Les clés d'accès synchronisées du système compliqueraient la prise en charge
commune aux plateformes. Le code de secours est indépendant du fournisseur.

## Tâches et critères

- [ ] T1 — Client asynchrone, identité locale persistante et signatures.
- [ ] T2 — Création, liaison, appareils, révocation et secours dans le jeu.
- [ ] T3 — Tester les échanges avec un serveur local et les échecs hors ligne.

## Journal

- 2026-12-25 — Périmètre autorisé dans J6. Aucun serveur public à contacter.

- 2026-12-26 — Démarrage après vérification de C27.
