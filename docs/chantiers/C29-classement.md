# C29 — Classement en ligne

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J6 | C26, C27 |

## Objectif et périmètre

Voir les meilleurs scores et son rang dans le jeu. Un record par compte.
Aucune simulation en temps réel sur le serveur.

## Décisions et interfaces

La signature identifie l'appareil. Le serveur vérifie la plausibilité du
résultat indépendamment du profil synchronisé. Décrire les limites de ces
contrôles et exclure les parties aidées par les outils de développement.

## Tâches et critères

- [x] T1 — Soumission depuis le jeu et affichage du classement.
- [x] T2 — Vérifier rejet des incohérences, tri, record et reprise hors ligne.

## Journal

- 2026-12-25 — Dernier chantier autorisé. Aucune publication à la clôture.

- 2026-12-26 — Démarrage après vérification de C28.
- 2026-12-26 — Essai HTTP avec douze comptes temporaires. Dix entrées
  affichables, rang personnel 12 pour le dernier compte, égalité départagée
  par le nom anonyme. Un résultat inférieur ne remplace pas le record.
  Le serveur refuse un score incompatible avec la distance parcourue.
- 2026-12-26 — Intégration dans `a67605a`. Le trophée donne accès au
  classement, avec le rang du compte même au-delà de la dixième place.
  Le jeu envoie les résultats de vols terminés, hors abandons et parties
  assistées. Le meilleur résultat non envoyé est conservé pour le compte
  et le service concernés. Les tests couvrent les réponses tardives et
  la perte de connexion, sans transfert du score à un autre compte.
- 2026-12-26 — Essai de deux comptes avec serveur temporaire et résultats
  de test. Un record importé reste absent du classement. Un meilleur score
  arrivé en cours d'envoi est conservé. Après une coupure, la reprise met
  à jour le rang de l'autre compte. Interactions vérifiées dans les zones
  sûres de 280 × 540 et 568 × 280. Pas de partie manuelle. Le contrôle
  de plausibilité ne protège pas contre un résultat inventé cohérent.
- 2026-12-26 — Le trophée ouvre directement le classement. Sans compte,
  `GET /v1/leaderboard` ne renvoie que le top 10. L'écran indique comment
  se connecter pour y apparaître. Avec une identité liée, la réponse
  signée inclut le rang personnel. Le pseudo est affiché quand il existe.
  L'identifiant permanent départage les égalités, même après renommage.
  Le test du client Wasm sous Chromium a vérifié la lecture invitée sans
  défi de signature ni création de clé. Un compte temporaire a aussi permis
  de vérifier la saisie et l'affichage du pseudo dans les menus.
- 2026-12-26 — Refonte visuelle demandée par l’utilisateur. Podium or, argent
  et bronze pour les trois premiers, médailles sur des lignes pleine largeur
  si les pseudos ne tiennent pas. Les autres places ont chacune une ligne
  avec un score aligné à droite. Le rang du joueur se distingue en turquoise
  et reste visible dans un bandeau, même en dehors du top 10. Les visiteurs
  voient comment rejoindre le classement. Sans score, un trophée invite
  au premier vol. En paysage, les résultats se répartissent sur deux colonnes.
- 2026-12-26 — Rendu dans `2469a53`. Contrôle des menus sous Chromium
  WebGL2, sans partie, avec des entrées de test. Vérification des tableaux
  vides, à une, deux, trois, quatre et dix places, des pseudos de 16
  caractères et du rang personnel. Formats testés de 280 à 980 pixels de
  large, en portrait et paysage. 70 tests natifs ciblés réussis.
