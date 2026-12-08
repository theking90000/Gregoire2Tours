# C19 — Outils de debug (base)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J1 (base) | C01 (rendu), C06 (règles), C07 (monde) |

## Objectif

Pouvoir **régler et inspecter le jeu pendant qu'il tourne**, sur ordinateur **et sur
téléphone**, sans recompiler ni lire le journal. Quand le chantier est fini :
- une touche (ou un geste sur téléphone) ouvre un **panneau de debug** par-dessus le
  jeu ;
- on y voit et change la **seed**, on rejoue un monde, on part à un kilomètre donné, on
  force un **tronçon** précis, on passe en **invincible**, on met en **pause**, au
  **ralenti** ou on avance image par image ;
- on voit **où l'on est dans le monde** : le tronçon en cours (nom, difficulté), les
  suivants, et, en option, les **boîtes de collision** et la **grille des couloirs**
  dessinées dans le jeu ;
- on **règle le pilotage en direct** (vitesse, saut, baissé…) pour sentir un
  changement tout de suite, puis on copie les valeurs retenues ;
- un **compteur de performance** toujours lisible à l'écran (images/s, pire image,
  appels de dessin), y compris sur iPhone, pour comprendre les saccades ;
- l'agent peut **faire une capture d'écran du jeu** lui-même (option de lancement),
  pour vérifier un rendu sans toi ;
- rien de tout ça n'existe dans la version publiée du jeu.

## Périmètre

**Dans le périmètre :**
- intégration de **Dear ImGui** (décision validée, ROADMAP §3 : debug uniquement,
  absent des builds de release) en natif et sur le web, souris, clavier et tactile ;
- un nouveau module **`game/debug`** : les panneaux ;
- panneaux **Partie**, **Monde**, **Pilotage**, **Performance** (voir Tâches) ;
- **dessins de debug** dans la scène : boîtes de collision, couloirs, limites et noms
  des tronçons ;
- **capture d'écran** par option de lancement (pour les agents) ;
- **mesure du lag au swipe sur iPhone** avec le compteur (ROADMAP §7), et correction si
  la cause est la page (défilement, rebond) ; sinon, la cause est notée pour C20.

**Hors périmètre** (et chantier qui s'en charge) :
- éditeur de tronçons dans le jeu : idée de §7 ; la planche de la galerie (C07) reste
  l'outil pour regarder les tronçons ;
- courbe de difficulté réglable : **C09** (il réutilisera le panneau) ;
- profils de qualité, HTTPS pour WebGPU sur téléphone, optimisation : **C20** ;
- interface du joueur (HUD, menus) : **C12**, sans ImGui.

## Décisions de conception

À valider par l'utilisateur.

1. **ImGui seulement dans les builds « outils »** : une option CMake `G2T_DEBUG_TOOLS`,
   allumée en `native-debug` et dans un nouveau build web de debug (`just web --debug`,
   ou une recette `just web-debug`), éteinte en release (`just build`). Respecte la
   décision §3 ; un test vérifie que la release n'en contient rien.
2. **Un module `game/debug`**, qui peut dépendre de `rules`, `world`, `sim`, `view`,
   `gfx`, `platform` ; seul `app` le connaît. Le jeu ne sait pas que le debug existe :
   le panneau agit par les mêmes portes que les options de lancement (seed, invincible,
   départ) et par des réglages exposés.
3. **ImGui par `sokol_imgui`** (fourni avec sokol, déjà utilisé) : dessiné après la
   scène, sur les trois backends (Metal, WebGPU, WebGL2). Pas de nouvelle dépendance
   lourde.
4. **Ouvrir le panneau** : touche **F1** (ou `²`/`` ` ``) sur ordinateur ; sur
   téléphone, **tap à trois doigts**. Quand ImGui a le pointeur ou le clavier, le jeu
   ne reçoit pas l'événement (un swipe sur le panneau ne fait pas changer de couloir).
5. **Compteur de performance séparé du panneau** : une petite ligne fixe dans un coin
   (images/s, pire image des 5 dernières secondes, appels de dessin), affichable seule.
   Il réutilise `RenderStatsLog` (C01). C'est l'outil pour les saccades d'iPhone.
6. **Réglages en direct et déterminisme** : changer le pilotage en pleine partie casse
   la promesse « même seed, même partie » et le validateur ne l'a pas vérifié. Le
   panneau l'affiche (« réglages modifiés ») et le journal l'écrit. Bouton « valeurs
   d'origine » et « copier » (le texte C++ des réglages, à coller dans le code).
7. **Forcer un tronçon** : le panneau (et une option `--segment=gate-carrier`)
   enchaîne un tronçon choisi, avec `World::reset_script` (C07). Pour tester un
   enchaînement sans chercher une seed.
8. **Dessins de debug par un petit rendu de lignes** dans `gfx` (primitive « lignes »
   de sokol, debug seulement) : plus simple et plus lisible que des boîtes pleines.
9. **Capture d'écran** : option `--screenshot=chemin.png --after=3` en natif (lecture
   de l'image rendue, écriture PNG, puis le jeu se ferme) ; c'est pour les agents, qui
   ne peuvent pas capturer la fenêtre. Sur le web, pas pour l'instant.

## Interfaces

À compléter au fil des tâches. Réutilise : `view::RenderStatsLog` (C01),
`world::World` (`reset`, `reset_script`, `piece_of`, `for_each_piece`),
`sim::FlightSettings`, `rules::Game` et `RulesSettings`, `view::collision_shapes`, les
options de `app/main.cpp` (`--seed`, `--start-km`, `--invincible`).

## Tâches

- [ ] T1 — **ImGui branché** : option `G2T_DEBUG_TOOLS`, module `game/debug`, rendu
  sokol_imgui sur les trois backends, F1 et tap à trois doigts, entrées captées par le
  panneau, build web de debug. *(critère : `just dev` et le build web de debug
  affichent une fenêtre vide qu'on ouvre et ferme ; `just build` n'en contient rien ;
  tests, fmt, lint)*
- [ ] T2 — **Panneau Partie** : seed (voir, copier, nouvelle, rejouer), partir à X km,
  invincible, pause, ralenti (×0,25, ×0,5), image par image, forcer un tronçon (et
  `--segment=`). *(critère : chaque commande marche en jeu ; tests de ce qui touche
  `rules`/`world`)*
- [ ] T3 — **Performance** : la ligne fixe (images/s, pire image, appels de dessin), et
  dans le panneau un graphe des temps d'image et les compteurs de C01. *(critère :
  lisible sur ordinateur et téléphone)*
- [ ] ⏸ **Pause : l'utilisateur essaie le panneau sur ordinateur et téléphone**
  (ouverture, lisibilité, tactile).
- [ ] T4 — **Monde et dessins de debug** : tronçon en cours et suivants (nom,
  variante, difficulté, classe), boîtes de collision, couloirs, limites des tronçons
  dans la scène, chacun activable. *(critère : visible en jeu, rien quand c'est
  éteint)*
- [ ] T5 — **Panneau Pilotage** : réglages de `FlightSettings` et des règles en direct,
  « valeurs d'origine », « copier », mention « réglages modifiés ». *(critère : un
  changement se sent tout de suite ; la copie se colle dans le code)*
- [ ] T6 — **Capture d'écran** pour les agents (`--screenshot`, `--after`).
  *(critère : `just dev --seed=1 --screenshot=build/shot.png --after=3` écrit une image
  correcte)*
- [ ] T7 — **Lag au swipe sur iPhone** : mesurer avec toi (sans toucher, puis en
  swipant) ; si la page bouge, corriger la coque web (`touch-action`,
  `overscroll-behavior`…) ; sinon, noter la cause pour C20. *(critère : mesure faite et
  expliquée)*
- [ ] ⏸ **Pause : validation par l'utilisateur.**
- [ ] T8 — **Documentation** : « Interfaces », `AGENT.md` (§1, §4 graphe avec `debug`,
  §9 commandes et touches), roadmap.

## Critères de fin

- F1 (ou trois doigts sur téléphone) ouvre un panneau de debug lisible, qui ne gêne
  pas le jeu quand il est fermé.
- Tu peux rejouer une seed, partir loin, forcer un tronçon, passer en invincible,
  ralentir ou figer le jeu depuis le panneau.
- Tu vois le tronçon en cours et, si tu veux, les boîtes de collision et les couloirs.
- Tu règles le pilotage en direct et tu peux garder les valeurs.
- Le compteur montre les images/s et les saccades, sur ordinateur et iPhone ; le lag
  au swipe est expliqué (et corrigé s'il vient de la page).
- Un agent peut faire une capture d'écran du jeu.
- La version publiée ne contient rien de tout ça.

## Risques et questions ouvertes

- **Tactile** : ImGui est fait pour la souris ; sur téléphone il faut une taille de
  police et de boutons adaptée. À juger à la pause.
- **Taille du build web de debug** : ImGui ajoute du poids, sans effet sur la release.
- **Capture d'écran** : lire l'image rendue diffère selon le backend (Metal en
  natif) ; si c'est trop coûteux, repli sur une capture de la fenêtre par l'app.
- **Lag iPhone** : la cause peut être Safari lui-même ; on n'en promet pas la
  correction, seulement l'explication.

## Journal

- 2026-12-08 — Fiche rédigée (Brouillon), en attente de validation.
