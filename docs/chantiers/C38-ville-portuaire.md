# C38 — Décor : la ville portuaire

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C24, C22, C08 |

> Référence validée par le propriétaire, `C38-Port.png` dans la Library
> (`libfile_e34cb91139488191af9d4592a22b68a2`). Le Dot valide les étapes
> visuelles et techniques sur délégation du propriétaire.

## Objectif

Un deuxième décor, très différent des cimes : on vole **au ras d'un grand port**,
entre les grues, les piles de conteneurs et les cargos, avec la mer d'un côté et la
ville de l'autre. C'est le décor qui a **le plus de sortes d'obstacles** : il doit
donner des esquives nouvelles, pas seulement de nouvelles couleurs.

## Périmètre

**Dans le périmètre :**
- 2 ou 3 **ambiances** du port (choix 1) ;
- le **sol et l'étage haut** du port : quais, toits d'entrepôts, piles de conteneurs ;
- le **décor lointain** : la mer, des cargos au mouillage, la ville derrière ;
- les **obstacles propres** au port (choix 2), avec leur signe d'esquive (C08) ;
- les **tronçons** du port, la **palette**, la **piste de départ** ;
- l'entrée du port dans la suite des décors (C24).

**Hors périmètre :** la musique du port (C24, choix 5) ; les autres décors (C39 à
C41).

## Décisions de conception

Le concept fixe la mer et les cargos à gauche, un quai dégagé, les entrepôts
et la ville à droite, des conteneurs en rangées et des portiques orange.
Le Dot a validé ces choix en contexte lors des trois pauses.

1. **Ambiances** : *matin brumeux sur l'eau* (gris bleu, contrejour doux), *plein
   soleil* (couleurs franches des conteneurs), *coucher orangé* (grues en
   silhouette). Le Dot valide les trois le 2026-12-25. Poids de tirage de
   2 pour la brume, 4 pour le soleil et 1 pour le coucher.
2. **Obstacles propres** (chacun se comprend en le voyant) :
   - **grue portique** enjambant les couloirs : sa poutre basse → **se baisser** ;
   - **conteneur suspendu** à un câble, au-dessus d'un couloir → **changer de
     couloir** ou se baisser selon sa hauteur (flèche peinte dessus) ;
   - **pile de conteneurs** : un mur coloré → changer de couloir, ou **monter
     dessus** par une rampe (l'étage haut du port) ;
   - **pont levant** à moitié levé → passer **dessous** (se baisser) ou **par-dessus**
     (sauter) selon le couloir ;
   - **cheminée de cargo** à quai → changer de couloir.

   Les cinq familles ont été retenues.
3. **Reprendre les formes des tronçons des cimes** quand elles vont au port (les
   mêmes grilles, habillées autrement) et écrire **8 à 12 tronçons propres** autour
   des nouveaux obstacles. *Pourquoi :* les tronçons des cimes sont déjà réglés et
   vérifiés ; le port gagne vite en variété.
4. **Les obstacles d'abord** (décision 8 de C16) : couleurs des conteneurs vives mais
   jamais celles du code des esquives ; tout se juge en jeu, sur la grille, avec le
   décor autour.

## Interfaces

- T1 — `--biome=port` ou `?biome=port` force le départ au port. Pour fixer la
  lumière, ajouter `--ambiance=<nom>` ou `&ambiance=<nom>` sur le web.
  Sans cette option, les graines 34, 35 et 36 donnent respectivement
  la brume (`port-mist`), le soleil (`port-sun`) et le coucher (`port-sunset`).

- T2 — Dans l’atelier, `tile: true` réserve aux grandes sections de décor
  une taille maximale de 500 × 220 × 250 m (x, y, z), toujours sous le
  plafond de 1 000 triangles. Les dalles `port.quay` (x = −88, y = −12) et
  `port.sea` (x = 330, y = −11, puis tous les 480 m) se posent tous les
  120 m en z. Le quai est au niveau de vol 0, l’eau à −10 m.
  `port.warehouse`, `port.yard`, `port.cargo`, `port.crane` et `port.city`
  sont indépendants. `runway.port` partage le tablier de départ des cimes.

- T3 — Les portiques et ponts couvrent une, deux ou trois voies
  (`port.gantry`, `port.bridge`, `port.bridge-high`). Les variantes d’une
  voie à palan prennent `port.hoist`. Les charges héliportées sont
  `port.suspended` et `port.suspended-low`. La grue en treillis devient
  `port.jib`, les cheminées `port.funnel`. Les appuis deviennent
  `port.stack`, `port.roof-stack`, `port.pallet` et les surfaces
  `port.ramp`, `port.roof`, `port.step`. Même ordre des variantes et
  mêmes points d’ancrage que les cimes.

- T2–T3 — `view::biome_layout` prépare pour le jeu et `world-check` les
  données de `WorldSettings::biomes`. Chaque `BiomeLayout` réunit le jeu
  de tronçons, l’ouverture, la piste et la scène. `World` conserve sa
  copie et mesure les modèles dans la table des collisions à sa construction.
  Les pièces de chaque bloc emploient ensuite les mêmes modèles pour les
  chocs et l’affichage, y compris avec `--segment=`.
- T2 — `world::for_each_decor` produit les tours ou les rangées du décor
  de chaque bloc, avec une jonction dans le passage calme. Les rangées
  `departure` partent vers l’arrière, les `layers` vers l’avant.
  `runwayLift` remonte la piste et le hangar de 100 m au port. Le tablier
  arrive à 0 m, la mer reste à −10 m avant et après le décollage. Les cimes
  gardent leur piste à −100 m. Le [guide des biomes](../GUIDE-BIOMES.md)
  détaille les champs et les bornes.

- T4 — Le jeu de tronçons `port` utilise le [lot 08](../../tools/world/segments/lot-08.mjs)
  et les grilles portant `biomes: ["cimes", "port"]`. `opening` fixe
  `harbor-mouth` pour un départ au port. Avec une sauvegarde vierge, la
  graine 41 enchaîne `quay-ascent.mirror`. Garder la voie centrale et
  utiliser `--moves=down@6.86,down@16.96` pour les deux portiques.
  La rampe vient ensuite à 18,72 s de vol.
- T4 — `world::CheckSettings::pieces` et le dernier argument de
  `world::lane_windows` donnent les modèles d’un décor aux contrôles sur
  script. Le [guide des tronçons](../GUIDE-TRONCONS.md) décrit le partage
  des grilles et la vérification des raccords. Le rapport résout les noms de
  modèles depuis le catalogue.

- T5 — Les parties normales et les défis du jour utilisent la liste
  `biomes` de `assets/world/biomes.json` dans son ordre. Avec les deux
  décors actifs, la graine 41 part du port et la 43 des cimes. Les défis
  du 19 et du 25 décembre 2026 commencent respectivement aux cimes et
  au port. Changer la taille ou l’ordre de la liste modifie le tirage.
  Pour retrouver le premier portique, garder `--biome=port --seed=41`.
- T5 — `view::piece_pass` conserve le rendu normal pendant l’approche
  et le contact. Une fois que le centre de l’avion dépasse la face de
  sortie de la boîte orientée d’une traverse haute (`P`, `S`),
  `ModelPass::ShadowOnly` réserve ce modèle à la passe d’ombre quand
  elle est active. La simulation garde ses boîtes et son calendrier
  de collision. La règle s’applique aussi aux passerelles des cimes.

- T5 — Sur la jonction d’un décor à couches et d’un décor de tours,
  `BiomeScene::edge` ajoute une rangée transversale sans collision. Elle
  se place sur le joint des dalles, face aux tours, dans les deux sens.
  Au port, quatre exemplaires de `port.seawall` couvrent les 1 976 m
  de façade de la ville à la mer. Le couronnement est à −9 m,
  les contreforts descendent à −228 m dans le brouillard.
- T5 — `view::ModelCache` laisse en mémoire CPU les silhouettes des
  appareils et pièces à la demande (`Category::Plane` et `on_demand`).
  Tant que le nouveau modèle manque sur le GPU, `find` renvoie
  `gfx::kNoMesh` pour ces entrées. `view::craft_model` conserve le corps
  précédent avec ses points d’attache, en vol et au hangar. Les autres
  modèles conservent leurs silhouettes sur le GPU.
- T5 — Le test de charge de `tests/view/model_cache_tests.cpp` charge
  le catalogue entier, y compris les deux variantes du hangar. Il compte
  les envois à la place du pilote graphique. Avec 124 variantes réelles,
  99 silhouettes et 19 maillages d’effets (`SceneView::kEffectMeshes`),
  la scène occupe au plus 242 des 256 maillages, soit 14 libres. Les
  sommets et les indices prennent deux tampons par maillage. Avec les
  deux tampons d’instances, l’interface, les lignes et le texte de
  diagnostic, la borne est de 489 tampons sur 512
  (`gfx::Device::kBufferPoolSize`), soit 23 libres. Seuls les bâtiments
  et obstacles alimentent `view::collision_shapes`, avec 76 formes sur
  128 et 94 boîtes sur 512, soit 52 formes et 418 boîtes libres.
  La boîte de l’avion est séparée.

## Tâches

- [x] T1 — **Ambiances** du port : 3 propositions en données, captures en jeu (monde
  des cimes, puis décor d'essai). *(critère : captures dans toutes les ambiances)*
- **Première pause validée** par le Dot sur délégation du propriétaire.
- [x] T2 — **Décor** dans l'atelier : quais, entrepôts, conteneurs, mer, cargos,
  ville lointaine, piste de départ. *(critère : planches en contexte, avion sur la
  grille ; `just test`)*
- [x] T3 — **Obstacles propres** dans l'atelier, avec leur signe. *(critère :
  planches en contexte, toutes ambiances)*
- **Deuxième pause validée** par le Dot sur délégation du propriétaire.
- [x] T4 — **Tronçons** : reprise des formes des cimes et tronçons propres.
  *(critère : `just check world`)*
- [x] T5 — **Branchement** : palette, lisibilité, le port dans la suite des décors.
  *(critère : `just check world web`)*
- **Troisième pause validée** par le Dot sur délégation du propriétaire.
- [x] T6 — Revue finale et clôture en version 0.31.0.

## Critères de fin

- On reconnaît le port au premier coup d'œil, dans toutes ses ambiances.
- Les nouveaux obstacles se comprennent sans explication.
- Le passage cimes ↔ port se fait sans à-coup et le jeu reste fluide sur téléphone.
  **Réserve à la clôture** — La fluidité sur téléphone reste à mesurer.

## Risques et questions ouvertes

- Beaucoup de modèles : surveiller le poids des assets du web.
- Les conteneurs multicolores peuvent brouiller la lecture des obstacles.

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon).
- 2026-12-25 — Lancement demandé sur main après C24 (`12b1ba6`).
  Planifié avec trois pauses. C24 permet de réserver le port aux essais
  avant de l’ajouter aux parties normales en T5. Musique de course commune.
- 2026-12-25 — Début de C38. Le décor d’essai `port` emprunte d’abord
  les modèles, les tronçons et la piste des cimes pour comparer l’éclairage.
  Les trois propositions gardent l’horizon dégagé. Le monde commence à
  plonger à 600 m et descend de 80 m sur le kilomètre suivant. Le tirage donne la priorité
  au soleil du concept. Sur 7 000 graines rejouées avec `pick_ambiance`,
  1 975 matins brumeux, 4 019 pleins soleils et 1 006 couchers (poids 2, 4, 1).
- 2026-12-25 — T1, captures Fedora avec la graine 41 et la lumière forcée.
  Dans `build/c38/validation/`, `C38-T1-natif.png` montre le titre sur les
  cimes en natif et `C38-T1-ambiances.png` les vols WebGL2 sur le décor
  d’essai `port` (départ à 0 s en qualité haute, 150 et 400 s en qualité basse).
  En T3, vérifier sur le quai le contraste des pièces et des grues orange
  avec le ciel au coucher du soleil. À la fermeture du jeu natif,
  LeakSanitizer signale 25 722 octets en 375 allocations dans NVIDIA et
  D-Bus (code 1, signalement déjà rencontré en C24). Fluidité mobile non mesurée.
- 2026-12-25 — T1, `just check web` réussi. 71 groupes CTest et 152 tests
  JavaScript, 105 tronçons, 11 025 paires et 100 graines sans blocage,
  20 départs vérifiés par décor. Les 9 avertissements préexistants subsistent
  sur 248 fichiers analysés. WebGPU et WebGL2 compilés. Pause pour le choix
  des ambiances avant T2.
- 2026-12-25 — Après examen des neuf vues, le Dot valide les trois
  éclairages et leur répartition. Début de T2 et T3. Les modèles de
  l’atelier précèdent leur mise en scène dans le décor d’essai. Les
  planches en jeu et le contrôle complet clôtureront ces deux tâches
  avant la validation du décor et des obstacles. Garder les indications
  d’esquive lisibles devant les grues orange au coucher.
- 2026-12-25 — T2, atelier. Treize variantes dans huit familles, 132 156
  octets de modèles compressés hors silhouettes. Deux générations identiques
  avec `just assets`, puis `just test` réussi. Aucun modèle indispensable
  ajouté. Les planches et le contrôle complet attendent la mise en scène.
- 2026-12-25 — T3, atelier. Les 31 variantes ajoutées portent le total du
  port à 44, soit 449 340 octets de modèles hors silhouettes. Le fichier
  commun de silhouettes passe de 72 252 à 138 748 octets. Les obstacles
  ouverts et les rampes gardent leur passage pendant le chargement, avec
  leurs signes d’esquive. Les deux tests C++ du chargement et des silhouettes
  suivent la taille réelle de la file et le plafond des silhouettes dessinées.
  Deux générations identiques, `just test` réussi (71 groupes natifs, 157
  tests JS), `just lint-changed` sans avertissement. Aucun changement de la
  logique C++. La mise en scène, les captures et le contrôle complet restent
  à faire avant la pause.
- 2026-12-25 — T2–T3, mise en scène dans le décor d’essai. Le port
  conserve les grilles des cimes et prend ses 44 variantes. La première
  capture du décollage révélait le dessous du quai et une rupture entre les
  deux niveaux de mer. La piste et le hangar ont été relevés ensemble.
  La caméra passe désormais au-dessus de l’eau jusqu’au bord du quai.
  Le chargement donne priorité à la piste et au décor vu depuis le titre
  sans demander de fichier indispensable supplémentaire. Les silhouettes
  restent visibles en attendant les modèles. `just test` réussi, 71 groupes
  natifs, 157 tests JS, 105 tronçons et 20 départs par décor sans blocage.
  `just lint-changed` relève les quatre avertissements préexistants dans
  `app/main.cpp`. Les planches et le contrôle complet restent à valider.
- 2026-12-25 — Vérification en jeu sous Fedora. Les planches
  `build/c38/validation/T2-T3/C38-T2.png` (natif) et `C38-T3.png`
  (WebGL2) montrent le décollage corrigé, les cinq familles d’obstacles
  et les trois ambiances. `C38-portrait.png` montre le format étroit sur
  ordinateur. Le port reste réservé aux essais et reprend les tronçons
  des cimes. Les rangées de T4 ne sont pas encore écrites.
  Le vol natif de `C38-vol.mp4` utilise `--biome=port --seed=41`,
  `--segment=skybridge-trial --moves=down@5.05,down@8.35` sans
  invincibilité. L’avion passe sous le premier portique et ramasse
  13 pièces en 1 250 m avant la fermeture du jeu. Les 54 captures
  horodatées sur 9,08 s documentent le mouvement sans mesurer la fluidité.
  La poutre masque brièvement la caméra quand celle-ci franchit l’obstacle.
  Point à revoir en T5 avec la lisibilité des flèches à contre-jour.
  Les captures WebGL2 utilisent l’invincibilité pour comparer les modèles.
  LeakSanitizer signale encore 375 allocations dans NVIDIA et D-Bus en
  sortie du vol natif. Aucun essai sur téléphone.
- 2026-12-25 — T2 et T3, `just check world web` réussi. 71 groupes CTest,
  157 tests JavaScript, 105 tronçons, 11 025 paires et 2 000 graines sans
  blocage, plus un contrôle distinct de 20 départs par décor. Analyse de
  249 fichiers, 9 avertissements préexistants. WebGPU et WebGL2 compilés
  avec l’avertissement Binaryen 134 au lieu de 133. Après la modification
  des priorités de chargement, `just test` indépendant réussi et démarrage
  WebGL2 de `14c2482` vérifié du titre au vol, avec la graine 41 et
  `?biome=port`, sans tronçon forcé ni invincibilité. Deuxième pause pour
  validation par le Dot avant T4.
- 2026-12-25 — Le Dot a validé le décor et les obstacles après examen
  des captures. Début de T4 et T5. Corriger la vue quand la caméra
  passe sous une poutre déjà franchie, sans modifier les collisions.
  Prochaine pause après les essais de parcours et de transitions en jeu.
  À la clôture, le propriétaire demande la version, le changelog joueur
  et l’étiquette annotée en local. Le Dot se charge de l’envoi.
- 2026-12-25 — T4, le port dispose de dix familles originales, neuf
  miroirs et 43 grilles partagées avec les cimes (21 familles). Les deux
  premiers tronçons de la graine 41 respectent l’apprentissage. Le portique
  vient seul comme nouveauté et la rampe peut apparaître après 12 s.
  Les ponts, les escaliers, les charges mobiles et le slalom entre cheminées
  couvrent ensuite les cinq niveaux de difficulté. Les grilles partagées
  gardent leur place dans le catalogue. L’empreinte des cimes seules sur
  20 graines de 480 s reste `0x2ba866e5962307c1`.
- 2026-12-25 — T4, `just test` réussi avec 72 groupes CTest et 158 tests
  JavaScript. Le contrôle `--seeds 20 --pairs 0` vérifie les 124 grilles avec
  leurs modèles à 150 et 275 m/s, sans alerte ni blocage, et 20 départs par
  décor. Les tests de parcours suivent 20 graines sur 200 s du port aux
  cimes puis retour, avec contrôle des présentations et des collisions.
  Le rejeu au centre sur la graine 41 franchit les deux portiques et monte
  sur le toit sans heurt. Le port reste réservé aux essais. Contrôle complet
  des paires et des graines prévu avec T5 avant de cocher les deux tâches.
  `just lint-changed` relève uniquement les quatre avertissements préexistants
  de `app/main.cpp` sur 22 fichiers analysés.
- 2026-12-25 — T5. Le port suit les cimes dans la liste jouable et
  `essai` reste réservé aux essais. Le test du calendrier lance chacun
  des 31 défis de décembre 2026 depuis deux parties ordinaires avec tous
  les décors actifs. Les scénarios de franchissement utilisent les deux
  décors réels en fixant le départ au port. Le test de caméra couvre les
  deux orientations de la poutre, le paysage, le portrait et le choc
  sans esquive. Sur la planche native de la graine 41, la poutre dégage
  la vue après le passage et son ombre reste au sol. `just test` réussi,
  72 groupes CTest, 158 tests JavaScript, 124 tronçons sans alerte
  ni blocage, 20 départs par décor. Empreinte des parties ordinaires sur
  20 graines de 480 s avec les deux décors, `0x8e2759c88f27c1a2`.
  La validation complète des paires et des graines et les contrôles web
  restent à consigner avant de cocher T4 et T5.
- 2026-12-25 — T5, raccord des cimes et du port. Une capture de la
  graine 41 montrait la mer et le quai suspendus au-dessus des tours.
  La digue ferme la coupe sur les deux bords du port, sans modifier
  le départ. La capture native du retour vers le port montre désormais
  les contreforts dans la brume. Un modèle de décor supplémentaire,
  722 triangles et 12 352 octets, porte le total à 124 variantes dont
  45 pour le port. Le fichier de silhouettes gagne 1 116 octets.
  Deux générations identiques avec `just assets`. Les tests des deux sens
  vérifient l’orientation, la position, les dimensions et l’absence
  d’obstacle à la jonction. `just test` réussi, 73 groupes CTest,
  159 tests JavaScript et la même empreinte sur les 20 graines.
- 2026-12-25 — T5, budget graphique. Avec tous les appareils du hangar
  et les deux décors, le catalogue complet pouvait porter la scène
  à 267 maillages pour 256 places. Le retrait des 25 silhouettes
  d’appareils et de pièces jamais dessinées sur le GPU ramène la borne
  à 242, sans augmenter les plafonds. Le test de remplacement conserve
  l’avion précédent jusqu’à l’envoi effectif du nouveau modèle, puis
  vérifie sa présence après le changement de décor. Les cinq tests
  du cache passent avec 426 assertions. `just test` réussi, 73 groupes
  CTest, 159 tests JavaScript, 124 tronçons sans alerte ni blocage.
- 2026-12-25 — Vols natifs sous Fedora, sans invincibilité ni tronçon
  forcé, avec gestes programmés et sauvegarde en mémoire. Pour comparer
  la vue avant et après correction, utiliser la graine 41 et se baisser
  à 6,86 s. Sans ce geste, le choc contre la poutre reste visible à
  1 095 m. Avec un second geste à 16,96 s, le vol passe les deux portiques
  et monte sur le toit. Graine 16, passage normal du port aux cimes,
  21 795 m et 234 pièces. Retour vérifié après ajout de la digue sur
  la graine 41 avec `--biome-every=5` (trois passages en 6 666 m).
  Essais avec les livrées Menthe et Obsidia après la correction GPU.
  Les limites du test du cache proviennent d’un double du pilote.
  Les clips utilisent un affichage privé avec Mesa et le son coupé.
  Fluidité et mémoire sur téléphone non mesurées.
- 2026-12-25 — Sur ce clone, les originaux, commandes et journaux se
  retrouvent depuis `build/c38/validation/T4-T5/LECTURE.md` et
  `build/c38/REPRISE.md`. Ces aides locales sont hors Git. Pour repartir
  sans ces fichiers, voir la synthèse du [guide des biomes](../GUIDE-BIOMES.md)
  et le [lot du port](../../tools/world/segments/lot-08.mjs).
- 2026-12-25 — T4 et T5, contrôle complet `just check world web` réussi
  sur la version stabilisée. 73 groupes CTest et 159 tests JavaScript,
  124 grilles, 15 376 paires et 2 000 graines de 180 s sans blocage.
  Les 249 fichiers analysés retrouvent les 9 avertissements préexistants.
  WebGPU et WebGL2 compilés (Binaryen 134 au lieu de 133). Le premier
  passage de clang-tidy avait planté pendant la modification d’un
  en-tête. Le dernier contrôle complet et le `just test` indépendant
  ont chacun terminé avec le code 0.
- 2026-12-25 — Sur la version web locale de `5eb33eb`, WebGL2 démarre
  au port en paysage avec la graine 41 et aux cimes en portrait avec
  la 43, sans imposer de décor, de tronçon ou d’ambiance. L’esquive
  du premier portique réussit dans le navigateur. WebGPU compilé
  seulement. Avertissement de compilation Binaryen 134 au lieu de 133.
  Troisième pause pour validation du Dot avant la clôture.
- 2026-12-25 — Le Dot valide T4 et T5 après examen des passages dans les
  deux sens, de la caméra avant et après correction et de la liste des
  décors jouables. Aucune retouche supplémentaire demandée. Pour le prochain
  décor, vérifier le budget graphique avant d’ajouter des modèles. Le test
  de charge laisse 14 maillages et 23 tampons libres. La mémoire et la
  fluidité sur téléphone restent à mesurer.
- 2026-12-25 — T6, C38 terminé en version 0.31.0. Le script de publication
  extrait le titre et les deux lignes du journal joueur. `just check` réussi
  avec 73 groupes CTest, 159 tests JavaScript, 15 376 raccords et 100 graines
  sans blocage. Les 9 avertissements sur 249 fichiers sont identiques à ceux
  de T5. Le Dot se charge de l’envoi de `main` et du tag annoté `v0.31.0`.
