# C51 — Finitions des transitions entre les mondes

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | Hors jalon | C24, C38, C39, C40, C41, C54, C55 |

## Objectif

En quittant le canyon pour la côte, voir les parois s'écarter puis la mer
apparaître au loin. Donner la même continuité aux passages entre les sept
mondes, sans couper le vol ni cacher le prochain obstacle.

## Périmètre

Habiller la sortie d'un décor et l'entrée du suivant dans les cimes, la ville
portuaire, la campagne, le canyon, la côte, [Mons](C54-mons.md) et
[Bruxelles](C55-bruxelles.md). Conserver les parcours, le
rythme des changements, les collisions et le défi du jour de [C24](C24-socle-decors.md).
Aucun nouveau monde à créer.

## Décisions de conception proposées

- Partir du raccord existant d'environ trois secondes sans obstacle et du
  fondu du ciel, de la brume et de la lumière. Faire aussi évoluer le sol,
  les bords de piste et les silhouettes à l'horizon.
- Préparer une sortie et une entrée par monde pour les combiner dans les
  deux sens. Essayer par exemple un quai qui s'ouvre sur le littoral ou
  des champs qui laissent place aux premiers reliefs rocheux.
- Garder le centre de la piste dégagé et le pilotage continu. Faire suivre
  la transition à la position de l'avion pour que les éléments restent
  alignés même pendant la postcombustion.

## Interfaces

Réutiliser `world::Block::transition()`, `biome` et `next_biome`, les
raccords de décor de `g2t/world/decor.hpp`, le mélange de
`SceneView::set_ambiance` et le chargement des deux décors de C24.
L'option `--biome-every` permet de rapprocher les passages pour les essais.

## Tâches

- [ ] T1 — Repérer, à parcours identique, les ruptures de sol, d'horizon
  et de lumière. Garder des vues avant, pendant et après dans les deux sens
  pour canyon et côte, port et campagne, puis Mons et Bruxelles. Inclure
  un passage par les cimes. Identifier ce qui change avec le jetpack.

**⏸ Pause : validation par l'utilisateur** du passage à prototyper et de son style.

- [ ] T2 — Prototyper le passage retenu dans les deux sens. Montrer
  l'arrivée au niveau de la piste et en altitude, à vitesse normale et accélérée.

**⏸ Pause : validation par l'utilisateur** du prototype avant généralisation.

- [ ] T3 — Décliner les entrées et sorties pour les sept décors. Vérifier
  les 42 passages orientés entre décors distincts sans ajouter de modèle
  propre à chaque paire. Distinguer les passages naturels des essais forcés.
- [ ] T4 — Vérifier la lisibilité des premières esquives, le chargement et
  la fluidité sur téléphone. Comparer les parcours et le défi du jour avant
  et après à graine identique.

## Critères de fin

- Je vois le prochain monde se dessiner et l'ancien disparaître sans coupe
  franche ni vide sous la piste.
- Je peux piloter tout au long du passage et anticiper la première esquive
  du monde suivant, y compris en sortant du jetpack.

## Risques et questions ouvertes

La grande vitesse raccourcit le passage. Tester tôt le cas du jetpack.
Limiter les superpositions de modèles, particulièrement sur téléphone.

## Journal

- 2026-12-26 — L’utilisateur demande des transitions entre les mondes. Le raccord
  et le fondu de C24 existent déjà. Leur habillage reste à valider séparément de C45.
- 2026-12-27 — Lancement sur `c51-transitions`. Inclure Mons et Bruxelles
  et avancer en autonomie jusqu’à T4. Préparer les comparatifs aux pauses
  prévues et conserver le choix du prototype pour la validation finale.
