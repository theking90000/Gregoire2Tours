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

Les paramètres [`setback` et `crossing`](../GUIDE-BIOMES.md#composer-une-entrée-et-une-sortie)
réservent les côtés et placent les éléments à distance fixe de
`world::ground_joint`. Le chargement via `view::biome_layout` vérifie la
catégorie, le groupe de chargement, la variante et le dégagement des voies,
rotation et échelle comprises. `world::for_each_scene_decor` transmet
`DecorPiece::scale` au rendu. Le calcul reste indépendant des collisions.

`gfx::SurfaceBand` décrit la teinte autour du joint, relative à la caméra.
`SceneView` sélectionne les maillages de sol à chaque image, y compris après
remplacement des silhouettes. Le shader `lit` traite leur couleur avant
éclairage dans la passe existante. Aucune texture ni passe supplémentaire.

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
- 2026-12-27 — T1. Sur `2314d13`, huit passages au rythme ordinaire, sans
  forcer le décor de départ. Graines aller et retour 7 et 66 (canyon, côte),
  128 et 71 (port, campagne), 28 et 12 (Mons, Bruxelles), 50 et 21 (cimes,
  canyon). Vues avant, pendant et après dans `build/c51/avant/` et
  `avant-haut/`, avec les distances et vitesses dans chaque `stats.csv`.
  Rendu OpenGL hors écran, 844 × 390, caméra et HUD du jeu, qualité basse,
  vol invincible. La postcombustion a été déclenchée pour le second relevé
  à l’approche du même raccord. À 260 m, le joint sous les voies quitte
  le champ avant le survol. Il faut regarder dès l’arrivée des reliefs.
- 2026-12-27 — Premier choix provisoire. Le fondu du ciel, de la brume et
  des ombres suit déjà le vol. En revanche, la mer commence sur une ligne
  droite au pied des parois. Le béton passe au pré d’un seul coup, la chaussée
  change de couleur sous les rails et un mur horizontal apparaît devant
  les dernières tours. Retenir le canyon et la côte dans les deux sens
  pour éprouver ensemble la hauteur du relief et la limite de deux sols.
  Garder les modèles existants et la lumière de C24. Choix à confirmer.
- 2026-12-27 — T2. Comparaison dans `build/c51/prototype.jpg` et
  `prototype-haut.jpg` (avant à gauche). Les parois décroissent par gradins
  décalés. La première version éclaircissait trop les limites du sable et
  traçait deux lignes d’écume. Seconde passe dans `iteration/` et
  `iteration-haut/` avec les rochers plus bas, les assises de sable teintées
  jusqu’au bord et une seule vague côté mer. La lèvre d’un mètre prend ensuite
  la lumière du sol pour éviter un trait sombre au retour. Généralisation
  provisoire de ce principe, sans validation visuelle acquise.
- 2026-12-27 — T3. Après `7ba79ac`, le quai se prolonge sur le côté du
  bassin pour fermer les neuf mètres de dénivelé avec la côte. Le contrôle
  des dalles a décelé un débord de trois mètres, corrigé en centrant les
  deux retours à 60 m. La campagne se termine sur une ferme basse. Les
  maisons s’écartent à droite à Mons et à gauche à Bruxelles, les monuments
  restent en place. Dans les cimes, les tours latérales changent de hauteur
  sur 200 m. L’essai d’une bande grise au bord des cimes accentuait la
  tranche du terrain. Le soutènement d’origine a été conservé.
- 2026-12-27 — Les 42 couples apparaissent dès le premier changement en
  variant la graine seule. Huit vues par couple dans `build/c51/matrice/`,
  synthèse `42-passages.jpg` et `matrice.csv`. Les vols campagne → côte et
  Mons → campagne ont ramassé le jetpack naturellement. À chaque pose, les
  variantes attendues du décor suivant sont disponibles en mémoire CPU
  sur disque local. Au plus 36 appels de dessin et 446 objets en qualité
  basse sur ces 336 vues. Les essais rapprochés sont comptés séparément.
