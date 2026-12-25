# Guide : régler la difficulté

Que changer pour quel effet, dans la courbe de difficulté du jeu (C09). Tout se règle
dans **un seul fichier**, `assets/world/difficulty.json`, lu par le jeu et par le
validateur ; aucune recompilation. Le détail des clés et de leurs bornes est dans la
fiche [`docs/chantiers/C09-difficulte.md`](chantiers/C09-difficulte.md), section
« En bref » ; l'écriture des tronçons, dans [`GUIDE-TRONCONS.md`](GUIDE-TRONCONS.md).

## 1. En bref

- La partie avance en **secondes de vol**. Une liste de **paliers** (`tiers`) dit, à
  chaque moment, ce qui est permis ; entre deux paliers, chaque valeur va **en ligne
  droite**. Deux paliers au même moment font une marche.
- La vitesse plafonne vite (275 m/s en 2 min) ; la difficulté de la suite vient
  surtout des **écarts** : `tempo` (les écarts des rangées), `breathScale` (le blanc
  entre deux tronçons), `spacing` (à quel point les tronçons se suivent).
- Aucun réglage ne fait passer un écart **sous la classe de réaction** d'un tronçon
  (1,0 / 0,7 / 0,5 / 0,35 s) : c'est la règle d'équité. Pour aller plus serré, il
  faut d'autres tronçons, pas une autre courbe.
- **On juge en jouant** : le rapport mesure, il ne dit pas si c'est amusant. Préférer
  un peu facile à injuste (leçon de C08).

## 2. Mesurer avant, mesurer après

```sh
cp assets/world/difficulty.json build/difficulty-essai.json   # essayer sans toucher au jeu
# … modifier build/difficulty-essai.json …
just world-check --pairs 0 --seconds 1 --difficulty build/difficulty-essai.json   # ≈ 2 s
just world-check --difficulty build/difficulty-essai.json                         # complet, ≈ 3 min
```

L'essai rapide donne les **alertes** des tronçons et le **rapport de progression**
(2 000 parties × 8 min, minute par minute). Colonnes utiles :

| Colonne | Ce qu'elle dit |
|---|---|
| `tempo`, `hardest` | tempo et difficulté permise moyens de la minute |
| `segs` | tronçons par minute |
| `d1` … `d5`, `calm stdy ints` | part de chaque difficulté et intensité |
| `breath (least)` | écart moyen (et le plus court) entre la dernière rangée d'un tronçon et la première du suivant : le « blanc » ressenti |
| `full-width` | rangées sans couloir libre par minute (manœuvres obligatoires) |
| `families`, `repeat` | variété : familles distinctes, la plus répétée |
| `shown` | présentations par minute |

Puis la première apparition de chaque type, `longest without a calm segment`, et
au plateau les familles les plus vues. Le complet ajoute les **paires** (chaque
tronçon suivi de chaque autre, au raccord le plus serré) et **2 000 seeds × 3 min**
jouées par le validateur ; ajouter `--start-time 300` pour les seeds du plateau.

Quand c'est bon : copier l'essai dans `assets/world/difficulty.json`, relancer
`just world-check` et `just world-check --start-time 300` (**0 alerte nouvelle,
0 paire et 0 seed bloquées**), noter la nouvelle **empreinte des mondes** (`worlds
fingerprint`, en tête du rapport : elle change dès qu'un monde change), puis jouer :

```sh
just dev --debug                        # depuis le début
just dev --start-time=300 --debug       # la fin ; la ligne de debug dit palier, tempo, tronçon
just dev --start-time=360 --segment=mast-maze --debug   # un tronçon en boucle à ce moment
```

## 3. Symptôme → réglage

Les valeurs entre parenthèses sont les bornes acceptées par le fichier.

| Ressenti | Clé à toucher | Sens | Mesure à regarder |
|---|---|---|---|
| **La fin est trop facile** | `tempo` du dernier palier (0,7–1,5) | baisser par pas de 0,05 ; sous 0,9, des fenêtres de changement de couloir passent sous leur classe (alertes) | `segs`, `full-width` au plateau ; alertes |
| | `difficulty` du dernier palier (1–5) | monter le minimum (moins de faciles), pas le maximum (déjà 5) | `d1`…`d5` |
| | `intense` (0–1), `calmEvery` (5–120 s) | monter `intense`, allonger `calmEvery` | `calm stdy ints`, `longest without a calm segment` |
| **La fin est trop dure / injuste** | les mêmes, dans l'autre sens | `tempo` vers 1, `calmEvery` plus court, `difficulty` max 4,5 | idem |
| **Trop de blanc entre les séquences** | `breathScale` (0–2) | baisser (0,05 au plateau aujourd'hui) | `breath` |
| | `spacing` (0–1,5) | baisser : rapproche le début du raccord et le premier écart du tronçon suivant | `breath`, `segs` |
| **Les séquences s'enchaînent trop vite** | `spacing`, puis `breathScale` | monter ; 1 = les écarts écrits | `breath (least)` |
| **Plus assez de blanc et pourtant > 0,9 s** | rien dans la courbe | le reste vient des **planchers** : classe large (1,0 s) des tronçons calmes, `lead`, chute d'un toit ; c'est un travail de tronçons (GUIDE-TRONCONS) | `breath` avec `breathScale` 0 et `spacing` 0 (essai) |
| **Le début est trop long / trop lent** | `at` des premiers paliers, `unlock` | rapprocher les paliers, débloquer plus tôt | `first appearance`, `shown` |
| | `breathScale` des paliers de 0 à 40 s | baisser (1,45–1,5 aujourd'hui) | `breath` minute 0 |
| | `leadIn` (0–30 s) | raccourcir le départ calme | — |
| **Le début est trop dur** | `difficulty` et `intense` des premiers paliers ; `tempo` (1,15 au départ) | baisser `difficulty`/`intense`, monter `tempo` | `d1`…`d3` minute 0 |
| **Un type arrive trop tôt** | `unlock` | le déplacer vers un palier plus tard (un type n'est débloqué qu'une fois) | `first appearance` : jamais avant le palier |
| **Un type arrive trop tard / pas présenté** | `unlock`, `presentations.mostDifficult` (1–5) | débloquer plus tôt ; `met without a presentation` liste ceux sans présentation possible (il faut alors un tronçon de présentation) | `first appearance`, `presented by` |
| **Les présentations lassent** | `presentations.enabled` | `false` les éteint ; depuis C14, un type déjà rencontré n'est plus jamais présenté (sauvegarde) | `shown` |
| **Le même tronçon revient trop** | `recent` (0–8) | monter (jamais une des N dernières familles) ; au-delà, écrire des tronçons | `repeat`, familles du plateau |
| **On ne souffle jamais** | `calmEvery` | raccourcir ; borne vraie : un tronçon non calme ne sort que s'il finit à temps | `longest without a calm segment` |
| **Trop lent / trop rapide** | `speed.top`, `speed.rampTime` | **à éviter** : tous les tronçons sont réglés à 150–275 m/s ; une vitesse plus haute repasse par le validateur (le saut couvre plus de mètres) | toutes les alertes |

Un palier en plus, pour une étape au milieu (par exemple entre 4 et 6 min), est
souvent plus simple que de changer deux paliers : chaque morceau se règle à part.

## 4. Ce que le validateur vérifie, et les pièges

- Chaque tronçon est vérifié **au tempo et au rythme les plus serrés** qu'il peut
  rencontrer à chaque vitesse (à 150 m/s : le plus serré jusqu'à `rampTime` ; à
  275 m/s : le plus serré de toute la courbe), et au tempo le plus lâche. Baisser un
  palier peut donc faire apparaître des alertes sur des tronçons qui n'ont pas changé.
- **La difficulté estimée d'un tronçon dépend du chemin trouvé**, qui dépend du
  raccord au rythme le plus serré : changer `breathScale` ou `spacing` jusqu'à 2 min
  peut faire apparaître ou disparaître une alerte `estimated difficulty N far from
  declared M` sans que le tronçon change (C09 T7 : `skybridge-trial.mirror`).
- Si une alerte `needs a reaction class tighter than declared` apparaît en baissant
  `spacing` : c'est la première rangée d'un tronçon qui ne tient pas à sa classe ;
  lui donner un `lead` dans son lot (GUIDE-TRONCONS §7), ne pas baisser sa classe.
- Les paires et les seeds prouvent qu'un passage **existe**, pas qu'il paraît
  faisable : juger les raccords serrés en jouant.
- Changer la courbe change les mondes (même seed, autre monde) : acceptable, la
  sauvegarde (C14) ne garde que les types rencontrés, pas les mondes ; à noter dans
  la fiche du chantier (à revoir avec le défi du jour, C31).
- **Revoir les présentations** : la sauvegarde retient les types déjà rencontrés
  (C14), qui ne sont plus présentés ; pour juger les présentations en jouant,
  `just dev --save=memory` (ou `?save=memory`) joue comme un nouveau joueur.
- **Tutoriel du premier vol** (C42). Avec une sauvegarde en mémoire, lancer
  une partie ordinaire depuis le titre pour essayer les trois gestes. Rejouer
  sans fermer le jeu pour retrouver un départ sans aide. Redémarrer avec
  `--save=memory` crée de nouveau un profil vierge. Le réglage
  `presentations.enabled` concerne les tronçons ordinaires de C09.
