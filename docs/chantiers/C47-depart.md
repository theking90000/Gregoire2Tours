# C47 — Achat du score ×2 et du jetpack au départ

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J7 | C28, C29, C42, C45 |

## Objectif

« J'ai 250 pièces. Je sélectionne le score ×2 et le jetpack pour 200 pièces.
Je décolle avec les deux effets actifs et il me reste 50 pièces. Si je
rejoue, je repars gratuitement. »

## Périmètre

- Achat facultatif en pièces du jeu pour **un vol ordinaire**, depuis
  l'accueil ou l'écran de fin. Les deux bonus se choisissent séparément.
- Les améliorations permanentes restent dans [C45](C45-bonus.md).
  Aucun abonnement, achat en argent réel ou renouvellement automatique.

## Décisions de conception

Martin a validé les prix, les modes et les règles de classement le
26/12/2026. Le parcours d'achat sera validé sur la maquette.

1. Un bouton secondaire **Préparer le vol** ouvre les deux offres, avec
   leur durée, le total et le solde après achat. « Décoller · 200 pièces »
   confirme les deux ensemble. Annuler efface le choix. Toucher pour jouer
   ou « Rejouer » hors du panneau lance toujours une partie gratuite.
2. Compter **50 pièces pour le score ×2** et **150 pour le jetpack**,
   soit **200 pièces pour les deux**.
   Le premier double les points uniquement. Le second permet aussi de
   récupérer des pièces en altitude.
3. Débiter une seule fois après contrôle du solde au lancement effectif.
   Les durées acquises commencent au premier instant de vol contrôlable,
   après la séquence de décollage. Un même bonus repris en vol repart
   à pleine durée. Deux ×2 successifs ne donnent jamais ×4.
4. Réserver les achats au vol ordinaire. Le tutoriel et le défi du jour
   restent sans achat de départ. Dès qu'un bonus est acheté au départ,
   le score peut améliorer le record personnel mais ne rejoint pas le
   classement public. Les bonus ramassés en vol restent autorisés en compétition.

## Interfaces

Réutiliser `progress::standing`, les dépenses par appareil et la fusion de
[C28](C28-synchronisation.md). Transmettre le choix au départ dans
`rules::Game` et appliquer les bonus de C25 aux durées de C45. Le choix
en attente reste local à l'écran. Garder les contrôles de score de C29.
Filtrer le score d'un vol avec achat avant sa mise en attente pour envoi,
y compris hors ligne. Préserver le meilleur score admissible déjà en attente.

## Mesures de T1

### Coût du départ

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

**Décision après les mesures.** Vu l'avance mesurée, Martin réserve le
classement public aux départs gratuits. Le filtrage revient au jeu, car
le serveur ne distingue pas un achat d'une prise en vol.

## Maquette interactive de T2

Depuis `tools/gallery`, lancer
`./node_modules/.bin/vite --host 127.0.0.1 --port 5187 --strictPort`.
Les achats sont simulés. La maquette ne modifie aucune sauvegarde.

- Depuis [l'accueil](http://127.0.0.1:5187/interface.html?screen=title&device=portrait&balance=250&safe=0)
  ou [la fin de partie](http://127.0.0.1:5187/interface.html?screen=over&device=portrait&balance=123&safe=0),
  toucher **Préparer le vol**. L'accueil permet toujours de jouer directement
  et **Rejouer** reste gratuit. Le bilan de l'exemple ajoute les 127 pièces
  du vol aux 123 pièces de départ.
- Avec [les deux bonus sélectionnés](http://127.0.0.1:5187/interface.html?screen=prepare&device=portrait&balance=250&bonus=both&safe=0),
  la dépense est de 200 pièces sur 250. Toucher une ligne pour retirer ou
  ajouter le bonus. Le prix, le solde prévu et la mention de classement
  suivent le choix. **Annuler** efface la sélection.
- Sur [petit écran en paysage](http://127.0.0.1:5187/interface.html?screen=prepare&device=mini-landscape&balance=120&bonus=both&safe=0),
  il manque 80 pièces pour les deux bonus. Le bouton de départ est grisé.
  Retirer le jetpack pour rendre le départ avec le score ×2 possible.

Les paramètres `x2` et `afterburner` règlent les niveaux de 1 à 6.
Les durées reprennent les améliorations permanentes de C45.

## Tâches

- [ ] T1 — Comparer les pièces accessibles en altitude aux niveaux 1 et 6
  avec le prix proposé. Vérifier les limites de score de C29 pour un
  départ combiné avec le multiplicateur de missions maximal.

**⏸ Pause levée le 26/12/2026.** Prix, modes et classement validés.

- [ ] T2 — Maquetter les deux entrées et le panneau, avec un solde suffisant
  puis insuffisant. Montrer aussi le départ gratuit sur petit écran.

**⏸ Pause : validation par l'utilisateur** du parcours d'achat.

- [ ] T3 — Relier confirmation et dépense. Vérifier annulation, solde modifié
  depuis l'ouverture, double appui, sauvegarde impossible et reprise hors
  ligne. Un achat refusé ne retire aucune pièce et n'active aucun effet.
- [ ] T4 — Intégrer les quatre départs possibles. Vérifier la première
  seconde de vol, la pause, la reprise du même bonus et la relance gratuite.
  Confirmer la dépense sur un second appareil. Vérifier qu'un record avec
  achat reste personnel et qu'un score admissible inférieur peut encore
  être envoyé, même après une coupure.

## Critères de fin

- Je peux partir gratuitement sans étape supplémentaire, ou choisir un ou
  deux bonus dont le coût et la durée sont visibles avant de payer.
- Les jauges sont pleines au départ et le solde ne baisse qu'une fois.
  Le vol suivant n'a gardé aucune sélection.
- Avant de payer, je vois que ce vol sera hors classement. Mon record
  personnel peut progresser et je peux rejouer gratuitement pour le classement.

## Risques et questions ouvertes

Un record personnel supérieur au record classé peut surprendre. Signaler
clairement le statut du vol avant confirmation. Si le départ échoue
après confirmation, éviter tout débit sans contrepartie.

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
  réservé aux départs gratuits. Début de la maquette T2.
- 2026-12-26 — T2 proposée dans la galerie. Sélection des quatre départs,
  annulation, dépense simulée, solde insuffisant et départ gratuit vérifiés
  dans Chromium au clic et au toucher simulé. Le tutoriel et le défi du
  jour restent sans offre. Contrôles de disposition sur sept formats et
  `just test` réussis. Captures locales dans `build/c47/maquette/`.
  Le blocage de C52 reste ouvert. Pause avant T3 pour valider la maquette.
