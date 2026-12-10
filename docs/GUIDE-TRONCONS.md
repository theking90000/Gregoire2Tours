# Guide : écrire des tronçons du monde

Ce guide explique comment écrire, vérifier et regarder les **tronçons** du monde : les
petits morceaux de parcours écrits à la main que le jeu assemble selon une seed
(chantier [C07](chantiers/C07-monde.md)). Il sert à Claude comme à un humain, pour
ajouter un lot, retoucher un tronçon ou comprendre une alerte. Comptez quelques
minutes pour retoucher un tronçon, une heure pour un lot de dix.

Le détail des choix (pourquoi ces hauteurs, ces classes, ce validateur) est dans la
fiche C07, sections A (gameplay) et B (technique), et dans ses « Interfaces ».

## 1. En bref

| Je veux… | Je fais… |
|---|---|
| voir tous les tronçons | `just gallery`, puis `/segments.html` |
| retoucher un tronçon | modifier sa grille dans `tools/world/segments/lot-01.mjs` |
| ajouter un lot | un nouveau fichier `tools/world/segments/lot-03.mjs` (§5) |
| ajouter un type d'obstacle (une lettre) | la recette du §11 |
| ajouter un motif | une entrée dans `tools/world/motifs.mjs` (§3) |
| vérifier et mesurer | `just segments` (aucune alerte, aucune seed bloquée) |
| jouer un tronçon en vrai | `just dev --segment=<id>` (le tronçon en boucle), ou une seed qui le contient : `just dev --seed=…` (§8) |

Où sont les choses :

- `tools/world/segments/` : **les lots**, un fichier par lot (`export const LOT = [...]`).
- `tools/world/motifs.mjs` : les **motifs**, les briques des tronçons.
- `tools/world/grid.mjs` : la lecture d'une grille et les variantes.
- `assets/world/segments.json` : ce que le jeu lit. **Ne jamais le modifier à la
  main** : `just segments` le réécrit (un test vérifie qu'il est à jour).
- `build/world/segments-report.json` : le rapport du validateur (mesures, alertes,
  chemins), lu par la galerie ; pas livré avec le jeu.

## 2. Lire et écrire une grille

Une grille se lit comme l'écran du joueur : **l'avion arrive par le bas**. Trois
colonnes : G (gauche), C (centre), D (droite). Chaque ligne est une **rangée** :

```
+1.2  .A .A ..   ← deux mâts : sauter, ou aller à droite
+1.2  .. .h ..   ← la charge : sauter, ou changer de couloir
+0.9  ## .. ##   ← la porte
```

- En tête de rangée, l'**écart avec la rangée du dessous, en secondes** (pour la
  première, depuis l'entrée du tronçon). Le jeu le convertit en mètres à la vitesse
  du moment : le même tronçon reste jouable à 150 comme à 275 m/s.
- Après `←`, une note libre (ignorée par le jeu, utile à la relecture).
- Une case fait **deux caractères** : le **sol**, puis l'**objet**.

| Sol | Sens |
|---|---|
| `.` | le plancher : l'altitude de vol, le vide dessous |
| `=` | un toit (+44 m) : un immeuble allongé où l'on roule |
| `/` | une rampe : l'avant d'un immeuble allongé, 180 m de pente jusqu'au toit |
| `1` `2` `3` | les marches d'un escalier (+11, +22, +33 m), toujours `1`, `2`, `3` puis un toit |
| `#` | une tour-obstacle : s'écrit `##`, bloque tout le couloir |

| Objet | Sens | Esquive |
|---|---|---|
| `.` | rien | |
| `A` | mât (tour télécom), sur le plancher ou un toit | sauter ; retomber dessus = se poser |
| `W` | château d'eau, sur un toit seulement | sauter ; retomber dessus = se poser |
| `H` | hélicoptère seul (trop haut pour être sauté) | se baisser, ou changer de couloir |
| `h` | hélicoptère porteur (sa charge à hauteur de vol) | sauter, ou changer de couloir |
| `G` | flèche de grue, depuis un couloir extérieur (une ou deux cases `G` côte à côte) | se baisser, ou changer de couloir |
| `P` | passerelle (C08), depuis un couloir extérieur : une, deux ou trois cases `P` côte à côte, à une même hauteur ; sur un seul couloir, le jeu met parfois une enseigne ou une nacelle à la place (même rôle, même boîte) | se baisser (trop haute pour être sautée : dessus au niveau d'un toit) ; sur trois couloirs, **se baisser obligatoirement** |
| `s` | échafaudage bas (C08), depuis un couloir extérieur comme `P` : de +2 à +14,5 m | sauter ; sur trois couloirs, **sauter obligatoirement** |
| `S` | échafaudage haut (C08), depuis un couloir extérieur comme `P` : de +14,5 à +44 m | se baisser (trop haut pour être sauté) ; sur trois couloirs, **se baisser obligatoirement** |
| `J` | flèche haute (C08), depuis un couloir extérieur comme `G` (une ou deux cases `J`) : de +30 à +52 m | **rien** : on passe dessous en roulant ; un saut dessous la heurte. Pour interdire de sauter un mât, l'encadrer de deux flèches hautes à 0,35 s (motif `high-jib-masts`) : une seule ne suffit pas |

Exemples : `..` vide ; `.A` mât sur le plancher ; `=H` hélico au-dessus d'un toit ;
`==` toit nu. Un `==` qui suit un `..` dans le même couloir commence un immeuble
**sans rampe** : sa face avant est un mur. Un troisième caractère est réservé aux
pièces (C11) : `==o`.

**Hauteurs à garder en tête** (centre de l'avion, boîte de C06) :

- Au sommet d'un saut depuis le plancher, le ventre est à 38,5 m : **sous** le toit
  (44 m). On ne monte jamais sur un toit d'un saut depuis le plancher, ni de face ni
  de côté.
- On monte sur un toit par la **rampe** (`/`, par son pied seulement : ses flancs
  sont des murs), par l'**escalier** (`1 2 3`, mêmes flancs), ou par un saut depuis un
  **appui** : posé sur un mât (+20 m) ou un château d'eau (+22 m), le saut monte le
  ventre à 47 ou 49 m.
- Quitter un toit fait tomber l'avion en 0,64 s jusqu'au plancher.

## 3. Les motifs

Un **motif** est un petit enchaînement nommé (une à trois rangées) : la porte
(`gate`), le slalom (`slalom`), le zigzag (`zigzag`), la barrière (`barrier`), sous
les hélicos (`helicopters`), la vague (`wave`), haut ou bas (`high-low`), l'hélico
porteur (`carrier`), la montée (`climb`), l'escalier (`stairs`), la route des toits
(`roofs`), le plongeon (`dive`), la marche haute ou l'appui (`high-step`), la fourche
(`fork`), la respiration (`breather`), la flèche de grue (`crane`), la passerelle (`skybridge`, C08), l'échafaudage bas (`low-scaffold`, C08),
l'échafaudage haut (`high-scaffold`, C08), la flèche haute (`high-jib`, C08), les mâts
sous les flèches (`high-jib-masts`, C08). Ils sont décrits
dans la fiche C07 (A4) (ceux de C08 dans sa fiche) et rangés dans `tools/world/motifs.mjs`, chacun avec sa grille,
la manœuvre attendue, sa classe de réaction et sa difficulté.

Un tronçon cite les motifs qu'il utilise (`motifs: ["gate", "carrier"]`) : la galerie
et le rapport comptent ainsi la variété d'un lot. Pour un nouveau motif : une entrée
dans `motifs.mjs` (identifiant en anglais, titre en français), et sa ligne dans la
fiche C07 (A4) ; le test `every motif of A4 is written in the notation` vérifie sa
grille, et le test C++ `each motif has a way through` peut en recevoir une copie.

## 4. Les règles d'un bon tronçon

Détail dans la fiche C07 (A5) ; en pratique :

1. **Toujours une sortie** : jamais `## ## ##`, jamais un obstacle à sauter juste
   sous un autre qui empêche le saut. Le validateur le prouve.
2. **Des écarts en temps de réaction**, selon la classe déclarée (`tr`) :

   | Classe | `tr` | Usage |
   |---|---|---|
   | `wide` (large) | 1,0 s | un choix de route à lire, début de partie |
   | `normal` | 0,7 s | le cas courant |
   | `tight` (serré) | 0,5 s | la deuxième manœuvre d'un enchaînement connu |
   | `reflex` (réflexe) | 0,35 s | la suite d'un geste déjà engagé ; jamais en dessous |

   Durées des manœuvres : un couloir 0,2 s, deux couloirs 0,3 s, saut 0,84 s, baissé
   0,62 s (prolongé tant qu'un obstacle est au-dessus), chute d'un toit 0,64 s.
3. **Un changement de couloir forcé** laisse une fenêtre d'au moins 0,5 s, et 0,7 s
   juste après un autre (gauche-droite-gauche entre des mâts). La longueur de l'avion
   (43 m) et la profondeur des obstacles mangent une bonne part de l'écart : deux
   rangées de mâts à 0,9 s ne laissent que 0,5 s à 150 m/s. Compter plutôt 1,1 à
   1,15 s entre deux changements forcés.
4. **Pas de piège invisible** : rien dans la zone de chute d'un toit, pas d'obstacle
   obligatoire caché derrière une tour, pas de route qui se ferme sans laisser `tr`
   pour en sortir.
5. **Accès aux toits** : la rangée qui suit une rampe est au moins 1,2 s plus loin
   (la pente se monte en 1,2 s à 150 m/s) ; un escalier est toujours `1`, `2`, `3`,
   puis `==` dans le même couloir (0,5 s d'écart par marche dans le motif) ; rien sur une rampe ni sur une
   marche ; un château d'eau seulement sur un toit.
6. **Un toit atteint par un appui** est une route **bonus** (pièces, C11), jamais la
   seule sortie : laisser une route basse.
7. **De la variété** : au moins deux manœuvres différentes par tronçon, deux à cinq
   motifs (4 à 10 s), une idée en une phrase, de préférence **deux routes** (sûre ou
   payante).
8. **Finir ouvert** : la dernière rangée laisse au moins deux couloirs libres (les
   raccords sont plus faciles).
9. Limites lues par le jeu : écart d'au moins 0,35 s, au plus 16 rangées et 14 s.

La difficulté (1 à 5) d'un tronçon est celle de son motif le plus dur, +1 si deux
motifs serrés se suivent. L'intensité (`calm`, `steady`, `intense`) règle les
respirations autour de lui.

## 5. Écrire un lot

Un lot est un fichier `tools/world/segments/lot-NN.mjs` (tous les fichiers du dossier
sont lus, dans l'ordre de leur nom) :

```js
export const LOT = [
  {
    id: "foothold-roofs",           // en anglais, minuscules et tirets, unique
    idea: "un mât au centre pour monter sur les toits d'un saut (l'appui), ou rester en bas à droite",
    motifs: ["high-step", "roofs"], // motifs de motifs.mjs
    difficulty: 3,                  // 1 (facile) à 5 (expert)
    intensity: "steady",            // calm | steady | intense
    reaction: "normal",             // la classe la plus serrée voulue : wide | normal | tight | reflex
    // variants: ["mirror"],        // facultatif (§6)
    grid: `
      +1.0  == == ..
      +1.2  =A == ..   ← sur les toits : un mât à gauche
      +0.6  == == ..   ← les toits G et C commencent : depuis le mât, sauter dessus
      +1.0  .. .A ..   ← un mât au centre : s'y poser (l'appui), ou passer à droite
    `,
  },
];
```

Méthode qui marche bien :

1. Partir d'une **idée** et de deux ou trois motifs ; dessiner la grille ; noter à
   droite de chaque rangée ce que fait le joueur.
2. `just segments --seeds 100` (rapide) : corriger les erreurs et alertes (§7).
3. Regarder la planche dans la galerie (§8) : le chemin trouvé est-il celui qu'on
   voulait ? La route bonus existe-t-elle ?
4. `just segments` (2 000 seeds, environ 3 min) avant le commit : aucune alerte,
   aucune seed bloquée.
5. Faire jouer l'utilisateur (§8) : c'est lui qui valide un lot.

## 6. Les variantes automatiques

`just segments` ajoute à chaque tronçon :

- son **miroir** G↔D (`id.mirror`) ;
- son **décalage** d'un couloir (`id.shift-left`, `id.shift-right`) quand un couloir
  extérieur est vide à toutes les rangées.

Une variante identique à un tronçon déjà là est ignorée (un tronçon symétrique n'a
pas de miroir) ; un tronçon écrit identique à un autre est une erreur.
`variants: ["mirror"]` (ou `[]`) limite les variantes d'un tronçon. Une variante a la
famille de sa base : l'assembleur ne les enchaîne pas de près.

## 7. Mesures et alertes

`just segments` écrit `assets/world/segments.json`, puis lance le validateur
(`tools/world-check`, le vrai vol du jeu) :

- **chaque tronçon seul**, à 150 et 275 m/s, avec sa classe : il doit passer ; le
  chemin trouvé est rejoué dans la vraie simulation ;
- avec chaque classe de la plus large à la plus serrée, **avec préavis** (le joueur
  ne répond à une rangée qu'une fois la précédente passée) : la **classe mesurée** est
  la plus large qui passe ;
- la **difficulté estimée** = 1 + 2 × manœuvres par seconde du chemin le plus simple
  (le moins de manœuvres, un saut de côté en compte deux) + 1 par classe plus serrée
  que normal ;
- les **fenêtres** des changements de couloir forcés ;
- puis **2 000 seeds** × 3 min de jeu, sur la courbe de vitesse.

| Alerte ou erreur | Que faire |
|---|---|
| `"id": row N: no way through at 150 m/s (lane G: …)` | aucun chemin : ouvrir un couloir, allonger un écart, ou changer d'obstacle ; la raison dit ce que chaque couloir a rencontré |
| `at 275 m/s, …` (rejeu) | le chemin trouvé ne passe pas dans la vraie simulation : signaler (c'est un écart entre validateur et jeu) |
| `needs a reaction class tighter than declared` | allonger les écarts, ou déclarer la classe plus serrée |
| `row N to N+1, lane X to Y: 0.45 s to change lanes …, under the tight class` | allonger l'écart entre ces deux rangées (≈ +0,1 s par 0,1 s manquant) |
| `estimated difficulty N far from declared M` | revoir la difficulté déclarée (ou le tronçon, s'il est plus dur que voulu) |
| deux tronçons presque identiques | changer l'un des deux, ou le supprimer (avec l'accord de l'utilisateur) |
| erreur de lecture (`row 2, lane C: …`) | la grille enfreint une règle de §4 (rampe trop courte, escalier incomplet, objet sur une rampe…) : le message dit laquelle |
| seed bloquée (`2000 seeds … (1 blocked, …)`, la seed est citée au-dessus) | un raccord entre deux tronçons coince : relancer avec la seed citée, regarder le rapport ; souvent une sortie trop fermée |

## 8. Regarder et jouer

**La planche** : `just gallery`, puis `http://localhost:5180/segments.html`
(l'adresse « Network » marche sur un téléphone du même Wi-Fi). Chaque tronçon vu de
dessus, avec ses cases, le chemin du validateur à 150 m/s (plus foncé en l'air), ses
mesures (classe, difficulté estimée, fenêtres) et ses alertes. Un clic l'ouvre en 3D
avec les vrais modèles, l'avion qui suit le chemin (curseur ou « Lecture »), les
boîtes de collision et le décor. L'onglet « Seeds » montre la première minute de trois
seeds assemblées par le jeu. Modifier un lot relance `just segments --seeds 100` et
recharge la page.

**En jeu** : le rapport (`build/world/segments-report.json`, section `seeds.samples`)
dit quels tronçons tombent à quelle distance pour les seeds 1 à 3. Puis :

```sh
just dev --seed=2 --start-km=8.8 --invincible   # natif ; sans --invincible pour de vrai
just web                                        # navigateur : ?seed=2&start_km=8.8
```

Sans `--seed`, la seed de la partie est écrite au journal (`--seed=0x…` pour la
rejouer).

## 9. Commandes

| Commande | Effet |
|---|---|
| `just segments [--seeds N]` | construit `segments.json` depuis les lots, puis le validateur (tronçons + N seeds, 2 000 par défaut) |
| `just world-check [options]` | le validateur seul : `--seeds N`, `--seconds S`, `--segments chemin`, `--threads T` |
| `just gallery` | la galerie, dont la planche des tronçons |
| `just test` | tests C++ (dont chaque motif et chaque tronçon de base), tests JS des lots, validateur sur 100 seeds |
| `just dev --seed=… --start-km=… --invincible` | jouer une seed donnée, à partir d'une distance |

## 10. Pièges

- **Ne pas écrire `segments.json` à la main** ; après avoir touché un lot, relancer
  `just segments` (un test échoue sinon).
- **Le nez et la queue de l'avion comptent** : un écart de 0,9 s entre deux rangées de
  mâts ne laisse que 0,5 s pour changer de couloir. Se fier à la fenêtre mesurée, pas
  à l'écart écrit.
- **Un toit ne se prend pas d'un saut depuis le plancher**, ni de côté : un tronçon qui
  compte dessus est refusé ou ne trouve qu'un autre chemin. Pour un toit d'accès
  rapide, poser un mât devant (l'appui) et garder une route basse.
- **Rampes et escaliers ne se prennent que par l'avant** : se décaler dessus depuis le
  plancher donne un heurt de côté.
- **Le chemin du validateur est le plus simple, pas le seul** : une route bonus
  n'apparaît pas forcément sur la planche ; la vérifier en jeu ou par un test.
- **Le préavis est une mesure, pas une règle de faisabilité** : un tronçon peut passer
  en « large » sans préavis et mesurer « normal » avec. C'est la classe mesurée qui
  compte pour l'alerte.
- **Les variantes doublent le nombre** : un tronçon dur l'est aussi en miroir ;
  `variants: []` si un tronçon ne doit pas être retourné.
- **Identifiants en anglais**, textes (idée, notes, titres de motifs) en français
  (`AGENT.md` §5).
- **Un nouveau type d'obstacle** (une nouvelle lettre) n'est pas un tronçon : c'est un
  chantier (C08), avec sa règle dans le jeu, le validateur et la galerie (§11).
- **Ce qui vient du bord de la grille** (`G`, `P`, `s`, `S`, `J`) ne se décale pas d'un couloir :
  `.P .. ..` décalé donnerait `.. .P ..`, refusé. Ses tronçons ont
  `variants: ["mirror"]`.
- **Un obstacle mince n'interdit pas un saut à lui seul** (C08 T4) : un saut qui passe
  un mât retombe avant ce qui vient 0,35 s après (la fin d'un saut est basse). Pour
  interdire le saut, encadrer : une flèche haute 0,35 s avant, une 0,35 s après.
- **Le chemin du validateur commence parfois par un saut inutile** (« sauter, puis se
  baisser ») : il compte autant de manœuvres que d'autres ; la difficulté estimée
  peut en être gonflée d'un point.

## 11. Recette : ajouter un type d'obstacle

Écrite avec la passerelle (`P`, C08 T2), le type « pilote », suivie pour les
échafaudages (`s`, `S`, T3) et la flèche haute (`J`, T4) : la suivre pour les
suivants. Un type = un seul rôle (sauter, se baisser, changer de couloir, ou passer
dessous sans rien faire comme `J`), une flèche d'esquive dessus (`dodgeArrow`, fiche
C08, décision 11 : en relief sur la surface de l'obstacle, jamais sur une plaque
ajoutée, jamais coplanaire avec une autre face ; pas sur les grues `G` et `J`,
décisions 12 et 13), des hauteurs tirées de `tools/assets/cimes.mjs` (jamais
recopiées).

**Avant de dessiner** : l'envergure de l'avion (46,4 m) dépasse un couloir (46 m) ;
rien de visible ne doit se tenir entre deux couloirs là où passent les ailes (un
poteau entre deux couloirs serait traversé par les ailes de l'avion qui se baisse ou
roule à côté). Un objet sur une partie des couloirs part donc du bord de la grille et
s'arrête à 1 m du couloir suivant, tenu par-dessus (haubans) ou par-dessous (étais
sous le plancher de vol), selon l'endroit où l'avion ne passe jamais.

**Régler une hauteur** : la boîte de l'avion est indulgente (dessus à +17,4 m en
roulant) mais sa dérive monte à +25,8 m : un plafond se règle sur le modèle, pas sur
la boîte. Un obstacle qu'on ne doit pas sauter par-dessus a son dessus au-dessus du
ventre au sommet d'un saut, même depuis un appui (49 m). Mesurer les cas limites
avec le validateur (`just segments --seeds 100`) et en vol (`world_tests.cpp`).

**1. Le modèle** (guide [`GUIDE-MODELES.md`](GUIDE-MODELES.md)) :

- une famille `tools/assets/families/<famille>.mjs` (`DEFAULTS`, `build`, et
  `collision(params)` qui rend ses boîtes recentrées, `recentredBoxes`), ou un
  réglage d'une famille qui existe quand le type en est une variante (`high: true`
  de `cimes-scaffold` pour `S`, de `cimes-crane` pour `J`, sans changer le modèle
  déjà validé : vérifier que ses `.glb` restent identiques) ; la flèche
  `dodgeArrow` en relief sur sa face tournée vers l'avion (jamais sur une plaque
  ajoutée, jamais coplanaire avec une autre face) ;
- l'inscrire dans `families/index.mjs` ; l'entrée dans `tools/assets/models.mjs`
  (`collision: <famille>Collision(params)` par variante) ; si le modèle sort des
  limites de sa catégorie, les justifier dans `LIMITS` (`model-list.mjs`) ;
- s'il sort du brouillard (base à la coupe), ajouter sa famille à `FROM_THE_CUT`
  (`tools/gallery/main.js`) ;
- `just assets`, puis la galerie.

**2. La lettre** (lecture JS et C++) :

- `tools/world/grid.mjs` : la lettre dans `THINGS` ;
- `game/world/include/g2t/world/segment.hpp` : une valeur de `world::Thing` ;
  `game/world/src/segment.cpp` : `parse_cell`, `notation`, et sa règle de lecture
  s'il en a une (où il peut être, sur combien de couloirs : `lane_problem` pour une
  case, `row_problem` pour une rangée ; exemple : `check_from_side` pour `G`, `P`,
  `s` et `S`, où un type venu du bord n'a qu'une entrée `FromSide` à ajouter).

**3. Dans le monde** :

- `game/world/include/g2t/world/world.hpp` : une valeur de `PieceKind`, son
  identifiant dans `models::` ;
- `game/world/src/world.cpp` : son placement dans `World::lay_out_row` (`add_obstacle`
  pour un objet d'une case ; une fonction à part s'il couvre plusieurs couloirs, comme
  `add_skybridge`, ou celle d'un type voisin, comme `add_crane` pour `G` et `J`) ;
  les tailles et positions lues dans ses boîtes (`ShapeTable`), au constructeur,
  jamais recopiées ;
- `game/world/src/feasibility.cpp` : son nom dans `what(PieceKind)` (les messages du
  validateur) ; `tools/world-check/main.cpp` : son identifiant dans `model_name` (le
  rapport et la galerie).

La règle de jeu vient de ses boîtes : la simulation et le validateur s'en servent tels
quels (collision, baissé prolongé sous ce qui est au-dessus : `sim::Overhead`). Un
rôle nouveau (autre que sauter, se baisser, éviter) demanderait plus : ce n'est pas
cette recette.

**4. La galerie** :

- planche (`tools/gallery/segments.js`) : sa couleur dans `COLORS`, sa ligne dans
  `LEGEND`, son dessin dans la grille ;
- carte de modèle : sa famille dans `FROM_THE_CUT` (`tools/gallery/main.js`) s'il
  sort du brouillard ;
- vue des cimes (`tools/gallery/cimes.js`) : son placement (comme le jeu) et une
  rangée dans `RUN` ; ses identifiants dans `IDS` ;
- vue couloirs (`tools/gallery/lanes.js`) : une entrée de `SECTION`.

**5. Les tronçons** : un motif dans `tools/world/motifs.mjs` (et dans la fiche du
chantier), un tronçon d'essai et deux à quatre tronçons dans un nouveau lot
(`tools/world/segments/lot-NN.mjs`) ; `just segments --seeds 100` pendant l'écriture,
`just segments` avant le commit (aucune alerte, aucune seed bloquée). Le tronçon
d'essai se joue avec `just dev --segment=<id>` (`--draw=collision` pour voir les
boîtes, `--screenshot=… --after=3` pour une image).

**6. Les tests** :

- `tests/world/segment_tests.cpp` : la lettre lue et écrite, ses erreurs de lecture ;
- `tests/world/world_tests.cpp` : où le monde le pose (boîte, couloirs, hauteurs) et
  son esquive en vol (le saut échoue, le baissé passe, ou l'inverse) ;
- `tests/world/feasibility_tests.cpp` : son motif dans « each motif has a way
  through », et ce que le validateur exige ;
- `tests/view/collision_shapes_tests.cpp` : ses modèles dans le catalogue du jeu ;
- `just test` (tests JS compris : `segments.json` à jour), `just fmt-check`,
  `just lint`.

**7. La documentation** : sa ligne dans le tableau des objets (§2), son motif (§3),
« Interfaces » de la fiche du chantier.

