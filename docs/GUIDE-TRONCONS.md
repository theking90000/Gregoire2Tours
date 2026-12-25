# Guide : écrire des tronçons du monde

Ce guide explique comment écrire, vérifier et regarder les **tronçons** du monde : les
petits morceaux de parcours écrits à la main que le jeu assemble selon une seed
(chantier [C07](chantiers/C07-monde.md)). Il sert à Claude comme à un humain, pour
ajouter un lot, retoucher un tronçon ou comprendre une alerte. Comptez quelques
minutes pour retoucher un tronçon, une heure pour un lot de dix.

Le détail des choix (pourquoi ces hauteurs, ces classes, ce validateur) est dans la
fiche C07, sections A (gameplay) et B (technique), et dans ses « Interfaces » ; ceux
des obstacles ajoutés ensuite (`P`, `s`, `S`, les flèches d'esquive) dans la fiche
[C08](chantiers/C08-obstacles.md).

## 1. En bref

| Je veux… | Je fais… |
|---|---|
| voir tous les tronçons | `just gallery`, puis `/segments.html` |
| retoucher un tronçon | modifier sa grille dans son lot, `tools/world/segments/lot-NN.mjs` (lots 01 à 09) |
| ajouter un lot | le prochain numéro libre dans `tools/world/segments/` (§5) |
| ajouter un type d'obstacle (une lettre) | la recette du §11 |
| ajouter un motif | une entrée dans `tools/world/motifs.mjs` (§3) |
| vérifier et mesurer | `just segments` (aucune alerte, aucune seed bloquée) |
| jouer un tronçon en vrai | `just dev --segment=<id>` (le tronçon en boucle), ou une seed qui le contient : `just dev --seed=…` (§8) ; à un moment de la partie : `--start-time=300` |
| savoir quand le jeu le sortira | §12 (difficulté, intensité, types, présentations, tempo) ; régler la courbe : [`GUIDE-DIFFICULTE.md`](GUIDE-DIFFICULTE.md) |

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
| `<` / `>` | hélicoptère qui glisse à gauche / à droite en 2 s | se baisser ou quitter le couloir d’arrivée |
| `[` / `]` | même trajet en dérive lente, 3,2 s | même esquive |
| `h` | hélicoptère porteur (sa charge à hauteur de vol) | sauter, ou changer de couloir |
| `G` | flèche de grue, depuis un couloir extérieur (une ou deux cases `G` côte à côte) | se baisser, ou changer de couloir |
| `P` | passerelle (C08), depuis un couloir extérieur : une, deux ou trois cases `P` côte à côte, à une même hauteur ; sur un seul couloir, le jeu met parfois une enseigne ou une nacelle à la place (même rôle, même boîte) | se baisser (trop haute pour être sautée : dessus au niveau d'un toit) ; sur trois couloirs, **se baisser obligatoirement** |
| `s` | échafaudage bas (C08), depuis un couloir extérieur comme `P` : de +2 à +14,5 m | sauter ; sur trois couloirs, **sauter obligatoirement** |
| `S` | échafaudage haut (C08), depuis un couloir extérieur comme `P` : de +14,5 à +44 m | se baisser (trop haut pour être sauté) ; sur trois couloirs, **se baisser obligatoirement** |

**Ce qui vient du bord de la grille** (`G`, `P`, `s`, `S`) : des cases côte à côte
depuis un couloir extérieur (`G` : une ou deux ; `P`, `s`, `S` : une à trois), sur une
même surface ; `.. .P ..` seul est refusé. Un `s` et un `S` peuvent partager une
rangée (`.s .. .S`).

**Les hélicoptères mobiles** ([C24](chantiers/C24-socle-decors.md)) se
notent dans leur couloir **d’arrivée**, sur le plancher. Dans `.. .> ..`,
l’hélico part de gauche vers le centre. Dans `.. .[ ..`, il arrive au centre
depuis la droite. Le départ exige une case `..` libre, réservée à ce seul
mobile. Le miroir inverse aussi les signes. Le déplacement suit la distance
de vol, avec un feu pulsé du côté du mouvement. À vitesse nominale, il finit
0,5 s avant la rangée. Le validateur contrôle le trajet et rejoue le passage.
Voir [le lot 07](../tools/world/segments/lot-07.mjs) et essayer
`just dev --biome=essai --seed=41 --save=memory`.

**Le code visuel des esquives** (C08, décision 11) : l'obstacle montre lui-même
l'esquive par une grosse flèche cyan (rôle de couleur `dodge`) en relief sur sa face
tournée vers l'avion : **vers le bas** pour se baisser (`H`, `P`, `S`), **vers le
haut** pour sauter (`h`, `s`). Rien sur la grue `G` (choix de l'utilisateur : sa
forme suffit), ni sur les mâts, les châteaux d'eau et les tours. Un nouveau type a sa
flèche dès sa première version (§11).

Exemples : `..` vide ; `.A` mât sur le plancher ; `=H` hélico au-dessus d'un toit ;
`==` toit nu. Un `==` qui suit un `..` dans le même couloir commence un immeuble
**sans rampe** : sa face avant est un mur.

**Les pièces** (C11) : un troisième caractère `o` met des pièces dans la case
(`..o`, `==o`, `.Ao`, `.Po`). L'auteur n'écrit qu'un caractère ; le jeu en tire la
forme d'après ce que la case contient, pour que les pièces soient toujours sur un
vol que l'avion fait vraiment :

| Case | Forme des pièces |
|---|---|
| sol libre (`..o`, `==o`, `//o`, `1.o`…) | une **ligne** le long du couloir, à hauteur de vol, qui suit le sol (rampe, marches) jusqu'à la rangée suivante |
| obstacle à sauter (`.Ao`, `=Wo`, `.ho`, `.so`) | un **arc** qui suit le vrai saut (montée 0,34 s, descente 0,5 s), le milieu du saut au-dessus de l'obstacle, puis la ligne une fois retombé |
| obstacle sous lequel se baisser (`.Ho`, `.Go`, `.Po`, `.So`) | une **ligne basse**, à hauteur de l'avion baissé, de l'instant où il est baissé jusqu'à ce qu'il soit remonté derrière l'obstacle, puis la ligne |

Une pièce tous les 40 m (une grille fixe le long du bloc : plusieurs cases qui se
suivent font une seule file), mais **au moins 3 pièces sur un arc ou une ligne
basse** (plus rapprochées s'il le faut : deux pièces ne se lisent pas comme un saut), une pièce de 8 m centrée là où passe le centre de
l'avion qui la prend. `##o` est refusé (une tour bloque le couloir).

**Les bonus** (C25) : un troisième caractère `*` marque l'**emplacement possible**
d'un bonus (`..*`, `==*`, `//*`), seulement dans une case libre (rien dessus : `.A*`
est refusé) ; une case porte des pièces ou un bonus, pas les deux. Le jeu n'en
**allume** qu'une partie, au fil de la partie (un premier vers 8 s de vol, puis un
toutes les 22 s environ, 9 fois sur 10 en moins de 32 s : `powerUps` dans
`assets/world/difficulty.json`, C25 T6), et tire
le bonus de la seed : un emplacement écrit ne garantit pas un bonus, mais un bonus
n'apparaît jamais ailleurs. Il se place au milieu du tronçon libre de la case : une
fois l'avion revenu au sol (après une chute, un saut), et 0,7 s avant la manœuvre
suivante du couloir (comme une ligne de pièces), à hauteur de vol.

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
l'échafaudage haut (`high-scaffold`, C08). Ils sont décrits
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

   Le validateur prouve qu'un passage **existe**, pas qu'il **paraît faisable** (leçon
   de C08 T4 : « grue, saut, grue » à 0,35 s, accepté mais injouable). Entre deux
   manœuvres **différentes** qui s'enchaînent, être généreux : 1,6 à 1,8 s d'un saut à
   un baissé, 1,5 s d'un baissé à un saut, 1,3 s entre deux baissés ou deux sauts ; le
   lot 4 tient ainsi en classe mesurée « large » partout.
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
9. **Finir sur une rangée pleine, jamais sur une rangée vide** (C09 T7) : le blanc
   après un tronçon est celui du **raccord**, que l'assembleur règle par la courbe
   (`breathScale` et `spacing` des paliers de `assets/world/difficulty.json`) : large
   au début, presque nul au plateau. Une rangée vide à la fin (`.. .. ..`) ajoutait
   un blanc fixe que la courbe ne pouvait pas réduire. La fin d'un toit n'a pas
   besoin de rangée vide non plus : le raccord prolonge le toit un instant, le
   termine, et place le tronçon suivant après la chute (rien dans la zone de chute).
   `just segments` refuse une dernière rangée vide.
10. Limites lues par le jeu : écart d'au moins 0,35 s, au plus 16 rangées et 14 s.
11. **Les pièces montrent une route, elles ne piègent jamais** (C11) : dans les
    respirations (un tronçon `calm`, une rampe pour le plaisir) et sur les routes
    bonus (un toit par un appui, le couloir du saut plutôt que celui de l'esquive).
    Le jeu s'en charge, l'auteur le sait : **pas de pièces juste avant un obstacle à
    éviter** (une ligne s'arrête 0,7 s avant la manœuvre suivante du couloir, sauf si
    les cases suivantes ont aussi des pièces et qu'on peut sauter ou se baisser : la
    file continue alors en arc ou en ligne basse) ; pas de pièces qui mènent dans une
    tour ou contre la face d'un toit (la ligne s'arrête avant) ; pas d'arc ni de
    ligne basse là où l'avion est encore en l'air (chute d'un toit, saut précédent).
    Mettre des pièces dans une case ne change rien au tronçon : `just segments`
    vérifie qu'elles restent attrapables (§7). **Une file par route, au plus 2 ou 3
    par tronçon** (C11 T5, ajusté par l'utilisateur) : là où le tronçon offre deux
    routes, une file sur chacune, pour que le choix soit récompensé (le sol et le
    toit, un passage bas et un saut, deux couloirs). Chaque file dans son couloir
    (jamais deux files l'une derrière l'autre vues de derrière), et chacune mène à un
    passage libre. Un tronçon symétrique garde des pièces symétriques (sinon son
    miroir devient un tronçon de plus). Environ trois familles sur quatre en ont ;
    pas les tronçons `intense` de tours ni les vagues pleine largeur : les pièces
    restent une récompense. Une file de moins de 3 pièces ne vaut rien : la retirer.
    Ne pas mettre d'`o` dans un couloir extérieur vide de bout en bout : il
    supprimerait la variante décalée (`shift`, qui ne prend que les cases `..`).

12. **Les bonus attendent sur une route sûre** (C25) : un `*` dans une respiration,
    un couloir libre ou une route bonus, **jamais juste avant un passage difficile**
    (il cacherait l'obstacle : un bonus fait 10 m), de préférence après l'obstacle
    d'une rangée, sur le couloir qui l'évite. Un seul par tronçon, dans les tronçons
    `calm` et `steady` (pas les `intense`), et **dans tous ceux qui ont une case libre
    sûre** (C25 T6 : le plus souvent la dernière rangée, sur le couloir de sortie) :
    plus il y en a, moins l'attente est longue entre deux bonus (le rapport de
    `world-check` donne le premier, l'écart moyen, 9 sur 10, 99 sur 100 et le pire).
    Exception : un tronçon symétrique en reçoit un de chaque côté, à la même rangée
    (`stairs-roofs`), pour rester symétrique (sinon son miroir devient un tronçon de
    plus) ; un seul des deux est allumé. Comme pour les pièces :
    pas de `*` dans un couloir extérieur vide de bout en bout (il supprimerait la
    variante décalée ; `just segments` affiche le nombre de tronçons, à comparer).
    `just segments` vérifie que chaque emplacement est attrapable (§7).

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
    // lead: 0.8,                   // facultatif (§7) : le premier écart le plus court au plateau
    grid: `
      +1.0  == == ..
      +1.2  =A == ..   ← sur les toits : un mât à gauche
      +0.6  == == ..   ← les toits G et C commencent : depuis le mât, sauter dessus
      +1.0  .. .A ..   ← un mât au centre : s'y poser (l'appui), ou passer à droite
    `,
  },
];
```

Pour réutiliser une grille dans plusieurs décors, ajouter par exemple
`biomes: ["cimes", "port"]` sur sa famille. Ses variantes suivent cette liste.
Sans le champ `biomes`, le lot cible les cimes. Les rôles restent ceux du §2 et
le champ `pieces` de chaque décor fournit ses modèles. Le
[lot 08](../tools/world/segments/lot-08.mjs) montre les grilles propres au port.
Le [lot 09](../tools/world/segments/lot-09.mjs) espace les rangées en
campagne et utilise `[` et `]` pour les montgolfières à dérive lente.
Le [lot 10](../tools/world/segments/lot-10.mjs) reprend cette dérive pour les
mouettes de la côte et alterne passages sous les arches et montées sur la falaise.
Pour un départ imposé par `opening`, respecter les types disponibles au premier
palier. Un tronçon simple qui introduit un seul type nouveau déjà débloqué
compte comme sa présentation (§12).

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
- **chaque paire** de tronçons (l'un puis l'autre, dans les deux ordres) aux deux
  vitesses, au raccord le plus serré de la courbe (tempo, respirations, `spacing`,
  sans hasard) : un chemin doit exister (`BLOCKED pair a then b`) ;
- puis **2 000 seeds** × 3 min de jeu, sur la courbe de vitesse et de difficulté
  (`--start-time 300` : depuis le plateau) ;
- enfin le **rapport de progression** (C09), minute par minute sur 8 min.

Le validateur rejoue chaque grille avec chaque jeu distinct de modèles
applicable, y compris les ouvertures des décors d’essai. Il refuse une grille
qu’aucun décor ne peut tirer. Une paire est vérifiée avec chaque jeu de
modèles commun. Si elle relie deux décors sans modèles communs, le validateur
teste aussi le raccord direct dans les deux habillages. En partie, la transition
calme sépare ces tronçons. Les graines vérifient ce passage réel. La galerie
montre un exemple par grille et regroupe les alertes des autres décors.

Les **pièces** (C11) sont vérifiées partout (chaque tronçon aux deux vitesses, chaque
seed) : chaque file de pièces est volée par le vrai vol, seul dans son couloir,
comme ses formes le disent (roulé, saut au pied de l'arc, baissé avant la ligne
basse) ; il doit ne rien toucher et prendre toutes les pièces avec le volume de
capture des règles. Le rapport donne leur nombre (`coins`, `coinRuns`) et, pour la
planche, la position de chacune (`layout.coins` : x, y, z, forme).

Les **bonus** (C25) aussi : chaque emplacement `*`, allumé ou non, est volé comme
une pièce d'une ligne (roulé dans son couloir, rien touché jusqu'à 0,7 s après) ; un
emplacement sans place dans sa case (manœuvre trop proche) est un problème. Le
rapport donne leur nombre (`powerUps`) et, sur les seeds, ceux allumés, le premier en
moyenne, l'écart moyen entre deux, le plus court et le plus long, l'écart que 9 et
99 écarts sur 100 ne dépassent pas, et la seed et l'instant du plus long
(`seeds.powerUps` : `meanFirst`, `meanGap`, `leastGap`, `mostGap`, `gap90`, `gap99`,
`mostGapSeed`, `mostGapAt` ; et une ligne `power-ups:` à la fin de la sortie).

Pour essayer vite : `just world-check --pairs 0 --seconds 1` (≈ 2 s) donne les
alertes des tronçons et la progression, sans paires ni seeds.

| Alerte ou erreur | Que faire |
|---|---|
| `"id": row N: no way through at 150 m/s (lane G: …)` | aucun chemin : ouvrir un couloir, allonger un écart, ou changer d'obstacle ; la raison dit ce que chaque couloir a rencontré |
| `at 275 m/s, …` (rejeu) | le chemin trouvé ne passe pas dans la vraie simulation : signaler (c'est un écart entre validateur et jeu) |
| `needs a reaction class tighter than declared` | allonger les écarts, ou déclarer la classe plus serrée ; si c'est la **première rangée** qui coince au plateau (son premier écart y est ramené à la classe, C09 T7), donner au tronçon un `lead` : le premier écart le plus court qui garde sa classe (essayer par pas de 0,05 s depuis la classe ; `just world-check --pairs 0 --seconds 1` va vite) |
| `row N to N+1, lane X to Y: 0.45 s to change lanes …, under the tight class` | allonger l'écart entre ces deux rangées (≈ +0,1 s par 0,1 s manquant) |
| `estimated difficulty N far from declared M` | revoir la difficulté déclarée (ou le tronçon, s'il est plus dur que voulu) |
| deux tronçons presque identiques | changer l'un des deux, ou le supprimer (avec l'accord de l'utilisateur) |
| erreur de lecture (`row 2, lane C: …`) | la grille enfreint une règle de §4 (rampe trop courte, escalier incomplet, objet sur une rampe…) : le message dit laquelle |
| paire bloquée (`BLOCKED pair a then b at 275 m/s: the junction before "b": …`) | le raccord le plus serré entre ces deux tronçons coince : souvent une première rangée sans couloir libre juste après une fin difficile ; allonger le premier écart de `b`, ou lui donner un `lead` |
| `at 150 m/s, "id": row N, lane C: coins at Z m: its arc leads into a mast at Z' m` | une file de pièces mène dans quelque chose : signaler (le placement des pièces devrait l'éviter), ou retirer le `o` de la case |
| `… a coin of its line is out of reach (12.0 m over the plane)` | une pièce n'est pas prise par le vol qu'elle montre : signaler (écart entre le placement et le vol) |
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
  Méthode rapide (C08 T5) : un lot de **sonde** temporaire (`lot-99-probe.mjs`, à
  supprimer avant le commit) où l'on copie le tronçon en bouchant l'autre route par
  des tours `##` ; `just segments --seeds 1` dit si la route restante passe seule, et
  sa classe mesurée.
- **L'appui (mât puis toit) n'est pas trouvé par le validateur** : même seul (route
  basse bouchée), `high-step` et `foothold-roofs` sont refusés. La simulation le
  permet (test `from a mast, a jump reaches the roof…`), mais pour un premier saut
  calé à quelques centièmes près : un geste trop précis pour en faire une route. Ne
  pas écrire de nouveau tronçon qui compte dessus (constaté en C08 T5). Pourquoi si
  précis : posé de la queue seulement, l'avion ne reste sur le mât que jusqu'à ce que
  l'arrière de sa boîte en dépasse le bout (`Flight::land_on` et sa borne `until`, posée par `game/sim/src/collide.cpp`),
  puis il tombe, et le saut est refusé en l'air (`game/sim/src/flight.cpp`).
  L'utilisateur le juge jouable et **garde ce comportement** (pas de délai de grâce
  ni de saut mémorisé) ; les tronçons du lot 1 qui l'utilisent restent.
- **Le premier écart n'est pas sacré** (C09 T7) : au plateau, la courbe (`spacing`)
  ramène le premier écart d'un tronçon à sa classe (ou à son `lead`), sauf quand
  le tronçon d'avant finit sur un saut ou un baissé obligatoire **et** que la
  première rangée en demande un aussi (alors il reste tel qu'écrit, au tempo). Ne
  pas compter sur un premier écart long pour laisser souffler : c'est le rôle du
  raccord et des tronçons calmes. Les autres écarts ne bougent qu'avec le tempo.
- **Le préavis est une mesure, pas une règle de faisabilité** : un tronçon peut passer
  en « large » sans préavis et mesurer « normal » avec. C'est la classe mesurée qui
  compte pour l'alerte.
- **Les variantes doublent le nombre** : un tronçon dur l'est aussi en miroir ;
  `variants: []` si un tronçon ne doit pas être retourné.
- **Identifiants en anglais**, textes (idée, notes, titres de motifs) en français
  (`AGENT.md` §5).
- **Un nouveau type d'obstacle** (une nouvelle lettre) n'est pas un tronçon : c'est un
  chantier (C08), avec sa règle dans le jeu, le validateur et la galerie (§11).
- **Ce qui vient du bord de la grille** (`G`, `P`, `s`, `S`) ne se décale pas d'un couloir :
  `.P .. ..` décalé donnerait `.. .P ..`, refusé. Ses tronçons ont
  `variants: ["mirror"]`.
- **Le validateur prouve qu'un passage existe, pas qu'il paraît faisable** : la
  flèche haute `J` (C08 T4, un plafond pour interdire de sauter un mât, essai
  **abandonné** et retiré du dépôt) passait le validateur à 0,35 s d'écart et
  paraissait impossible en jeu. D'où les écarts généreux du §4. Autre leçon de cet
  essai : la dérive de l'avion (son aileron de queue) monte à 25,8 m, plus haut que
  le dessus de sa boîte (17,4 m) ; un plafond se règle sur le modèle visible, pas
  seulement sur la boîte.
- **Le chemin du validateur commence parfois par un saut inutile** (« sauter, puis se
  baisser ») : il compte autant de manœuvres que d'autres ; la difficulté estimée
  peut en être gonflée d'un point.
- **Une difficulté 4 ou 5 se mesure en densité** (C09 T6) : à classe mesurée
  normale, l'estimation vaut 3 à partir de 0,75 manœuvre par seconde du chemin le
  plus simple, et 4 à partir de 1,25 (l'alerte tombe à deux points d'écart). Avec les
  écarts généreux du §4, une difficulté 4 demande une manœuvre forcée à chaque rangée
  (slalom de tours coupé de rangées pleine largeur) ; une difficulté 5, un couloir
  **et** un saut ou un baissé à chaque rangée (un trou dans un mur de tours, avec un
  obstacle dedans), le plus souvent le même geste à 1,3 s. Une rangée qui laisse un
  couloir libre ne compte pas (le chemin le plus simple y reste), et les toits sont
  trop lents pour une difficulté 4 (rampe et chute sans manœuvre) : modèles dans
  `lot-06.mjs`.

## 11. Recette : ajouter un type d'obstacle

Écrite avec la passerelle (`P`, C08 T2), le type « pilote », suivie pour les
échafaudages (`s`, `S`, T3) : la suivre pour les suivants. Un type = un seul rôle
(sauter, se baisser ou changer de couloir), une flèche d'esquive dessus (`dodgeArrow`,
fiche C08, décision 11 : en relief sur la surface de l'obstacle, jamais sur une plaque
ajoutée, jamais coplanaire avec une autre face), des hauteurs tirées de
`tools/assets/cimes.mjs` (jamais recopiées).

**Avant de dessiner** : l'envergure de l'avion (46,4 m) dépasse un couloir (46 m) ;
rien de visible ne doit se tenir entre deux couloirs là où passent les ailes (un
poteau entre deux couloirs serait traversé par les ailes de l'avion qui se baisse ou
roule à côté). Un objet sur une partie des couloirs part donc du bord de la grille et
s'arrête à 1 m du couloir suivant, tenu par-dessus (haubans) ou par-dessous (étais
sous le plancher de vol), selon l'endroit où l'avion ne passe jamais.

**1. Le modèle** (guide [`GUIDE-MODELES.md`](GUIDE-MODELES.md)) :

- une famille `tools/assets/families/<famille>.mjs` (`DEFAULTS`, `build`, et
  `collision(params)` qui rend ses boîtes recentrées, `recentredBoxes`) ; la flèche
  `dodgeArrow` en relief sur sa face tournée vers l'avion (jamais sur une plaque
  ajoutée, jamais coplanaire avec une autre face) ;
- l'inscrire dans `families/index.mjs` ; l'entrée dans `tools/assets/models.mjs`
  (`collision: <famille>Collision(params)` par variante) ; si le modèle sort des
  limites de sa catégorie (`LIMITS`, `model-list.mjs` : un obstacle fait au plus
  200 m de large, ce qui suffit à la passerelle sur trois couloirs et ses deux
  noyaux, 175 m ; 2 000 triangles indicatifs), les justifier ;
- couleurs par rôle seulement (`tools/assets/modeling/palette.mjs`) ; un rôle nouveau
  s'y ajoute (exemple : `scaffold.net`, `scaffold.plank` en T3) ; la flèche est
  toujours `dodge` ;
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
  `add_skybridge`) ; les tailles et positions lues dans ses boîtes (`ShapeTable`), au
  constructeur, jamais recopiées ;
- `game/world/src/feasibility.cpp` : son nom dans `what(PieceKind)` (les messages du
  validateur). Le rapport et la galerie lisent les noms de modèles du catalogue.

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

**7. La documentation** : sa ligne dans le tableau des objets (§2), sa flèche dans
« le code visuel des esquives » (§2), son motif (§3), « Interfaces » de la fiche du
chantier.

## 12. Le tronçon dans la partie (C09)

Ce que le jeu lit d'un tronçon pour décider **quand** il sort (chantier
[C09](chantiers/C09-difficulte.md) ; la courbe elle-même :
[`GUIDE-DIFFICULTE.md`](GUIDE-DIFFICULTE.md)) :

- **`difficulty`** (1 à 5) : chaque palier de la courbe permet une plage (`[1, 2]` au
  départ, jusqu'à `[1,5, 5]` au plateau). Celle d'un tronçon est celle de son motif
  le plus dur (§4) ; `world-check` l'estime et alerte à deux points d'écart. Une
  difficulté 4 ou 5 se mesure en densité (§10).
- **`intensity`** : `calm` (les respirations : un tronçon calme revient au moins
  toutes les `calmEvery` secondes), `steady`, `intense` (permis selon le palier ;
  jamais trois de suite). Elle règle aussi la respiration avant et après lui.
- **Les types** (tour, mât, hélico…) se lisent dans la grille, rien à écrire ; un
  tronçon ne sort qu'une fois tous ses types débloqués par la courbe.
- **Une présentation** est un tronçon où le type débloqué apparaît pour la première
  fois de la partie : **un seul type nouveau** dans le tronçon, **pas intense**, de
  **difficulté 2 au plus** (`mostDifficult`). Le jeu la tire parmi toutes celles qui
  conviennent. Pour en écrire une : ce type seul, sur un couloir ou deux, classe
  large, calme (modèles : `lot-05.mjs`). La tour et le mât ne sont jamais présentés.
- **Le tempo** multiplie tous les écarts (× 1,15 au départ, × 0,9 au plateau), sans
  jamais descendre sous la classe du tronçon (`reaction`) : vérifié par
  `world-check` au plus serré et au plus lâche. Écrire les écarts pour le tempo 1.
- **Le premier écart** est en plus rapproché au plateau (`spacing`), jusqu'à la
  classe, ou jusqu'à **`lead`** si le tronçon le donne : le premier écart le plus
  court qui garde sa classe (§5, §7). Il n'est pas rapproché quand le tronçon d'avant
  finit sur un saut ou un baissé obligatoire et que la première rangée en demande un
  aussi (§10).
- **Le blanc entre deux tronçons** est celui du raccord, réglé par la courbe : un
  tronçon ne finit jamais sur une rangée vide (§4, règle 9).
