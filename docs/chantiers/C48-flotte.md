# C48 — Refonte et extension de la flotte et des livrées

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J7 | C15, C22, C33 |

## Objectif

Retrouver sur chaque appareil la finesse de l'avion de ligne d'origine.
Reconnaître sa livrée depuis la caméra de jeu grâce aux motifs des ailes,
du fuselage et de la queue. Avoir beaucoup plus de choix au Hangar.

## Périmètre

- Revoir les quatre appareils de C33 et leurs **17 livrées** (8 sur
  l'avion de ligne, 3 sur chacun des autres). Garder les acquisitions,
  les sélections et l'identité visuelle de chaque livrée.
- Proposer de nouveaux modèles et des livrées inédites. Préparer les
  récompenses de [C49](C49-boites.md), qui gère leur obtention.
- Conserver les décors, les obstacles et les règles de vol. Toutes les
  compagnies, marques et livrées sont inventées.
- Les personnages de C53 et C56 restent hors de la refonte. Les compter
  séparément dans le budget du catalogue. T1 peut avancer en parallèle de
  C56 sans modifier les modèles, le catalogue ni le moteur.

## Décisions de conception proposées

1. **Référence visuelle demandée par l’utilisateur** — l'avion de ligne avec sa
   livrée Aerolis. Fuselages arrondis, raccords lisses, vitrages en relief,
   moteurs détaillés et marquages nets. Supprimer l'aspect facetté des
   appareils. Faire varier le dessin des motifs autant que les couleurs.
2. **Doubler la flotte** avec un jet d'affaires, un hydravion à flotteurs,
   un cargo à deux dérives et un avion de voltige monoplan. Choisir les
   silhouettes après comparaison de dos, à l'échelle de jeu. Tous gardent
   la même boîte de collision, y compris les appareils à flotteurs.
3. **Proposer 32 nouvelles livrées**, pour un total de 49 après C49.
   Chaque appareil neuf inclut une livrée de base. Les exclusivités sont
   préparées dans la galerie et entrent dans le jeu avec les boîtes.

| Groupe | Reprises | Ajouts au Hangar en C48 | Exclusivités C49 |
|---|---:|---:|---:|
| 4 appareils actuels | 17 | 4 × 1 | 4 × 2 |
| 4 nouveaux appareils | 0 | 4 × 3 | 4 × 2 |
| Total | 17 | 16 | 16 |

4. Garder les identifiants, les prix et les sélections existants. Proposer
   les prix des nouveautés sur la planche de T2 en reprenant les paliers
   de C15. Continuer à charger les modèles à la demande sur téléphone.

## Interfaces

Les catalogues conservent leur format. `tools/assets/liveries.mjs`
fournit les neuf livrées de ligne. `tools/assets/crafts.mjs` réunit les
appareils, leurs prix, leurs peintures et les modèles partagés.
`partModel` résout une référence `shared` ou `propeller` sans ajouter de
variante au catalogue. Chaque axe conserve son pivot et sa vitesse dans
`progress::Craft` et `view::CraftLook`. La simulation continue à lire la
collision de `plane.airliner`. Voir le
[guide des modèles](../GUIDE-MODELES.md#ajouter-un-appareil-au-hangar-c33).

Les profils conservent les clés `craft`, `crafts`, `livery`, `liveries`
et `livery.<id>`. Le test de boutique utilise `ProfileSync` et deux
profils en mémoire. La galerie enrichit sa copie des appareils avec
`galleryLooks` de `tools/gallery/collections.js`. Les identifiants
proposés pour C49 sont indiqués en T7.

## Tâches

- [ ] T1 — Inventorier les 17 livrées, les pièces mobiles et les points
  d'attache. Relever le poids des fichiers, la mémoire et le temps de rendu
  de référence sur téléphone pour l'avion de ligne et l'hélicoptère.

**⏸ Pause : validation par l'utilisateur** du nombre de modèles, des quatre
candidats et des deux collections prévues pour C49.

- [x] T2 — Présenter côte à côte Aerolis, un biplan retravaillé et une
  livrée à motifs vue de dos et de trois quarts. Ajouter les silhouettes
  des quatre candidats, les prix proposés et le coût mesuré du prototype.

**⏸ Pause : validation par l'utilisateur** de la finition, des silhouettes et des prix.

- [x] T3 — Reprendre l'avion de ligne et ses huit livrées, dont Aerolis.
  Comparer chaque version avant et après à la même échelle.
- [x] T4 — Reprendre le biplan, l'hélicoptère et l'aile volante, leurs neuf
  livrées et les quatre ajouts à la boutique existante. Vérifier les rotors,
  les hélices, les traînées et le Hoverboard de C46.
- [x] T5 — Modéliser le jet et l'hydravion, trois livrées chacun. Vérifier
  les silhouettes avec la boîte de collision superposée.
- [x] T6 — Même contrôle pour le cargo et le monoplan, trois livrées chacun.
- [x] T7 — Préparer deux collections exclusives de huit livrées chacune
  dans la galerie. Fournir à C49 la correspondance avec chaque appareil.

**⏸ Pause : validation par l'utilisateur** des planches avant intégration.

- [ ] T8 — Intégrer les 33 livrées du Hangar. Reprendre une ancienne
  sauvegarde, parcourir les huit appareils, équiper une livrée et vérifier
  la synchronisation. Comparer les mesures mobiles à T1 et la lisibilité
  dans les sept décors. Vérifier aussi les sélections et achats des Brainrot.

## Critères de fin

- Je retrouve toutes mes livrées, y compris celle que je portais, avec des
  formes lisses et des détails lisibles en vol.
- Je distingue les nouveaux appareils de dos. Aucun appareil ne facilite
  le passage des obstacles. Le carrousel reste fluide sur téléphone.

## Risques et questions ouvertes

Confirmer la répartition entre nouveaux appareils et nouvelles peintures.
Si les détails ralentissent le jeu, privilégier les contours visibles en
vol et réserver les plus petits détails à la présentation au Hangar.

## Journal

- 2026-12-26 — L’utilisateur demande de reprendre tous les skins au niveau de
  détail du premier avion, sans aspect low-poly, et d'en créer beaucoup
  plus. Quantités et modèles proposés, à valider.
- 2026-12-27 — Lancement sur `c48-flotte` depuis la 0.42.0. Poursuivre
  en autonomie jusqu’à T8 dans la mesure du possible. Préparer les planches
  aux pauses prévues et signaler les choix proposés pour la validation finale.
  Préserver les personnages de C56. Les livrées exclusives restent en galerie
  jusqu’à leur mise en jeu par C49.

### T1 · Référence du 27 décembre 2026

Les 17 livrées C33 occupent 26 fichiers GLB distincts, soit 576 380 octets.
Les pièces mobiles figurent dans ce total. Les quatre appareils utilisent
le centre (0, 7,747, 0) et la même boîte de 18 × 5,9 × 43 m.
Les positions exactes avant refonte sont conservées dans
`build/c48/avant/crafts.json` avec les modèles et les deux autres catalogues.

| Appareil | Prix | Livrées par ordre de prix | Pièces mobiles |
|---|---:|---|---|
| Avion de ligne | 0 | Aerolis, Pivoine, Altivo, Sapinia, Lavandine, Cerisaie, Obsidia, Dorane | Aucune |
| Biplan | 2 000 | Coquelicot, Mimosa, Vermeil | Hélice autour de z, 16 rad/s |
| Hélicoptère | 3 000 | Azur, Menthe, Nocturne | Rotor autour de y, 9 rad/s et fenestron autour de x, −30 rad/s |
| Aile volante | 4 500 | Aurore, Lagune, Éclipse | Aucune |

La première livrée est incluse. Les trois suivantes de l’avion de ligne
coûtent 400 pièces, les deux suivantes 1 200 et les dernières 3 500.
Les autres appareils ont chacun une commune à 400 et une rare à 3 500.
Les traînées partent des extrémités des ailes ou des nacelles. Les tuyères
et le centre d’explosion restent propres à chaque appareil.

| Référence | Triangles | GLB (octets) | Sommets et indices décodés (octets) |
|---|---:|---:|---:|
| Aerolis | 5 626 | 50 596 | 206 784 |
| Azur avec ses deux rotors | 974 | 22 900 | 67 184 |

Le volume décodé compte 28 octets par sommet et 4 par indice pour une
copie des données. Il ne couvre ni les allocations du pilote ni la mémoire
résidente du jeu. Sans téléphone physique, T1 reste ouvert pour le relevé
C20 de trois minutes sur appareil réel.

- 2026-12-27 · Pause T1. Proposition maintenue de quatre silhouettes,
  16 ajouts au Hangar et deux collections de huit en galerie. Poursuite
  locale autorisée pour les décisions réversibles, sans validation visuelle
  ni tarifaire à ce stade. Inventaire détaillé dans `build/c48/inventaire.txt`.

### T2 · Prototype et choix proposés

- 2026-12-27 · Pause T2. La planche `build/c48/etalon.png` présente Aerolis,
  Coquelicot et Cerisaie dans deux vues. Chevrons bleu-vert et rouges sur
  l’étalon, filets sur les deux ailes du biplan, damier sur Cerisaie.
  Le prototype Aerolis représente 6 946 triangles et 69 944 octets,
  Coquelicot 4 116 triangles et 46 356 octets, hélice comprise.
- Les silhouettes retenues provisoirement sont le jet à empennage en T,
  l’hydravion à deux flotteurs, le cargo à double dérive et le monoplan à
  verrière bombée. Proposition de prix entre 4 500 et 5 000 pièces par
  appareil. Les prix de livrée suivent les paliers de C15. Les comparatifs
  et la grille de prix restent à confirmer avant fusion.

Les rubans de couleur découpent les profils d’aile aux changements de
section. Les normales de sommets sont partagées de part et d’autre d’une
frontière de couleur. Les arêtes franches restent marquées. Les calculs
ont lieu à la génération des modèles et dans la galerie.

### T3 · Avion de ligne

- 2026-12-27 · Les huit peintures C15 gardent leur nom, leurs couleurs,
  leur monogramme et leur prix. Les hublots sont séparés, les soufflantes
  ont des aubes et les couleurs se prolongent sur les nacelles, le dos et
  les empennages. La planche `build/c48/ligne.png` présente chaque paire
  avant et après dans le même cadrage. La neuvième livrée, Zenith, est
  proposée à 3 500 pièces. Aerolis reste le seul appareil indispensable au
  démarrage.

### T4 · Biplan, hélicoptère et aile volante

- 2026-12-27 · Profils d’ailes et capot arrondis, habitacle ouvert du
  biplan, bulle vitrée et fenestron dégagé de l’hélicoptère, nacelles à
  soufflante et verrière fumée de l’aile volante. Comparatif des neuf
  reprises dans `build/c48/historiques.png`. Fanion, Polaire et Plasma
  complètent les trois appareils à 3 500 pièces chacun. Fanion réutilise
  l’hélice de Vermeil, Polaire les deux rotors d’Azur. Les 17 entrées
  historiques de `crafts.json` et leurs points d’attache sont identiques
  à la référence. Les cinq personnages gardent leurs fiches et leurs GLB.

### T5 · Jet d’affaires et hydravion

- 2026-12-27 · Proposition du jet à 4 500 pièces (Satin, Soie, Opale) et
  de l’hydravion à 5 000 (Estuaire, Écume, Ponant). Les deux axes de
  l’hydravion portent deux instances de l’hélice Coquelicot qui tournent en
  sens opposés. Les flotteurs ne modifient pas la collision. Les deux
  esquisses C33 restent consultables sous `sketch-bizjet` et
  `sketch-seaplane`. Relevés par motif dans `build/c48/bizjet-geometry.json`
  et `build/c48/seaplane-geometry.json`.
- Les 304 variantes du catalogue intermédiaire, le remplacement et les
  21 maillages d’effets demandent 326 places. La capacité de 320 au départ
  passe à 352, plafond prévu avec C56. Aucun changement de shader, de
  chargement ou de logique de jeu.

### T6 · Cargo et voltige

- 2026-12-27 · Proposition du cargo à 5 000 pièces (Convoi, Relais,
  Titane) et du monoplan à 4 500 (Boucle, Slalom, Éclair). Les dérives
  encadrent la rampe arrière du cargo. Le monoplan porte la même hélice
  que Coquelicot, avec son propre axe de rotation. Les deux silhouettes
  restent dans le gabarit d’Aerolis. Relevés par motif dans
  `build/c48/cargo-geometry.json` et `build/c48/aerobatic-geometry.json`.
- Les deux angles arrière reprennent les élévations du jeu (12° et 34°).
  Les vues agrandies et la boîte rouge figurent dans
  `build/c48/silhouettes.png`. Les prix des 16 ajouts sont réunis dans
  `build/c48/hangar.png`.

### T7 · Collections réservées à la galerie

- 2026-12-27 · Pause T7. Proposition de Solstice pour la première
  collection (tons safran, grenat et ivoire), Astrale pour la seconde
  (bleu nuit, violet et reflets turquoise). La planche
  `build/c48/collections.png` présente les deux vues par peinture.
  Les seize sélections ont été parcourues dans la galerie. Aucun achat
  ni déblocage de ces livrées n’entre dans le jeu. L’ordre reste proposé.

| Appareil | 1 · Solstice | 2 · Astrale |
|---|---|---|
| `airliner` | Cadran (`sundial`) | Nebula (`nebula`) |
| `biplane` | Safran (`saffron`) | Pulsar (`pulsar`) |
| `helicopter` | Halo (`sun-halo`) | Arc céleste (`sky-arc`) |
| `flying-wing` | Éruption (`flare`) | Supernova (`supernova`) |
| `aerobatic` | Oiseau de feu (`firebird`) | Comète (`comet`) |
| `bizjet` | Ambre (`amber`) | Poussière d’étoile (`stardust`) |
| `seaplane` | Récif (`reef`) | Marée lunaire (`tide`) |
| `cargo` | Méridien (`meridian`) | Quasar (`quasar`) |

### T8 · Intégration et coût

- 2026-12-27 · Huit appareils et 33 livrées classiques au Hangar, en plus
  des cinq personnages de référence. Les tests de boutique reprennent un
  profil C33 synthétique équipé de Nocturne avec les 17 livrées historiques,
  puis parcourent les 33 choix. Les achats locaux, le solde, les modèles
  affichés, le contenu de la requête de synchronisation et la relecture
  après sauvegarde sont contrôlés en mémoire. Les anciens profils C15 et
  les achats des cinq personnages sont également couverts. Aucun profil
  réel ni serveur distant sollicité.
- Les deux générations de `just assets` donnent les mêmes 314 fichiers
  (modèles, silhouettes et catalogues). Les 42 fichiers distincts de la
  flotte classique totalisent 1 753 612 octets, contre 576 380 avant
  refonte. Au démarrage, Aerolis prend 19 348 octets de plus et les
  silhouettes communes 12 028. Le catalogue des modèles augmente de 7 160
  octets et celui des appareils de 8 320. Les autres appareils restent à
  la demande. Le cache hors ligne de la version publiée conserve, lui,
  tous les fichiers.
- Une fois toutes les livrées classiques parcourues, les sommets et indices
  représentent 6 465 588 octets par copie, contre 2 213 664 auparavant.
  Les 25 maillages des cinq personnages sont comptés séparément. La
  livrée la plus détaillée en vol, Lavandine, reste à 7 070 triangles
  sur 8 000. Dans le tableau suivant, les pièces sont comprises. Les
  deux hélices de l’hydravion comptent deux fois pour le dessin et une
  seule fois pour le stockage.

| Livrée | Triangles dessinés | GLB distincts (octets) | Sommets et indices distincts (octets) |
|---|---:|---:|---:|
| Aerolis | 6 946 | 69 944 | 279 996 |
| Coquelicot | 4 116 | 46 356 | 162 204 |
| Azur | 3 726 | 42 012 | 140 836 |
| Aurore | 2 578 | 31 664 | 107 712 |
| Boucle | 4 702 | 49 632 | 169 432 |
| Satin | 5 290 | 55 268 | 198 356 |
| Estuaire | 4 962 | 52 880 | 175 824 |
| Convoi | 6 534 | 70 664 | 253 044 |

#### Essais locaux du 27 décembre

- Les 33 assemblages ont été relus après compression des GLB. Les
  normales, l’encombrement avec les pièces en rotation et le remplissage
  de la boîte de collision respectent les limites. Les résultats par
  livrée figurent dans `build/c48/gabarits.csv` et `build/c48/couts.csv`.
  La comparaison de dos a conduit à éclaircir Polaire en bleu glacier
  pour mieux la distinguer d’Azur. Le moyeu et les pales restent partagés.
- En WebGL2 dans Chromium hors écran, les huit appareils ont volé dans
  les sept décors à raison d’au moins un appareil par décor. Les captures
  en 390 × 844 montrent aussi les traînées et le Hoverboard de l’hydravion.
  En 360 × 720, ouverture tactile du Hangar puis parcours des huit appareils
  au clavier. L’achat du cargo et de Titane fait passer le solde de
  120 000 à 115 000 puis 111 500 pièces. Titane apparaît équipée.
- Les planches sont réunies dans `build/c48/index.html`. Voir notamment
  `lecture.png` pour les 33 livrées de dos et `vol.png` pour les captures
  du jeu. Pour un essai isolé depuis le worktree après compilation native,
  lancer `./build/native-debug/app/g2t --save=memory --coins=120000`.

Les écrans tactiles sont émulés et le rendu est logiciel. Quatre essais
courts sur les deux catalogues avec le même exécutable WebGL2 figurent
dans `build/c48/mesures.md`. Les rapports donnent 7 Mo de mémoire Wasm
utilisée sur 19 réservés, à l’arrondi près. La cadence est inférieure
au budget dans les quatre cas. La charge de la machine empêche d’isoler
le coût du rendu des appareils. T1 et T8 restent ouverts pour mesurer
Aerolis et Azur sur un même téléphone avant et après refonte, avec le
protocole C20 de trois minutes, puis vérifier le carrousel à froid et
après le chargement des 33 livrées.

Le contrôle complet `just check` passe sur la branche. Les 198 tests JS,
les 79 groupes natifs, les 213 tronçons, leurs 45 369 raccords et les
100 parcours de trois minutes passent sans blocage. Sous forte charge,
le test de génération de toutes les familles a parfois dépassé son délai
de cinq secondes, conservé tel quel. Les 15 avertissements de clang-tidy
sur 262 fichiers concernent des fichiers inchangés. Les deux compilations
web passent avec un avertissement de version de Binaryen (version 134,
133 attendue). Journaux dans `build/c48/check.log`,
`build/c48/webgpu.log` et `build/c48/webgl2.log`. Aucun smoke lancé.

Les choix de T2 à T7 restent des propositions. Conserver les quatre
silhouettes et les tarifs de la planche pour l’essai. Confirmer la
finition, les prix et l’ordre Solstice puis Astrale avant intégration.

#### Point d’intégration avec C56 et C51

Le test de résidence charge toutes les variantes à la demande et parcourt
les paires de décors. Avec les cinq personnages du commit de départ,
310 variantes, un remplacement et 21 effets donnent **332 maillages sur
352**, 669 tampons sur 712, 172 formes sur 192 et 214 boîtes sur 512.
Les 16 ajouts de C48 portent la projection fournie par C56 de 336 à **352
sur 352**, soit 709 tampons sur 712. Cette addition reste une projection.
Aucune branche combinée n’a été construite.

À l’intégration, conserver les personnages et le budget de C56, réunir les
entrées de `tools/assets/crafts.mjs`, adapter les effectifs des tests puis
régénérer les catalogues et les silhouettes depuis les sources réunies.
Rejouer le test de résidence sur les sept personnages et les transitions
de C51. Toute nouvelle variante dépasse le plafond projeté. Les exclusivités
n’y figurent pas. Leur entrée ultérieure demandera une décision sur la
résidence des livrées avant C49.
