# C47 — Achat du score ×2 et du jetpack en début de vol

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J7 | C28, C29, C42, C45 |

## Objectif

« Je touche l'écran pour jouer et je décolle comme d'habitude. Deux
boutons apparaissent en bas à droite. Je touche le ×2, il s'active aussitôt
et je continue à piloter. Si je ne touche à rien, les offres disparaissent
et je garde toutes mes pièces. »

## Périmètre

- Deux achats facultatifs pour le vol ordinaire en cours. L'accueil,
  le bilan et « Rejouer » restent inchangés. Aucun écran de préparation,
  de sélection ou de confirmation.
- Les améliorations permanentes restent dans [C45](C45-bonus.md).
  Aucun achat en argent réel ni renouvellement automatique.

## Décisions de conception

Martin a validé le 26/12/2026 les deux boutons en bas à droite pendant
les **8 premières secondes de vol** avec les ajustements ci-dessous.

1. Afficher les boutons dès que le pilote a la main après le décollage.
   Décompter uniquement le temps de vol. Suspendre les offres pendant
   la pause et les retirer à l'expiration ou en fin de partie.
2. Un toucher sur **Score ×2** dépense **50 pièces**. Un toucher sur
   **Jetpack** dépense **150 pièces**. Les deux achats restent indépendants.
   Avec 250 pièces et sans autre gain, le premier laisse 200 pièces et
   le second 50. Le ×2 double les points uniquement.
3. Proposer chaque bonus une fois par partie. Activer l'effet au moment
   de l'achat pour toute la durée acquise dans C45, même si les boutons
   disparaissent entre-temps. Garder l'autre bouton à sa place. Reprendre
   un même bonus en vol renouvelle sa durée sans multiplier son effet.
4. Reconnaître l'achat au relâchement sur le bouton. Un glissement reste
   un geste de pilotage. Un contact annulé, un solde insuffisant ou une
   offre expirée ne doivent entraîner aucune dépense.
5. Afficher l'icône et le prix de chaque offre. Garder le compteur de
   pièces du vol à sa place. Aucun solde supplémentaire, aucun temps
   chiffré, aucun message de classement. Les boutons clignotent doucement
   pendant les deux dernières secondes.
6. Chaque offre trop chère reste visible, grisée et inactive. Après
   l'achat du ×2 avec 150 pièces, il reste 100 pièces et le jetpack
   se grise immédiatement. Le solde exact suffit pour acheter.
7. Le tutoriel et le défi du jour ne présentent aucune offre. Les vols
   avec achat comptent pour le record personnel et le classement public
   dans les mêmes conditions que les autres vols ordinaires.

## Interfaces

- `GameFlow::offers(game, shop)` fournit `HudFrame::offers` via `Records`.
  La fenêtre suit `simulation().current().play_time`. La pause et le
  compte à rebours masquent les deux boutons. Le vol du tutoriel reste
  exclu même après la fin des indications. Rejouer le défi conserve son mode.
- `HudLayout::offers` garde deux places fixes dans la zone sûre.
  Seules les offres accessibles enregistrent un bouton. `HudInput::offer`
  signale un relâchement sur le bouton de départ. Le contact reste disponible
  pour `sim::Controls`. Seul un tap reconnu avant huit secondes déclenche
  une demande, datée comme les commandes de vol.
- Après chaque pas, avant les missions et le son, `GameFlow::buy_offers`
  traite les demandes dans l'ordre. `progress::flight_price` donne le prix.
  `progress::buy_for_flight` vérifie le solde et débite `coins_spent` sur
  cet appareil. `GameShop::buy_for_flight` écrit le profil immédiatement,
  même hors ligne. Une erreur rétablit le profil précédent avant la prochaine
  tentative d'écriture. En lecture seule, les deux offres restent grisées.
- Après une écriture réussie, `rules::Game::activate` applique le même
  effet qu'un ramassage de C25, avec la durée du niveau de C45.
  Seule la dépense persiste. C28 synchronise le profil entre les vols.
  C29 conserve sa file d'envoi et ses contrôles habituels.

## Mesures de T1

Ces mesures de référence supposent une activation à 0 m. Pour un achat
en cours de vol, la vitesse et la distance déjà parcourue peuvent modifier
les résultats. Refaire la comparaison au début et à la fin de la fenêtre en T4.

### Coût des bonus

Sur le parcours de [C45 T4](C45-bonus.md#mesures-après-intégration-t4)
(graine `0x2a`), le pilote suit les files et prend toutes les pièces
d'altitude. Le ×2 ne double que les points.

| Niveau | Jetpack / ×2 | Pièces d'altitude | Jetpack à 150 moins ces pièces | Duo à 200 moins ces pièces |
|---|---:|---:|---:|---:|
| 1 | 12 s / 20 s | 43 | 107 | 157 |
| 6 | 22 s / 50 s | 87 | 63 | 113 |

Les pièces d'altitude seules couvrent 29 % ou 58 % du jetpack. À la fin
de la descente, le compteur du duo indique 43 pièces au niveau 1 et 90
au niveau 6, dont 87 en altitude et 3 près du sol. En déduisant toutes
ces prises des 200 pièces, le coût net à cet instant serait de **157 et
110 pièces**, hors récompenses et suite du vol.

### Avantage à durée égale

Rejeu dans les Cimes avec le même pilotage, les deux bonus actifs dès
0 m et les missions au plafond ×30. À la fin de la descente, le ×2 agit
encore. Le témoin suit la même courbe de vitesse en terrain libre,
sans bonus ni ralentissement. Le temps exclut le décollage.

| Niveau | Temps de vol | Points du témoin | Points avec les deux bonus | Rapport |
|---|---:|---:|---:|---:|
| 1 | 13,12 s | 8 347 | 46 998 | ×5,63 |
| 6 | 23,12 s | 15 334 | 88 808 | ×5,79 |

### Contrôles de C29

**Calcul.** Le jetpack porte progressivement la vitesse à ×3. Le score
passe de 0,1 × 30 = 3 à 6 points par mètre pendant le ×2. Le client
transmet la base des missions (30), même quand le HUD affiche ×60.
Pour une durée positive de 24 h au plus et une base entière de 1 à 30,
[`plausible`](../../server/scores.go) vérifie distance et score positifs.
Sur ces deux vols de moins de 30 s, la distance arrondie doit rester
entre `100 × (t − 1)` et `3 × 250 × (t + 1/60) + 1` mètres pour `t` en
secondes. Avec la base 30 et les arrondis du score et de la distance
`d`, le score entier admis va de `3d − 2` à `6d + 3`.

**Rejeu jusqu'à la fin du vol**, sans commande après la descente.
[`ScoreQueue`](../../app/leaderboard.cpp) a produit les deux résultats
ci-dessous. Le serveur Go testé hors ligne (`httptest`, comptes et bases
temporaires) les a acceptés et renvoyés au classement local.

| Niveau | Durée | Distance | Score | Plafond de score | Réponse |
|---|---:|---:|---:|---:|---|
| 1 | 17 783 ms | 8 864 m | 53 186 | 53 187 | HTTP 200 |
| 6 | 27 167 ms | 15 750 m | 94 499 | 94 503 | HTTP 200 |

Dans les deux cas, remplacer la base par 60 ou porter le score à `6d + 4`
donne HTTP 422. Aucun seuil à relever. La sonde applique les effets dans
`rules::Game`. L'option de test `--bonus` reste exclue du classement.

**Décision finale.** Martin autorise les scores des vols avec achat au
classement public. Les vérifications ordinaires du serveur restent en place.

## Maquette interactive de T2

Depuis `tools/gallery`, lancer
`./node_modules/.bin/vite --host 127.0.0.1 --port 5187 --strictPort`.
La galerie simule le défilement, le score, la montée et la durée des effets.
Le solde de démonstration détermine quelles offres sont accessibles.
Seules les pièces du vol apparaissent en haut à droite. Aucune sauvegarde
n'est modifiée.

- [Début du vol, 250 pièces](http://127.0.0.1:5187/interface.html?screen=flight&device=portrait&balance=250&safe=0)
  — essayer chaque bouton, puis les deux à la suite.
- [Petit écran en paysage, 120 pièces](http://127.0.0.1:5187/interface.html?screen=flight&device=mini-landscape&balance=120&safe=0)
  — seul le ×2 est accessible.
- [Après neuf secondes](http://127.0.0.1:5187/interface.html?screen=flight&device=portrait&balance=250&at=9&safe=0)
  — les deux offres ont disparu.

Les paramètres `x2` et `afterburner` règlent les niveaux de 1 à 6.
Le bouton « Rejouer la transition » de la galerie relance l'aperçu.
Un glissement annule l'achat. Le pilotage et les collisions relèvent du jeu.

## Tâches

- [ ] T1 — Comparer les pièces accessibles en altitude aux niveaux 1 et 6
  avec le prix proposé. Vérifier les limites de score de C29 pour un
  départ combiné avec le multiplicateur de missions maximal.

**⏸ Pause levée le 26/12/2026.** Prix, modes et classement validés.

- [ ] T2 — Maquetter les deux boutons en vol en portrait et paysage,
  avec un solde suffisant puis insuffisant. Montrer leur apparition,
  leur activation et leur disparition. Vérifier le départ et la relance.

**⏸ Pause levée le 26/12/2026.** Martin valide la maquette en vol avec
le clignotement, les offres grisées et le maintien du classement.

- [ ] T3 — Relier chaque bouton à l'achat et à l'activation en vol.
  Vérifier les glissements, le double toucher, l'expiration pendant un
  geste, la pause, le solde, les échecs de sauvegarde et le jeu hors ligne.
- [ ] T4 — Vérifier les quatre combinaisons à différents instants du vol,
  aux niveaux 1 et 6. Tester la reprise du même bonus, la relance, le
  tutoriel et le défi du jour. Vérifier le solde sur un second appareil
  et l'envoi au classement d'un score réalisé avec achat.

## Critères de fin

- Je joue et je rejoue en un geste, sans achat ni étape supplémentaire.
- Je peux acheter un bonus ou les deux en pilotant. Chaque achat coûte
  le prix indiqué, une seule fois. L'effet part à pleine durée.
- Je peux ignorer les offres sans perdre de pièces. Une fois les boutons
  disparus, la zone retrouve son fonctionnement habituel.
- Si je n'ai pas assez de pièces, l'offre reste grisée. Un achat n'empêche
  pas mon score de figurer au classement.

## Risques et questions ouvertes

Vérifier sur téléphone que les offres ne couvrent ni l'avion ni les
obstacles et qu'une esquive commencée sur un bouton reste possible.
Vérifier que le clignotement laisse les prix lisibles.

## Journal

- 2026-12-26 — Martin demande le ×2 et le jetpack dès le début du vol.
  Prix, accès et conditions de compétition proposés, à valider.
- 2026-12-26 — Martin lance C47 après la clôture de C45. Mesures de T1
  et essais hors ligne dans `build/c47/` (`t1-probe.log`, `t1-server.log`).
  `just test` réussi. T1 reste non cochée car `just check` n'a pas été
  relancé en raison du blocage suivi dans C52.
  Pause avant T2 pour valider les prix, les modes et le classement.
- 2026-12-26 — Martin valide les achats pour un vol ordinaire à 50, 150
  ou 200 pièces, le maintien des records personnels et le classement
  réservé aux vols sans achat. Début de la maquette T2.
- 2026-12-26 — Première maquette T2 (`d2045dc`) refusée. Martin exclut
  tout ajout à l'accueil et au bilan pour lancer une partie. Il demande
  deux boutons d'achat en bas à droite pendant les 5 à 10 premières secondes
  du vol. Les prix et la règle de classement sont conservés.
- 2026-12-26 — Nouvelle maquette T2 dans la galerie. Depuis l'accueil ou
  « Rejouer », les offres apparaissent pendant huit secondes de vol.
  Essais dans Chromium au clic et au toucher simulé, y compris les deux
  ordres d'achat, un solde insuffisant, la pause, les glissements et le
  relâchement après expiration. Captures et contrôles dans `build/c47/vol/`.
  Pause avant T3 pour validation des boutons et de la durée.
- 2026-12-26 — Martin valide la disposition en vol. Il retire la restriction
  de classement et demande de supprimer la barre de solde et de temps,
  de faire clignoter les offres avant leur disparition et de garder les
  offres trop chères grisées. La pause de T2 est levée.
- 2026-12-26 — T3. Intégration dans le HUD et les règles, débit local
  avant activation. Tests du double appui, d'une deuxième demande devenue
  trop chère, du glissement, de l'annulation, de la pause et du dernier pas.
  La sonde locale `build/c47/t3-probe.log` vérifie qu'après une écriture
  refusée, la reprise conserve le solde et les changements antérieurs.
  `just test` réussi. T3 reste non cochée en raison du blocage de
  `just check` suivi dans C52.
