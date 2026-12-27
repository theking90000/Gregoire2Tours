# C51 — Finitions des transitions entre les mondes

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Hors jalon | C24, C38, C39, C40, C41, C54, C55 |

**Direction visuelle de la V5 validée le 27 décembre 2026** sur les
quatre trajets de `build/c51/V5/final/selection.mp4`. La présentation
retenue est intégrée à la 0.44.0. [C59](C59-performances.md) reprend
la partie de T4 qui nécessite un téléphone physique.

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
- Dans le passage dégagé, faire décoller l’avion, l’incliner en virage
  puis le ramener sur sa voie. La caméra montre son flanc et redécouvre
  la piste suivante avant la première esquive. Garder l’horizon horizontal.
- Rendre la traversée compréhensible même avec l’appareil masqué. Suivre
  la géographie locale, les matériaux et la hauteur des rives. Garder la
  première esquive visible en altitude comme au ras de la piste.

## Interfaces

Réutiliser `world::Block::transition()`, `biome` et `next_biome`, les
raccords de décor de `g2t/world/decor.hpp`, le mélange de
`SceneView::set_ambiance` et le chargement des deux décors de C24.
L'option `--biome-every` permet de rapprocher les passages pour les essais.

Les paramètres [`setback` et `crossing`](../GUIDE-BIOMES.md#composer-une-entrée-et-une-sortie)
réservent les côtés et placent les éléments à distance fixe de chaque
rive. Le chargement via `view::biome_layout` vérifie la
catégorie, le groupe de chargement, la variante et le dégagement des voies,
rotation et échelle comprises. `world::for_each_scene_decor` transmet
`DecorPiece::scale` au rendu. Le calcul reste indépendant des collisions.

`gfx::SurfaceBand` décrit la teinte et la normale de la rive dans le
repère de la caméra.
`SceneView` sélectionne les maillages de sol à chaque image, y compris après
remplacement des silhouettes. Le shader `lit` traite leur couleur avant
éclairage dans la passe existante. Aucune texture ni passe supplémentaire.

`App::prepare_crossing` surveille la révision de `Library` lors de
`keep_biomes`. Dès l’arrivée du prochain décor dans la file, le sol et le
soutènement éventuel passent en premier, suivis des variantes de
`crossing`. La limite de deux téléchargements simultanés reste inchangée.

`view::CrossingPath` place les deux pistes dans des repères 3D distincts.
Le tracé horizontal suit la distance de course. L’axe de la caméra de
poursuite est exprimé dans le repère tangent à l’appareil. Les pièces, les
bonus et les obstacles gardent leur position dans leur voie. Leurs copies
à l’écran suivent ce même tracé. La simulation reste en coordonnées de course.

`view::CrossingFlight::apply` accompagne la pente et le virage avec le
modèle et la caméra. Le virage finit à 84 % du bloc. Une commande ou un
changement de phase du jetpack relâche les mouvements supplémentaires en
0,42 s au plus. Les rives restent fixes. Un bloc avec obstacle, pièce ou
bonus au sol conserve le raccord droit de `world::ground_joint`.

`SceneView::add_banks` place les deux rives, le sol intermédiaire et leurs
reliefs. `add_interlude` compose la scène entre les deux lieux en fonction
de la distance. `add_crossing_motion` anime les rives avec l’horloge du jeu.
Les accessoires réutilisent des modèles des deux décors et des maillages
d’effets dans la liste de dessin ordinaire. Le catalogue et les budgets de
particules et de maillages restent identiques.

### Traversées de la V5

La première ligne qui correspond au passage détermine la traversée.
Les effectifs comptent les couples orientés. Leur fréquence en course
dépend des tirages de C24.

| Passage | Espace traversé | Couples |
|---|---|---:|
| Port → campagne | Chargement d’un cargo le long d’un quai. Les champs descendent vers la baie. | 1 |
| Canyon → côte | La courbe traverse une grotte. La lumière bleuit sous la voûte avant la sortie vers le phare. | 1 |
| Depuis ou vers les cimes | Les îlots de tours s’espacent entre les bancs de brume. Côté mer, les tours reposent sur des quais ou des falaises. | 12 |
| Autres passages par le port ou la côte | Un chenal animé par les voiliers, entre les grues ou les promontoires des deux rives. | 16 |
| Autres passages par la campagne | Survol de la vallée et des montgolfières entre les versants en terrasses. | 6 |
| Mons ↔ Bruxelles et canyon ↔ chacune des deux villes | Un train circule en contrebas sur le viaduc. Le beffroi ou l’Atomium marque l’entrée en ville. | 6 |

## Tâches

- [x] T1 — Repérer, à parcours identique, les ruptures de sol, d'horizon
  et de lumière. Garder des vues avant, pendant et après dans les deux sens
  pour canyon et côte, port et campagne, puis Mons et Bruxelles. Inclure
  un passage par les cimes. Identifier ce qui change avec le jetpack.

Le canyon et la côte ont servi de prototype pour les deux sens.

- [x] T2 — Prototyper le passage retenu dans les deux sens. Montrer
  l'arrivée au niveau de la piste et en altitude, à vitesse normale et accélérée.

La généralisation a précédé la validation de la sélection V5.

- [x] T3 — Décliner les entrées et sorties pour les sept décors. Vérifier
  les 42 passages orientés entre décors distincts sans ajouter de modèle
  propre à chaque paire. Distinguer les passages naturels des essais forcés.
- [x] T4 — Vérifier le chargement, la première esquive et les commandes
  tactiles en émulation. Comparer les parcours et le défi du jour avant
  et après à graine identique. Le confort et la fluidité sur téléphone
  physique restent à mesurer dans C59.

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
  Garder T4 ouverte jusqu’à cet essai. Aucun smoke lancé.
- 2026-12-27 — Complément demandé après les raccords fixes. Donner du
  mouvement à la sortie, à la traversée et à l’arrivée sur les sept décors.
  Conserver ces premiers relevés comme référence et refaire les comparaisons
  en jeu, à vitesse normale et en altitude, sans ajouter de modèle au catalogue.
- 2026-12-27 — La première poussière ressemblait à des pierres et les
  embruns se perdaient en altitude. Deuxième essai avec des tourbillons
  au canyon, une vague qui déferle sur la côte, des nuages qui s’écartent
  dans les cimes et des feuilles dans les champs. Le cargo s’éloigne du
  quai. Les oiseaux s’envolent des toits de Mons puis de Bruxelles sur
  deux côtés opposés. Films à caméra inchangée dans `build/c51/films-animation/`.
- 2026-12-27 — Précision de la demande. Donner la priorité au vol de
  l’avion et au changement de point de vue. Premier essai à gauche
  (graine 7), à droite en portrait (66) et en altitude (28). Au sol,
  déport de 48 m, montée de 72 m et inclinaison maximale voisine de 49°.
  La caméra tourne jusqu’à 32° autour de l’appareil en paysage, 14° en
  portrait. Au jetpack, le déport est limité à 6 m et la montée à 5 m pour
  garder les pièces sur le passage de l’avion. Amplitudes à confirmer.
- 2026-12-27 — Le premier essai interrompait le virage sur les sorties de
  toit. La seconde version laisse passer la chute avant de démarrer à 34 %
  du raccord. Le virage est visible sur 42 vols naturels et 42 reprises
  au jetpack (`build/c51/manoeuvres.csv`). Aucun changement de trajet
  simulé, de collecte ni de contact sur les 78 relectures (142 598 instants,
  dont les trois descentes avec collisions). Les chiffres du score affiché
  sont identiques sur les 672 paires de vues. En portrait, deux directions
  opposées à 0,28 s d’intervalle puis un saut interrompent la manœuvre
  (`vol-commandes/sommet-vol.mp4`).
- 2026-12-27 — Galerie dans `build/c51/index.html`. Voir le vol complet
  dans `pilotage/virages.mp4`, le cadrage vertical dans `portrait.mp4` et
  les retours du jetpack avec collisions dans `films-cinema/retour-au-sol.mp4`.
  Sur 2 521 images, le passage du raccord fixe au virage animé porte les
  moyennes de 21 à 22,57 appels de dessin, de 135 à 175 objets et de
  48 694 à 49 736 triangles. Le maximum passe de 39 à 42 appels. Deux
  variantes sur 45 restent à charger sur la première image de la descente
  côte → canyon, encore à 1 294 m du joint. Disponibles dès l’image suivante.
- 2026-12-27 — `just check world` réussi, 213 tronçons, 45 369 paires
  et 2 000 graines sans blocage. Empreinte `0xdcb84fefaf986206`.
  La vérification du cadrage et de la reprise du pilotage passe en paysage
  et en portrait. Les 672 vues ont été reproduites à l’identique après
  les corrections de lint. Les deux compilations web signalent Binaryen
  134 pour 133 attendu.
- 2026-12-27 — Version V1. `just test` réussi et quatre avertissements
  antérieurs dans `app/main.cpp` sur les 19 fichiers contrôlés par
  `just lint-changed 2314d13`. Les quatre vols tactiles émulés atteignent la côte avec le
  virage sous WebGL2 et WebGPU (`build/c51/emulation-vol.jpg`,
  `mesures-vol.csv`). Entre 9,48 et 13,37 rappels d’affichage par seconde
  sur le rendu logiciel de cette session. Reste à juger le confort de la
  caméra et la fluidité sur téléphone physique.
- Pour l’intégration, `AGENT.md` est commun à C48 et C56. C56 touche aussi
  `scene_view.hpp`, `scene_view.cpp`, `scene_renderer.hpp`, `scene_renderer.cpp`
  et `lit.glsl`. Revérifier ensemble les poses, les ombres et le chargement.
  Aucun modèle, emplacement de catalogue ou écran de boutique ajouté.

### Reprises spatiales et scènes intermédiaires

- 2026-12-27. Le virage de `e1615b3` laisse les deux pistes sur le même axe.
  Cette proposition est écartée. La V2 sépare les sols et les points de
  fuite, avec un palier entre les deux rives. Les premières prises en
  portrait montrent un seuil trop haut devant l’avenue. L’abaissement des
  toits et l’ouverture de la digue améliorent le franchissement. Le même
  double arc de 70° puis 36° reste trop prévisible. Comparaisons dans
  `build/c51/V2/`.
- 2026-12-27. La V3 conserve la rupture d’axe et varie le trajet selon les
  deux lieux. Voir `build/c51/V3/trajectoires.png` et `build/c51/V3/plans/vols.mp4`.
  La variation de la seule manœuvre ne suffit pas. Le tracé sert de support
  à la V4, avec priorité à la mise en scène des lieux.
- 2026-12-27. La mise en scène de la V4 est écartée. Les essais restent
  archivés à part sous `build/c51/V4/`. La V5 conserve les courbes et fait
  porter la transition sur les lieux.
- 2026-12-27. V5. L’avenue de Bruxelles apparaît au-delà du viaduc et du
  parc de l’Atomium. La grue travaille sur un quai dans l’axe de la rive
  agricole. Le premier placement au milieu du virage pouvait échouer le
  cargo sur le sable. Le poste de chargement suit désormais le bord réel
  des dalles. Les pentes des champs se rejoignent dans le fond de vallée.
- 2026-12-27. Sur les premiers essais, un nuage passait devant la caméra
  aux cimes et la falaise intérieure s’approchait d’une voie latérale.
  Les nuages s’écartent du champ proche. Les reliefs, les repères urbains
  et la sortie de la grotte tiennent compte de la courbe. L’écart par
  rapport à la piste dépend aussi de la longueur du bloc à grande vitesse.
- 27/12/2026. Validation explicite de la direction visuelle V5 à la vue
  de Mons → Bruxelles, canyon → côte, port → campagne et cimes → côte.
  Cette sélection de 20,6 s en portrait est la référence pour l’intégration
  ultérieure. Aucun nouveau choix de mise en scène après cet accord.


### Contrôles de la V5

La galerie locale `build/c51/V5/index.html` réunit les extraits en portrait,
les vues larges, les vols en altitude et la reprise avec le seul modèle de
l’appareil et son bouclier masqués. Les 26 lectures et le sélecteur de
liaisons ont été vérifiés à 390 et 1 320 pixels de large. Les fichiers
ci-dessous sont dans `build/c51/V5/final/`, hors Git.

- `avant-apres.mp4` juxtapose la base `2314d13` à gauche et la V5 à droite
  aux mêmes instants et avec les mêmes graines. `selection.mp4`,
  `paysage.mp4`, `decor.mp4` et `altitude.mp4` restituent la vitesse de
  course à 30 images/s. Captures natives hors écran en qualité basse.
  L’invincibilité permet d’atteindre les raccords. Aucun contact dans les
  extraits retenus. Les essais avec collisions actives restent distincts.
- `couverture.csv` compare le rendu à `e1615b3`. Les 42 couples sont obtenus
  au premier passage en variant uniquement la graine. Deux ramassages
  naturels du jetpack, campagne → côte et Mons → campagne. Les 42 reprises
  en altitude déclenchent la postcombustion à l’annonce du bloc. Les huit
  vues de chaque vol donnent 672 positions et vitesses inchangées. Toutes
  les variantes attendues sont chargées en mémoire CPU aux instants observés.
  Le masque des chiffres du score reste identique à la base sur les 672 vues
  (`score-chiffres.csv`).
- `matrice.log`. Les appels de dessin par image passent de 21,69 à 25,04
  sur les vols naturels, de 23,48 à 26,53 au jetpack. Maximum de 42 appels,
  521 objets et 159 830 triangles, sur des images différentes.
- `courbes.log`. Les 42 passages naturels, 32 passages forcés, le défi du
  27/12/2026 et trois sorties du jetpack avec collisions actives totalisent
  142 598 instants. Tracés, commandes rejouées, collectes et 962 contacts
  concordent avec la référence. Défi inchangé, empreinte
  `0x4eca4ee182eae957`. `manuel.mp4` montre les deux changements de voie
  et le saut pendant le raccord.
- `just check world` réussi avec 213 tronçons, 45 369 paires et
  2 000 graines sans blocage. Empreinte `0xdcb84fefaf986206`.
  La vérification complète du monde a tourné pendant les reprises de
  rendu, sans modification de la génération. Le lint complet a signalé
  la complexité de `add_banks`. Le calcul de la teinte de rive a été
  isolé dans `Channel::beach`. `just lint-changed HEAD` sur les 15 fichiers
  concernés ne relève plus que les quatre avertissements antérieurs
  d’`app/main.cpp`. `just test` réussit, dont les 79 suites C++.
  Après cette simplification, les 672 images de la V5 sont identiques
  octet pour octet (`relecture.log`).
- Les deux compilations web réussissent. Avertissement de version déjà
  présent dans la chaîne WebAssembly, Binaryen 134 pour 133 attendu.
- `emulation.jpg` et `mesures.csv`. Quatre vols tactiles sous Chromium
  hors écran avec SwiftShader, 390 × 844, qualité basse. WebGL2 et WebGPU
  atteignent la côte dans les deux conditions. Entre 9,14 et 11,52 rappels
  d’affichage par seconde en rendu logiciel. Le jetpack atteint trois fois
  par moteur le plafond de 96 particules. Ce signal existait déjà en V1
  (trois fois sous WebGL2, deux sous WebGPU). Les accessoires de décor
  utilisent la liste de dessin et aucun emplacement de particule.
  Ces mesures ne renseignent pas la fluidité sur téléphone réel.

### Intégration dans la 0.44.0

Le 27/12/2026, intégration de `c1ced4c` sur la 0.43.0. Le bloc de lumière
de C56 garde ses 15 vecteurs et le lot de C51 en utilise quatre. La teinte
du sol intervient avant l’éclairage et l’ombre de contact après. Le virage
se compose avec la pose et le cadrage propres à chaque personnage. Aucun
nouvel emplacement au catalogue.

Les 42 liaisons rejouées sur piste et au jetpack ont produit les mêmes
traces de parcours et les mêmes 672 images que la V5 validée. Un contrôle
supplémentaire en portrait a couvert l’avion de ligne et les sept personnages
de C56 dans les deux conditions. Les essais sur téléphone physique restent
à faire dans [C59](C59-performances.md).
