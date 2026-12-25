# C39 — Décor : la campagne et ses éoliennes

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C24, C22, C08 |

> Le Dot a validé les trois étapes sur délégation du propriétaire. La référence est
> `C39-Campagne.png` (`libfile_a3301deeb51481918c579d6553895779`).

## Objectif

Un décor **calme et lumineux** : on vole bas au-dessus de champs, de fermes et de
villages, entre les éoliennes et les lignes électriques, avec des montgolfières dans
le ciel. Le plus **facile à lire** des décors : il repose les yeux entre deux décors
plus chargés.

## Périmètre

**Dans le périmètre :**
- 2 ou 3 **ambiances** (choix 1) ;
- le **sol et l'étage haut** : champs, chemins, toits de granges, silos, meules ;
- le **décor lointain** : collines, villages, clochers, haies ;
- les **obstacles propres** (choix 2), avec leur signe d'esquive (C08) ;
- les **tronçons**, la **palette**, la **piste de départ** (une piste en herbe) ;
- l'entrée de la campagne dans la suite des décors (C24).

**Hors périmètre :** sa musique (C24, choix 5) ; les autres décors.

## Décisions de conception

La référence fixe la piste tondue entre deux clôtures, les parcelles vertes et
dorées, les fermes rouges et les collines en plusieurs plans. Les lignes portent
des balises orange à flèche cyan.

1. **Ambiances** : *matin de printemps* (vert tendre, rosée), *midi d'été* (blé doré,
   ciel bleu franc), *soir doré* (ombres longues). Les trois validées par le Dot le 25/12/2026, poids 2, 4 et 1.
2. **Obstacles propres** :
   - **éolienne** : son mât → changer de couloir ; ses pales **tournent** mais restent
     hors des couloirs (décor vivant, pas un piège) ;
   - **ligne haute tension** entre deux pylônes : basse → **sauter**, haute → **se
     baisser** (flèche cyan sur chaque balise orange) ;
   - **pylône** → changer de couloir ;
   - **silo** et **grange** : un mur → changer de couloir, ou monter sur le toit par
     une rampe (meules de foin) ;
   - **montgolfière** qui **dérive** lentement d'un couloir à l'autre (obstacle mobile
     de C24).

   Les cinq familles ont été validées par le Dot le 25/12/2026. Les
   pales restent hors du volume jouable.
3. **Reprendre les formes des tronçons existants** (cimes, port) quand elles vont à la
   campagne, et écrire **10 tronçons propres**. Plus d'espace entre les
   obstacles que dans les autres décors (décor « respiration »), sans toucher à la
   difficulté (C09).
4. **Les obstacles d'abord** : le vert et le jaune des champs ne doivent pas couvrir
   le code des esquives.

## Interfaces

- Les familles `farm-*` de l'atelier emploient les rôles `farm.*` de la
  palette. La bande `farm.meadow` accueille la grille. Les versants
  `farm.hills` et les crêtes `farm.ridge` prolongent chaque côté. Leurs
  dalles de 480 × 240 m se raccordent quel que soit le tirage des variantes.
- Le mât de bord de piste `farm.turbine` reçoit le rotor `farm.rotor` en
  (0, 111, −11). Le point d'attache du rotor est (0, 24, 0) dans le
  modèle recentré, l'axe est z et le rayon des pales vaut 48 m.
- `view::ModelCache::update` conserve un seul maillage par variante.
  Après le démarrage, les modèles prêts puis les silhouettes à rétablir
  partagent les deux envois par image, échecs compris. Le remplacement
  utilise une place temporaire. Si un des deux tampons manque, le cache
  conserve le maillage précédent. Il réessaie au prochain changement
  de disponibilité. Le cache libère ses maillages avant la destruction
  du `MeshUploader` qui les lui fournit.
- `assets/world/biomes/campagne.json` est accessible avec
  `--biome=campagne` ou `?biome=campagne`. La piste, les deux listes de
  décor et les quinze rôles de grille emploient les modèles de campagne.
  L'ouverture `meadow-wire` place la ligne haute sur les trois voies,
  puis dégage le centre. La campagne tire ses propres grilles du
  [lot 09](../../tools/world/segments/lot-09.mjs) et les familles
  étiquetées `campagne` des lots 01 à 06.
- Les variantes de `farm.tower` sont le silo ardoise, le pylône, le mât
  d'éolienne et le silo rouge, dans cet ordre. Le moyeu de la variante 2
  se place en (x = 0, y = 455,7 et z = −11) dans le modèle, à 195,7 m au-dessus du
  plancher. Le rotor commun balaie les altitudes 147,7 à 243,7 m.
- Les lignes `farm.cable`, `farm.drop` et `farm.line-high` se franchissent
  en se baissant et `farm.line-low` en sautant. Les balises indiquent
  le geste sur chaque voie dans les deux sens, y compris dans les silhouettes.
  Les montgolfières `farm.drift` et `farm.drift-low` conservent les boîtes
  et le mouvement des charges mobiles. Les bottes de foin remplacent les
  appuis, les marches et les rampes d'accès aux toits de granges.
- Avec `--biome=campagne`, la graine 34 donne le matin (`campagne-spring`), la 41 le midi
  (`campagne-noon`) et la 42 le soir (`campagne-golden`). Pour comparer
  les lumières sur le même parcours, garder la graine 41 et passer
  `--ambiance=campagne-spring`, `--ambiance=campagne-noon` ou
  `--ambiance=campagne-golden`.
- `world::BiomeScene::rotor` associe une pièce tournante à une variante
  de tour ou de décor. `World::for_each_scene_piece` et
  `world::for_each_scene_decor` donnent la scène du support même à la
  jonction de deux décors. `view::rotor_pose` place les pales autour du
  moyeu en réutilisant la rotation des hélices. Voir le
  [guide](../GUIDE-BIOMES.md#animer-des-pales).

## Tâches

- [x] T1 — **Ambiances** : 3 propositions, captures en jeu. *(critère : captures dans
  toutes les ambiances)*
- [x] **Ambiances validées par le Dot**
- [x] T2 — **Décor** dans l'atelier (champs, fermes, silos, collines, villages, piste
  en herbe). *(critère : planches en contexte)*
- [x] T3 — **Obstacles propres** (dont éoliennes animées et montgolfière mobile).
  *(critère : planches en contexte, toutes ambiances)*
- [x] **Décor et obstacles validés par le Dot**
- [x] T4 — **Tronçons**. *(critère : `just check world`)*
- [x] T5 — **Branchement** : palette, lisibilité, suite des décors. *(critère : `just
  check world web`)*
- [x] **Vols et défis validés par le Dot**
- [x] T6 — Clôture en version 0.32.0, sans retouche supplémentaire.

## Critères de fin

- Un décor reposant, reconnaissable, dans toutes ses ambiances.
- Les lignes électriques se lisent (sauter ou se baisser) sans hésiter.
- Fluidité sur téléphone avec les pales en mouvement (reste à mesurer).

## Risques et questions ouvertes

- Les balises ont été vérifiées en paysage et en portrait sur ordinateur.
  La mémoire et la fluidité sur téléphone restent à contrôler. Les mesures
  du pilote logiciel Mesa ne permettent pas de les déduire.

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon).
- 2026-12-25 — Lancement demandé sur `main` après C24 et C38. Plan retenu
  pour les essais, avec les trois pauses de validation du Dot. Réutiliser
  les rôles et les mouvements de C24, contrôler la capacité de chaque paire
  de décors et conserver la musique commune. Le Dot assure les envois.
- 2026-12-25 — T1, la campagne rejoint les décors d'essai. Poids proposés
  de 2 pour le matin, 4 pour le midi de la référence et 1 pour le soir.
  Les deux tirages sur chacune des 7 000 mêmes graines donnent le même
  résultat (1 975 matins, 4 019 midis et 1 006 soirs). La courbure commence
  à 650 m puis descend de 55 m sur le kilomètre suivant pour garder
  l'horizon ouvert. Revoir la lisibilité sur les modèles définitifs en T3.
- 2026-12-25 — T1, neuf captures natives sous Fedora (Mesa, qualité basse,
  graine 41, `--invincible`, `--start-time=0`, `150` et `400`). Sur les
  modèles empruntés au port, les flèches cyan ressortent dans les trois
  ambiances. Le bleu de midi est le plus proche de la référence. Planche
  locale hors Git dans `build/c39/validation/C39-T1.png`.
- 2026-12-25 — T1, `just check web` réussi. 73 groupes CTest et 159 tests
  JavaScript, 124 tronçons, 15 376 paires et 100 graines de 180 s sans
  blocage. Les 20 départs en campagne passent aussi. Les parties ordinaires
  conservent l'empreinte de C38 sur 20 graines (`0x8e2759c88f27c1a2`).
  WebGPU et WebGL2 compilés. Les neuf avertissements de l'analyse des
  249 fichiers et la version de Binaryen (134 au lieu de 133) sont ceux de
  C38. Première pause avant de construire les modèles.
- 2026-12-25 — Le Dot valide la planche T1 et les trois ambiances, avec
  priorité au midi d'été. Deux départs WebGL2 depuis le titre sans
  invincibilité ont également atteint le vol, graine 41 en paysage et 34
  en portrait. Début de T2 et T3, avec contrôle du budget de la vue avant
  d'ajouter les variantes. Garder la campagne en essai jusqu'à T5.
- 2026-12-25 — T2, budget avant les modèles ruraux. Le test du cache
  charge toutes les variantes, y compris les appareils à la demande,
  puis parcourt les paires d’étiquettes du catalogue. Pour 124 variantes,
  le plafond de la scène, effets et remplacement compris, passe de
  242 à 144 maillages sur 256 et de 489 à 293 tampons sur 512.
  Il reste 52 formes de collision sur 128 et 418 boîtes sur 512.
  Les silhouettes restent disponibles sur le processeur. Le test simule
  l’échec d’un envoi dans les deux sens et un retour rapide à un décor.
  Le halo des bonus est réinitialisé pour les places réutilisées.
  `just test` réussi avec 73 groupes CTest et 159 tests JavaScript,
  `just lint-changed` sans alerte sur quatre fichiers. Les six tests du
  cache passent avec 1 537 assertions sur un double du pilote. Vérifier
  les passages avec les nouvelles variantes avant de cocher T2 et T3.
- 2026-12-25 — T2, l'atelier produit 16 variantes pour le paysage et
  la piste. Les clôtures encadrent les trois bandes tondues. Les
  parcelles plantées, chemins, granges et silos précèdent le village
  sur sa terrasse et les crêtes bleues. Deux montgolfières de décor
  et les mâts reçoivent des modèles distincts des obstacles. Les pales
  ont leur propre maillage pour l'animation. Deux générations identiques
  avec `just assets`, 140 variantes au total, silhouettes de 167,5 Kio.
  `just test` réussi, 73 groupes CTest et 162 tests JavaScript. Le
  branchement en essai attend les obstacles et le contrôle en vol.
- 2026-12-25 — T3, branchement des modèles de campagne dans le décor
  d'essai. Les premières vues de la graine 41 ont conduit à écarter
  les haies des chemins, à varier les vergers et à espacer les villages.
  Avec les 48 variantes rurales, le catalogue compte 172 variantes.
  Les silhouettes occupent 224,9 Kio. Les six tests du cache passent
  avec 2 832 assertions. Borne de 192 maillages et 389 tampons, 108
  formes de collision et 135 boîtes sans changer les capacités.
  Deux générations identiques avec `just assets`. `just test` réussi,
  73 groupes CTest et 165 tests JavaScript, 124 tronçons sans alerte
  ni blocage, 20 départs en campagne. Restent l'animation des rotors,
  les raccords du pas de 240 m avec le port et la validation en vol.
- 2026-12-25 — T3, les rotors tournent à 0,96 rad/s au bord des champs
  et 0,81 rad/s sur la grille. La position du support décale les pales.
  Elles suivent l’horloge des hélices, y compris au titre et au décollage,
  sans changer les collisions. Le raccord des sols suit le pas le plus
  grand des deux grilles alignées, soit 240 m entre campagne et port.
  Cinq tests ciblés, 117 assertions, couvrent les données, le pivot,
  la rotation, les dégagements et huit passages dans les deux sens à
  1 000 km du départ. `just test` réussi avec 73 groupes CTest,
  165 tests JavaScript et 20 départs en campagne sans blocage.
  Après simplification des contrôles de données et de jonction, le lint
  ciblé conserve seulement les quatre avertissements de `app/main.cpp`
  déjà présents au début du chantier.
- 2026-12-25 — T2, correction du départ après essai du hangar en
  WebGL2. La grange occupait l'avant-plan et des arbres traversaient
  la dalle. La ferme recule à 635 m du début du vol. Un second pré
  repousse le premier versant côté hangar. Les deux variantes fixées
  au départ gardent les haies à distance de la dalle. Aucun triangle
  du décor de départ ne traverse son emprise au-dessus du sol. Deux
  vues du hangar et le retour au titre sont vérifiés sur la graine 41.
  `just test` réussi. Les rangées en vol restent inchangées.
- 2026-12-25 — T2 et T3, contrôle complet `just check world web` sur
  `1b47cfb`. 73 groupes CTest et 165 tests JavaScript, 124 tronçons,
  15 376 paires et 2 000 graines de 180 s sans blocage dans la sélection
  ordinaire. Le départ d'essai en campagne est vérifié sur 20 graines.
  Les neuf avertissements de l'analyse des 249 fichiers sont identiques
  à C38. WebGPU et WebGL2 compilés avec Binaryen 134 au lieu de 133.
- 2026-12-25 — Sous Fedora, `just dev --biome=campagne --seed=41`
  sans esquive donne un choc à 1 095 m. Avec `--moves=down@6.86`,
  l'avion continue. Dans les deux cas, à la fermeture de l'affichage
  privé, LeakSanitizer signale 368 octets et le processus de debug
  quitte en erreur. Les trois allocations ont été localisées dans
  Gallium via GLX Mesa lors de l'initialisation graphique. Aucune
  alerte de validation graphique de sokol. Comme en C38, la configuration
  locale garde la détection des fuites active avec
  `alloc_dealloc_mismatch=0`.
- 2026-12-25 — En natif sans invincibilité, `--biome=campagne` avec
  `--biome-every=5` donne un aller-retour par le port sur la graine 41
  (6 034 m, 47 pièces), puis sur la graine 40 un vol par les cimes avec
  postcombustion (6 858 m, 48 pièces). La planche des obstacles utilise
  des tronçons imposés et l'invincibilité pour comparer les trois
  éclairages. Le départ en qualité moyenne après correction du hangar
  atteint 2 626 m et 35 pièces sans invincibilité.
- 2026-12-25 — Après le déplacement de la ferme au départ, `just build`
  et essais WebGL2 dans Brave sur `7a8704f`. Titre, hangar puis retour
  et décollage à midi en paysage. La première ligne est franchie sans
  invincibilité dans les trois ambiances. Descente à 6,86 s pour les
  graines 41 et 34 (matin en portrait), à 6,52 s pour la graine 42.
  Sur cette dernière, un premier essai à 6,86 s a donné un choc à
  1 039 m et la limite de 96 particules en qualité basse a écarté
  17 particules de l'explosion. Aucun changement de cette limite.
  WebGPU compilé uniquement. Fluidité et mémoire sur téléphone non
  vérifiées. Planches, films, commandes et journaux locaux dans
  `build/c39/validation/T2-T3/LECTURE.md`. Pause pour le Dot avant T4.
- 2026-12-25 — Le Dot approuve T2 et T3 sur les vues de campagne et
  la planche des six obstacles. Début de T4 et T5 avec dix tronçons
  propres, les grilles communes adaptées et l’entrée de la campagne
  dans les parties ordinaires et les défis. Conserver les limites
  de validation sur téléphone et le signalement du pilote Mesa.
- 2026-12-25 — T4, fin de l'emprunt des grilles du port. Dix familles
  propres, neuf miroirs et 41 grilles partagées (21 familles) couvrent
  les cinq difficultés. Au tempo nominal, les rangées des nouvelles
  familles de niveau 1 à 3 sont espacées d'au moins 1,8 s après la
  première approche, hors escalier. Les ballons dérivent lentement
  dans `balloon-festival` et `silo-balloon`. Aucun réglage de C09 modifié.
  Une file de pièces de `pylon-crossing` conduisait parfois à une tour.
  La tour de sortie est passée de l'autre côté. Les essais suivants
  n'indiquent plus de blocage. Les 143 grilles passent à 150 et 275 m/s
  sans alerte et les 20 départs par décor passent. L'empreinte de C38
  reste inchangée sur 20 graines avant l'activation dans la rotation.
  `just test` réussi avec 73 groupes CTest et 166 tests JavaScript.
  Contrôle complet des paires et des graines après T5.
- 2026-12-25 — T5, la liste jouable est `cimes`, `port`, `campagne`.
  La graine 1 démarre dans la campagne, la 2 aux cimes et la 4 au port.
  Le test de la graine 1 vérifie le choc sans esquive et le passage au
  centre en se baissant à 5,55 s. Dans les règles de jeu sans invincibilité,
  le choc survient à 887 m et le vol avec esquive atteint 2 260 m et
  36 pièces à 14 s. Les 20 graines ordinaires de 200 s du test de
  progression couvrent les six sens de passage, les présentations des
  obstacles, les modèles et les boîtes de collision. Les tests de bordure
  vérifient le talus de la campagne et la digue du port dans les deux sens.
- 2026-12-25 — T5, le test des 31 défis de décembre 2026 compare les
  décors et tronçons des 120 premières secondes depuis deux parties
  ordinaires différentes par jour. Pour ces dates, huit départs en campagne
  (dont le 25), dix aux cimes et treize au port. Cinq tests ciblés réussis,
  28 168 assertions. L'empreinte de la progression sur les 20 graines de
  480 s avec les trois décors est `0x1ae0cbb0ddc2a051`.
  `just test` réussi avec 73 groupes CTest et 166 tests JavaScript,
  143 grilles sans alerte ni blocage. `just lint-changed` sans avertissement
  sur trois fichiers. Contrôle complet et captures avant de cocher T4 et T5.
- 2026-12-25 — T4 et T5, `just check world web` réussi sur `2435644`.
  73 groupes CTest, 166 tests JavaScript, 143 grilles sans alerte à 150
  et 275 m/s, 20 449 raccords et 2 000 graines de 180 s sans blocage.
  Le validateur a élargi sa recherche sur 58 graines. Les neuf alertes
  de l'analyse des 249 fichiers sont celles de C38. WebGL2 et WebGPU
  compilés, même avertissement Binaryen 134 au lieu de 133.
- 2026-12-25 — Départs natifs sous Fedora sans invincibilité, sans décor
  ni tronçon imposés. À l'intervalle ordinaire, la graine 1 passe de la
  campagne au port, 22 025 m et 326 pièces à l'arrêt. Les 18 gestes du
  premier essai dépassaient la limite de 16 et ont été ignorés, d'où
  le choc à 887 m. La série rejouée avec 15 gestes passe sans choc.
  Avec `--biome-every=5`, la graine 8 fait le tour port → cimes →
  campagne → port (7 511 m, 61 pièces) et la 15 le tour inverse depuis
  les cimes (6 129 m, 50 pièces). Quatre vols ciblés sans invincibilité
  complètent les six familles observées dans ces parties. Pas de contact
  dans les journaux des sept vols réussis.
- 2026-12-25 — WebGL2 dans Brave sur le site local de `2435644`, depuis
  le titre puis « Missions » et « Jouer le défi ». Les défis des 25, 1er
  et 3 décembre démarrent respectivement en campagne, au port et aux
  cimes, avec les graines du calendrier. La partie ordinaire en portrait
  franchit la première ligne de la graine 1. Départs et premières
  esquives vérifiés, pas les récompenses. WebGPU compilé uniquement,
  mémoire et fluidité sur téléphone à mesurer. Commandes, journaux,
  planches et vidéos sur ce clone dans `build/c39/validation/T4-T5/`,
  voir `LECTURE.md`. Pause pour le Dot avant la clôture.
- 2026-12-25 — Le Dot valide les dix familles rurales, les six sens de
  passage, les trois défis et la vue en portrait. Il confirme l'activation
  des cimes, du port et de la campagne, avec `essai` réservé aux tests.
  T6 clôt C39 en version 0.32.0. Le journal joueur et le guide sont à
  jour. La clôture ne change ni les données de jeu ni le code. Les
  limites relevées sur téléphone et à la fermeture de Mesa en debug
  restent consignées. Le Dot prend en charge l'envoi de `main`.
- 2026-12-25 — La première rédaction du journal joueur atteignait
  561 éléments dessinés sur l'écran « Nouveautés », pour une limite
  stricte de moins de 560. Après raccourcissement des deux phrases,
  les 11 tests du journal et de son affichage passent sans modifier
  la limite. Le script de notes extrait le titre et les deux phrases.
