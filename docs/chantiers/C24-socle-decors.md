# C24 — Le socle des décors

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C07, C08, C13, C16, C17 |

> Fiche écrite d'avance (2026-12-19, à la demande de l'utilisateur, avec celles des
> quatre décors C38 à C41). Avant de la lancer, relire les tâches : elles s'appuient
> sur l'état du dépôt au 2026-12-19.

## Objectif

Aujourd'hui, le jeu ne connaît qu'un décor, les cimes, écrit en dur à plusieurs
endroits. Ce chantier prépare le moteur pour **plusieurs décors**, une fois pour
toutes, afin que chaque nouveau décor (C38 à C41) ne soit plus que des modèles, des
couleurs et des tronçons. Quand il est fini :

- une partie peut **passer d'un décor à l'autre en vol**, par un passage de
  transition, avec un fondu de la lumière et du ciel ;
- chaque décor a **sa piste de départ** et peut avoir **sa musique** ;
- le jeu ne garde en mémoire que **le décor en cours et le suivant** (téléphone) ;
- le monde sait faire des **obstacles qui bougent** (glisser d'un couloir à l'autre,
  dériver lentement), dont plusieurs décors ont besoin.

On le vérifie avec les cimes et un **décor d'essai** (les cimes sous une autre
lumière) : rien de nouveau à regarder pour le joueur avant le premier vrai décor.

## Périmètre

**Dans le périmètre :**
- lire plusieurs biomes (`kBiomePath` et `in_biome()` ne sont plus en dur) ;
- la **suite des décors** dans une partie et les **tronçons de transition**
  (`kind: "transition"`, prévu par C07 ; décision 10 de C16) ;
- le **fondu d'ambiance** (lumière, ciel, brumes) pendant la transition ;
- le **chargement par décor** (étiquette `biomes` déjà posée par C16) ;
- **une piste de départ par décor** (C13, décision 4) ;
- **une musique de course par décor**, chargée à l'entrée et libérée ensuite (ce que
  C17 a laissé : `Mixer::clear_clip`, `SoundBank::request`) ;
- les **obstacles mobiles** prévus par C08 (décisions 6 et 7) : rendu et tronçons ;
- le défi du jour et le validateur du monde (`world-check`) avec plusieurs décors.

**Hors périmètre** (et chantier qui s'en charge) :
- les décors eux-mêmes : ville portuaire (C38), campagne (C39), canyon (C40), côte
  (C41) ;
- des musiques nouvelles : choix 5 ;
- des missions propres à un décor (C31 l'avait renvoyé ici) : notées au §7, à faire
  quand il y aura au moins deux décors.

## Décisions de conception

Les décisions 1 à 6 sont **validées par l'utilisateur** (2026-12-19), avec les
recommandations.

1. **Comment on change de décor : en vol, toutes les ≈ 90 s.** Une partie commence
   dans un décor tiré au hasard (lié à la seed, comme l'ambiance), puis passe au
   suivant par un tronçon de transition toutes les ≈ 90 s ; l'ordre est tiré aussi.
   *Pourquoi :* c'est ton idée de C16 (décision 10) ; une longue partie traverse
   plusieurs paysages, ce qui récompense le joueur qui tient. *Autre choix possible :*
   choisir son décor sur l'écran titre (comme une boutique), un décor pour toute la
   partie.
2. **Les mêmes hauteurs de jeu partout** : le sol, l'étage haut, les rampes et les
   marches ont la même taille dans tous les décors ; seul l'habillage change.
   *Pourquoi :* le joueur garde ses repères, les transitions se raccordent sans
   couture, et le validateur des tronçons (C07, C09, C23) reste valable tel quel.
3. **La transition est un passage court et lisible** (≈ 3 s, sans obstacle dur) : par
   exemple un banc de nuages qu'on traverse, pendant lequel la lumière et le ciel
   glissent d'un décor à l'autre. *Pourquoi :* on cache le changement de modèles et
   le joueur souffle un instant.
4. **Obstacles mobiles dans le socle** (hélico qui glisse d'un couloir à l'autre,
   montgolfière qui dérive, vol de mouettes) : ils s'annoncent en bougeant ou en
   clignotant, comme prévu par C08. *Pourquoi :* la campagne, le canyon et la côte en
   ont besoin ; mieux vaut l'écrire une fois.
5. **Une musique par décor : le mécanisme maintenant, les musiques plus tard.** En
   attendant, tous les décors gardent la musique actuelle. *Pourquoi :* les
   musiques actuelles viennent de mashups (voir `assets-src/audio/README.md`) ; de
   nouvelles musiques demandent une source à choisir avec toi.
6. **Le défi du jour traverse les décors comme une partie normale** (même seed, même
   suite de décors pour tout le monde ce jour-là).

Décisions techniques (le sous-agent peut les ajuster en le notant) :

7. **Un décor d'essai** `essai` (les tronçons des cimes, une ambiance très différente)
   sert aux tests et aux captures ; il n'est jamais tiré en jeu normal.
8. **Option `--biome=`** (`?biome=` sur le web) pour forcer le décor de départ, et
   `--biome-every=` pour raccourcir l'intervalle entre deux décors (essais).
9. **Chargement** : à l'approche de la transition, les modèles du décor suivant se
   chargent ; ceux du décor quitté sont libérés après. Rien ne se télécharge pendant
   la partie qu'on ne puisse cacher derrière la transition.

## Interfaces

- T1 — `world::read_biomes` lit `world/biomes.json`. `biomes` est la liste jouable, `tests` est réservée à `--biome=` (web `?biome=`). Le champ `segments` reprend les tronçons d’un autre décor. Le validateur vérifie chaque départ.
- T2 — `WorldSettings::biome_every` (90 s, `--biome-every=` ou `?biome-every=`), `first_biome` facultatif. `Block::biome`, `next_biome` et `transition()` décrivent le passage.
- T3 — `runway` dans le fichier du décor nomme un modèle du catalogue. `World::runway()` garde le modèle de départ. `SceneView::set_ambiance(from, to, t)` mélange les lumières en espace linéaire. La progression suit la distance interpolée de l’avion.
- T4 — `models` (par défaut le nom du décor), `music` (par défaut `music.race`). `Library::keep_biomes` et `SoundBank::keep_music` sélectionnent les ressources de la paire courante. Les pistes communes conservent leur horloge.
- T5 — `opening` désigne un tronçon initial facultatif du décor ou de son jeu de tronçons. Dans la grille, `.<` et `.>` glissent vers la gauche et la droite, `.[` et `.]` dérivent dans le même sens plus lentement. On écrit la destination. Le départ demande une case voisine vide au sol, réservée à un seul mobile. Le miroir inverse aussi le sens.

## Tâches

- [x] T1 — **Plusieurs biomes lus** : liste des biomes, `in_biome()` par biome,
  décor d'essai, `--biome=`. *(critère : `just test`, `just world-check` vérifie
  chaque biome)*
- [x] T2 — **Suite des décors et transitions** dans le monde (seed, ≈ 90 s, tronçon
  de transition), défi du jour compris. *(critère : tests du monde ; `just check
  world`)*
- [x] T3 — **Fondu d'ambiance** pendant la transition et **piste de départ** par
  décor. *(critère : captures avant, pendant, après la transition ; `just check web`)*
- **Première pause validée** (captures de la transition avec le décor
  d'essai)
- [x] T4 — **Chargement par décor** et **musique par décor** (mécanisme).
  *(critère : la mémoire n'augmente pas au fil des décors ; `just check web`)*
- [x] T5 — **Obstacles mobiles** (rendu, annonce, tronçons, validateur).
  *(critère : `just check world` ; captures en contexte)*
- **Deuxième pause validée** (`just dev --biome=essai --biome-every=20`)
- [x] T6 — Retouches ; `GUIDE-BIOMES.md` mis à jour (plus rien en dur).

## Critères de fin

- Une partie passe d'un décor à l'autre sans saccade ni coupure.
- Les obstacles mobiles se comprennent en les voyant.
- Le jeu reste fluide sur téléphone et sa mémoire ne grossit pas.

## Risques et questions ouvertes

- Le chargement d'un décor pendant le vol peut faire une saccade sur téléphone :
  à mesurer (`?perf=1`), quitte à tout charger au départ pour les petits décors.
- Les mobiles compliquent le validateur (C07) : le chemin doit exister à tout instant.

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon), avec celles de C38 à
  C41.
- 2026-12-19 — L'utilisateur valide les décisions 1 à 6 : statut Planifié.
- 2026-12-25 — Début de C24, T1 à T3 jusqu’à la première pause de validation.
- 2026-12-25 — T1 implémentée. Le décor essai reprend les cimes au crépuscule. Contrôle complet groupé avec T2 et T3 sur Fedora.
- 2026-12-25 — T2 implémentée. La transition est un raccord généré de trois secondes, sans obstacle, qui termine proprement les toits. Pas de grille à écrire pour ce passage. Tirage indépendant des présentations, testé sur plusieurs parties et avec les types déjà connus. T1 validateur complet sans blocage (104 tronçons, 10 816 paires, 2 000 graines).
- 2026-12-25 — T3. Le décor d’essai utilise la même piste que les cimes.
  Le modèle est choisi dans chaque fichier de décor et reste celui du départ.
  Captures natives Fedora avec `just dev --seed=0x29 --biome=essai --biome-every=5 --invincible`
  dans `build/c24/validation/` (trois PNG et `C24-vol.mp4`). Le ciel passe du
  crépuscule rose à la lumière dorée. Session graphique à environ une image par
  seconde, donc fluidité à juger sur une machine en conditions normales.
  À la fermeture, LeakSanitizer signale 25 706 octets en 375 allocations dans
  NVIDIA et D-Bus, comme en T1. Pour CTest, désactivation du contrôle
  `alloc_dealloc_mismatch` dans le fichier généré, contournement Linux du §7
  de la feuille de route. Le test de la boutique crée désormais son répertoire
  avant tout lien, car Fedora peut énumérer un fichier en premier.
  Vérification web par le chef de projet sur la version locale compilée,
  `?webgl2&biome=essai&biome-every=5&seed=41&invincible`. Passage de
  `essai-dusk` à `cimes-golden` observé en WebGL2, neuf vues dans
  `build/c24/validation/C24-WebGL2.png`.
- 2026-12-25 — `just check world web` réussi. 70 groupes CTest réussis, tests JS,
  104 tronçons, 10 816 paires et 2 000 graines sans blocage, deux départs vérifiés,
  248 fichiers analysés (9 avertissements préexistants), compilation WebGPU et WebGL2.
  Première pause de validation, avant T4. Aucune modification de la musique,
  du chargement des modèles par décor ou des obstacles mobiles.
- 2026-12-25 — Première pause validée par le Dot sur délégation du propriétaire (rose vers doré). Reprise T4 et T5.
- 2026-12-25 — T4. Les maillages quittent la mémoire CPU et les tampons GPU sont
  libérés et leurs emplacements réutilisés. Silhouettes et éléments partagés conservés.
  La piste de course est demandée à la banque sonore, les pistes quittées rendues au
  fil principal après acquittement du mixeur natif. Aucune nouvelle musique. Vérifications
  par cycles de libération et retour, 20 tests ThreadSanitizer réussis (sur Fedora,
  bibliothèque dynamique avec `-shared-libsan` pour éviter un conflit avec le
  compteur d’allocations). Contrôle complet groupé avec T5.
- 2026-12-25 — T5. Les deux hélicos de `sliding-helicopters` ouvrent le vol
  d’essai. Le premier glisse en 2 s, le deuxième dérive en 3,2 s à vitesse
  nominale. Un feu pulse du côté du déplacement. La durée de l’annonce
  dépasse celle de la classe large (1 s). Les cimes seules restent inchangées.
  Le déplacement est calculé depuis la distance de vol et la vitesse prévue à la
  rangée. Il ralentit avec l’avion après un choc et s’arrête en pause. La position
  est définitive une demi-seconde nominale avant la rangée, avant tout contact.
  Le rendu et les collisions partagent la trajectoire, le masque des couloirs
  suit le modèle. La validation refuse les origines occupées ou hors grille.
  Tests ciblés du départ, du milieu, de l’arrivée et du rejeu à 150 et 275 m/s.
- 2026-12-25 — Mesure mémoire sur Fedora, binaire natif release intermédiaire
  avec `--biome=essai --biome-every=5 --seed=41 --invincible --mute`.
  Quatre transitions en 7 936 m, sortie 0. Entre les secondes 190 et 442
  de temps réel, la mémoire résidente reste entre 80 804 et 80 816 Kio.
  Ce vol partage les modèles des cimes et coupe le son. La restitution de
  ressources distinctes est couverte séparément par les tests du cache
  et du mixeur. La mesure ne prouve pas le budget d’un téléphone.
- 2026-12-25 — Essai natif sous Fedora avec
  `just dev --biome=essai --biome-every=20 --seed=41 --mute --save=memory`,
  sans invincibilité. Un déplacement à gauche évite les deux hélicoptères,
  vol de 2 054 m. Captures locales dans `build/c24/validation/`,
  `C24-T5-esquive.png` et `C24-T5-vol.mp4`. À la fermeture, même
  signalement LeakSanitizer de 25 706 octets dans NVIDIA et D-Bus que
  pendant T1. La session graphique lente ne permet pas de mesurer la fluidité.
- 2026-12-25 — T4 et T5, `just check world web` réussi. 71 groupes CTest,
  tests JS, 105 tronçons, 11 025 paires et 2 000 graines sans blocage ni
  alerte, 20 graines par décor de départ. 248 fichiers analysés. Après
  correction de la complexité de `place_next`, le lint ciblé de `world.cpp`
  est propre. Il reste 9 avertissements préexistants ailleurs. Dernières
  vérifications `just test` et `just build` réussies (WebGPU, WebGL2 et Vite,
  avertissement Emscripten sur Binaryen 134 au lieu de 133). Deuxième pause
  pour l’essai en jeu, avant T6.
- 2026-12-25 — Le Dot valide T4 et T5 sur délégation du propriétaire.
  T6 actualise les guides des biomes et des tronçons. Aucune retouche du
  code ni des données après les contrôles de T5. `git diff --check` vérifie
  la documentation. C24 terminé sur la branche de travail, sans nouvelle
  version ni publication. Restent à mesurer sur téléphone la fluidité et la
  mémoire avec des modèles distincts et le son actif. Le signalement de
  LeakSanitizer dans NVIDIA et D-Bus à la fermeture reste ouvert.
