# C57 — Reprendre le record invité à la création du compte

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Suivi de J6 | C26, C28, C29 |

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

## Décisions de conception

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
4. Pour les anciens profils, reprendre uniquement un résultat complet
   attribuable au compte. Préserver le record personnel même si le total
   seul subsiste. Les maxima de points et de distance peuvent provenir
   de parties différentes. Ne pas inventer les champs manquants.

## Interfaces

- Sur un profil sans propriétaire, `GameAccount::record_score` confie
  les quatre valeurs du vol à `ScoreQueue`. L’emplacement
  `score-account-<service>-guest` est local à l’appareil et reste
  exclu des envois. Il est distinct du profil synchronisé et des files
  identifiées par compte.
- `POST /v1/account` renvoie le pseudo et le code de secours. Après
  « J’ai noté le code », `GET /v1/devices` vérifie la clé de l’appareil
  et fournit l’identifiant du compte. [`GameAccount::bind`](../../app/game_account.cpp)
  confirme le rattachement du profil après écriture locale. Cette étape
  est commune à la création, à la liaison et à la récupération.
- Seule une réponse de création valide autorise la reprise. Le jeu garde
  la clé publique et le pseudo confirmé dans `created-account-<service>`
  jusqu’au transfert. Au redémarrage, il vérifie à nouveau l’appareil.
  Après rattachement, `ScoreQueue::take_guest` conserve le meilleur des
  deux résultats et écrit la file du compte avant de retirer le vol invité.
- `update_leaderboard` envoie le résultat de `ScoreQueue` par `POST /v1/score`.
  L’acceptation déclenche une nouvelle lecture par `GET /v1/leaderboard`
  si le trophée est déjà ouvert, sinon à la prochaine ouverture.
- Le trophée lit `AccountFrame::guest_score` pour indiquer les points
  qu’un invité peut envoyer à l’inscription. Ce nombre provient du vol
  complet admissible. Le rang et le score classé restent ceux du serveur.

## Diagnostic T1 sur la 0.41.0

Le code du jeu et du serveur testé est identique à celui de `v0.41.0`.
Essais sans interface en natif et en WebAssembly sous Chromium,
avec le serveur Go sur `127.0.0.1:5757`, une base SQLite neuve par série
et des comptes de test. Le simulateur du jeu calcule les résultats à
200 m/s, sans obstacle, avec une fin déclenchée au score voulu. Aucun
accès à la production ni aux données du joueur qui a signalé le problème.

### Résultats observés

Le serveur a accepté les trois scores de départ de 12 000, 10 000 et
8 000 points. Les deux clients donnent les mêmes résultats après relance
du programme ou rechargement de la page.

| Étape | Record du profil | Résultat en attente | Classement du joueur |
|---|---|---|---|
| 9 000 puis 4 000 en invité | 9 000 sur l’appareil | Aucun | Consultation anonyme, podium inchangé |
| Création confirmée et profil synchronisé | 9 000 sur l’appareil et le serveur | Aucun | Aucune ligne, score et rang à zéro |
| Redémarrage et vérification du compte | 9 000 des deux côtés | Aucun | Toujours sans rang |
| Nouveau vol de 4 000 sur ce compte, fermeture avant envoi | 9 000 des deux côtés | 4 000, 40 000 m, 200 000 ms, ×1 | Toujours sans rang |
| Redémarrage et envoi automatique | 9 000 des deux côtés | Aucun | 4 000, 4ᵉ place |

Sur le web, le défaut se reproduit aussi en créant le compte juste après
les 9 000 points. À l’inscription, le client envoie `PUT /v1/profile`
sans appeler `POST /v1/score`. Le profil enregistré dans SQLite est
identique à celui de l’appareil. Le trophée invite alors à terminer un vol.

Deux contrôles isolent la cause. En natif, un autre compte créé **avant**
son vol de 9 000 obtient la 3ᵉ place. Sur les deux clients, un envoi de
test signé du seul champ `score` à 9 000 reçoit `422 implausible_score`.
Le serveur laisse le classement intact.

### Ce qui reste d’un ancien vol

- En fin de partie, [le jeu](../../app/main.cpp) transmet les points et
  les mètres de `FinishedGame`, le temps de simulation hors pauses et le
  multiplicateur de départ. [`GameAccount::record_score`](../../app/game_account.cpp)
  s’arrête si le joueur est invité. Le retour à l’accueil réinitialise le vol.
- [Le profil](../../game/progress/src/progress.cpp) conserve des maxima
  indépendants, y compris lors d’un abandon. Après les deux vols, le
  profil et sa copie de secours contiennent 9 000 points et 90 000 m,
  sans durée ni multiplicateur de départ. Ces fichiers en natif et les
  entrées de `localStorage` sur le web ne permettent pas d’associer les
  deux maxima à un même vol. Les journaux éventuels ne donnent pas la
  durée requise. La table `scores` ne garde que le meilleur total accepté
  par compte.
- [La file d’envoi](../../app/leaderboard.cpp) peut encore contenir les
  quatre valeurs pour un compte déjà lié au même service. Elle reprend
  après vérification de ce compte. La 0.41.0 n’y écrit aucun vol invité.
  Un vol ultérieur, même classé, ne permet pas de compléter l’ancien.

### Traitement validé à T1

1. **Anciens records.** Garder le record personnel. Reprendre uniquement
   un résultat admissible complet dont le rattachement est établi. Si le
   joueur du cas signalé ne dispose que du profil, il faudra un nouveau
   vol admissible pour entrer au classement. Un score inférieur suffit.
   Classer le total seul demanderait de modifier le serveur et de déroger
   à ses [contrôles](../../server/scores.go).
2. **Prochaines créations.** Garder le meilleur vol invité admissible sur
   l’appareil. Après création confirmée et rattachement du profil, le
   transférer automatiquement une seule fois à la file du nouveau compte.
   Exclure la liaison et la récupération. Après acceptation, actualiser
   le classement ouvert et afficher le rang actuel. Le serveur sait déjà
   traiter ce résultat.

En cas d’échec, garder le vol invité. Si la réponse de création elle-même
se perd, la liste des appareils ne prouve pas qu’il s’agissait d’une
création. Dans ce cas, conserver le protocole actuel et suspendre l’envoi.

## Tâches

- [x] T1 — Reproduire sur la 0.41.0 avec un serveur de test et un podium
  connu. Comparer les données avant et après inscription et redémarrage.
  Déterminer ce qui est récupérable pour un compte déjà créé. Présenter
  les cas avec et sans résultat complet et l’impact éventuel sur le serveur.

**Validation du 27/12/2026** — Traitement des anciens records et
comportement à la création du compte approuvés.

- [x] T2 — Mémoriser le meilleur vol invité admissible. Vérifier deux vols
  de scores différents, une partie abandonnée, un départ avec bonus,
  une partie assistée et un redémarrage avant l’inscription.
- [x] T3 — Rattacher le résultat à la création confirmée, gérer les anciens
  profils selon la décision de T1 et actualiser le rang. Vérifier une
  inscription interrompue, une réponse perdue et un meilleur vol pendant l’envoi.
- [x] T4 — Vérifier le parcours complet avec deux appareils et deux comptes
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

Une fermeture peut faire perdre un résultat ou une confirmation de création
que l’appareil n’a pas pu écrire. Un ancien record isolé ne suffit pas
pour soumettre un vol. Aucun champ manquant n’est reconstitué.

## Journal

- 2026-12-26 — L’utilisateur désigne C57 comme prochain chantier. Un joueur
  explique avoir manqué le podium après avoir créé son compte à la suite
  de son meilleur vol. Fiche préparée, réalisation en attente de validation.
- 2026-12-27 — Lancement de T1 sur `c57-record-invite`. Reproduire le cas
  sur un serveur de test et soumettre les options de reprise à l’utilisateur avant T2.
- 2026-12-27 — T1 terminée. Défaut reproduit en natif et sous Chromium. Le jeu
  synchronise le record invité sans le soumettre. La reprise fonctionne
  pour un vol déjà dans la file du compte. Voir le diagnostic ci-dessus.
  Aucun changement du jeu ou du serveur. `go test ./...` dans `server/`
  et `just check` réussis, dont `just test`, 45 369 raccords et 100 parcours.
  Compilation native de débogage sans avertissement. L’analyse statique
  en signale 15 dans des fichiers inchangés. La compilation WebGPU
  réussit avec Binaryen 134 au lieu de la version 133 attendue.
  Pause avant T2 pour valider le traitement des anciens records et la
  reprise à la création du compte.
- 2026-12-27 — Diagnostic et deux recommandations de T1 validés.
  Reprise de T2 à T4 sur `c57-record-invite` après le diagnostic de T1.
- 2026-12-27 — T2. Après 9 000 puis 4 000 points, la file invitée
  contient toujours le vol de 9 000 au redémarrage. Un abandon à 10 000
  et un essai assisté à 12 000 le laissent intact. Consultation anonyme
  sans création de clé. Un profil déjà rattaché reste exclu après
  suppression du compte. Avec ×2 et jetpack achetés, le résultat de test
  garde 9 000 points, 81 240 m, 382 400 ms et la base ×1.
- 2026-12-27 — T3. Décision confirmée pour la perte de la réponse de
  création. Après « Actualiser », le profil conserve ses 9 000 points
  sans envoi du vol. Aucun changement de protocole. Avec la confirmation,
  le classement indique 9 000 et le rang 3 en natif et sous Chromium,
  même après redémarrage. Vérifications sur serveur local avec un pseudo
  refusé puis corrigé, une fermeture à l’écran du code, une réponse de
  vérification perdue et une écriture de la file du compte refusée puis
  rétablie. Le trophée déjà ouvert affiche le rang à la reprise du réseau.
  La perte de la réponse du score laisse une seule ligne après nouvel envoi.
  Un vol de 11 000 terminé pendant l’envoi de 9 000 prend la 2ᵉ place.
- 2026-12-27 — T4. Parcours vérifié avec des vols simulés, le client
  natif et le client WebAssembly sous Chromium, sans partie manuelle.
  Après 9 000 puis 4 000, une fermeture avant inscription et une autre
  après, le compte garde la 3ᵉ place. Un vol connecté inférieur ne la
  remplace pas. Avec dix scores supérieurs, le serveur renvoie le rang 11.
  Les achats, les missions et les réglages de test sont conservés.
- 2026-12-27 — Deux dossiers natifs et deux comptes de test. Lier le
  second appareil avec 14 000 en invité conserve les 12 000 classés.
  Un nouveau vol connecté à 13 000 apparaît sur les deux appareils.
  La récupération laisse les 8 000 classés dans un autre essai. Les
  15 000 en attente sur l’appareil révoqué ne passent pas au compte
  suivant, même après fusion du profil. La mise à jour depuis la 0.41.0
  conserve les 9 000 personnels et reprend les 4 000 déjà en attente
  pour le compte. Le [guide](../EN-LIGNE.md#5-consulter-le-classement)
  et les textes du trophée précisent la différence.
- 2026-12-27 — Contrôles de T2 à T4 réussis sur la version finale.
  `just test`, `just lint-changed`, `just check` et tests Go du serveur.
  Les 15 avertissements de l’analyse complète sont identiques à ceux de
  T1. Même avertissement de version Binaryen à la compilation WebGPU.
  Le trophée tient dans les zones sûres en 280 × 540 et 568 × 280,
  y compris avec un score invité de dix chiffres. Serveur local arrêté.
- 2026-12-27 — Validation finale et intégration sur `main` avec C50.
  Aucun changement de serveur ou de protocole. Publication à venir.
