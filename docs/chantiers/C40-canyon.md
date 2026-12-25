# C40 — Décor : le canyon désertique

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C24, C22, C08 |

> Le propriétaire a validé le décor et les obstacles puis demandé de terminer
> en une passe. Référence visuelle sur Fedora dans
> `build/c24/references/C40/C40-Canyon.png` (`libfile_8e33337641f88191a98e77ccb7274af6`).

## Objectif

Le décor de la **vitesse** : on file au fond d'un canyon de roche rouge, entre des
parois proches, sous des arches naturelles, avec les plateaux (mesas) en hauteur. Les
parois qui défilent près de l'avion donnent une forte sensation de vitesse, avec
**peu de modèles** à faire (la roche se répète bien).

## Périmètre

**Dans le périmètre :**
- 2 ou 3 **ambiances** (choix 1) ;
- le **sol** (lit de rivière à sec, sable) et l'**étage haut** (rebords et plateaux de
  roche) ; les **parois** du canyon de chaque côté ;
- le **décor lointain** : buttes, mesas, ciel immense ;
- les **obstacles propres** (choix 2), avec leur signe d'esquive (C08) ;
- les **tronçons**, la **palette**, la **piste de départ** (piste de terre battue) ;
- l'entrée du canyon dans la suite des décors (C24).

**Hors périmètre :** sa musique (C24, choix 5) ; les autres décors.

## Décisions de conception

Le concept montre un lit de sable clair, des strates orange et ocre aux
ombres violacées, des plateaux étagés sous un ciel bleu à l'horizon rosé.
La première vue à retrouver en vol présente un pilier coiffé d'une dalle
à gauche, une file de pièces au centre et une arche à flèche cyan à droite.

1. **Ambiances** : *plein midi* (lumière écrasante, ombres courtes), *fin de journée
   rouge* (parois en feu, ombres longues), *nuit de lune* (bleu, plus rare).
   Le Dot a validé les trois le 25/12/2026, avec les poids 4, 2 et 1.
   Vérifier à nouveau le contraste des flèches cyan sur la roche.
2. **Obstacles propres** :
   - **arche rocheuse** : basse → **se baisser** ; haute, avec un rebord → sauter
     dessus (étage haut) ;
   - **pilier de roche** (cheminée de fée) → changer de couloir ;
   - **éboulis** au sol → **sauter** ;
   - **pont de corde** entre deux rebords → se baisser (ou passer dessus depuis
     l'étage haut) ;
   - **resserrement** : une paroi avance et ferme un couloir → changer de couloir ;
   - **montgolfière** qui dérive (obstacle mobile de C24, modèle partagé avec la
     campagne).

   Le resserrement est la signature du canyon.
3. **Les parois sont proches mais jamais un piège** : elles bordent les trois
   couloirs (le choc contre la paroi au bord existe déjà, C05) ; seul le resserrement
   annoncé ferme un couloir.
4. **Reprendre les grilles compatibles et écrire dix tronçons propres**.
   Alterner les défilés et les ouvertures sur les mesas sans changer les
   réglages de difficulté de C09.
5. **Reprendre les cinq entrées du [guide des biomes](../GUIDE-BIOMES.md)**.
   Emprunter un décor complet pour comparer les lumières, puis seulement
   ses grilles pendant la mise au point des modèles. Conserver la musique
   commune. Réserver `essai` aux tests.
6. **Passages en hauteur validés le 25/12/2026**. Pour conserver les
   collisions et les gestes de C08, la montée se fait par les marches
   et les rampes de grès. L'arche placée sur un rebord se franchit en
   se baissant sur ce rebord. Le pont de corde est une traverse haute,
   sans plancher porteur. Le resserrement utilise les piliers et les
   contreforts dans les voies fermées.

## Interfaces

- Le canyon est le cinquième décor des parties ordinaires et des défis.
  `--biome=canyon` ou `?biome=canyon` force le départ sur `sandstone-gate`.
  Les dix grilles de `tools/world/segments/lot-11.mjs`, leurs huit miroirs
  et 41 grilles partagées donnent 59 tronçons.
- Avec ce départ, les graines 40, 41 et 42 donnent respectivement
  le plein midi (`canyon-noon`), le soir rouge (`canyon-sunset`) et la
  nuit de lune (`canyon-moon`). Pour comparer la même scène, garder
  `--seed=41` et changer seulement le nom dans `--ambiance=canyon-noon`.
- `canyon.wash` pose les trois voies dans un lit de 192 m de large.
  Les parois `canyon.wall` et les plateaux `canyon.rim` prolongent
  les deux côtés. Les dalles font toutes 240 m de long. Les quatre
  pans de `canyon.edge` ferment le terrain vers les cimes.
  `canyon.apron` dégage la piste `runway.canyon` et le hangar.
- Les quinze rôles de `pieces` utilisent la palette `canyon.*` et les deux
  montgolfières de campagne `farm.drift` et `farm.drift-low` désormais
  partagées. Les contreforts et cheminées de `canyon.pillar` ferment une
  voie (`##`). Les éboulis et blocs (`A`, `W`, `s`) se sautent. La rampe
  et les marches donnent accès aux rebords à 44 m.
- L'arche `P` et le pont de corde `S` ont trois largeurs. Les supports
  restent hors des voies. Les arches d'une et deux voies se prolongent
  depuis la paroi pour laisser passer l'aile sur la voie voisine.
  La grande arche repose sur deux pieds. L'intrados se situe à 14,5 m
  au-dessus de la voie. Garder les flèches sur les silhouettes.

## Tâches

- [x] T1 — **Ambiances** : 3 propositions, captures en jeu. *(critère : captures dans
  toutes les ambiances)*
- [x] **Ambiances validées par le Dot**
- [x] T2 — **Décor** dans l'atelier (parois, lit à sec, mesas, piste). *(critère :
  planches en contexte)*
- [x] T3 — **Obstacles propres**. *(critère : planches en contexte, toutes
  ambiances)*
- [x] **Décor et obstacles validés par le propriétaire**
- [x] T4 — **Tronçons** et contrôles ciblés des raccords.
- [x] T5 — **Branchement** dans les parties ordinaires et les défis.
  Passages dans les deux sens avec les cimes, le port, la campagne et la côte.
- [x] T6 — Éloigner les pièces du pilier de `scree-bed` et resserrer
  le passage de `red-rapids`.

## Critères de fin

- On sent la vitesse plus que dans les autres décors.
- Les arches et les resserrements se lisent tôt, même en fin de journée.
- Fluide sur téléphone.

## Risques et questions ouvertes

- Roche rouge partout : les obstacles risquent de se fondre dans les parois ; jouer
  sur la lumière et le contour (C16).
- Contrôler le hangar et la piste, puis la caméra en approche et en sortie
  d'arche, en paysage et en portrait, y compris sur la voie voisine.
- Après C39, 108 des 128 formes de collision sont occupées. Compter les
  variantes et partager les ballons avant de dimensionner les modèles.
  Vérifier aussi les maillages et les tampons aux changements de décor.

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon).
- 2026-12-25 — Reprise après C39 sur `5033778`. Référence retrouvée sur
  Fedora. Plan précisé avec les trois pauses du Dot et les contrôles du
  guide mis à jour en version 0.32.0.
  Le Dot demande de lancer C40 sur `main`. Les trois lumières restent
  des propositions jusqu'à l'examen des captures de T1.
- 2026-12-25 — La régénération CMake après C39 a rétabli le contrôle
  d'appariement des allocations. Sept groupes échouent sur le tampon de
  tri de la bibliothèque standard avec le compteur d'allocations des
  tests. Avec le réglage local de C38 et C39 dans le répertoire de
  construction (`detect_leaks=1:alloc_dealloc_mismatch=0`), les 73 groupes,
  166 tests JavaScript et 143 grilles passent avant T1.
- 2026-12-25 — T1, début des essais sur le port. Les poids proposés sont de 4 pour
  midi, 2 pour le soir et 1 pour la lune. Deux tirages sur chacune des
  graines 0 à 6 999 donnent les mêmes résultats, soit 4 019 midis,
  1 975 soirs et 1 006 nuits. Sonde locale dans `build/c40/seed_probe.cpp`.
  Les trois lumières reprennent la courbure de la campagne, avec une
  descente de 55 m sur le kilomètre qui suit les 650 premiers mètres.
  Vérifier la lisibilité à nouveau en T3 sur les obstacles de roche.
- 2026-12-25 — Neuf vues natives sous Fedora sans invincibilité, graine
  41, départs à 0, 150 et 400 s. Sur la première planche, le rose de
  midi remontait trop haut. Le dégradé à 0,25 et l'horizon adouci
  laissent davantage de bleu. Les flèches restent visibles dans les
  trois ambiances. Planche locale dans `build/c40/validation/C40-T1.png`.
  Le vol avec `--seed=41 --biome=canyon --ambiance=canyon-noon`,
  `--start-time=400 --moves=down@4.57` atteint 1 572 m et 16 pièces sans
  contact. Avec `--start-time=150 --moves=down@5.72`, choc à 1 524 m.
  Comme en C39, l'explosion en qualité basse dépasse la limite de
  96 particules et 17 ne sont pas dessinées lors de ce choc.
- 2026-12-25 — T1, `just check web` réussi. Les 73 groupes CTest,
  166 tests JavaScript, 143 grilles et 20 449 raccords passent. Aucun
  blocage sur les 100 graines de 180 s, dont deux avec recherche élargie.
  Les 20 départs du canyon passent et les 20 graines de 480 s des parties
  ordinaires gardent l'empreinte de C39 (`0x1ae0cbb0ddc2a051`).
  WebGPU et WebGL2 compilés. Les neuf avertissements sur 249 fichiers
  et la version de Binaryen (134 au lieu de 133) sont ceux de C39.
  Journal local dans `build/c40/t1.log`. Pause pour le choix du Dot
  avant la modélisation.
- 2026-12-25 — T1, deux départs du titre en WebGL2 dans Brave sur le
  site local, sans invincibilité. La première traverse du port se passe
  sans contact à midi en paysage (graine 40, descente à 6,62 s) et de
  nuit en portrait (graine 42, 6,52 s). Le premier essai à 6,86 s avec
  la graine 40 a donné un heurt à 1 074 m. Détails et commandes dans
  `build/c40/validation/LECTURE.md`. WebGPU compilé uniquement.
  Fluidité et mémoire sur téléphone à vérifier.
- 2026-12-25 — Le Dot a validé T1 puis enregistré le plan et les
  lumières sur `main` dans `3b1b7ab`. Début de T2 et T3. Avant les
  modèles du canyon, les six tests du cache passent avec 2 832
  assertions. La scène utilise au plus 192 maillages et 389 tampons,
  la simulation 108 formes de collision et 135 boîtes.
- 2026-12-25 — T2, quatorze variantes pour le départ et le relief.
  Les obstacles empruntés au port portent temporairement l'étiquette
  du canyon. Le premier vol de midi a révélé des pointillés le long
  du sable. La compression des modèles décalait les hauteurs de
  quelques millimètres. Les berges recouvrent désormais le joint
  en pente sur un mètre. Raccord revu en vol et aire du hangar dégagée.
  Deux générations identiques, 186 variantes, 267,4 Kio de silhouettes.
  `just test` réussi avec 73 groupes CTest et 171 tests JavaScript.
  Le contrôle complet et les planches sont communs avec T3.
- 2026-12-25 — T3, la table fixe de la simulation passe de 128 à 144
  formes, soit 576 octets supplémentaires par table. Les six tests du
  cache passent avec 5 238 assertions. Les 214 variantes du catalogue
  demandent au plus 234 maillages sur 256 et 473 tampons sur 512,
  remplacement compris. La simulation utilise 137 formes et 168 boîtes
  sur 512. Les limites GPU sont inchangées.
- 2026-12-25 — Les premières prises en jeu ont conduit à retailler
  l'arche en blocs irréguliers, à grouper les pierres des éboulis et
  à élargir les bases des piliers. Les quatre sommets s'échelonnent de
  136 à 176 m, au-dessus du super-saut depuis un appui sur le toit.
  Deux générations identiques. Les silhouettes occupent 345,5 Kio.
  Les neuf tests de l'atelier couvrent le paysage, les dégagements,
  les variantes et la lecture des esquives pendant le chargement.
- 2026-12-25 — Sous les nacelles de `gate-wave`, la caméra traversait
  le ballon après l'esquive. Même problème avec le bras latéral de
  `towers-under-bridges`.
- 2026-12-25 — Vol natif de midi depuis la piste avec la graine 40,
  descente à 6,58 s, 2 613 m et 33 pièces. Six vols ciblés sans
  invincibilité montrent les obstacles dans les trois ambiances. Sur
  les grilles provisoires `dry-dock` et `loading-bay`, les essais
  prolongés sans dernière esquive ont fini contre un pilier. Les vols
  rejoués avec le dernier changement de voie passent sans contact.
- 2026-12-25 — Trois allers-retours natifs sans invincibilité ni tronçon
  imposé avec `--biome=canyon --biome-every=5`. La graine 3 passe par
  la campagne (6 136 m, 67 pièces), la 5 par le port (4 592 m, 45 pièces)
  et la 36 par les cimes (5 459 m, 39 pièces). Aucun contact. Les graines
  et les gestes seront à revoir avec les lots définitifs.
- 2026-12-25 — Le contrôle natif en debug à midi donne un choc sans
  commande à 1 074 m et un vol sans choc avec la descente à 6,58 s.
  Les trois sorties de debug, y compris le passage de nuit sous les
  ballons en portrait, signalent 368 octets à la fermeture de l'affichage
  privé. Le relevé du vol en portrait retrouve les mêmes adresses
  relatives dans Gallium et GLX Mesa que lors de C39. Aucune erreur de
  validation graphique de sokol. Les performances sur téléphone restent
  à mesurer.
- 2026-12-25 — Après interruption du premier contrôle, reprise de
  `just check world web` par un service temporaire. 73 groupes CTest,
  175 tests JavaScript, 143 grilles sans alerte, 20 449 raccords et
  2 000 graines de 180 s sans blocage. La recherche a été élargie pour
  58 graines. Les 20 départs du canyon passent sur les grilles du port.
  Le parcours ordinaire conserve l'empreinte de C39 sur 20 graines
  de 480 s (`0x1ae0cbb0ddc2a051`).
- 2026-12-25 — T2 et T3, `just check world web` réussi. Les neuf
  avertissements sur 249 fichiers et l'écart de version de Binaryen
  (134 au lieu de 133) sont ceux de C39. Le site local fonctionne en
  WebGL2 dans Brave. Titre, hangar et retour à midi. La première arche
  est franchie sans contact en paysage à midi et le soir (graines 40
  et 41, descente à 6,58 s), et en portrait de nuit (graine 42, 6,42 s).
  WebGPU compilé uniquement. Planches, films, commandes et journaux
  dans `build/c40/validation/T2-T3/LECTURE.md` sur ce clone. Pause
  pour la validation du décor et des obstacles par le Dot avant T4.
- 2026-12-25 — À la demande du propriétaire, retrait du masquage
  des grues et des hélicoptères, y compris les variantes mobiles,
  après franchissement. Le rendu ordinaire reprend sans changement
  de caméra ni de collisions.
- 2026-12-25 — T4 à T6 terminées en une passe à la demande du propriétaire,
  avec contrôles ciblés. Version 0.33.0 avec la côte. Aucun changement de
  la vitesse ni de la difficulté générale. La graine 3 part dans le canyon
  sans forcer le décor et passe la première arche avec `down@4.75`.
- 2026-12-25 — 177 tronçons sans alerte et 20 graines par décor sur 60 s
  sans blocage. Les 20 tests C++ ciblés couvrent notamment les 20 sens de
  transition et les 31 défis de décembre. Les 180 tests JavaScript passent.
  Quatre allers-retours de 31 s en simulation sans invincibilité, sans heurt
  ni bouclier consommé, avec `--biome=canyon --biome-every=5`. Graines 5
  (port), 12 (côte), 60 (cimes) et 73 (campagne). Journaux locaux dans
  `build/c40/finish/`.
- 2026-12-25 — Limites de la vérification. `just test` s'arrête sur le
  formatage existant de `flight.cpp`. En exécution séparée, cinq groupes
  CTest échouent comme avant l’intégration sur la vitesse, les espacements
  et les gestes enregistrés. À 180 s, le contrôle des départs aux cimes
  signale des placements sur des grilles existantes (voir ROADMAP §7).
  Pas de matrice exhaustive, de série de 2 000 graines, de nouvelle
  vérification graphique ou web, ni de mesure sur téléphone pour T4 à T6.
