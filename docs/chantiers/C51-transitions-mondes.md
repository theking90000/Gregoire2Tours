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

`App::prepare_crossing` surveille la révision de `Library` lors de
`keep_biomes`. Dès l’arrivée du prochain décor dans la file, le sol et le
soutènement éventuel passent en premier, suivis des variantes de
`crossing`. La limite de deux téléchargements simultanés reste inchangée.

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
- 2026-12-27 — Le comparateur local `build/c51/index.html` reprend aussi
  les 42 trajets en déclenchant le jetpack à l’approche du joint, sans
  changer de graine ni de cadence. Huit vues de plus par sens, à 260 m.
  Les 672 paires avant/après ont les mêmes positions et les mêmes vitesses.
  À cette altitude, le maximum reste de 33 appels et 493 objets. Détail
  dans `panorama.csv`, synthèse dans `42-altitude.jpg`.
- 2026-12-27 — T4. Sur les 42 vols naturels, 32 vols accélérés à cadence
  forcée (5, 28, 32 ou 35 s) et le défi du 27 décembre, les traces sont
  identiques à celles de `2314d13` sur 140 837 instants. Même parcours,
  mêmes obstacles, 962 contacts identiques et même défi (monde
  `0x4eca4ee182eae957`).
  Trois descentes ont aussi été rejouées avec les collisions actives en
  390 × 844. Les mêmes commandes passent les premières barrières de la
  côte, les colonnes du canyon et la rampe de Bruxelles. Comparatifs dans
  `build/c51/index.html`, `films/retour-au-sol.mp4` et `parcours.csv`.
- 2026-12-27 — Sur les 2 521 images des 19 séquences avant/après, les
  moyennes passent de 20,54 à 21 appels de dessin et de 48 249 à 48 694
  triangles par image. Même maximum de 439 objets et 138 986 triangles.
  Le jetpack atteint déjà la limite de 96 particules en qualité basse sur
  la référence. Détail par image dans `build/c51/films.csv`.
- 2026-12-27 — Réseau simulé à 700 Kio/s et 85 ms de latence, graine 7,
  jetpack au départ, `--start-time=180 --biome-every=5`. À horloge fixe,
  la priorité au sol et aux berges fait arriver l’eau à 2,73 s au lieu de
  3,83 s et les falaises à 2,83 s au lieu de 3,93 s après le démarrage.
  Les silhouettes restent nécessaires à cette cadence, avec 11 variantes
  sur 33 disponibles dès la première vue (`build/c51/priorite.jpg`).
- 2026-12-27 — Émulation tactile Chromium hors écran en 390 × 844,
  SwiftShader sur trois cœurs partagés, qualité basse. Deux balayages par
  vol, quatre arrivées sur la côte au sol et en altitude sous WebGL2 et
  WebGPU. Le premier essai WebGPU perdait le périphérique au démarrage.
  Activer Vulkan dans Chromium a permis de rendre les images avec les
  mêmes binaires. Les 3,62 à 12,42 rappels d’affichage par seconde de ce
  rendu logiciel sous charge ne permettent aucune conclusion sur téléphone
  (`build/c51/emulation.jpg`, `mesures-web.csv`).
- À mesurer sur téléphone physique, cache froid puis chaud, avec le profil
  automatique. Essayer `?perf=1&seed=7&start_time=180&biome-every=32&bonus=afterburner`
  puis les graines 66 et 28. Vérifier la première esquive au toucher et
  relever la durée des images pendant le passage dans le rapport de C20.
  Garder T4 ouverte jusqu’à cet essai. La direction visuelle reste à
  confirmer, ainsi que l’autorisation du smoke de rendu avant fusion.
- 2026-12-27 — Complément demandé après les raccords fixes. Donner du
  mouvement à la sortie, à la traversée et à l’arrivée sur les sept décors.
  Conserver ces premiers relevés comme référence et refaire les comparaisons
  en jeu, à vitesse normale et en altitude, sans ajouter de modèle au catalogue.
