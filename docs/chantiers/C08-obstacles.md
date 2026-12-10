# C08 — Catalogue d'obstacles

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J2 | C02 (catalogue), C07 (tronçons, validateur, galerie), C22 (atelier de modèles), C19 (`--segment=`, dessins de debug) |

## Objectif

Donner au monde des cimes **de nouveaux obstacles**, pour que les enchaînements ne se
ressemblent plus et qu'il y ait enfin **plusieurs façons de passer dessous**. Quand le
chantier est fini, dans `just dev` et `just web` :

- chaque obstacle **dit lui-même comment l'esquiver** : une grosse flèche vers le bas
  sur ce qui se passe dessous (à commencer par le module de l'hélicoptère, demandé par
  l'utilisateur), un repère vers le haut sur ce qui se saute ;
- on croise des **passerelles** entre les tours (se baisser, parfois sur toute la
  largeur), des **câbles tendus** balisés (sauter ou se baisser selon leur hauteur),
  des **flèches de grue hautes** qui empêchent de sauter ;
  *(livré : passerelles `P` ; les câbles ont été remplacés par des **échafaudages**
  `s` / `S`, l'utilisateur ayant refusé leur design ; la flèche haute a été essayée
  puis abandonnée, T4)*
- un **deuxième étage de toits**, plus haut, pour des routes bonus ; *(repoussé à
  plus tard, T6)*
- chaque nouveau type a été **joué et validé par l'utilisateur, un par un**, avant le
  suivant ; chacun a un seul rôle, se comprend du premier coup et a une collision
  juste ;
- de nouveaux tronçons les utilisent, tous prouvés franchissables par le validateur.

## Périmètre

**Dans le périmètre :**
- les types de la section « Les types » ci-dessous, dans l'ordre des tâches : pour
  chacun, sa **lettre** dans la notation des tronçons, son **modèle** (atelier C22,
  jugé dans la galerie avec l'avion et la grille), ses **boîtes de collision** dans le
  catalogue, sa **règle** dans le jeu et dans le validateur, sa **vue** dans la galerie
  (planche et 3D), un **motif** au moins et un **tronçon d'essai** jouable avec
  `--segment=` ;
- le **code visuel des esquives** (décision 11), appliqué aussi aux obstacles de C07
  (hélicoptère seul en premier, demandé par l'utilisateur) ;
- de nouveaux **lots de tronçons** qui mélangent anciens et nouveaux types ;
- le **deuxième étage** de toits (surface, accès, validateur, modèles) ; *(repoussé
  à plus tard par l'utilisateur, 2026-12-11)*
- `docs/GUIDE-TRONCONS.md` : une recette « ajouter un type d'obstacle » et les
  nouvelles lettres.

**Hors périmètre** (et chantier qui s'en charge) :
- les **obstacles mobiles** (hélicoptère qui glisse d'un couloir à l'autre, train
  aérien qui arrive en face) : **plus tard**, plus compliqués à faire (décision de
  l'utilisateur, 2026-12-10) ; notés dans la roadmap (C08, « plus tard ») avec la
  conception déjà faite (décisions 6 et 7) ;
- la courbe de difficulté, la vitesse, les paliers qui débloquent les types (C09) :
  C08 ne fait que déclarer la difficulté de ses tronçons ;
- avions en sens inverse, nuées d'oiseaux, ballons et dirigeables, tunnels et canyons :
  ils appartiennent à d'autres biomes (C16, J5) ;
- un avertissement dans l'interface (flèche, icône) : C12 ; ici l'annonce est dans le
  monde ;
- pièces sur les nouvelles routes (C11), lumière et ambiance (C16), effets (C18), sons
  (C17) ;
- retoucher les anciens obstacles ou supprimer des tronçons existants (seulement avec
  l'accord de l'utilisateur).

## Décisions de conception

Validées par l'utilisateur le 2026-12-10, avec la fiche (les mobiles repoussés à plus
tard, décision 11 ajoutée à sa demande).

1. **Un type à la fois, joué avant le suivant** (demandé par l'utilisateur pendant
   C22) : chaque tâche de type se termine par une pause ⏸ où l'utilisateur joue le
   tronçon d'essai. On ne commence pas le type suivant avant son accord : un type raté
   ne contamine pas les autres.
2. **Les fiches des types sont dans cette fiche-ci** (section « Les types »), validées
   d'un coup avec elle. On évite une pause supplémentaire par type ; l'agent ajuste les
   chiffres en jeu et le note.
3. **Un seul rôle par obstacle** (leçon de C07) : chaque type se saute, se passe
   dessous ou s'évite par le côté, jamais « au choix selon la hauteur ». Ce qui doit se
   passer dessous est trop haut pour être sauté (comme l'hélicoptère seul depuis T6).
4. **Réutiliser les hauteurs déjà réglées** : « se baisser » = dessous à +14,5 m
   (flèche de grue, hélicoptère seul) ; « sauter » = la hauteur de la charge de
   l'hélicoptère porteur (+2 à +11 m) ou du mât (+20 m). Ces hauteurs ont été jouées
   et validées ; des chiffres nouveaux demanderaient de tout rejouer. Elles viennent de
   `lanes.mjs` / `lanes.hpp` et `cimes.mjs`, jamais recopiées.
5. **La première tâche fixe la recette** : la passerelle est le type « pilote ». En la
   faisant, l'agent écrit dans `GUIDE-TRONCONS.md` la marche à suivre pour ajouter un
   type (fichiers à toucher, tests). Les types suivants la suivent ; on ne construit
   pas de mécanisme général avant d'en avoir besoin.
6. *(Pour plus tard : les mobiles sont hors périmètre.)* **Un mobile s'écrit là où on
   le rencontre** : dans la grille, un obstacle mobile
   est noté à la rangée et au couloir où l'avion le croise ; le monde calcule d'où il
   part pour y être pile au moment prévu (à la vitesse du moment). La grille reste
   lisible comme l'écran, et le validateur raisonne comme pour un obstacle fixe, plus
   le chemin du mobile. La simulation le sait déjà faire (`sim::Obstacle::velocity`,
   position calculée, jamais accumulée : déterministe).
7. *(Pour plus tard.)* **L'annonce est dans le monde** : un mobile se voit bouger ou s'allumer **au moins
   le temps de réaction de sa classe** avant qu'il faille réagir (phares du train,
   feux clignotants de l'hélico qui va glisser). Pas d'icône à l'écran (C12).
8. **Variété visuelle sans nouvelle règle** : enseignes suspendues, panneaux et
   nacelles de laveurs de vitres sont des **variantes de la passerelle** (même rôle,
   même boîte, autre modèle), comme l'hélicoptère a remplacé le ballon en C07
   (décision 17). Plus de « à passer dessous » sans multiplier les règles.
9. *(Pour plus tard : T6 repoussée.)* **Deuxième étage à +88 m** (question laissée par C07) : à +72 m, un saut depuis un
   toit (+44 m) l'atteindrait ; à +88 m on garde la règle de T7b : un étage se prend
   par une rampe ou un appui (mât posé sur un toit), jamais d'un simple saut.
10. **Nouveaux tronçons dans de nouveaux lots** (`lot-02.mjs`, `lot-03.mjs`…) : le
    lot 1 ne bouge pas. Chaque tâche de type ajoute son tronçon d'essai et deux à
    quatre tronçons qui l'utilisent ; T5 écrit un lot de mélange.
11. **Des obstacles intuitifs : l'obstacle montre l'esquive** (demandé par
    l'utilisateur, 2026-12-10). Le joueur doit comprendre sans apprendre :
    - **se baisser** : une grosse **flèche vers le bas** (ou des chevrons) peinte ou
      affichée sur l'obstacle, face à l'avion. D'abord sur le **panneau du module de
      l'hélicoptère seul** (`H`, demandé par l'utilisateur), puis sur la flèche de
      grue (`G`), la passerelle et le câble haut ; *(au final : `H`, `P` et
      l'échafaudage haut `S` ; pas la grue, décision 12)*
    - **sauter** : un repère vers le haut (chevrons) sur ce qui se saute (charge de
      l'hélico porteur, câble bas), si ça reste lisible ; *(au final : une flèche
      vers le haut sur la charge `h` et l'échafaudage bas `s`)*
    - **changer de couloir** : rien à ajouter (une tour se comprend seule) ;
    - même couleur et même forme de flèche partout (rôle de couleur dans
      `palette.mjs`), en géométrie dans le modèle (faces plates, pas de texture),
      assez grande pour se lire à 1 s d'avance à 275 m/s ;
    - **la flèche fait partie du modèle** (demandé par l'utilisateur à la pause
      de T1-T2) : en relief sur la surface même de l'objet (le panneau du module,
      la vitre de la passerelle…), sur son fond à lui, **jamais sur une plaque
      ajoutée** ; et **jamais coplanaire** avec une autre face : elle dépasse de la
      surface et de ce qui en dépasse déjà (bandes, cadres) et s'y enfonce un peu,
      pour qu'aucune face ne scintille, de loin comme de près, en natif comme sur le
      web ;
    - chaque nouveau type l'a dès sa première version ; un type qu'on ne comprend pas
      au premier essai à la pause est revu avant d'aller plus loin.
12. **Pas de flèche sur la grue** (*demandé par l'utilisateur* à la pause de
    T1-T2). La flèche de grue n'a que 3,5 m de haut et sa boîte ne doit pas
    changer : la première version de T1 y mettait une rangée de petites flèches,
    qui scintillaient (z-fighting avec le bras) et que l'utilisateur ne veut pas.
    La grue est revenue à son modèle d'avant T1 ; sa forme (une flèche de grue
    au-dessus du couloir, balisée) suffit.

## Les types

Ordre des tâches. Lettres et chiffres retenus après les pauses (le détail des
réglages est au journal). « Surface » = le plancher ou le toit sous l'obstacle : un
même objet a la même hauteur partout (C07, A1). **Dans le jeu aujourd'hui** : `P`,
`s`, `S` (et les flèches de T1 sur `H` et `h`) ; rien d'autre.

| Tâche | Type | Lettre | Couloirs | Hauteur | Esquive | Modèle et lisibilité |
|---|---|---|---|---|---|---|
| T2 | **Passerelle** entre tours | `P` | 1, 2 ou 3 côte à côte | dessous à +14,5 m, dessus à +43 m ou plus (ne se saute pas) | **se baisser** ; sur 3 couloirs, le baissé est obligatoire | couloir vitré entre deux tours, ou structure accrochée aux tours-obstacles voisines ; dessous balisé (bandes) ; variantes : enseigne suspendue, nacelle de laveurs (1 couloir) ; flèche vers le bas sur le dessous |
| T3 | **Échafaudage bas** (remplace le câble bas, refusé par l'utilisateur) | `s` | 1 à 3, depuis un couloir extérieur | de +2 m (la charge de l'hélico porteur) à +14,5 m | **sauter** ; sur 3 couloirs, le saut est obligatoire | passerelle d'échafaudage de chantier accrochée à une tour en construction hors de la grille, étayée par-dessous ; tubes jaunes, planchers de bois, filets orange, plinthe rayée ; flèche vers le haut en relief sur le filet |
| T3 | **Échafaudage haut** (remplace le câble haut) | `S` | 1 à 3, depuis un couloir extérieur | dessous à +14,5 m, dessus à +44 m (ne se saute pas) | **se baisser** ; sur 3 couloirs, le baissé est obligatoire | pont d'échafaudage sur cinq niveaux, haubané depuis le haut de la tour en construction ; même habillage ; flèche vers le bas en relief sur le filet |
| ~~T4~~ abandonnée | ~~**Flèche haute** (plafond)~~ : essayée puis retirée (2026-12-11, voir journal) | aucune (la lettre `J` essayée n'existe plus) | — | — | (devait interdire le saut : passer en roulant) | — |
| ~~T6~~ plus tard | **Deuxième étage** (non fait) | surface `^` proposée | un couloir, sur une longueur | +88 m | y monter par une rampe posée sur un toit ou un appui (mât sur un toit) ; route bonus seulement | immeuble allongé plus haut, même code couleur du dessus (clair, balisé d'ambre) |

**Plus tard** (hors périmètre ; conception gardée pour quand on les reprendra) :

| Tâche | Type | Lettre | Couloirs | Hauteur | Esquive | Modèle et lisibilité |
|---|---|---|---|---|---|---|
| — | **Hélico qui glisse** | `>` / `<` | part d'un couloir, finit sur le voisin | celle de l'hélico seul (`H`) | **se baisser** ou choisir le couloir qu'il quitte | l'hélico de C07, feux qui clignotent du côté où il va ; mobile (décision 6) |
| — | **Train aérien** | `T` | 1 couloir, long (deux à quatre rangées) | du plancher à +44 m (le toit) | **changer de couloir** ; se poser dessus depuis un toit voisin : à juger en jeu, pas promis | rame de monorail sur un viaduc qui sort du brouillard ; arrive **en face**, phares allumés de loin ; peut aussi être à l'arrêt |

## Interfaces

### En bref (état du dépôt à la fin de C08)

| Lettre | `world::Thing` | `PieceKind` | Modèles (`models::`) | Famille | Hauteur | Esquive | Motif | Lot |
|---|---|---|---|---|---|---|---|---|
| `P` | `Skybridge` | `Skybridge` | `obstacle.skybridge` a/b/c (`kSkybridge`), `obstacle.skybridge-sign` (`kSkybridgeSign`), `obstacle.skybridge-gondola` (`kSkybridgeGondola`) | `cimes-skybridge` | +14,5 → +44 m | se baisser | `skybridge` | `lot-02.mjs` |
| `s` | `LowScaffold` | `LowScaffold` | `obstacle.scaffold` a/b/c (`kLowScaffold`) | `cimes-scaffold` | +2 → +14,5 m | sauter | `low-scaffold` | `lot-03.mjs` |
| `S` | `HighScaffold` | `HighScaffold` | `obstacle.scaffold-high` a/b/c (`kHighScaffold`) | `cimes-scaffold` | +14,5 → +44 m | se baisser | `high-scaffold` | `lot-03.mjs` |

- **Aucune nouvelle valeur de `world::Surface`** (le deuxième étage `^` est repoussé).
  Les lettres valides côté JS : `THINGS` dans `tools/world/grid.mjs`
  (`.AWHhGPsS#=/`).
- **Règle de lecture commune « depuis le bord de la grille »** (`G`, `P`, `s`, `S`) :
  `check_from_side` et ses entrées `FromSide` (`kCraneJib`, au plus 2 couloirs ;
  `kSkybridge`, `kLowScaffold`, `kHighScaffold`, 1 à 3) dans
  `game/world/src/segment.cpp`, appelées par `row_problem` : des cases côte à côte
  depuis un couloir extérieur, sur une même surface. Tronçons en
  `variants: ["mirror"]` (le décalage d'un couloir les rendrait illisibles).
- **Limite de largeur des obstacles : 200 m** (`LIMITS.obstacle.max`,
  `tools/assets/model-list.mjs` ; 160 m avant C08) : la passerelle sur trois couloirs
  avec ses deux noyaux fait 175 m.
- **Rôles de couleur ajoutés** (`tools/assets/modeling/palette.mjs`) : `dodge`
  (`#3FF0FF`, les flèches), `scaffold.net` (`#FF8A1E`, filets) et `scaffold.plank`
  (`#D9A35E`, planchers).
- **Règle de jeu** : aucune nouvelle ; la simulation et le validateur se servent des
  boîtes (heurt, renvoi d'un obstacle flottant, baissé prolongé `sim::Overhead`).
- **Placement** : `World::lay_out_row` appelle `World::add_skybridge` et
  `World::add_scaffold` ; le bord de chaque modèle est lu dans sa boîte au
  constructeur. Noms dans les messages : `what(PieceKind)` (`feasibility.cpp`) ; dans
  le rapport : `model_name` (`tools/world-check/main.cpp`).
- **Tronçons** : 68 en tout avec les variantes (lots 2 à 4 : 36), `just segments` sans
  alerte ni seed bloquée sur 2 000.
- **Recette pour ajouter un type** : `docs/GUIDE-TRONCONS.md`, §11.

### Le code visuel des esquives (T1)

```js
import { dodgeArrow } from "../modeling/index.mjs";
// En relief sur la face d'un modèle tournée vers l'avion (ici z = d / 2) :
dodgeArrow({ direction: "down", height: 9.6, at: [0, 1.9, d / 2] });
// Sur les deux faces d'une dalle de 2 × 3,7 m d'épaisseur, en dépassant de 0,7 m :
dodgeArrow({ direction: "down", height: 15, side: "both", depth: 7.4, relief: 0.7, at: [x, y, 0] });
```

- `tools/assets/modeling/dodge.mjs` : `dodgeArrow({ direction, height, width, at, side,
  depth, relief, sink })` — une flèche pleine (tige et pointe, prisme plat), **sans
  plaque**, en relief sur la surface du modèle. `direction` : `"down"` (se baisser)
  ou `"up"` (sauter) ; `side` : `"front"` (surface tournée vers +z), `"back"` (−z) ou
  `"both"` (les deux faces d'une dalle de `depth`) ; `at` = milieu du bas de la
  flèche, sur la surface ; `relief` (0,4 m par défaut) : ce qui dépasse, à régler pour
  passer devant les bandes et les cadres de la surface ; `sink` (0,1 m) : ce qui
  s'enfonce, pour qu'aucune face ne soit sur la surface (refusé à 0). Largeur au plus
  0,9 × la hauteur.
- **Rôle de couleur `dodge`** (`palette.mjs`, `#3FF0FF`, cyan lumineux) : la seule
  couleur des flèches, partout ; lisible sur l'ardoise du module, la vitre de la
  charge et de la passerelle, le filet corail de la nacelle ; le fond de l'enseigne
  est passé du blanc à `glazing.dark` pour qu'elle s'y lise.
- **Où** : `H` (module de l'hélicoptère, face avant : flèche de 9,6 m, 0,4 m devant
  les persiennes) ; `h` (flèche vers le haut de 6,8 m sur la vitre de la charge) ;
  `P` et ses variantes (une flèche de 15 à 16 m par couloir, sur les deux faces) ;
  `s` (vers le haut) et `S` (vers le bas), une par couloir sur chaque face, sur le
  filet (T3). Pas de flèche sur la grue `G` (décision 12) ; rien sur les mâts, les
  châteaux d'eau ni les tours (leur forme suffit).
- **Boîtes de collision inchangées** : seuls les triangles changent ; les flèches
  restent dans la boîte de leur pièce, à quelques décimètres près en z.

### La passerelle (`P`, T2)

```
+1.6  .P .P .P   ← toute la largeur : se baisser (obligatoire)
+1.5  .. .. .P   ← un couloir, depuis la droite : se baisser, ou à côté
+1.3  .P .P ..   ← deux couloirs, depuis la gauche : se baisser, ou à droite
```

- **Notation** : `P` (`world::Thing::Skybridge`), sur le plancher ou un toit, jamais
  sur une rampe ou une marche. Comme `G`, elle **vient du bord de la grille** : une,
  deux ou trois cases `P` côte à côte depuis un couloir extérieur, à une même hauteur
  (`check_from_side` dans `segment.cpp`, partagé avec la grue) ; sinon la lecture la
  refuse (« a skybridge comes from beside the grid… », « a skybridge is at one
  height… »). Ses tronçons n'ont que le miroir (`variants: ["mirror"]`).
- **Hauteurs** (aucun nombre nouveau, décision 4) : dessous à `CIMES.duckBottom`
  (+14,5 m, comme `H` et `G`), dessus à `CIMES.roof` (+44 m : au-dessus du ventre au
  sommet d'un saut, 38,5 m ; elle ne se saute pas). 8 m de profondeur.
- **Modèles** (famille `tools/assets/families/cimes-skybridge.mjs`, réglages `lanes`
  1 à 3 et `kind`) : un noyau en béton hors de la grille (deux sur trois couloirs),
  d'où part la passerelle, haubanée vers son bout libre ; bandes jaunes et graphite
  sous elle, une flèche vers le bas par couloir sur ses deux faces.

  | Modèle | Variantes | Rôle |
  |---|---|---|
  | `obstacle.skybridge` | a, b, c (1, 2, 3 couloirs) | couloir vitré à cadre corail, sur cinq niveaux |
  | `obstacle.skybridge-sign` | 1 | un couloir : grande enseigne en caisson suspendue sous une poutre |
  | `obstacle.skybridge-gondola` | 1 | un couloir : nacelle de laveurs et son échafaudage bâché, sous une potence |

  **Une seule boîte** : la travée au-dessus des couloirs (de +14,5 à +44 m, 8 m de
  profondeur, du bord de la grille jusqu'à 1 m du couloir suivant) ; la même pour
  l'enseigne et la nacelle (décision 8). Les noyaux et les haubans, hors de portée,
  n'en ont pas : le devant de la boîte (sur la rangée) est celui de la travée.
- **Dans le monde** (`World::add_skybridge`, `PieceKind::Skybridge`,
  `models::kSkybridge`, `kSkybridgeSign`, `kSkybridgeGondola`) : une pièce par rangée,
  variante selon le nombre de couloirs ; sur un couloir, la passerelle, l'enseigne ou
  la nacelle, une fois sur trois chacune (seedé) ; le noyau du côté du couloir
  extérieur (tournée d'un demi-tour à droite). Le bord de la grille dans chaque modèle
  est lu dans sa boîte (face +x), au constructeur.
- **Règle** : rien de nouveau dans la simulation ni le validateur : la boîte suffit
  (heurt, baissé prolongé sous elle par `sim::Overhead`). Sur trois couloirs, le seul
  chemin est le baissé (test `feasibility: a skybridge over the three lanes is passed
  ducking, or not at all`).
- **Motif** : la passerelle (`skybridge`), `+1.2  .P .P ..`, se baisser ou aller à
  droite ; sur trois couloirs, se baisser. Normal, difficulté 1.
- **Lot 2** (`tools/world/segments/lot-02.mjs`) : `skybridge-trial` (le tronçon
  d'essai : `just dev --segment=skybridge-trial`), `skybridge-gate` (la porte, la
  passerelle sur toute la largeur, deux mâts), `skybridge-load` (une passerelle puis la
  charge d'un hélico), `skybridge-roofs` (une passerelle au-dessus des toits) ; avec
  leurs miroirs, 8 tronçons de plus (40 en tout).
- **Galerie** : planche (`/segments.html`, cyan « passerelle (P) »), vue des cimes
  (deux rangées de passerelles dans le parcours), vue couloirs (passerelle sur deux
  couloirs), cartes des trois modèles.
- **Recette pour les types suivants** : `docs/GUIDE-TRONCONS.md`, §11.

### Les échafaudages (`s`, `S`, T3)

```
+1.6  .S .S .S   ← échafaudage haut sur toute la largeur : se baisser (obligatoire)
+1.6  .s .s .s   ← échafaudage bas sur toute la largeur : sauter (obligatoire)
+1.3  .s .. .S   ← sauter à gauche, se baisser à droite, ou rester au centre
```

- **Notation** : `s` (`world::Thing::LowScaffold`) et `S` (`HighScaffold`), sur le
  plancher ou un toit. Comme `P`, ils **viennent du bord de la grille** (une, deux ou
  trois cases côte à côte depuis un couloir extérieur, à une même hauteur :
  `check_from_side`, entrées `kLowScaffold` et `kHighScaffold`) ; tronçons en
  `variants: ["mirror"]`. Un `s` et un `S` peuvent partager une rangée.
- **Hauteurs** (aucun nombre nouveau, décision 4) : le bas de `CIMES.loadBottom`
  (+2 m) à `CIMES.duckBottom` (+14,5 m) : il attrape l'avion qui roule (11,45 à
  17,35 m) et l'avion baissé (5,45 à 11,35 m), un saut le franchit ; le haut de
  `CIMES.duckBottom` à `CIMES.roof` (+44 m), comme `P`. 7,7 m de profondeur.
- **Modèles** (famille `tools/assets/families/cimes-scaffold.mjs`, réglages `lanes`
  1 à 3 et `high`) : `obstacle.scaffold` (bas) et `obstacle.scaffold-high` (haut),
  variantes a, b, c (1, 2, 3 couloirs). Une tour en construction hors de la grille
  (deux sur trois couloirs : dalles, derniers étages ouverts, filet orange) ;
  l'échafaudage part de sa face. Le bas est étayé par un éventail de jambes de force
  sous le plancher de vol (rien au-dessus : on le saute) ; le haut est haubané depuis
  le haut de la tour (rien dessous : on passe dessous). Une seule boîte, l'échafaudage
  au-dessus des couloirs ; le bout libre s'arrête à 1 m du couloir suivant, comme la
  passerelle. Nouveaux rôles de couleur : `scaffold.net` (filets orange),
  `scaffold.plank` (planchers de bois).
- **Flèches** (règle de l'utilisateur depuis T2) : une flèche par couloir sur chaque
  face, en relief sur le filet de l'échafaudage, sans plaque ; profondeurs étagées
  (planchers, filet, flèche, montants, lisses) pour qu'aucune face ne soit coplanaire
  avec une autre (outil commun `dodgeArrow`).
- **Dans le monde** (`World::add_scaffold`, `PieceKind::LowScaffold`,
  `HighScaffold`, `models::kLowScaffold`, `kHighScaffold`) : une pièce par rangée et
  par sorte, variante selon le nombre de couloirs, tour du côté du couloir extérieur
  (demi-tour à droite) ; le bord de la grille est lu dans la boîte (face +x).
- **Règle** : rien de nouveau dans la simulation ni le validateur (la boîte suffit).
  Le bas, flottant, renvoie l'avion qui retombe dessus (comme la charge de `h`).
- **Motifs** : l'échafaudage bas (`low-scaffold`, `+1.3  .s .s .s`, sauter) et
  l'échafaudage haut (`high-scaffold`, `+1.3  .S .S .S`, se baisser). Normal,
  difficulté 2.
- **Lot 3** (`tools/world/segments/lot-03.mjs`) : `scaffold-trial` (le tronçon
  d'essai : `just dev --segment=scaffold-trial`), `scaffold-gate`,
  `scaffold-high-low` (haut puis bas, sans échappatoire), `scaffold-sides` (bas à
  gauche, haut à droite, centre libre), `scaffold-roofs` (le haut au-dessus des
  toits) ; 9 tronçons avec les miroirs (49 en tout).
- **Galerie** : planche (orange « échafaudage bas (s) », violet « échafaudage haut
  (S) »), vue des cimes (deux rangées), vue couloirs (le bas sur un couloir), cartes
  des six variantes.

### Le lot de mélange (T5)

- **Lot 4** (`tools/world/segments/lot-04.mjs`) : 10 tronçons qui mélangent `P`, `s`,
  `S` et les obstacles de C07, aucun nouveau motif ; 19 avec les miroirs (68 en tout).
  Cinq ont **deux routes** (`skybridge-or-roofs`, `stairs-over-the-site`,
  `under-high-or-low`, `bridges-zigzag`, `roofs-or-carriers`), chacune prouvée seule
  par une sonde (l'autre route bouchée, guide §10). Les dix ont au moins un passage
  « par-dessous » (`H`, `G`, `P` ou `S`).
- **Écarts généreux** (leçon de T4) : 1,6 à 1,8 s d'un saut à un baissé, 1,5 s d'un
  baissé à un saut, 1,3 s entre deux gestes pareils ; tous déclarés `normal` et
  mesurés `wide` ; aucun appui (guide §10). Seule exception, voulue par
  l'utilisateur : dans `site-wave`, l'échafaudage bas puis la passerelle sont à
  1,57 s. Difficultés déclarées : 2 (×5) et 3 (×5).

## Tâches

Chaque tâche de type comprend : le modèle (atelier C22, regardé dans la galerie avec
l'avion et la grille), les boîtes de collision, la lettre (lecture JS et C++), la
règle dans le jeu et le validateur, la vue dans la galerie, un motif, un tronçon
d'essai et deux à quatre tronçons ; `just segments` sans alerte ni seed bloquée.

- [x] T1 — **Code visuel des esquives** (décision 11) sur les obstacles existants :
  grosse flèche vers le bas sur le panneau du module de l'hélicoptère seul (`H`), puis
  sur la flèche de grue (`G`) ; repère vers le haut sur la charge de l'hélico porteur
  (`h`) si lisible ; rôle de couleur dans `palette.mjs`. *(Repris après la pause :
  flèches en relief sur les surfaces, sans plaque ; pas de flèche sur la grue.)*
  *(critère : dans la galerie,
  avec l'avion et la grille, et en jeu, on lit la flèche à 1 s d'avance ; boîtes de
  collision inchangées)*
- [x] T2 — **Passerelle** (`P`), type pilote, et ses variantes (enseigne, nacelle) ;
  recette « ajouter un type » dans `GUIDE-TRONCONS.md`. *(critère : `just dev
  --segment=<essai-passerelle>` la montre ; le validateur exige le baissé quand elle
  couvre 3 couloirs ; la recette est écrite)*
- ⏸ Pause : validation par l'utilisateur (il regarde les flèches et joue la
  passerelle)
- [x] T3 — **Échafaudages** bas et haut (`s`, `S`), à la place des câbles (`c`,
  `C`) refusés par l'utilisateur. *(critère : on les distingue à l'œil à 1 s
  d'avance ; le validateur exige saut ou baissé quand ils couvrent la largeur)*
- ⏸ Pause : validation par l'utilisateur (il joue les échafaudages)
- ~~T4 — **Flèche haute** (`J`).~~ **Abandonnée par l'utilisateur** (2026-12-11) :
  faite, jouée, puis annulée (revert) ; plus rien de `J` dans le dépôt, voir journal.
  *(critère d'origine, sans objet : un tronçon où un mât est suivi d'une flèche haute
  force le changement de couloir ; le validateur refuse le saut dessous)*
- ⏸ Pause : faite (l'utilisateur a joué `J` et l'a refusée)
- [x] T5 — **Lot de mélange** : une dizaine de tronçons qui combinent anciens et
  nouveaux types (routes sûres ou payantes, plus de « à passer dessous »), planche à
  la galerie. *(critère : `just segments` sans alerte ; au moins la moitié des
  tronçons du lot ont deux routes)*
- ⏸ Pause : validation par l'utilisateur (il regarde la planche et joue quelques
  seeds)
- ~~T6 — **Deuxième étage** (`^`, +88 m)~~ **repoussée à plus tard** (choix de
  l'utilisateur, 2026-12-11) : surface, rampe sur un toit, appui sur un toit,
  modèles, tronçons bonus ; la conception reste ici (décision 9, tableau « Les
  types »). *(critère pour plus tard : on ne l'atteint jamais d'un saut depuis le
  toit ; une route basse existe toujours)*
- ⏸ Pause : sans objet
- [x] T7 — **Documentation** : « Interfaces », `GUIDE-TRONCONS.md` (lettres, code
  visuel, recette, leçons), `AGENT.md` (§1, §5), roadmap. *(critère : un agent peut
  ajouter un type en suivant le guide seul)*

## Critères de fin

État au 2026-12-11 (T7), avant la validation finale de l'utilisateur.

- En jouant quelques parties, on croise régulièrement les nouveaux obstacles, et il y
  a nettement plus de passages « par-dessous » qu'avant. — **Atteint** : 36 tronçons
  sur 68 (variantes comprises) utilisent `P`, `s` ou `S` ; dans les seeds 1 à 3 du
  rapport, 2 à 5 tronçons sur 10 ou 11 en contiennent, et les cases « à passer
  dessous » (`H`, `G`, `P`, `S`) sont deux à six fois plus nombreuses que dans les
  tronçons de C07 seuls. La fréquence fine (quand ils apparaissent) est à régler en
  C09.
- Chaque obstacle se comprend du premier coup : on sait s'il faut sauter, se baisser
  ou changer de couloir avant d'y être, grâce à sa forme et à sa flèche. — **Atteint
  pour les types validés** (`P` et ses variantes, `s`, `S`, flèches de `H` et `h`) ;
  la grue `G` n'a pas de flèche (décision 12), sa forme suffit selon l'utilisateur.
- Aucun crash « injuste » (collision qui ne correspond pas à ce qu'on voit) : vérifiable
  avec `--draw=collision`. — **Atteint** pour les nouveaux types (boîtes vérifiées
  dans la galerie et en jeu, rien entre deux couloirs là où passent les ailes) ;
  nuance : l'**appui** (se poser sur un mât de la queue seulement, puis sauter) est
  jugé jouable par l'utilisateur mais très précis, et gardé tel quel.
- `just segments` : aucun tronçon refusé, aucune alerte, aucune seed bloquée sur 2 000.
  — **Atteint** (68 tronçons, 0 alerte, 0 seed bloquée ; revérifié par `just
  world-check` en T7).
- Les images par seconde sur téléphone ne baissent pas de façon visible. — **Non
  mesuré par les agents** : chaque modèle reste sous le plafond indicatif de 2 000
  triangles des obstacles (`model-list.mjs`), une pièce par rangée ; à confirmer par
  l'utilisateur sur son téléphone.

## Risques et questions ouvertes

- **Câbles peu lisibles** : un câble fin se voit mal à 275 m/s. D'où des câbles
  épais et des boules de balisage ; si ça ne suffit pas, les supprimer plutôt que de
  garder un obstacle injuste. *(Réglé : les câbles ont été remplacés par les
  échafaudages, T3.)*
- **Flèches trop discrètes ou trop chargées** : une flèche trop petite ne sert à
  rien, trop de signes rendent l'écran confus. Jugé à la première pause, sur
  l'hélicoptère, avant de l'appliquer partout. *(Réglé : flèches en relief validées,
  pas sur la grue.)*
- **Baissé ou saut obligatoire sur toute la largeur** : nouveau pour le joueur (plus
  d'échappatoire par le côté) ; à doser (rare, classe large ou normale), réglage fin
  en C09.
- **Le validateur prouve qu'un passage existe, pas qu'il paraît faisable** (T4 :
  « grue, saut, grue » à 0,35 s accepté mais injouable) : d'où les écarts généreux du
  lot 4 ; à reprendre en C09 avec les classes de réaction.
- **L'appui** (mât puis toit) n'est jamais trouvé par le validateur : un geste au
  centième près ; aucun nouveau tronçon ne compte dessus (guide §10).
- **Taille du chantier** : cinq tâches de jeu et la documentation ; les mobiles et le
  deuxième étage, plus longs à faire, attendent une suite.

## Journal

- 2026-12-10 — Fiche écrite par le chef de projet (statut `Brouillon`), après la
  validation de l'ordre de J2 (C08 → C09 → C16) par l'utilisateur.
- 2026-12-10 — Fiche **validée par l'utilisateur** (statut `Planifié`), avec deux
  changements : les **obstacles mobiles** (hélico qui glisse, train aérien) sont
  repoussés à plus tard, plus compliqués à faire ; les obstacles doivent être
  **intuitifs**, avec une **flèche vers le bas** sur le panneau de l'hélicoptère
  (décision 11, nouvelle tâche T1). Tâches renumérotées (T1 à T7).
- 2026-12-10 — Chantier `En cours`. **T1 fait** : `dodgeSign` et le rôle `dodge`
  (cyan) ; grosse flèche vers le bas sur le module de `H`, rangée de petites flèches
  sur la flèche de grue `G` (décision 12, à confirmer), flèche vers le haut sur la
  charge de `h` ; boîtes de collision inchangées. **T2 fait** : la passerelle `P`
  (trois modèles : passerelle sur 1 à 3 couloirs, enseigne, nacelle), règle de lecture
  partagée avec la grue, placement dans le monde, tests (lecture, placement, saut
  impossible, baissé obligatoire sur trois couloirs, baissé un peu tôt), galerie, lot
  2 (4 tronçons, 8 avec les miroirs), recette au §11 du guide des tronçons. `just
  segments` : aucune alerte, aucune seed bloquée sur 2 000. **Reste** : la pause ⏸
  (l'utilisateur regarde les flèches et joue `skybridge-trial`), puis T3. **Pièges** :
  un modèle qui sort du brouillard est recentré sur ses bornes : le monde lit sa
  position dans ses boîtes (`just assets` avant `just segments`, sinon le catalogue
  est périmé et la pièce mal placée) ; le chemin « le plus simple » du validateur
  commence parfois par un saut inutile, ce qui gonfle la difficulté estimée (d'où
  `skybridge-trial` déclaré en difficulté 2) ; la limite de largeur des obstacles
  passe de 160 à 200 m (passerelle sur trois couloirs et ses deux noyaux : 175 m).
- 2026-12-10 — **Retours de l'utilisateur à la pause** : les flèches étaient des
  autocollants (une plaque sombre derrière) et celles de la grue scintillaient.
  Repris : `dodgeSign` devient `dodgeArrow`, une flèche en relief sur la surface même
  de l'objet, sans plaque, jamais coplanaire (règle ajoutée à la décision 11) ; la
  grue revient à son modèle d'avant T1 (décision 12 réécrite) ; `H`, `h`, `P` et ses
  variantes portent la nouvelle flèche ; le fond de l'enseigne passe en
  `glazing.dark` ; les filets de la nacelle reculent derrière ses montants (ils
  étaient coplanaires). Boîtes inchangées, tronçons inchangés. Vérifié en natif par
  captures (`--screenshot`), de loin et de près. **Reste** : nouvelle pause ⏸ avant
  T3.
- 2026-12-10 — **T1 et T2 validées par l'utilisateur** (flèches intégrées, passerelle
  et ses variantes), ainsi que : la passerelle part toujours du bord de la grille,
  comme la grue ; la limite de largeur des obstacles passe à 200 m ; pas de flèche sur
  la grue (décision 12). **Exception** : à la demande de l'utilisateur, T3 (câbles) a
  été lancé en parallèle, dans un worktree séparé, pendant la reprise des flèches ;
  c'est **exceptionnel** : la règle « un seul sous-agent actif à la fois » reste en
  vigueur pour la suite (précisé par l'utilisateur).
- 2026-12-10 — **T3 fait** (en attente de la pause ⏸). **Design câbles refusé par
  l'utilisateur, remplacé par des échafaudages** de chantier : même gameplay (le bas
  se saute de +2 à +14,5 m, le haut se passe dessous de +14,5 à +44 m, sur 1 à 3
  couloirs, saut ou baissé obligatoire sur 3), nouvelles lettres `s` / `S` (au lieu de
  `c` / `C`, à confirmer), venant du bord de la grille comme `P`. Famille
  `cimes-scaffold` (tour en construction, tubes, planchers, filets orange, plinthes
  rayées), rôles `scaffold.net` et `scaffold.plank`, flèches en relief sur le filet
  (jamais de plaque, aucune face coplanaire), règle de lecture, placement, tests
  (lecture, placement, saut et baissé sur trois couloirs, validateur), galerie, deux
  motifs, lot 3 (5 tronçons, 9 avec les miroirs). `just segments` : aucune alerte,
  aucune seed bloquée sur 2 000. **À confirmer à la pause** : le look, les lettres,
  les couleurs (filets orange pour les deux sortes). **Pièges** : avec un poteau entre
  deux couloirs (premier essai de câbles sur le couloir du milieu seul), les ailes
  (46,4 m d'envergure pour des couloirs de 46 m) traversent le poteau quand on se
  baisse dessous : d'où des échafaudages qui viennent du bord, bout libre à 1 m du
  couloir suivant, haubans au-dessus pour le haut, étais sous le plancher pour le
  bas. Intégré sur `main` après la reprise des flèches : les échafaudages utilisent
  l'outil commun `dodgeArrow`.
- 2026-12-10 — **T3 validée par l'utilisateur** (échafaudages bas `s` et haut `S`),
  avec les trois choix : lettres `s` / `S` à la place de `c` / `C` ; les échafaudages
  partent toujours du bord de la grille (un poteau entre deux couloirs serait traversé
  par les ailes) ; mêmes filets orange pour les deux, distingués par la hauteur et le
  sens de la flèche. Intégré sur `main` (`dcc6110`), worktree supprimé. Suite : T4.
- 2026-12-11 — **T4 faite puis abandonnée.** La flèche haute `J` (grue en treillis,
  bras de +30 à +52 m, motif « mâts sous les flèches » : un bras 0,35 s avant le mât,
  un 0,35 s après) a été jouée par l'utilisateur : l'enchaînement grue, saut, grue
  paraît **impossible** (distances trop serrées), et il n'aime pas la grande grue.
  Décision de l'utilisateur : **garder seulement la petite grue** (`G`). Commit
  `d3c43f3` annulé par `d3ec3d5` : le dépôt est revenu exactement à l'état d'après
  T3. Leçons à garder : un seul plafond n'interdit pas de sauter un mât (le saut
  retombe avant un bras placé à l'écart minimal de 0,35 s) ; la dérive de l'avion
  monte à 25,8 m, plus haut que sa boîte (17,4 m) : un plafond se règle sur le modèle
  visible, pas seulement sur la boîte. Suite : T5 (lot de mélange).
- 2026-12-11 — **T5 faite** (en attente de la pause ⏸). Lot 4
  (`tools/world/segments/lot-04.mjs`) : 10 tronçons (19 avec les miroirs, 68 en
  tout), dont **5 à deux routes** (une sûre, une payante par les toits ou par un
  détour) ; les dix passent dessous au moins une fois ; difficultés 2 (×5), 3 (×4), 4
  (×1, `site-wave`). Écarts généreux (1,6 à 1,8 s d'un saut à un baissé, 1,5 s d'un
  baissé à un saut) : tous mesurés en classe `wide`, fenêtres de changement de couloir
  d'au moins 0,82 s. Aucun nouveau motif, aucun code touché. `just segments` : aucune
  alerte, aucune seed bloquée sur 2 000. **Pièges** : le validateur ne montre que le
  chemin le plus simple, d'où une **sonde** temporaire par tronçon à deux routes (la
  route basse bouchée, puis la haute) pour prouver chaque route seule (méthode ajoutée
  au guide, §10) ; **l'appui (mât puis toit) n'est jamais trouvé** par le validateur,
  même pour `high-step` et `foothold-roofs` du lot 1 : la simulation le permet, mais
  au centième près ; le premier jet `foothold-over-scaffold` a été remplacé, et le
  guide le note (§10). Règle d'écarts généreux ajoutée au guide (§4). **Reste** : la
  pause (l'utilisateur regarde la planche et joue quelques tronçons), puis T6.
- 2026-12-11 — Retour de l'utilisateur sur `site-wave` : les deux premiers obstacles
  (échafaudage bas puis passerelle) rapprochés d'environ 13 % (écart 1,8 → 1,57 s) ;
  difficulté déclarée 4 → 3 (le validateur l'estime désormais à 2 : alerte sinon).
  `just segments` : 68 tronçons, 0 alerte, 0 seed bloquée sur 2 000.
- 2026-12-11 — **T5 validée par l'utilisateur** (lot de mélange, `site-wave` retouché).
- 2026-12-11 — Décisions de l'utilisateur : **T6 (deuxième étage) repoussée à plus
  tard**, comme les mobiles ; l'**appui** (se poser sur un mât puis sauter sur un
  toit) est jugé jouable par l'utilisateur. Expliqué : posé de la queue seulement,
  l'avion ne reste sur le mât que jusqu'à ce que l'arrière de sa boîte en dépasse le
  bout (`collide.cpp`, `land_on` : `until`), puis tombe, et le saut est refusé en
  l'air (`flight.cpp`, « no jumping in mid-air ») ; un délai de grâce et un saut
  mémorisé ont été proposés : **l'utilisateur garde le comportement tel quel**. Suite :
  T7 (documentation), puis fin du chantier.
- 2026-12-11 — **T7 faite** (documentation, aucun code, modèle ni tronçon touché).
  Fiche remise d'aplomb : « Interfaces » complétée (tableau récapitulatif des lettres
  `P`, `s`, `S` avec `world::Thing`, `PieceKind`, `models::`, familles, motifs et lots ;
  règle commune `check_from_side` ; limite de largeur 200 m ; rôles de couleur
  `dodge`, `scaffold.net`, `scaffold.plank` ; flèches de `s` et `S`) ; plus aucune
  mention de `J` comme type existant ; T4 et T6 rayées (abandonnée, plus tard) ;
  critères de fin annotés (atteints, sauf les images par seconde sur téléphone, non
  mesurées par les agents) ; risques mis à jour. `GUIDE-TRONCONS.md` (code visuel
  des esquives, leçons de T4 et de l'appui, limite de largeur dans la recette),
  `AGENT.md` (§1, §5) et la roadmap (C08, ce qui reste à C09 et C16) mis à jour.
  `just world-check` : 68 tronçons, 0 alerte, 0 seed bloquée sur 2 000. **Reste** : la
  validation finale de l'utilisateur, puis le statut `Terminé`.
- 2026-12-11 — Chantier **validé par l'utilisateur** après T7 : **Terminé**. La
  mesure des images par seconde sur téléphone n'a pas été faite : à vérifier pendant
  C09 (`just web`, `?perf=1`). Restent pour plus tard : obstacles mobiles, deuxième
  étage.
