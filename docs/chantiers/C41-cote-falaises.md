# C41 — Décor : la côte et ses falaises

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C24, C22, C08 |

> Direction validée par le propriétaire. Référence Fedora dans
> `build/c24/references/C41/C41-Cote.png`. Validation technique déléguée,
> essai personnel réservé au propriétaire.

## Objectif

Un décor aux **couleurs vives** : on vole au ras de la mer, le long de falaises
blanches, entre les phares, les voiliers et les ponts suspendus, avec des mouettes.
L'étage haut, c'est le **haut des falaises** ; le sol, c'est la **mer** (ou la plage).

## Périmètre

**Dans le périmètre :**
- 2 ou 3 **ambiances** (choix 1) ;
- le **sol** (mer, plage, rochers) et l'**étage haut** (haut des falaises, prairie) ;
- le **décor lointain** : îles, horizon marin, village de pêcheurs ;
- les **obstacles propres** (choix 2), avec leur signe d'esquive (C08) ;
- les **tronçons**, la **palette**, la **piste de départ** (piste au bord de la
  falaise) ;
- l'entrée de la côte dans la suite des décors (C24).

**Hors périmètre :** sa musique (C24, choix 5) ; les autres décors.

## Décisions de conception

- Trois ambiances pondérées, été (4), matin (2) et grain (1).
- Les phares et voiliers bloquent une voie. Les mouettes reprennent la dérive
  des montgolfières. Les ponts, arches et surplombs utilisent les signes et
  les collisions des traverses communes. Le passage haut longe le pont sur
  la falaise. Le tablier n’ajoute pas de nouvelle surface roulante.
- La piste surélevée, les marches, rampes, caisses et ponts bas viennent du
  port. La mer reprend ses dalles avec une palette propre, sans reflets.
- Neuf familles locales et des grilles partagées. Le premier pont apprend
  à se baisser. Le départ libre de graine 2 se joue avec `down@5.55`.

## Interfaces

- `assets/world/biomes/cote.json`, `tools/world/segments/lot-10.mjs`,
  familles `coast-*` de l’atelier. L’entrée du manifeste est jouable
  en partie ordinaire et en défi du jour.
- `waterLevel` est facultatif sur les sols à dalles, de −10 à 0 m.
  `world::water_level_at` suit le joint réel de la transition.
  La vue réemploie le maillage du vent pour quatre traits au maximum.
- 153 formes sur 160 après ajustement de la table CPU (144 auparavant),
  193 boîtes sur 512. Le test de charge inclut 253 maillages sur 256 et
  511 tampons sur 512. Aucun budget GPU modifié.

## Tâches

- [x] T1 — Trois ambiances.
- [x] T2 — Mer, plages, falaises, îles, village et piste.
- [x] T3 — Phares, voiliers, ponts, arches, surplombs et mouettes.
- [x] T4 — Neuf familles, seize tronçons avec les miroirs.
- [x] T5 — Parcours ordinaires, défis du jour, sillage et raccords.
- [x] T6 — Placement des bonus, difficulté et ajustement du sillage.

## Critères de fin

- Un décor vif, reconnaissable, dans toutes ses ambiances.
- La mer se lit comme un sol : on sait où l'on peut voler.
- Fluide sur téléphone (la mer ne doit pas coûter cher).

## Risques et questions ouvertes

- Une grande surface d'eau peut coûter cher en rendu sur téléphone : rester en faces
  plates, sans reflets.
- Le blanc des falaises peut éblouir : régler l'exposition (C16).

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon).

- 2026-12-25 — C41 traité sur Fedora à partir de `4f49eac`, C40 laissé
  en pause. Un départ automatisé sans invincibilité, graine 2, sous Mesa,
  capture `build/c41/C41.jpg`. Le sillage a été rapproché de l’avion
  après cette prise, sans nouvelle capture. Le propriétaire garde les essais
  en jeu. Pas de vidéo ni de planche livrée.
- 2026-12-25 — Génération des modèles reproductible. Les 179 tests JS
  passent. Sur 73 groupes CTest, seul le journal dépassait sa limite
  d’affichage. Texte raccourci, groupe repassé avec succès. Réglage CTest
  local hérité de C39 (`detect_leaks=1:alloc_dealloc_mismatch=0`).
  Le contrôle rapide a fait déplacer un bonus de la descente au sommet et
  ajuster les grilles. Dernier passage, 159 tronçons, 20 graines par départ,
  zéro blocage, zéro alerte (16,5 s avec génération et tests de grilles).
  Tests ciblés des transitions et du calendrier réussis après retouches.
  WebGPU et WebGL2 compilés (Binaryen 134 au lieu de 133), site reconstruit.
  Sur demande du propriétaire, pas de matrice des raccords ni de série
  de 2 000 graines. Pas de mesure sur téléphone, de smoke Metal ni de test
  visuel des deux autres ambiances. Clôture sans publication.
