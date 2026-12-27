# C57 — Reprendre le record invité à la création du compte

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | Suivi de J6 | C26, C28, C29 |

## Objectif

« J’ai fait le troisième meilleur score en jouant sans compte. J’ai créé
mon compte après la partie. J’ouvre le trophée et je vois mon score et
mon rang sans devoir refaire cette partie. »

Le rang dépend des résultats acceptés au moment où le classement est lu.
Le joueur garde son record même si le podium a changé entre-temps.

## Constat en 0.41.0

[C28](C28-synchronisation.md) conserve le maximum du profil.
[C29](C29-classement.md) classe uniquement des résultats de vol acceptés
par le serveur. La synchronisation du seul nombre de points ne soumet
aucune partie. Voir le [guide](../EN-LIGNE.md) et le
[contrat du serveur](../../server/README.md#score-et-classement).

## Périmètre

- Meilleur vol admissible en invité sur cet appareil, création d’un compte,
  redémarrage, envoi différé et affichage du rang. Couvrir le web et le natif.
- Examiner aussi les anciens profils et les comptes créés après le record,
  y compris le cas signalé. Distinguer les résultats récupérables des scores
  dont il ne reste que le total.
- Conserver les règles de classement, les achats, les missions et les
  réglages. La simple consultation du trophée reste anonyme. La liaison à
  un compte existant et la récupération de compte restent distinctes de
  la création. Aucun transfert automatique d’un compte à un autre.

## Décisions de conception proposées

1. Conserver localement le meilleur **résultat complet admissible** dès
   la fin du vol invité. Garder ensemble points, distance, durée de vol
   hors pauses et multiplicateur de départ. Un vol inférieur, un abandon
   ou un essai assisté ne l’écrase pas. Le ×2 et le jetpack achetés en jeu
   restent autorisés comme en C47.
2. À la confirmation de création et de rattachement du profil, confier ce
   résultat à la file du nouveau compte pour le service concerné. Le faire
   une seule fois, sans bouton ni écran supplémentaire. En cas d’échec
   de création, garder le résultat invité. Après rattachement, empêcher
   qu’une déconnexion ou un changement de compte ne le réattribue.
3. Réutiliser la soumission de C29. En cas de coupure, reprendre au prochain
   échange, même après redémarrage. Conserver un meilleur vol arrivé pendant
   l’envoi. Dès acceptation, actualiser le classement, même s’il est déjà
   ouvert. Afficher le rang renvoyé par le serveur, y compris hors du top 10.
4. Pour les anciens profils, rechercher d’abord une trace complète du même
   vol et son rattachement. Les maxima de points et de distance peuvent
   provenir de parties différentes. Ne pas inventer les champs manquants.
   Si le total seul subsiste, préserver le record personnel et présenter
   à l’utilisateur les possibilités de reprise et leurs limites avant toute
   dérogation aux contrôles actuels.

## Interfaces

Suivre le résultat de `progress::FinishedGame` jusqu’à
`GameAccount::record_score` et `ScoreQueue`. Vérifier quand
`GameAccount::bind` confirme la création et comment
`update_leaderboard` recharge le classement. Réutiliser
`POST /v1/score` et `GET /v1/leaderboard`. Évaluer à T1 si une évolution
du serveur est nécessaire pour les profils antérieurs.

## Tâches

- [ ] T1 — Reproduire sur la 0.41.0 avec un serveur de test et un podium
  connu. Comparer les données avant et après inscription et redémarrage.
  Déterminer ce qui est récupérable pour un compte déjà créé. Présenter
  les cas avec et sans résultat complet et l’impact éventuel sur le serveur.

**⏸ Pause : validation par l'utilisateur** du traitement des anciens records
et du comportement à la création du compte.

- [ ] T2 — Mémoriser le meilleur vol invité admissible. Vérifier deux vols
  de scores différents, une partie abandonnée, un départ avec bonus,
  une partie assistée et un redémarrage avant l’inscription.
- [ ] T3 — Rattacher le résultat à la création confirmée, gérer les anciens
  profils selon la décision de T1 et actualiser le rang. Vérifier une
  inscription interrompue, une réponse perdue et un meilleur vol pendant l’envoi.
- [ ] T4 — Vérifier le parcours complet avec deux appareils et deux comptes
  de test. Contrôler le podium, le rang hors top 10, la conservation d’un
  meilleur score en ligne et l’absence de transfert entre comptes. Actualiser
  le guide et le texte du trophée selon le comportement livré.

## Critères de fin

- Avec des scores de 12 000, 10 000 et 8 000 sur le serveur de test, je
  marque 9 000 en invité puis 4 000. Après inscription, je retrouve 9 000
  à la troisième place sans rejouer, même après avoir fermé le jeu.
- Si la connexion coupe, mon résultat est envoyé à la reprise et je garde
  une seule ligne au classement. Un score supérieur reste prioritaire.
- Mon record ne passe pas à un autre joueur. Le cas signalé sur une ancienne
  version a une réponse vérifiée et documentée.

## Risques et questions ouvertes

Un ancien record isolé ne suffit pas au serveur actuel. Vérifier dès T1
les données réellement disponibles avant de promettre une reprise rétroactive.
Une création interrompue doit rester récupérable sans attribuer le score
au mauvais compte.

## Journal

- 2026-12-26 — L’utilisateur désigne C57 comme prochain chantier. Un joueur
  explique avoir manqué le podium après avoir créé son compte à la suite
  de son meilleur vol. Fiche préparée, réalisation en attente de validation.
- 2026-12-27 — Lancement de T1 sur `c57-record-invite`. Reproduire le cas
  sur un serveur de test et soumettre les options de reprise à l’utilisateur avant T2.
