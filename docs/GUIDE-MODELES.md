# Guide : ajouter ou modifier un modèle 3D

Ce guide explique comment voir, retoucher, créer ou importer un modèle 3D du jeu
(immeuble, obstacle, décor). Il ne suppose aucune connaissance de la 3D. Comptez
quelques minutes pour un réglage, un quart d'heure pour un nouveau modèle simple.

Les modèles du jeu sont inventés, sauf les repères de
[Mons et Bruxelles](MONS-BRUXELLES.md) recréés pour ces deux biomes.
Les marques et les compagnies aériennes restent fictives.

## 1. En bref

| Je veux… | Je fais… |
|---|---|
| voir tous les modèles | `just gallery`, puis ouvrir l'adresse affichée |
| changer un réglage (couleur, nombre d'étages…) | modifier `tools/assets/models.mjs` |
| ajouter une variante d'un modèle | ajouter une ligne dans `variants` de `tools/assets/models.mjs` |
| créer un nouveau modèle | un fichier dans `tools/assets/families/`, une ligne dans `families/index.mjs`, une entrée dans `models.mjs` |
| importer un modèle fait dans Blender | le fichier dans `assets-src/models/<nom>/`, une entrée `source` dans `models.mjs` |
| produire ce que le jeu lit | `just assets` (la galerie le fait toute seule quand elle est ouverte) |

Où sont les choses :

- `tools/assets/models.mjs` : **la liste** de tous les modèles du jeu.
- `tools/assets/families/` : un fichier par sorte de modèle (immeuble bas, grue…),
  qui dit comment le construire à partir de réglages.
- `tools/assets/modeling/` : la boîte à outils (formes de base, palette).
- `assets/models/`, `assets/catalog.json` : ce que le jeu lit. **Ne jamais les modifier
  à la main** : `just assets` les réécrit.

## 2. Voir les modèles : la galerie

```sh
just gallery
```

Le terminal affiche deux adresses :

- `Local: http://localhost:5180/` : à ouvrir sur l'ordinateur ;
- `Network: http://192.168.…:5180/` : à ouvrir sur un téléphone connecté au même
  Wi-Fi.

La page montre chaque modèle et chaque variante qui tourne, avec l'avion de ligne
(48 m) posé à côté pour l'échelle et une grille au sol de 10 m. Sous chaque modèle :
son nombre de triangles (en orange s'il dépasse le plafond conseillé), le poids du
fichier et ses dimensions. Toucher une carte l'agrandit ; on la fait tourner au doigt
ou à la souris. Ajouter `#tower.decor.b` à l'adresse ouvre directement ce modèle.

En bas de page, le **nuancier** montre les couleurs du jeu avec leur nom.

Le lien **Vue couloirs** (en haut) montre l'avion sur la grille de vol (3 couloirs et
ses hauteurs) et les obstacles du monde des cimes à l'endroit où il faudra les éviter.
La case **Jets de chasse** y montre les deux jets de part et d'autre de l'avion, avec
leurs curseurs (écart sur le côté, retrait, hauteur). La case **Pièces** y montre
une ligne de pièces dans le couloir de l'avion et un arc au-dessus du pylône (le
chemin d'un saut), qui tournent ensemble ; curseurs pour l'écart entre pièces (20 m),
leur diamètre (8 m, la vue seulement) et la vitesse de l'avion (longueur de l'arc),
bouton **Vue des pièces** pour les voir de près. La pièce elle-même (étoile dorée,
`pickup.coin`, plate, 8 m) se règle dans `tools/assets/families/coin.mjs`.
La case **Bonus** y pose les cinq bonus de C25 (postcombustion, aimant, score ×2,
super-saut, bouclier) autour de l'avion, chacun dans son anneau lumineux, avec une
pièce à côté pour comparer ; bouton **Vue des bonus** pour les voir de près. Ils se
règlent dans `tools/assets/families/power-up.mjs` (réglage `kind`), l'anneau dans
`power-up-halo.mjs`.

Le lien **Vue des cimes** montre les modèles du monde des cimes (C07) en situation :
l'avion qui vole au-dessus des toits, un petit parcours d'obstacles, les tours de décor
et le brouillard en hauteur. Ces tours n'ont pas de pied : elles montent d'un
brouillard 260 m sous l'avion (hauteurs dans `tools/assets/cimes.mjs`) ; sur leur
carte, la grille est donc à la hauteur de vol, avec l'avion. La piste de départ
(`runway.cimes`, C13) se montre avec l'avion posé à son point d'attente ; la page
**Interface** la montre dans le décor, sous l'écran titre et pendant le décollage.

**La galerie se met à jour toute seule** : dès qu'on enregistre un fichier de
`tools/assets/`, elle régénère les modèles et recharge la page (une seconde environ).
Si quelque chose ne va pas, un message rouge en haut de la page dit quoi.

## 3. Modifier un modèle existant

### Changer un réglage

Ouvrir `tools/assets/models.mjs`. Chaque modèle y a une entrée :

```js
{
  id: "tower.decor",
  category: "building",
  essential: true,
  family: "cimes-tower",
  params: { fins: 1, setbacks: [0.6], facade: "cimes.concrete" },
  variants: [
    { name: "a", params: { top: -20, width: 30, depth: 30, crown: "flat" } },
    { name: "b", params: { top: -45, width: 40, depth: 28, crown: "stepped", facade: "cimes.slate" } },
  ],
},
```

`params` contient les réglages de la variante. Les réglages possibles, avec leur
valeur par défaut et une explication, sont en haut du fichier de la famille
(`tools/assets/families/cimes-tower.mjs`, bloc `DEFAULTS`). Par exemple, pour
monter le sommet de la variante b à 30 m sous l'avion : `top: -30`. Enregistrer : la galerie se met à jour.

Un réglage mal écrit est refusé avec un message clair, par exemple :

```
models.mjs: tower.decor b: unknown setting "tpo" (settings of cimes-tower: top, width, depth, …)
```

### Changer une couleur

Les modèles ne contiennent jamais de code couleur, seulement des **rôles** de la
palette : `cimes.slate`, `cimes.concrete`, `cimes.glass`, `metal`, `obstacle`… Pour
peindre une tour autrement, changer son réglage (`facade: "cimes.graphite"`). Pour
changer une couleur **partout dans le jeu**, modifier sa valeur dans
`tools/assets/modeling/palette.mjs`.

### Changer la forme

La forme se décrit dans le fichier de la famille (`tools/assets/families/…`). Chaque
morceau est une forme de base posée à un endroit (voir le §8). Modifier une valeur,
enregistrer, regarder la galerie.

## 4. Ajouter une variante

Une variante est simplement **un autre jeu de réglages** du même modèle : le jeu
pourra choisir l'une ou l'autre pour varier la ville. Ajouter une ligne dans
`variants`, avec un nom court en minuscules :

```js
{ name: "g", params: { top: -60, width: 28, depth: 34, crown: "slant" } },
```

Elle produit `assets/models/tower-decor-g.glb` et apparaît dans la galerie.

## 5. Créer un nouveau modèle

Exemple : un kiosque à journaux, `scenery.kiosk`.

**1. Le fichier de la famille** : `tools/assets/families/scenery-kiosk.mjs`.

```js
/**
 * scenery.kiosk — an invented newspaper kiosk: walls, a shop window on the
 * front, a gable roof and a chimney. Metres, base centred at the origin.
 */
import { box, cylinder, merge, prism } from "../modeling/index.mjs";

export const DEFAULTS = {
  width: 3, // x, metres
  depth: 2.4, // z
  walls: "facade.mint",
  roof: "facade.rose",
};

export function build(params) {
  const p = { ...DEFAULTS, ...params };
  return merge(
    box({ size: [p.width, 2.4, p.depth], color: p.walls, top: false }),
    box({ size: [p.width - 0.6, 1, 0.05], at: [0, 1, p.depth / 2], color: "glazing" }),
    prism([[-p.width / 2 - 0.3, 0], [p.width / 2 + 0.3, 0], [0, 1.2]], { length: p.depth + 0.6, at: [0, 2.4, 0], color: p.roof }),
    cylinder({ radius: 0.15, height: 0.8, sides: 6, at: [0, 3.6, 0], color: "metal" }),
  );
}
```

Règles à respecter :

- **en mètres**, le modèle posé au sol (y = 0), centré ;
- **l'avant vers +z** (la vitrine du kiosque est du côté +z) ;
- uniquement des **rôles de la palette** comme couleurs ;
- tous les réglages dans `DEFAULTS`, avec un commentaire.

**2. L'inscrire** dans `tools/assets/families/index.mjs` :

```js
import * as sceneryKiosk from "./scenery-kiosk.mjs";
// …
export const FAMILIES = {
  // …
  "scenery-kiosk": sceneryKiosk,
};
```

**3. L'ajouter à la liste** `tools/assets/models.mjs` :

```js
{
  id: "scenery.kiosk",
  category: "scenery",
  essential: false,
  family: "scenery-kiosk",
},
```

- `id` : le nom que le jeu utilisera, en minuscules (`catégorie.nom`).
- `category` : `building`, `obstacle`, `scenery`, `plane` ou `pickup` (ce que l'avion ramasse : pièces, C11).
- `essential` : `true` seulement si le jeu en a besoin avant le premier écran ;
  sinon il est téléchargé en arrière-plan.
- `part: true` : une pièce qui tourne d'un appareil du hangar (hélice, rotor ; C33),
  avec des garde-fous de taille plus minces. Les appareils et leurs livrées ne
  s'écrivent pas ici à la main : ils viennent de `tools/assets/crafts.mjs` (page
  **Appareils** de la galerie).
- Sans `variants`, le modèle a une seule version.

**4. Regarder** dans la galerie (`just gallery`) : la carte `scenery.kiosk` apparaît.

### Ajouter un appareil au hangar (C33)

Un appareil (biplan, hélicoptère…) est un modèle comme les autres, plus quelques
règles pour que le jeu reste juste.

1. **La forme** : un fichier `tools/assets/families/craft-<nom>.mjs` (prendre
   `craft-biplane.mjs` pour modèle), déclaré dans `families/index.mjs`. Ce qui tourne
   (hélice, rotor) est une **pièce à part**. Le jet de `craft-bizjet.mjs`
   illustre les pièces de `craft-airframe.mjs`. Dans `craft-paint.mjs`,
   `decoratedWing` prend des sections du centre vers le saumon
   `[x, hauteur, z du bord de fuite, z du bord d’attaque, épaisseur]` en
   mètres. `paintedHalf` fournit une seule moitié, utilisable en dérive.
2. **Livrées et attaches.** L’entrée de `CRAFTS` dans `tools/assets/crafts.mjs`
   associe l’identifiant, le nom, le prix, la famille, les pièces mobiles et
   les peintures (`pattern`, couleurs et palier). La première est incluse
   (`free`). La famille définit dans `rig()` les traînées, l’explosion, les
   flammes et les axes des pièces. Une livrée peut reprendre les pièces
   mobiles d’une autre via `shared`. Le champ `propeller` de l’appareil
   permet à plusieurs axes de porter le même modèle d’hélice. Les dimensions
   et le pivot doivent coïncider entre la galerie et le GLB référencé.
3. **La règle d'équité** : l'appareil doit tenir dans l'encombrement de l'avion de
   ligne et remplir sa boîte de collision ; `just test` le vérifie
   (`tests/crafts.test.mjs`). S'il échoue, agrandir ou réduire la forme, jamais la
   boîte.
4. **Voir** : `just gallery`, page **Appareils** (en situation de jeu, boîte visible),
   puis `just dev --craft=<id>` pour voler avec, et
   `just dev --coins=50000 --save-dir=build/save-essai` pour l'acheter au hangar.
5. `just assets` écrit les modèles et `assets/crafts.json` ; le jeu n'a rien d'autre
   à apprendre.

## 6. Importer un modèle fait à la main (Blender ou autre)

On peut aussi dessiner un modèle dans un logiciel de 3D et l'importer : il passera
par les mêmes étapes que les autres (couleurs de la palette, faces plates, échelle,
vérifications).

**Dans Blender :**

1. Modéliser en peu de faces (style low-poly), **posé au sol**, l'avant tourné vers
   l'avant de Blender (vue de face, touche 1 du pavé numérique).
2. Couleurs : une couleur unie par matériau (« Base Color »). Pour tomber pile sur
   une couleur du jeu, copier son code depuis le nuancier de la galerie (par exemple
   `#F7C548`). Sinon, chaque couleur est remplacée par **la plus proche de la
   palette**. Les textures sont ignorées.
3. Fichier → Exporter → glTF 2.0 (`.glb`), avec « +Y Up » coché (réglage par défaut).

**Dans le projet :**

1. Ranger le fichier dans `assets-src/models/<nom>/<nom>.glb` (par exemple
   `assets-src/models/bench/bench.glb`), nom en minuscules sans espaces.
2. Ajouter l'entrée à `tools/assets/models.mjs` :

   ```js
   {
     id: "scenery.bench",
     category: "scenery",
     essential: false,
     source: "assets-src/models/bench/bench.glb",
     size: { length: 2 }, // facultatif : une dimension en mètres, le reste suit
     turn: 180,           // facultatif : quart(s) de tour si l'avant n'est pas vers +z
   },
   ```

   - `size` : utile si le fichier n'est pas en mètres. Une seule dimension parmi
     `width` (largeur), `height` (hauteur), `length` (longueur).
   - `turn` : 0, 90, 180 ou 270 degrés. Dans la galerie, la face avant du modèle
     doit être du côté de l'avion vu de face ; sinon, essayer 180.
3. `just assets` (ou la galerie ouverte) affiche comment les couleurs ont été
   ramenées à la palette : `#f2c24a → obstacle.yellow`.

Un exemple complet existe : `assets-src/models/street-sign/street-sign.gltf`, un
panneau en centimètres, tourné de 180° (`scenery.sign` dans la liste).

## 7. Les vérifications, et que faire si…

`just assets` vérifie chaque modèle :

| Message | Ce que ça veut dire | Que faire |
|---|---|---|
| `unknown setting "…"` / `unknown field "…"` | faute de frappe dans un réglage ou un champ | corriger le nom (la liste des noms possibles est dans le message) |
| `setting "floors" must be a number, got "10"` | mauvais type de valeur | enlever les guillemets, ou en mettre |
| `listed twice`, `variant listed twice` | deux fois le même id ou le même nom de variante | renommer |
| `unknown palette colour "…"` | rôle de couleur inexistant | prendre un nom du nuancier |
| `height 4000.0 m is not plausible for a building` | dimensions impossibles, souvent une erreur d'unité (centimètres au lieu de mètres) | vérifier les unités, ou donner `size` |
| `warning: … triangles, over the indicative … budget` | le modèle est plus lourd que conseillé | simple avertissement : alléger si possible (moins de côtés aux cylindres, moins de répétitions) |

Plafonds conseillés : avion 8000 triangles, immeuble 2500, obstacle 2000, décor 1000.
Un téléphone affiche des dizaines de modèles à la fois : plus léger, c'est mieux.

## 8. Aide-mémoire des formes

Toutes s'importent depuis `tools/assets/modeling/index.mjs`. Tailles en mètres ;
`at` est le centre de la base (au sol), `[x, y, z]`.

| Forme | Exemple | Pour |
|---|---|---|
| `box` | `box({ size: [20, 30, 15], color: "facade", top: "roof" })` | murs, dalles, étages |
| `cylinder` | `cylinder({ radius: 1.5, height: 3, sides: 8, color: "metal" })` | réservoirs, poteaux ; `radiusTop: 0` donne un cône |
| `extrude` | `extrude([[0, 0], [10, 0], [10, 6], [0, 10]], { height: 12 })` | un contour vu du dessus, monté en hauteur |
| `prism` | `prism([[-5, 0], [5, 0], [0, 3]], { length: 12 })` | un profil vu de face, poussé en longueur (toit à deux pans) |
| `beam` | `beam([0, 0, 0], [4, 10, 0], { width: 0.2 })` | une barre entre deux points (treillis, câbles) |
| `lathe` | `lathe([[0, 0], [3, 2], [0, 4]], { sides: 12 })` | un profil tourné autour de l'axe vertical (ballon, cuve) |
| `loft` | `loft([{ z: -5, points: carré }, { z: 5, points: [[0, 0], [0, 0], [0, 0], [0, 0]] }])` | des sections (vues de face) reliées le long de la longueur : fuselage, nez en pointe (le jet de chasse, `fighter-jet.mjs`) |
| `tube` | `tube([[0, 0, 0], [0, 4, 0], [3, 7, 0]], { radius: 0.5, sides: 8 })` | une barre ronde le long d'un chemin de points : barre courbée, aimant en U, ressort (les bonus, `power-up.mjs`) |
| `repeat` | `repeat(10, (i) => box({ … at: [0, i * 3, 0] }))` | répéter une forme (étages, fenêtres) |
| `merge` | `merge(a, b, c)` | assembler les morceaux en un seul modèle |

Options de couleur : `color` peint les côtés, `top` et `bottom` le dessus et le
dessous (`false` pour ne pas les dessiner ; le dessous ne l'est pas par défaut, car
on ne le voit jamais). Chaque morceau se déplace avec `.translate([x, y, z])`, se
tourne avec `.rotateY(angle)`.

Pour un avion, `fighter-jet.mjs` (fuselage en sections, ailes, dérives) ; pour une tour, `cimes-tower.mjs` (étages en retrait, bandes de fenêtres, couronne)
est un bon exemple à recopier ; pour un obstacle, `cimes-tank.mjs` (château d'eau).

## 9. Avant de committer

```sh
just assets      # deux fois de suite : `git status` ne doit rien montrer de nouveau la seconde fois
just test        # tests du jeu et des outils
git add tools/assets assets assets-src
```

Les fichiers de `assets/` font partie du commit : ce sont eux que le jeu télécharge.
