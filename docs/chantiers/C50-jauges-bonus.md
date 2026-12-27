# C50 — Finitions des jauges de bonus en vol

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Hors jalon | C12, C25, C45 |

## Objectif

L’utilisateur voit des bonus commencer avec une jauge déjà vide d'environ un quart.
À la prise, le disque doit paraître plein. À mi-durée, il en reste la moitié.
Le pilote doit reconnaître le bonus et voir ce qu'il lui reste d'un coup d'œil.

## Périmètre

Les cinq jauges en vol, leur apparition, leur remise à plein et leur disparition.
Examiner aussi la lisibilité de plusieurs effets simultanés sur petit écran.
Les niveaux du Hangar, les prix et les durées de [C45](C45-bonus.md)
restent inchangés.

## Décisions de conception validées

- Corriger le secteur coloré au dessin. Le temps restant et la fraction
  transmise à l'affichage sont corrects dès le contact.
- Conserver le disque de [C25](C25-power-ups.md), qui se vide depuis midi
  dans le sens horaire. Vérifier le cercle entier, le contraste de la partie
  écoulée et la place du symbole au centre.
- Une reprise remet le seul bonus concerné à plein. La pause fige les
  jauges. Un choc peut toujours consommer le bouclier avant la fin de sa durée.

## Interfaces

`rules::Game::activate` remet le temps restant à `PowerUpRules::duration`
après le décompte du pas. `app::Interface::build` envoie au HUD les secondes
restantes et la durée du niveau dans `HudFrame::power_ups` et `durations`.
`Hud::draw_power_up` divise les deux valeurs. `power_up_badge` et
`ui::Batch::pie` transmettent cette fraction au dessin du disque
(`params.x` du quad).

- Dans [`pie`](../../shaders/ui.glsl#L310), la part écoulée fixe l'angle
  depuis midi. Seule la limite mobile est lissée sur un pixel. À 0 et
  100 %, aucune ligne radiale ne traverse le disque.
- Le facteur `pulse` de `power_up_badge` agit sur le disque. Le symbole
  et son contour suivent l'opacité générale du HUD. Le Hangar garde la
  valeur par défaut de 1. La galerie applique le même clignotement.
- `Interface::build` indique à `MissionBanner::build` les deux limites
  à respecter en portrait, à droite des jauges et sous le compteur
  éventuel. Le bandeau conserve toute la largeur disponible entre la
  colonne de jauges et le bord droit.

## Tâches

- [x] T1 — Relever la première fraction affichée à la prise et au
  renouvellement pour les cinq bonus aux niveaux 1 et 6. Comparer les
  valeurs à l'image observée et isoler la première divergence.

**Pause levée le 2026-12-27.** Diagnostic et rendu validés avant T2.

- [x] T2 — Corriger le décalage à sa source et revoir le dessin des jauges.
  Présenter le même bonus à 100 %, 75 %, 50 % et 25 % de temps restant,
  puis les cinq ensemble, en portrait et paysage.
- [x] T3 — Vérifier dans le jeu la prise, le cumul, la pause, la reprise
  et la fin d'effet en natif et sur le web. Vérifier un profil déjà amélioré.

**Rendu final validé le 2026-12-27.**

## Critères de fin

- Dès la première image visible, je vois un disque plein sans quart manquant.
- Le temps écoulé et la portion vidée concordent. Les symboles restent
  identifiables pendant le clignotement final.

## Risques et questions ouvertes

Une image peut couvrir plusieurs pas de jeu. Ne pas rallonger le bonus
ni retarder le compte à rebours pour compenser un défaut visuel.

## Diagnostic T1 avant correction

### Mesures au contact et au renouvellement

Sur la 0.41.0, à un dessin par pas de 1/60 s, **les 20 contacts donnent
100 %** dans les règles, dans le HUD et dans la commande de dessin.
La première image montre un disque plein. Puis le quart supérieur droit
s'assombrit d'un coup. Chaque bonus a été mesuré séparément. La prise et
le renouvellement donnent les mêmes valeurs et les mêmes images.

| Bonus | Niveau | Restant / durée au contact | Disque à 75 % après | Part restante à cet instant (jeu et HUD) |
|---|---:|---:|---:|---:|
| Postcombustion | 1 | 12 / 12 s | 16,7 ms | 99,861 % |
| Postcombustion | 6 | 22 / 22 s | 33,3 ms | 99,848 % |
| Aimant, score ×2, super-saut | 1 | 20 / 20 s | 33,3 ms | 99,833 % |
| Aimant, score ×2, super-saut | 6 | 50 / 50 s | 50,0 ms | 99,900 % |
| Bouclier | 1 | 30 / 30 s | 33,3 ms | 99,889 % |
| Bouclier | 6 | 60 / 60 s | 66,7 ms | 99,889 % |

L'animation d'entrée déplace le HUD entre 0,15 et 0,40 s du décollage.
Le vol commence à 1,20 s. À chaque contact, le HUD est déjà en place,
sans décalage vertical et à pleine opacité. La jauge n'a pas d'entrée propre.

### Première divergence

Dans `pie` de `shaders/ui.glsl` sur la 0.41.0,
`share > 0.999` donne un disque plein. Dès que cette condition cesse
d'être vraie, `max(from, noon)` masque tout le quart supérieur droit.
Dans ce quart, `noon` vaut la coordonnée horizontale positive du pixel,
même si l'angle calculé dans `from` le place dans la partie restante.
Ce calcul explique aussi pourquoi le secteur sombre ne peut plus grandir
avant qu'un quart de la durée soit réellement écoulé.

### Conditions et limites

- Deux contacts par bonus et par niveau sur une piste de test à bonus
  unique, avec les règles de capture et les durées du jeu. La deuxième
  postcombustion se prend sur une marche pendant la montée. Ces placements
  rapprochés servent à provoquer le renouvellement pendant l'effet.
- Rendu natif hors écran avec `ui::Renderer` et le shader du jeu, OpenGL
  logiciel, 390 × 844, disque de 44 pixels, fond uni. Sur les 16 images
  par contact de 0 à 250 ms, la couronne entre 16 et 18,5 pixels du centre
  évite le symbole et la bordure. Elle passe de 248 à 186 pixels colorés
  sur 248. Les 62 pixels perdus sont tous dans le quart supérieur droit.
- À 30 images/s simulées, si la postcombustion de niveau 1 est prise
  au premier des deux pas d'une image, le premier dessin montre déjà
  75 %. Si la prise a lieu au second pas, le premier dessin est plein.
  À 15 images/s, tous les bonus sauf le bouclier de niveau 6 peuvent
  apparaître à 75 %.
- **Hypothèse pour la partie signalée.** L'image pleine a pu passer
  inaperçue ou ne jamais être dessinée. La cadence de l'appareil reste
  inconnue. Aucun essai du jeu en navigateur ou sur téléphone
  à ce stade. Les images et les mesures locales sont dans `build/c50/releve.html`
  et `build/c50/contacts.csv`.

### Rendu validé

Conserver le disque de 44 points et le symbole blanc au centre. À la prise
et au renouvellement, le disque paraît plein puis la zone sombre progresse
depuis midi dans le sens horaire, en proportion du temps écoulé. À mi-durée,
la moitié gauche reste colorée. Garder le symbole lisible pendant le
clignotement final. Corriger le calcul du secteur sans figer la jauge
au départ ni décaler le décompte.

## Rendu T2

Le comparatif local `build/c50/current/jauges.html` présente les cinq
bonus de niveau 1 activés au départ. Les captures natives hors écran
montrent chaque instant en portrait et paysage, en 390 × 844 et
320 × 568, sans avancer la simulation entre les formats.

| Temps de vol | Postcombustion | Aimant, score ×2, super-saut | Bouclier |
|---|---:|---:|---:|
| Départ | 100 % | 100 % | 100 % |
| 3 s | 75 % | 85 % | 90 % |
| 6 s | 50 % | 70 % | 80 % |
| 9 s | 25 % | 55 % | 70 % |

La couronne de mesure de T1 donne successivement 248, 186, 124 et
62 pixels colorés pour la postcombustion à 390 × 844 et 844 × 390.
Sur les 440 dessins de T1 rejoués avec le nouveau shader, les 20 prises
et renouvellements donnent 248 pixels colorés au contact. À 60, 30 et
15 images/s simulées, le quart ne disparaît plus d'un coup. Si plusieurs
pas précèdent la première image, seule la part de temps réellement
écoulée commence à s'assombrir.

En portrait, le bandeau « Mission accomplie ! » pouvait cacher la deuxième
jauge. Il laisse maintenant libre la colonne des bonus et passe sous le
compteur du Hoverboard quand celui-ci est visible. Cette disposition évite
de comprimer le texte à droite du compteur sur un écran de 280 × 500.
Le placement en paysage reste inchangé.

## Vérifications T3

- **Natif hors écran.** Dans le jeu, l'achat de score ×2 en vol
  fait passer sa jauge de 81,08 % à 100 % en un pas. L'aimant, le
  bouclier et le compteur du Hoverboard continuent de descendre.
  Le super-saut et la postcombustion sont ensuite ramassés sur le
  parcours. Le bandeau de mission laisse les jauges visibles jusque
  sur l'écran de test de 280 × 500.
- **Profil amélioré.** Le profil de test a été rechargé en mémoire après
  l'achat des cinq améliorations de chaque bonus via `GameShop`. Sur
  une piste de test en natif, les cinq effets se cumulent. Les temps
  et les jauges restent fixes pendant 60 pas de pause et 100 pas de
  compte à rebours, puis repartent au pas suivant. Dans un autre essai,
  un choc consomme le bouclier et laisse le score ×2 actif.
  Pendant le clignotement, l'opacité du disque varie de 77 à 255
  sur 255. Celle du symbole reste à 255.
- **Fin des effets.** La postcombustion expire à 22 s au niveau 6.
  Pour les durées de 50 et 60 s, un résidu d'arrondi dans le temps
  restant maintient l'effet un pas de plus (16,7 ms). Le dessin suit
  cette valeur. Le décompte et les durées restent inchangés.
- **Chromium, WebGL2 et WebGPU.** En portrait (390 × 844), les cinq
  jauges partent pleines et les quatre mesures de T2 se retrouvent
  à l'identique, jusqu'au nombre de pixels colorés. En paysage
  (568 × 320), seul le score ×2 remonte au renouvellement. Il passe
  de 83 % à 99,58 % sur la première image suivante, cinq pas de
  décompte après l'achat à la cadence de test de 100 ms par image.
  Pause, reprise, collecte du super-saut et disparition des jauges
  expirées vérifiées dans les deux moteurs.
- **Dessin partagé.** Les six disques du Hangar restent pleins avant
  et après les cinq améliorations de la postcombustion sous WebGPU.
  En vol, elle dure alors 22 s. Le compteur du Hoverboard s'éteint
  à la fin de son effet. Le symbole reste visible dans l'aperçu
  des bonus de la galerie pendant le clignotement.

Essais locaux, données en mémoire, horloge pilotée et rendu logiciel
(OpenGL sur Linux et Chromium avec SwiftShader). Les captures de vol
utilisent le mode invincible. Le choc est vérifié séparément dans les
règles du jeu. Au premier essai, Chromium a signalé la perte du
périphérique WebGPU. Les essais ont abouti après sélection explicite
de Vulkan avec SwiftShader.
Aucun essai sur téléphone physique ni contrôle Metal.
Les captures et relevés locaux sont dans `build/c50/current/` et
`build/c50/scenarios/`.

## Journal

- 2026-12-26 — L’utilisateur signale un départ visuel aux trois quarts et demande
  de revoir l'affichage des bonus. Finition séparée de C45, à planifier.
- 2026-12-27 — Lancement de T1 sur `c50-jauges`. Comparer les temps et
  le premier affichage des cinq bonus pour validation avant T2.
- 2026-12-27 — T1 reproduit le quart manquant sur les cinq bonus aux
  niveaux 1 et 6, à la prise et au renouvellement. Le calcul du secteur
  dans `shaders/ui.glsl` est en cause. Le jeu, le serveur, les durées et
  les prix restent inchangés. `just test` et `just check` réussis après
  une interruption du premier contrôle des raccords. Aucun blocage sur
  45 369 raccords et 100 parcours. L'analyse signale 15 avertissements sur
  du code inchangé. La compilation WebGPU passe avec un avertissement de
  version de Binaryen (134 au lieu de 133). **Pause avant T2** pour
  valider le diagnostic et le rendu proposé.
- 2026-12-27 — Diagnostic T1 et rendu validés. Reprise de T2 puis T3
  sur `c50-jauges` après le diagnostic de T1. Validation finale après T3.
- 2026-12-27 — T2 corrige le secteur au dessin et garde le symbole
  lisible en fin d'effet. Le bandeau de mission dégage les jauges en
  portrait, avec un test de non-recouvrement. Les durées, règles et
  prix restent inchangés. `just test`, `just lint-changed`, `just check`
  et compilations WebGL2 et WebGPU réussis. Les 15 avertissements de
  l'analyse complète sont identiques à ceux de T1. Emscripten signale
  toujours Binaryen 134 au lieu de 133 à l'édition de liens.
- 2026-12-27 — T3 vérifie le cumul, le renouvellement, la pause, la
  reprise et la fin des effets en natif, WebGL2 et WebGPU. Profil
  de niveau 6 rechargé en natif, amélioration dans le Hangar sous
  WebGPU. Aucun blocage sur les 45 369 raccords et 100 parcours de
  `just check`. Dernier `just test` réussi après T2 avec 78 groupes
  natifs et 190 tests JavaScript.
- 2026-12-27 — Rendu validé et intégré sur `main` avec C57. Les durées
  et les prix sont inchangés. Publication à venir.
