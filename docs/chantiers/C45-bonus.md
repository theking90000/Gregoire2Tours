# C45 — Accès aux améliorations et durée du jetpack

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J7 | C43 |

## Objectif

Depuis l'accueil, atteindre les cinq améliorations en un geste. Même au
niveau maximal, le jetpack (« Postcombustion » dans le jeu) doit rendre
la main au pilote assez vite pour qu'il continue à esquiver les obstacles.

## Périmètre

- Faciliter la découverte des améliorations permanentes et réduire le temps
  ajouté par les achats de postcombustion.
- Garder le Hangar, les niveaux acquis et les quatre autres bonus. L'achat
  pour un seul départ relève de [C47](C47-depart.md).

## Décisions de conception

Martin a validé le raccourci, les six durées et la grille de la maquette
`8d022bf` le 2026-12-26.

1. Ajouter un raccourci **Améliorations** avec une flèche de progression près
   de « Skins ». Donner les mêmes dimensions aux quatre boutons de l'accueil
   et centrer leurs libellés verticalement.
   Le raccourci ouvre directement l'onglet Bonus existant. Retour ramène à
   l'accueil. Le trophée et le départ en un geste gardent leur place.
   Cela révise la décision 1 de [C43](C43-ameliorations.md).
2. Conserver les 12 secondes offertes et ajouter **2 secondes par niveau**.
   Le premier achat garde sa valeur et les gains suivants deviennent prévisibles.

| Niveau | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---:|---:|---:|---:|---:|---:|
| Durée C43 (s) | 12 | 14 | 18 | 24 | 32 | 42 |
| Durée C45 (s) | 12 | 14 | 16 | 18 | 20 | 22 |

3. Appliquer cette durée en partie ordinaire et en défi du jour. Garder
   la fréquence, la vitesse, les pièces en altitude et la protection
   à l'atterrissage. Conserver les cinq prix de C43, soit 150, 300, 550,
   1 000 et 1 500 pièces.

## Interfaces

- `view::TitleLayout` expose la grille (`missions`, `news`, `hangar`,
  `upgrades`), les zones tactiles et la taille commune `label_size`.
  La pastille `badge` appartient au bouton Missions. La flèche de progression
  utilise `ui::Icon::Upgrade`.
- `view::FlowIntent::Shop` et `Upgrades` mènent à `GameScreen::Shop`.
  `Flow::shop_entry()` donne l'onglet initial, `ShopTab::Craft` pour Skins
  ou `ShopTab::Bonuses` pour Améliorations. `ShopScreen::update` le prend
  en dernier argument et ne l'applique qu'à l'arrivée.
- Les prix et niveaux viennent de `g2t/progress/shop.hpp`. Le profil garde
  les niveaux acquis. `rules::PowerUpRules::duration(bonus, niveau)` fournit
  les durées de la boutique. Après `Game::set_power_up_levels`, la partie
  et la jauge utilisent `duration(bonus)`. C47 pourra reprendre cette table.

## Mesures de référence (T1)

Avec les réglages de `13aa607`, au niveau 6, le pilote attend **43,13 s**
avant de pouvoir remonter ou descendre. Il peut toujours changer de couloir.
Sur ce parcours, suivre les rangées suffit pour prendre toutes les pièces
en altitude sans aimant.

| Niveau | Durée annoncée | Pas sans pilotage vertical | Temps correspondant | Pièces générées | Pièces prises |
|---|---:|---:|---:|---:|---:|
| 1 | 12 s | 787 | 13,12 s | 43 | 43 |
| 3 | 18 s | 1 147 | 19,12 s | 69 | 69 |
| 6 | 42 s | 2 588 | 43,13 s | 181 | 181 |

La montée (79 pas) est comprise dans la durée annoncée. La descente
(67 pas) s'y ajoute. Au niveau 6, le décompte expire un pas après les
42 s. Haut et bas répondent dès l'atterrissage, pendant la seconde de
protection. Le chronométrage va de l'activation après le décollage
jusqu'à l'atterrissage.

**Simulation du réglage validé.** La sonde simule aussi le niveau 6 à 22 s en
changeant cette seule durée en mémoire. Le pilotage vertical revient après
**23,12 s** (1 387 pas). Sur le même parcours, les 87 pièces générées en
altitude sont toutes prises, soit 94 de moins qu'avec le réglage de C43.

### Refaire la mesure de référence

Depuis la racine, après `just test`, lancer `python3 build/c45/replay.py`.
La sonde locale (`build/c45/probe.cpp`, hors Git) utilise les bibliothèques
de `native-debug`. Pour reproduire le test dans un autre clone, reprendre
les aides de `tests/support/world_data.hpp` et le suivi des rangées de
`tests/rules/power_ups_tests.cpp`.

1. Recréer `world::World` et `rules::Game` pour chaque niveau avec la
   graine `0x2a`, les tronçons et la difficulté du jeu, `playable_biomes`,
   départ dans les Cimes (`first_biome = 0`) et l'avion de ligne.
   Régler `set_power_up_levels({niveau, 1, 1, 1, 1})` et activer uniquement
   `Afterburner` via `power_ups.start`. Lancer `Action` à 0 s.
2. Avancer de `kStep` (1/60 s). À partir de la montée à 0 m, regarder avant
   chaque pas les pièces à moins de 0,15 s devant l'avion à sa vitesse
   courante. Viser le centre au départ. Dès qu'une pièce se présente dans
   un autre couloir, envoyer gauche ou droite et viser ce nouveau couloir.
3. Jusqu'au retour à `Soar::None`, compter les pas où `Flight::apply`
   refuse haut et bas, chaque commande sur une copie du vol. Vérifier les
   deux commandes à l'arrivée. Relever alors `sky_coins.count()` et le
   nombre d'indices où `sky_coins.taken(i)` est vrai, hors pièces au sol.

## Mesures après intégration (T4)

Même parcours et mêmes commandes que pour T1. Les quinze essais donnent
les mêmes mesures par niveau dans les Cimes, au Port, à la Campagne,
sur la Côte et dans le Canyon.

| Niveau | Durée annoncée | Pas sans pilotage vertical | Temps correspondant | Pièces générées | Pièces prises |
|---|---:|---:|---:|---:|---:|
| 1 | 12 s | 787 | 13,12 s | 43 | 43 |
| 3 | 16 s | 1 027 | 17,12 s | 60 | 60 |
| 6 | 22 s | 1 387 | 23,12 s | 87 | 87 |

La montée dure toujours 79 pas et la descente 67. Haut et bas répondent
dès l'atterrissage, sous protection. Le niveau 6 rend la main environ
20 secondes plus tôt. Sur ce parcours, il donne accès à 94 pièces de moins.

Pour reproduire les essais, faire varier `first_biome` de 0 à 4 avec les
règles du jeu. La sonde locale `python3 build/c45/t4-replay.py` vérifie
aussi le profil d'essai `build/c45/integration/from-previous-build.json`
dans un stockage en mémoire. Au niveau 3, la boutique affiche 16 s et
propose 18 s pour 550 pièces. Le solde reste de 250 pièces. En partie
ordinaire et en défi du jour, après 8 s, il reste 8 s et la jauge reçoit
une fraction de 0,5. Cette mesure porte sur la valeur avant dessin.

## Maquette de la galerie (T2)

Depuis `tools/gallery`, lancer
`./node_modules/.bin/vite --host 127.0.0.1 --port 5187 --strictPort`,
puis ouvrir [l’accueil en portrait](http://127.0.0.1:5187/interface.html?screen=title&device=portrait&afterburner=3&safe=0)
ou [le petit écran en paysage avec le multiplicateur ×30](http://127.0.0.1:5187/interface.html?screen=title&device=mini-landscape&missions=capped&afterburner=3&safe=0).

- Les quatre boutons occupent deux rangées. En haut, **Missions** et
  **Nouveautés**. En bas, **Skins** et **Améliorations**. La pastille
  du multiplicateur ouvre aussi les missions.
- Toucher **Améliorations** ou la flèche sur fond orange ouvre les cinq bonus.
  Le profil d’exemple possède 2 350 pièces et la postcombustion au niveau 3.
  Le bouton **Améliorer 550** propose de passer de 16 à 18 s pour 550 pièces.
  Le solde reste intact jusqu’à confirmation. Les achats de la galerie sont simulés.
- **Retour** ramène à l’accueil. **Skins** (avion sur fond bleu) ouvre Appareils.
  Les deux onglets restent accessibles depuis les deux entrées.
- Dans le panneau de la galerie, changer le format ou cocher l’aperçu de
  **Préparer le vol**. Ce bouton et le trophée s’enfoncent sans lancer de
  vol. Le classement et les offres de départ ne font pas partie de l’essai.

Le paramètre `afterburner` règle le niveau de départ de 1 à 6. La maquette
conserve les cinq prix du Hangar.
Les captures locales sont dans `build/c45/maquette/`.

## Tâches

Clôture validée par Martin le 26/12/2026. Les quatre tâches sont réalisées.
L'échec antérieur de `just check` reste ouvert dans [C52](C52-collisions-toits.md).

- [x] T1 — Relever sur un même parcours, aux niveaux 1, 3 et 6, le temps
  sans pilotage vertical et les pièces accessibles. Conserver ces trois
  mesures pour comparer les réglages.

**⏸ Pause levée le 2026-12-26.** Martin valide le raccourci et les six
durées. La maquette peut commencer après les contrôles de T1.

- [x] T2 — Maquetter l'accueil en portrait et paysage, petit téléphone
  compris. Montrer le trajet jusqu'au prix de la prochaine amélioration.

**⏸ Pause levée le 2026-12-26.** Martin valide la grille et demande la suite.

- [x] T3 — Relier le raccourci au Hangar. Vérifier au toucher et au clavier
  qu'une ouverture ne déclenche ni dépense ni départ.
- [x] T4 — Appliquer la courbe et reprendre les trois mesures de T1.
  Vérifier la concordance entre prix affiché, durée annoncée et durée en vol
  sur un profil existant, puis le retour au pilotage sur les cinq décors.

## Critères de fin

- Je peux consulter les cinq bonus en un geste et acheter comme avant.
- Mon jetpack niveau 6 reste au niveau 6 et dure 22 secondes. Mon aimant
  niveau 6 dure toujours 50 secondes.

## Risques et questions ouvertes

Les derniers achats donnent moins de secondes au même prix. Le bouton
« Préparer le vol » reste un aperçu de la galerie en attendant C47.

## Journal

- 2026-12-26 — Demande de Martin. Accès simplifié et réduction des gains
  de durée à planifier. Emplacement, prix et courbe à valider.
- 2026-12-26 — Martin lance C45. Mesurer d'abord la postcombustion actuelle
  avant de lui soumettre le raccourci et les six durées.
- 2026-12-26 — Mesures T1 reproduites à l'identique. Martin valide
  « Améliorer » près du Hangar, les six durées et le passage à la maquette
  après les contrôles. Prix à confirmer avant T3. Deux `just test` réussis.
  Les deux `just check` ont reçu un signal d'arrêt pendant la vérification
  des raccords. T1 reste à cocher après un contrôle complet.
- 2026-12-26 — Le troisième contrôle aboutit à un échec du validateur du
  monde avec le code de la 0.36.0, avant toute modification de la galerie.
  Six raccords et la graine 21 échouent sur le flanc d'un toit
  ([roadmap §7](../ROADMAP.md#7-idées-et-dettes)). La graine 21 échoue aussi
  sans tester les raccords. Rapport local dans `build/c45/reference/rapport.json`.
  Les mesures de T1 sont disponibles et la maquette peut avancer séparément.
  Les cases de fin de tâche attendent un `just check` réussi.
- 2026-12-26 — Maquette T2 soumise à validation. Accueil, aperçu C47 et
  trajet jusqu’au prix examinés dans Chromium en portrait et paysage
  (393 × 852, 320 × 568 et 280 × 500 points). Clic et toucher simulé,
  annulation du geste, onglets et retour vérifiés. Contrôles de disposition
  et des offres des cinq bonus aux six niveaux réussis, ainsi que
  `just test`. T2 reste ouverte en raison du contrôle complet signalé en T1.
- 2026-12-26 — Martin demande « Améliorations » et le centrage vertical
  des quatre libellés de l’accueil. Les boutons s’adaptent à la longueur
  des mots pour garder la même taille de texte. Chaque médaillon fait
  partie du bouton. La pastille ×30 tient sous « Missions » sur 280 points
  dans les deux orientations. Centrage, zones tactiles et navigation
  vérifiés dans la galerie. `just test` réussi. Maquette et prix à valider.
- 2026-12-26 — Martin demande quatre boutons de même taille. Après
  comparaison avec une rangée, la maquette propose une grille 2 × 2
  pour afficher « Améliorations » en entier à la même taille que les
  trois autres libellés. La pastille revient en haut à droite de Missions.
  En paysage, le ruban s’adapte à la place disponible sous le logo.
  Dimensions, espacements et centrage contrôlés sur sept formats.
  Clic sur la pastille, toucher simulé sur les icônes, navigation et
  `just test` réussis. Maquette et prix à valider avant T3.
- 2026-12-26 — Martin valide la grille 2 × 2 et demande de poursuivre.
  Les prix de C43 sont maintenus. T3 intègre les quatre boutons au jeu
  avec la pastille des missions cliquable et le ruban adapté en paysage.
  Le trophée continue à ouvrir le classement en ligne. L'aperçu de C47
  reste dans la galerie.
  Sept formats vérifiés sans fenêtre, dont 280 × 500 dans les deux sens.
  Le test de navigation enchaîne toucher sur la flèche, annulation au
  clavier, retour et clic sur Hangar puis Tab, sans achat ni départ.
  Le chef de projet confirme les deux accès et le trophée sous WebGL2
  (classement simulé). `just test` réussi. `just lint-changed` signale
  quatre avertissements existants dans `app/main.cpp` (236, 432, 522, 592).
  T3 reste ouverte en raison du contrôle complet signalé en T1.
- 2026-12-26 — T4 applique les six durées de postcombustion dans
  `PowerUpRules`, sans modifier les quatre autres bonus ni la sauvegarde.
  Les tests vérifient les durées des cinq bonus à chaque niveau, l'offre
  après relecture du profil et les départs ordinaires, défis et relances.
  Les quinze vols et la relecture du profil de test ont réussi
  (`build/c45/t4-mesures.log`). `just test` réussi. `just lint-changed`
  retrouve les quatre avertissements de T3 dans `app/main.cpp`.
  Les tâches restent à cocher après un `just check` réussi.
- 2026-12-26 — Contrôle des menus après intégration de T3 (`41cbb04`)
  et T4 (`0770e21`). Dans Chromium en WebGL2, l'ancien profil de test
  retrouve ses 250 pièces et son jetpack niveau 3 à 16 s. Annulation,
  deux achats, refus faute de pièces et rechargement vérifiés sur un
  second profil. WebGPU compilé uniquement. Emscripten signale Binaryen
  134 au lieu de 133. Les 100 parcours rejoués sans les raccords conservent
  la même empreinte et le même heurt sur le parcours 21 qu'en T1.
  Résultats locaux dans `build/c45/integration/`. Le défaut visuel signalé
  sur les jauges en vol sera étudié dans [C50](C50-jauges-bonus.md).
- 2026-12-26 — Le bouton « Hangar » devient « Skins » dans le jeu et la
  galerie (`086c800`). Martin valide la clôture de C45 en 0.37.0 et
  sépare les heurts latéraux dans [C52](C52-collisions-toits.md).
  Cette décision de clôture concerne uniquement C45. Le contrôle complet
  reste en échec et les règles de vérification des autres chantiers sont inchangées.
