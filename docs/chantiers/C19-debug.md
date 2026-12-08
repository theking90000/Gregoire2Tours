# C19 — Outils de debug (base)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J1 (base) | C01 (rendu), C06 (règles), C07 (monde) |

## Objectif

Pouvoir **inspecter le jeu pendant qu'il tourne**, sur ordinateur **et sur téléphone**,
sans lire le journal, et donner aux agents un moyen de **voir le jeu** eux-mêmes. Quand
le chantier est fini :
- un **compteur de performance** s'affiche dans un coin de l'écran (images/s, pire
  image récente, appels de dessin), y compris sur iPhone, pour comprendre les
  saccades ;
- le **lag au swipe sur iPhone** est mesuré et expliqué (corrigé s'il vient de la
  page web) ;
- on peut **partir sur un tronçon précis** (`--segment=…`), en plus de la seed, du
  kilomètre de départ et de l'invincibilité qui existent déjà ;
- sur ordinateur, quelques **touches de debug** : pause, ralenti, image par image,
  afficher les boîtes de collision, les couloirs et les limites des tronçons ;
- un agent peut **faire une capture d'écran du jeu** (option de lancement) pour
  vérifier un rendu sans toi.

Pas de panneau à curseurs ni de réglages en direct (choix de l'utilisateur,
2026-12-08 : le pilotage se règle par réglages tout prêts comparés à l'essai, comme en
C06, et les valeurs finissent dans le code).

## Périmètre

**Dans le périmètre :**
- compteur de performance à l'écran, par `sokol_debugtext` (texte simple fourni avec
  sokol) ;
- option de lancement `--segment=` (et `?segment=` sur le web) ;
- touches de debug (ordinateur) ;
- **dessins de debug** dans la scène : boîtes de collision, couloirs, limites et noms
  des tronçons ;
- **capture d'écran** par option de lancement (pour les agents) ;
- **mesure du lag au swipe sur iPhone** avec le compteur (ROADMAP §7), et correction si
  la cause est la page (défilement, rebond) ; sinon, la cause est notée pour C20.

**Hors périmètre** (et chantier qui s'en charge) :
- Dear ImGui, panneau cliquable, réglages en direct : abandonnés (choix de
  l'utilisateur, 2026-12-08) ; à reconsidérer seulement si un vrai besoin apparaît ;
- éditeur de tronçons : idée de §7 ; la galerie (C07) reste l'outil pour regarder les
  tronçons ;
- courbe de difficulté : **C09** (réglée en données) ;
- profils de qualité, HTTPS pour WebGPU sur téléphone, optimisation : **C20** ;
- interface du joueur (HUD, menus) : **C12**.

## Décisions de conception

Validées par l'utilisateur le 2026-12-08 (touches de debug comprises).

1. **Pas d'ImGui.** Le texte à l'écran passe par `sokol_debugtext` (déjà dans sokol,
   minuscule, marche sur Metal, WebGPU et WebGL2) ; le reste passe par des options de
   lancement et des touches. Évite une intégration sur trois backends, un build web
   séparé et un panneau mal adapté au tactile.
2. **Tout est éteint par défaut, et s'allume par option** : `--perf` (`?perf=1`) pour
   le compteur, `--debug` (`?debug=1`) pour les touches et les dessins de debug. Le
   code est présent dans tous les builds, comme `--seed` ou `--invincible` aujourd'hui :
   on peut ainsi mesurer l'iPhone sur la **vraie** version web, sans build spécial. Un
   joueur qui n'ajoute rien à l'adresse ne voit rien.
3. **Sur téléphone, un tap à trois doigts** affiche ou cache le compteur (pratique pour
   mesurer « sans toucher » puis « en swipant » sans recharger la page).
4. **Le compteur réutilise `RenderStatsLog` (C01)** : mêmes mesures qu'au journal,
   affichées à l'écran (images/s, pire image des 5 dernières secondes, appels de
   dessin, triangles).
5. **Touches de debug** (avec `--debug`, ordinateur seulement) : `P` pause, `[`/`]`
   ralenti (×1, ×0,5, ×0,25), `N` image suivante en pause, `C` boîtes de collision,
   `L` couloirs, `T` limites et noms des tronçons. Une ligne d'aide s'affiche à côté du
   compteur. Choix des touches ajustable.
6. **Ralenti et image par image dans la boucle de `app`**, pas dans la simulation :
   le pas fixe et le déterminisme restent intacts (même seed, même partie).
7. **Forcer un tronçon** : `--segment=gate-carrier` enchaîne ce tronçon en boucle par
   `World::reset_script` (C07), pour tester un passage sans chercher une seed.
8. **Dessins de debug par un petit rendu de lignes** dans `gfx` (primitive « lignes »
   de sokol) : plus simple et plus lisible que des boîtes pleines.
9. **Capture d'écran** : `--screenshot=chemin.png --after=3` en natif (lecture de
   l'image rendue, écriture PNG, puis le jeu se ferme). La capture montre ce que les
   options demandent (`--seed`, `--segment`, `--start-km`, dessins par
   `--draw=collision,lanes`) : l'agent ne peut pas appuyer sur des touches. Sur le
   web, pas pour l'instant.

## Interfaces

À compléter au fil des tâches. Réutilise : `view::RenderStatsLog` (C01),
`world::World` (`reset`, `reset_script`, `piece_of`, `for_each_piece`),
`rules::Game`, `view::collision_shapes`, les options de `app/main.cpp` (`--seed`,
`--start-km`, `--invincible`).

## Tâches

- [ ] T1 — **Compteur de performance** : `sokol_debugtext` branché, compteur dans un
  coin, `--perf` / `?perf=1`, tap à trois doigts sur téléphone. *(critère : visible et
  lisible sur ordinateur et téléphone, rien sans l'option ; tests, fmt, lint)*
- [ ] T2 — **Options et touches** : `--segment=`, `--debug`, pause, ralenti, image par
  image, ligne d'aide. *(critère : chaque commande marche en jeu ; même seed = même
  partie, ralenti ou pas ; tests de ce qui touche `world`)*
- [ ] ⏸ **Pause : l'utilisateur essaie le compteur (ordinateur et iPhone) et les
  touches.**
- [ ] T3 — **Lag au swipe sur iPhone** : mesurer avec toi (sans toucher, puis en
  swipant) ; si la page bouge, corriger la coque web (`touch-action`,
  `overscroll-behavior`…) ; sinon, noter la cause pour C20. *(critère : mesure faite et
  expliquée)*
- [ ] T4 — **Dessins de debug** : boîtes de collision, couloirs, limites et noms des
  tronçons, chacun activable (`C`, `L`, `T`, ou `--draw=`). *(critère : visible en jeu,
  rien quand c'est éteint)*
- [ ] T5 — **Capture d'écran** pour les agents (`--screenshot`, `--after`).
  *(critère : `just dev --seed=1 --screenshot=build/shot.png --after=3` écrit une image
  correcte)*
- [ ] ⏸ **Pause : validation par l'utilisateur.**
- [ ] T6 — **Documentation** : « Interfaces », `AGENT.md` (§1, §2 sans ImGui, §9
  options et touches, « Réutiliser avant d'écrire »), roadmap.

## Critères de fin

- Avec `?perf=1` (ou trois doigts), tu vois les images/s et les saccades, sur
  ordinateur et iPhone ; le lag au swipe est expliqué (et corrigé s'il vient de la
  page).
- Tu peux partir sur un tronçon précis, mettre en pause, ralentir, avancer image par
  image.
- Tu vois, si tu veux, les boîtes de collision, les couloirs et les tronçons.
- Un agent peut faire une capture d'écran du jeu.
- Sans option, le jeu est exactement le même qu'avant.

## Risques et questions ouvertes

- **Lisibilité du texte sur téléphone** : `sokol_debugtext` est une police pixel ; il
  faudra l'agrandir selon l'écran. À juger à la pause.
- **Capture d'écran** : lire l'image rendue diffère selon le backend (Metal en
  natif) ; si c'est trop coûteux, repli sur une capture de la fenêtre par l'app.
- **Lag iPhone** : la cause peut être Safari lui-même ; on n'en promet pas la
  correction, seulement l'explication.

## Journal

- 2026-12-08 — Fiche rédigée (Brouillon), en attente de validation.
- 2026-12-08 — Réécrite à la demande de l'utilisateur : pas d'ImGui ni de réglages en
  direct ; compteur par `sokol_debugtext`, options de lancement et touches de debug.
- 2026-12-08 — Fiche validée par l'utilisateur (Planifié), touches de debug comprises.
- 2026-12-08 — Chantier commencé (En cours) : T1 (compteur) puis T2 (options et
  touches), jusqu'à la pause.
