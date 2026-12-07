# C07 — Génération du monde

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J1 (base), J2 | C06 (livré : collisions, `Obstacles`, `Ground`, règles) |

## Objectif

Remplacer la démo qui se répète par un **vrai monde**, généré à l'infini, et **bien
conçu pour jouer**. Quand le chantier est fini, dans `just dev` et `just web` :
- on vole **au-dessus des toits d'une ville de gratte-ciel**, sans rue : en dessous,
  le vide et les tours plus basses qui défilent ; autour, une forêt de tours ;
- les tours **plus hautes** que l'avion bouchent un couloir, les **toits à hauteur**
  de l'avion servent de route où se poser, les **antennes, grues et ballons** des
  sommets se sautent ou se passent dessous ;
- les obstacles arrivent en **enchaînements pensés** (choisir le bon couloir, sauter
  puis se baisser, une route par les toits…), jamais au hasard pur, **toujours
  franchissables**, avec assez de temps pour réagir ;
- chaque partie est différente (seed), mais une seed donnée redonne exactement le même
  monde (`--seed`) ;
- on peut **regarder les enchaînements dans la galerie** (vue couloirs) avant de les
  jouer.

## Périmètre

**Dans le périmètre :**
- **conception du gameplay d'abord** (T1, validée avant le code) : familles
  d'obstacles du monde des cimes, enchaînements, règles d'un bon niveau, temps de
  réaction ;
- nouveau module **`game/world`** : tronçons conçus à la main en données, assemblés de
  façon seedée, qui fournissent à la simulation le **sol porteur** (`sim::Ground`) et
  les **obstacles** (`sim::Obstacles`) de C05 et C06 ;
- **validateur de faisabilité** : un chemin existe toujours, avec un temps de réaction
  suffisant à la vitesse du moment ; testé sur des milliers de seeds ;
- **premiers tronçons** (une quinzaine), écrits selon la conception, prévisualisés
  dans la vue couloirs de la galerie ;
- le **monde des cimes** à l'écran : altitude de vol au-dessus des toits, tours de
  décor en dessous et sur les côtés, générées et recyclées sans allocation en partie ;
- quelques **modèles** nécessaires au monde des cimes (tours à toit plat à hauteur de
  vol, tours de décor), avec l'atelier C22 ;
- retrait de la **démo** (`demo_scenery`, `DemoGround`, `DemoObstacles`) et de la
  **commande de test « changer d'étage »** (tap, F) : c'est le monde qui fait changer
  d'étage, par ses toits ;
- option **`--seed`** (`?seed=` dans le navigateur) pour rejouer un monde.

**Hors périmètre** (et chantier qui s'en charge) :
- nouveaux types d'obstacles et leurs modèles (passerelles, câbles, trains aériens,
  obstacles mobiles…) : **C08**, type par type ; C07 dit ce dont il aura besoin ;
- courbe de difficulté (paliers, répit selon la distance, déblocages) : **C09** ; C07
  pose les marqueurs de difficulté dans les tronçons et un choix simple ;
- pièces et power-ups : **C11** ; le format des tronçons garde une place pour eux ;
- habillage du biome (couleurs, ciel, lumière, brouillard), autres biomes et
  transitions entre biomes : **C16** ;
- éditeur de tronçons dans le jeu : idée de §7 ; réglage en direct : **C19**.

## Décisions de conception

À valider par l'utilisateur. Les décisions 1 à 3 sont déjà acceptées (2026-12-07).

1. **Premier monde : « les cimes »** (nom provisoire), au-dessus des toits d'une ville
   de gratte-ciel, sans rue. *Accepté par l'utilisateur* ; il remplace la ville
   portuaire comme premier biome (ROADMAP §6). Le générateur ne connaît pas le biome :
   un autre monde (canyon, mer de nuages…) réutilisera le même principe.
2. **L'avion ne tombe jamais dans le vide** : quitter un toit le ramène à son
   **altitude de vol** ; on ne perd qu'en heurtant un obstacle (règles de C06).
   *Accepté par l'utilisateur.*
3. **La conception du gameplay passe avant le code** (T1, puis pause). *Accepté par
   l'utilisateur.*
4. **Trois rôles pour une tour, selon la hauteur de son toit** : nettement plus bas que
   l'altitude de vol = **décor** (sous l'avion, jamais touché) ; à hauteur de vol =
   **toit** où l'on se pose et roule (l'étage haut de C05, sol porteur) ; plus haut =
   **obstacle** qui bouche le couloir. Une seule règle, lisible d'un coup d'œil par le
   joueur.
5. **L'altitude de vol est le « sol » de C05** : le monde fournit un `sim::Ground` dont
   la surface de base est un plancher invisible au-dessus des tours basses, et dont les
   toits à hauteur de vol sont l'étage haut. Rien ne change dans le pilotage de C05 ni
   dans les collisions de C06 : on réutilise `Ground`, `Obstacles` et `Flight::perch`.
6. **Le monde est fait de tronçons écrits à la main** (décision de ROADMAP §3), décrits
   en données : obstacles par couloir et par distance, toits, marqueurs de difficulté,
   place réservée aux pièces (C11). Ils sont écrits dans une liste en JavaScript
   (comme les modèles de C22) qui produit un fichier de données lu par le jeu **et**
   par la galerie : une seule source, prévisualisable. Le format exact est fixé par la
   note de T1.
7. **L'espacement se compte en temps de réaction, pas en mètres** : à 275 m/s, 110 m
   ne laissent que 0,4 s. Un tronçon dit « il faut au moins X s entre ces deux
   manœuvres » ; l'assembleur et le validateur convertissent en mètres selon la
   vitesse. C'est la base de C09.
8. **Assemblage seedé et validé** : le générateur choisit les tronçons au hasard
   (seed), en respectant des règles de raccord (le couloir libre à la sortie d'un
   tronçon est atteignable à l'entrée du suivant) ; le **validateur** vérifie qu'un
   chemin existe toujours. Il est testé sur des milliers de seeds, et refuse un
   tronçon mal écrit dès les tests.
9. **Décor procédural séparé des obstacles** : les tours de décor (en dessous, sur les
   côtés) viennent d'un générateur à part, jamais d'un tronçon ; elles ne comptent pas
   pour les collisions. Le joueur voit une ville dense sans que le jeu en devienne
   illisible.
10. **Zéro allocation en partie, précision loin de l'origine** : tronçons et décor sont
    recyclés (fenêtre glissante devant l'avion), positions en `f64` converties en
    relatif comme le rendu (C01) et les collisions (C06).
11. **Le monde est déterministe** : même seed, même monde, sur la même machine (limite
    déjà notée en C06). Option `--seed` / `?seed=` pour rejouer.
12. **Fin de la commande « changer d'étage »** (`Command::SwitchFloor`, tap et F) :
    demandé par l'utilisateur, c'était devenu de la triche. On monte sur un toit en le
    rejoignant (de côté ou en sautant), comme prévu par C05. En vol, `Action` ne fait
    plus rien.
13. **Les modèles restent ceux de l'atelier** (C22) : tours basse, moyenne et haute,
    antenne, grue, ballon, avec les variantes nécessaires pour les trois rôles
    (décision 4). Les nouveaux types d'obstacles (passerelles entre tours, câbles…)
    sont pour C08, chacun validé par l'utilisateur.

## Interfaces

À compléter au fil des tâches. Réutilise : `sim::Ground` (`ground.hpp`),
`sim::Obstacles` / `Obstacle` / `ShapeTable` (`collision.hpp`), `Flight::perch`,
`rules::Game` et `Environment`, la grille `lanes.hpp` / `lanes.mjs`, la vue couloirs
de la galerie (`tools/gallery/lanes.html`), l'atelier C22 (`docs/GUIDE-MODELES.md`).

## Tâches

- [ ] T1 — **Conception du gameplay et du générateur** (note dans cette fiche,
  section « Conception », sans code de jeu) :
  - **gameplay** : familles d'obstacles du monde des cimes avec leur esquive et leur
    modèle ; une douzaine d'**enchaînements** dessinés sur la grille (couloirs ×
    hauteurs, en texte), chacun avec la manœuvre attendue et le temps de réaction ;
    **règles d'un bon niveau** (toujours une sortie, temps de réaction minimal selon la
    vitesse, variété, alternance tension et répit, pas de piège invisible) ; ce qui est
    demandé à C08, C09 et C11 ;
  - **technique** : format des tronçons, raccords, assemblage seedé, validateur
    (comment il prouve qu'un chemin existe), recyclage, API de `world`, décor, tests
    prévus ; questions à trancher, avec une recommandation.
  *(critère : chaque point ci-dessus est traité ; les enchaînements se lisent sans
  connaître le code)*
- [ ] ⏸ **Pause : validation de la conception par l'utilisateur.**
- [ ] T2 — **Module `world`** : format et lecture des tronçons, assemblage seedé,
  fenêtre glissante recyclée, `Ground` et `Obstacles` du monde pour la simulation.
  *(critère : tests sans rendu : même seed = même monde, zéro allocation par pas,
  toits et obstacles bien rendus à la simulation, loin de l'origine)*
- [ ] T3 — **Validateur de faisabilité** et tests sur des milliers de seeds, à la
  vitesse de départ et à la vitesse maximale. *(critère : un tronçon infranchissable
  écrit exprès est refusé ; aucune seed testée n'est infranchissable)*
- [ ] T4 — **Premiers tronçons** (une quinzaine) selon la conception, **modèles**
  nécessaires (atelier C22), et **aperçu dans la galerie** (vue couloirs : choisir un
  tronçon ou une seed, voir les obstacles et les boîtes). *(critère : `just test`
  passe ; `just gallery` montre chaque tronçon)*
- [ ] ⏸ **Pause : l'utilisateur regarde les tronçons dans la galerie.**
- [ ] T5 — **Le monde des cimes en jeu** : altitude de vol, tours de décor en dessous et
  sur les côtés, monde généré à la place de la démo (retirée), retrait de
  `SwitchFloor`, option `--seed`. *(critère : `just dev` et `just web` (WebGPU et
  WebGL2) ; une partie complète dans le monde généré)*
- [ ] ⏸ **Pause : validation par l'utilisateur** : intérêt des enchaînements, équité,
  rythme, impression de hauteur et de vitesse (ordinateur et téléphone).
- [ ] T6 — **Réglages et tronçons supplémentaires** suivant les retours. *(critère :
  l'utilisateur valide)*
- [ ] T7 — **Documentation** : « Interfaces », `AGENT.md` (§1, §3, §4 graphe des
  modules avec `world`, §5, §9), roadmap (C08, C09, C11, C16 : ce que C07 leur laisse).

## Critères de fin

- Tu voles au-dessus d'une ville de tours, sans rue, avec du vide et des tours qui
  défilent en dessous.
- Les obstacles arrivent en enchaînements variés et intéressants ; tu ne tombes jamais
  sur un passage impossible ou trop serré pour réagir.
- Tu te poses sur des toits et tu en redescends ; changer d'étage ne se fait plus d'un
  tap.
- Deux parties avec des seeds différentes sont différentes ; `--seed` rejoue le même
  monde.
- `just test` passe, dont le validateur sur des milliers de seeds.

## Risques et questions ouvertes

- **Peu de types d'obstacles avant C08** : avec tours, antennes, grues et ballons, les
  enchaînements risquent de se ressembler. La note de T1 dit jusqu'où on peut aller et
  ce qui attend C08.
- **Lisibilité de la hauteur** : il faut voir d'un coup d'œil si un toit est à hauteur
  de vol ou plus haut. Sans le travail de lumière (C16), on compte sur les silhouettes
  et les couleurs ; à juger à la pause.
- **Performances** : beaucoup de tours de décor visibles ; rester dans le budget mobile
  (instancing de C01, culling). Mesure sur téléphone à la pause.
- **Espacement définitif** : C07 fixe un rythme de base ; la courbe selon la distance
  est pour C09.

## Journal

- 2026-12-07 — Fiche rédigée (Brouillon). Décisions 1 à 3 déjà acceptées par
  l'utilisateur (monde des cimes, pas de chute dans le vide, conception d'abord) ; il
  demande aussi la fin du tap « changer d'étage » (décision 12). En attente de
  validation.
