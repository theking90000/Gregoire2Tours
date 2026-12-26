# C45 — Accès aux améliorations et durée du jetpack

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J7 | C43 |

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

Martin a validé le raccourci et les six durées le 2026-12-26.

1. Ajouter un raccourci **Améliorer** avec une flèche de progression près
   du Hangar. Il ouvre directement l'onglet Bonus existant. Retour ramène à
   l'accueil. Le trophée et le départ en un geste gardent leur place.
   Cela révise la décision 1 de [C43](C43-ameliorations.md).
2. Conserver les 12 secondes offertes et ajouter **2 secondes par niveau**.
   Le premier achat garde sa valeur et les gains suivants deviennent prévisibles.

| Niveau | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---:|---:|---:|---:|---:|---:|
| Durée actuelle (s) | 12 | 14 | 18 | 24 | 32 | 42 |
| Durée proposée (s) | 12 | 14 | 16 | 18 | 20 | 22 |

3. Appliquer cette durée en partie ordinaire et en défi du jour. Garder
   la fréquence, la vitesse, les pièces en altitude et la protection
   à l'atterrissage. Le maintien des prix reste à confirmer avant T3.

## Interfaces

Réutiliser la navigation de l'accueil (`view::Flow`) et l'onglet de
`ShopScreen`. Les prix et niveaux viennent de `g2t/progress/shop.hpp`.
La boutique, les jauges et C47 doivent lire la même durée dans
`rules::PowerUpRules`. Aucun nouveau champ de sauvegarde prévu.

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
altitude sont toutes prises, soit 94 de moins qu'avec le réglage actuel.

### Refaire la mesure en T4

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

## Tâches

- [ ] T1 — Relever sur un même parcours, aux niveaux 1, 3 et 6, le temps
  sans pilotage vertical et les pièces accessibles. Conserver ces trois
  mesures pour comparer les réglages.

**⏸ Pause levée le 2026-12-26.** Martin valide le raccourci et les six
durées. La maquette peut commencer après les contrôles de T1.

- [ ] T2 — Maquetter l'accueil en portrait et paysage, petit téléphone
  compris. Montrer le trajet jusqu'au prix de la prochaine amélioration.

**⏸ Pause : validation par l'utilisateur** de la maquette.

- [ ] T3 — Relier le raccourci au Hangar. Vérifier au toucher et au clavier
  qu'une ouverture ne déclenche ni dépense ni départ.
- [ ] T4 — Appliquer la courbe et reprendre les trois mesures de T1.
  Vérifier la concordance entre prix affiché, durée annoncée et durée en vol
  sur un profil existant, puis le retour au pilotage sur les cinq décors.

## Critères de fin

- Je peux consulter les cinq bonus en un geste et acheter comme avant.
- Mon jetpack niveau 6 reste au niveau 6 et dure 22 secondes. Mon aimant
  niveau 6 dure toujours 50 secondes.

## Risques et questions ouvertes

Les derniers achats perdent de la valeur. Confirmer le maintien de leurs
prix avant T3. Face au risque d'encombrer l'accueil, examiner aussi la
maquette avec le bouton « Préparer le vol » de C47.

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
