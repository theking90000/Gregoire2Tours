# C26 — Comptes et appareils

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J6 | C30, C27 |

## Objectif et périmètre

Créer un compte sans e-mail ni mot de passe depuis le jeu, lier un autre
appareil et récupérer l'accès après perte. Le jeu reste local par défaut.

## Décisions et interfaces

Une paire de clés par appareil. La clé privée ne sort pas de l'appareil.
La liaison utilise six chiffres. La récupération demande le pseudo actuel
et un code de secours à huit chiffres.
Les clés d'accès synchronisées du système compliqueraient la prise en charge
commune aux plateformes. Le code de secours est indépendant du fournisseur.

## Tâches et critères

- [x] T1 — Client asynchrone, identité locale persistante et signatures.
- [x] T2 — Création, liaison, appareils, révocation et secours dans le jeu.
- [x] T3 — Tester les échanges avec un serveur local et les échecs hors ligne.

## Journal

- 2026-12-25 — Périmètre autorisé dans J6. Aucun serveur public à contacter.

- 2026-12-26 — Démarrage après vérification de C27.
- 2026-12-26 — Client signé dans `04c0894`. `platform::SignedClient`
  accepte une seule demande à la fois. Une réponse de statut zéro signale
  un échec local ou réseau. L’identité est propre au service et au stockage
  local. En natif, le fichier de clé est réservé à son propriétaire sous
  Fedora. Dans le navigateur, IndexedDB conserve une clé privée non exportable.
  Essais avec une base temporaire, deux dossiers natifs et un client Wasm
  sous Chromium. La clé reste utilisable après rechargement. Création,
  liaison, révocation, récupération, suppression et coupure réseau vérifiées.
- 2026-12-26 — Menu intégré dans `923b052`. Depuis le trophée du record,
  `GameAccount` gère les appareils et la récupération. Le compte utilise un
  nom anonyme du serveur. L'identité locale et les réglages sont séparés du
  profil. Les signaux de liaison, actualisation et retrait sont disponibles
  pour la synchronisation. Deux instances temporaires de l'application ont
  vérifié ce parcours sans lancer de partie. Essais de saisie tactiles
  simulés sur petit écran. Compilations Fedora avec et sans service, WebGL2
  connecté. Aucun essai physique sur téléphone.
- 2026-12-26 — À la demande de l’utilisateur, déplacer la gestion du compte dans
  **Réglages → Compte** et réserver le trophée de l'accueil au classement.
  Le joueur peut choisir puis modifier son pseudo public. La saisie accepte
  de 3 à 16 lettres latines sans accent, chiffres, tirets ou tirets bas. La
  comparaison des noms ignore la casse. `PUT /v1/username` utilise une
  requête signée. `username` change sans toucher à l'identifiant permanent
  `name`, aux appareils, au profil ni aux scores. Les comptes existants
  gardent leur identifiant comme libellé tant qu'aucun pseudo n'est choisi.
- 2026-12-26 — L’utilisateur demande de passer de huit à six chiffres pour la
  liaison. Le code à usage unique reste valable trois minutes. Le code
  de secours et les identifiants de compte ne changent pas.
- 2026-12-26 — L’utilisateur demande que tout nouveau compte ait un pseudo
  choisi dès l'inscription. Le serveur réserve le pseudo et crée le compte
  en une seule transaction. Les anciens comptes restent utilisables.
- 2026-12-26 — L’utilisateur choisit huit chiffres pour le secours. Le joueur
  utilise son pseudo actuel, ou l'identifiant affiché pour un ancien compte
  sans pseudo. L'option **Ancien code** accepte les 32 caractères jusqu'à
  utilisation ou renouvellement. La récupération révoque les anciens
  appareils et fournit un nouveau code.
  Inscription avec correction d'un pseudo pris et récupération vérifiées
  dans Chromium en WebGL2 sur des comptes temporaires. WebGPU compilé
  seulement. Les 40 tests C++ ciblés et les 13 tests Go passent.
