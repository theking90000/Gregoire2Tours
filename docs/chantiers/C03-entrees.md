# C03 — Entrées unifiées

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 | C04 (pour la démo uniquement) |

## Objectif

Transformer tout ce que fait le joueur (swipe sur mobile, flèches ou WASD au clavier,
glisser à la souris) en **ordres de jeu** simples et fiables : `Left`, `Right`, `Up`,
`Down`, `Pause`. Sur mobile, c'est la qualité de cette partie qui fait qu'un runner
paraît « réactif » ou « mou » : un swipe doit être reconnu **pendant** le geste, pas
au lever du doigt, et aucun ordre ne doit être perdu ni doublé.

Quand le chantier est fini, on voit dans le labo un carré qui se déplace sur une grille
3×3 au doigt et au clavier (avant-goût de C05), et le dernier geste reconnu s'affiche.

## Périmètre

**Dans le périmètre :**
- la capture des événements bruts (clavier, souris, tactile, perte de focus) ;
- la reconnaissance des gestes : swipe dans 4 directions, tap ;
- la traduction en ordres de jeu, et leur livraison horodatée à la simulation à pas
  fixe ;
- la pause automatique quand la fenêtre ou l'onglet perd le focus ;
- les réglages de la coque web pour que le navigateur ne vole pas les gestes
  (défilement, zoom, menu contextuel) ;
- une démo dans le labo.

**Hors périmètre** (et chantier qui s'en charge) :
- le vrai déplacement de l'avion (C05) ;
- la navigation dans les menus et les boutons tactiles (C12, C13), qui réutiliseront
  ces entrées ;
- la vibration (C20) ;
- la manette et la reconfiguration des touches (plus tard, voir « Idées » de la
  roadmap).

## Décisions de conception

- **Nouveau module `engine/input`** (`g2t::input`), qui ne dépend que de `core` : types
  d'événements, file d'événements à capacité fixe, reconnaissance des gestes. C'est de
  la logique pure, testable sans fenêtre. `platform` en dépend et lui transmet les
  événements de sokol_app. Graphe de `AGENT.md` §4 à mettre à jour :
  `input → core`, `platform → input`.
- **Le moteur ne connaît pas les ordres du jeu.** `input` produit des gestes et des
  touches. La liste des ordres (`sim::Command` : `Left`, `Right`, `Up`, `Down`, `Pause`)
  appartient au jeu, comme la table qui associe touches et gestes aux ordres.
- **Swipe reconnu pendant le mouvement**, dès que le doigt a parcouru un seuil exprimé
  en fraction du petit côté de l'écran (indépendant de la résolution et de la densité
  de pixels). Un seul swipe par contact. La direction est l'axe dominant. Les seuils
  sont des constantes nommées, réglables plus tard dans C19.
- **Un seul doigt suivi** à la fois : un second doigt est ignoré tant que le premier
  est posé.
- **Horodatage** : chaque ordre porte l'instant où il a été reconnu. La simulation
  consomme, à chaque pas fixe, les ordres arrivés avant la fin de ce pas. Le résultat
  d'une partie ne dépend donc que de la seed et de la suite d'ordres (déterminisme,
  replays possibles plus tard).
- **Répétition automatique du clavier ignorée** : maintenir une flèche ne donne qu'un
  seul ordre.
- **À la souris, glisser = swipe et clic = tap**, pour tester le jeu mobile sur
  ordinateur.
- *(2026-12-06, T4, validé par l'utilisateur)* La table touches/gestes → ordres
  (`sim::Controls`) vit dans `sim`, qui dépend donc de `input` (logique pure, comme
  `anim`) : la logique de jeu reste testable sans fenêtre et `app` ne fait qu'assembler.
- *(2026-12-06, T4, validé par l'utilisateur)* **Espace = `Pause`** (comme Échap
  et P) plutôt que `Up` : Échap est réservé par les navigateurs en plein écran, il faut
  une autre touche de pause fiable ; `Up` a déjà ↑ et W.
- *(2026-12-06, T7, validé par l'utilisateur)* **Pause et reprise, au plus simple** : `Pause` (Espace, Échap, P,
  perte de focus) met toujours en pause, sans bascule, pour qu'une perte de focus ne
  puisse jamais relancer le jeu. La partie reprend au premier ordre de direction
  (flèche, WASD, swipe), qui ne déplace pas le carré : le joueur revoit d'abord le jeu.
  Le menu de pause viendra avec C13.

## Interfaces

- `g2t/core/fixed_queue.hpp` : `FixedQueue<T, N>`, file FIFO stockée en place (aucune
  allocation). `push(v)` renvoie `false` si la file est pleine (rien n'est écrasé),
  `front()`, `pop()`, `clear()`, `operator[](i)` (0 = le plus ancien), parcours
  `for (const T& v : queue)` du plus ancien au plus récent.
- `g2t/input/event.hpp` : un `input::Event` est un agrégat ; seuls les champs de son
  type comptent.
  - `type` : `KeyDown`, `KeyUp`, `PointerDown`, `PointerMove` (aussi le survol de la
    souris, bouton relâché), `PointerUp`, `PointerCancel`, `FocusLost`, `FocusGained`.
  - `time` : horloge de la plateforme (secondes depuis le lancement) à la réception.
  - touches : `key` (`Key::Left`…, `Key::A`…`Key::Z`, `Space`, `Enter`, `Escape`, `Tab`,
    `Backspace`, sinon `Key::Other`), **position physique** (`Key::W` = Z en AZERTY),
    `repeat` (répétition automatique).
  - pointeurs : `kind` (`Mouse`, `Touch`), `pointer` (identifiant du contact, unique
    pour un `kind` donné ; la souris vaut `kMousePointer`), `position` dans [0, 1]²
    (origine en haut à gauche, y vers le bas), `screen` (taille de l'écran en pixels).
  - `EventQueue` = `FixedQueue<Event, kMaxEventsPerFrame>` (256) ; `name(Key)`,
    `name(EventType)` pour les logs.

  ```cpp
  for (const input::Event& event : events) {
      if (event.type == input::EventType::KeyDown && !event.repeat) { ... }
  }
  ```
- `g2t/input/gesture.hpp` : `GestureRecognizer::feed(const Event&)` renvoie au plus un
  `std::optional<Gesture>` par événement ; `Gesture` : `type` (`Swipe`, `Tap`),
  `direction` (`Left`, `Right`, `Up`, `Down`, swipe seulement), `kind`, `position` (point
  de départ du contact, [0, 1]²), `time` (`Event::time` de l'événement qui l'a complété).
  - Swipe : reconnu **pendant** le mouvement dès que le contact s'est éloigné de
    `swipe_distance` de son point de départ (aussi au lever pour un lancer sans
    `PointerMove`) ; axe dominant, horizontal en cas d'égalité ; un seul par contact.
  - Tap : contact relâché en moins de `tap_max_duration` sans s'être éloigné de plus de
    `tap_slop`.
  - Un seul contact suivi (identifié par `kind` + `pointer`) ; les autres doigts sont
    ignorés jusqu'à son lever. `PointerCancel` et `FocusLost` l'oublient sans geste ;
    un nouveau `PointerDown` du même contact le redémarre (lever perdu).
  - Seuils en fraction du **petit côté** de l'écran : `kSwipeDistance = 0.06`,
    `kTapSlop = 0.02`, `kTapMaxDuration = 0.5 s` ; modifiables par `GestureSettings`
    (`GestureRecognizer({.swipe_distance = 0.05f})`), réglage fin prévu en C19.
  - `name(Direction)`, `name(GestureType)` pour les logs.

  ```cpp
  input::GestureRecognizer gestures;
  for (const input::Event& event : events) {
      if (const auto gesture = gestures.feed(event)) { ... }
  }
  ```
- `g2t/platform/app.hpp` : `Application::frame(Seconds frame_time, Seconds now,
  const input::EventQueue& events)`. `frame_time` : durée lissée de la frame (horloges,
  animations) ; `now` : horloge de la plateforme au début de la frame, la même que
  `Event::time` ; `events` : tout ce qui est arrivé depuis la frame précédente, du plus
  ancien au plus récent (valide pendant l'appel seulement).
  - Horodatage : heure de réception via `sokol_time`, secondes depuis le lancement.
  - Souris : seul le bouton gauche fait `PointerDown`/`PointerUp` ; `PointerMove` est
    envoyé aussi au survol ; sortir de la fenêtre bouton enfoncé donne `PointerCancel`.
  - Tactile : un événement par doigt **qui a changé** (`touch.changed` de sokol_app).
  - Focus : perte de focus, fenêtre réduite, application suspendue (mobile) et onglet
    masqué (`visibilitychange`, via `engine/platform/src/web/bridge.cpp`) donnent
    `FocusLost` ; le retour donne `FocusGained`. Les doublons (blur puis onglet masqué)
    sont fusionnés.
  - Plus de 256 événements dans une frame : les suivants sont ignorés, avec un
    avertissement unique dans le log.
- `g2t/sim/command.hpp` : `enum class Command { Left, Right, Up, Down, Pause }`,
  `name(Command)`.
  - `TimedCommand{command, time}` : `time` en **temps de simulation**.
  - `CommandClock` : place les événements (horloge de la plateforme) sur l'axe de la
    simulation. À chaque frame, `begin_frame(now, sim_begin, sim_end)` où `sim_begin`
    / `sim_end` sont le temps « virtuel » de la simulation (temps simulé +
    `FixedStepClock::accumulated()`) avant et après `advance` ; puis
    `to_sim_time(event.time)` répartit proportionnellement (borné à la frame).
- `g2t/sim/simulation.hpp` : `Simulation::push(TimedCommand)` met un ordre en file
  (`kMaxPendingCommands` = 64, renvoie `false` si pleine ; un ordre plus ancien que le
  précédent est traité avec lui). `step(dt)` applique, dans l'ordre, tous les ordres
  dont `time` ≤ fin du pas, puis fait avancer le jeu s'il n'est pas en pause.
  - `State::paused` et `State::play_time` : pendant une pause, `tick` et `time` (horloge
    de simulation, sur laquelle les ordres sont datés) continuent d'avancer, mais pas
    `play_time`, le labo ni la grille. La vue anime avec `play_time`, jamais avec `time`.
  - Règle de pause (T7) : `Pause` met en pause, même déjà en pause ; un ordre de
    direction reprend la partie **sans déplacer** le carré.
  - `State::grid` (`sim::GridDemo`, provisoire) et, pour les tests, `command_count`,
    `last_command`, `last_command_tick`.
- `g2t/sim/grid_demo.hpp` (provisoire, avant-goût de C05) : `GridDemo{column, row}`,
  cases de -1 à 1, y vers le haut ; `apply(Command)` déplace d'une case et renvoie
  `false` si le bord bloque (pas de tour) ou pour `Pause`.
- `g2t/view/animation_lab_view.hpp` : `render(simulation, alpha, aspect_ratio,
  last_gesture, now)` ; `last_gesture` vient de `Controls::last_gesture()`, `now` est
  l'horloge de la plateforme passée à `Application::frame`. Le carré glisse vers sa case
  avec `anim::smooth_damp` (`kGridSmoothTime`), au rythme de `play_time`.
- `app/main.cpp` : `kLogInput = false`. Le passer à `true` journalise chaque événement
  brut (sauf le survol de la souris) et chaque ordre (`command <t> <ordre> (sim <t>)`),
  en natif dans le terminal et sur le web dans la console.
- `g2t/core/fixed_step.hpp` : `FixedStepClock::accumulated()` (temps accumulé vers le
  prochain pas, en secondes).

  ```cpp
  // app/main.cpp, à chaque frame
  const Seconds sim_begin = simulation.current().time + clock.accumulated();
  const u32     steps     = clock.advance(frame_time);
  const Seconds sim_end   = simulation.current().time + steps * clock.step() + clock.accumulated();
  command_clock.begin_frame(now, sim_begin, sim_end);
  for (const input::Event& event : events)
      if (const auto command = controls.feed(event))
          simulation.push({*command, command_clock.to_sim_time(event.time)});
  for (u32 i = 0; i < steps; ++i) simulation.step(clock.step());
  ```
- `g2t/sim/controls.hpp` : la table du jeu.
  - `kKeyBindings` (tableau `constexpr` de `KeyBinding{key, command}`) : flèches et
    WASD (positions physiques, ZQSD en AZERTY) → directions ; `Space`, `Escape`, `P` →
    `Pause`. `command_for(Key, bindings = kKeyBindings)` ; `command_for(const Gesture&)` :
    swipe → sa direction, tap → rien.
  - `Controls::feed(const input::Event&)` → `std::optional<Command>` : `KeyDown` sans
    répétition via la table, pointeurs via un `GestureRecognizer` interne, `FocusLost`
    (fenêtre quittée, réduite, onglet masqué) → `Pause` (et le contact en cours est
    oublié) ; `last_gesture()` pour l'affichage.

  ```cpp
  for (const input::Event& event : events) {
      if (const auto command = controls.feed(event)) { ... }
  }
  ```

## Tâches

- [x] T1 — **Module `input` et événements** : types d'événements bruts (touche
  enfoncée ou relâchée, pointeur posé / déplacé / levé / annulé avec identifiant,
  focus), positions normalisées, file à capacité fixe. *(critère : tests ; aucune
  allocation après l'initialisation)*
- [x] T2 — **Branchement plateforme** : `platform` traduit les événements de sokol_app
  en événements `input`, les horodate et les livre au jeu à chaque frame (`Application`
  reçoit les événements de la frame). *(critère : les événements sont journalisés en
  natif et sur le web, souris, clavier et tactile)*
- [x] T3 — **Reconnaissance des gestes** : swipe dans 4 directions pendant le
  mouvement, tap, un seul doigt suivi, seuils relatifs à l'écran. *(critère : tests sur
  des suites d'événements synthétiques : swipe lent, swipe rapide, diagonale,
  micro-mouvement qui reste un tap, second doigt ignoré, annulation)*
- [x] T4 — **Ordres de jeu** : `sim::Command` et la table touches/gestes → ordres
  (flèches, WASD, espace, Échap, swipes). *(critère : tests ; la répétition clavier ne
  produit pas d'ordre)*
- [x] T5 — **Livraison à la simulation** : file d'ordres horodatés consommée au pas
  fixe par `Simulation::step`. *(critère : test de déterminisme : même seed et mêmes
  ordres donnent exactement le même état final, quel que soit le découpage des frames)*
- [x] T6 — **Focus et navigateur** : ordre `Pause` automatique à la perte de focus ou
  quand l'onglet est masqué. Dans la coque web : `touch-action: none`, pas de
  défilement ni de zoom, pas de menu contextuel sur le canvas. *(critère : vérifié en
  natif et dans le navigateur)*
- [x] ⏸ **Pause : validation par l'utilisateur avant T7.**
- [x] T7 — **Démo dans le labo** : un carré se déplace sur une grille 3×3 au clavier,
  au doigt et à la souris (lissé avec `anim`), avec l'affichage du dernier geste
  reconnu. *(critère : agréable et réactif sur ordinateur et sur téléphone)*
- [x] T8 — **Documentation** : section « Interfaces », tableau « Réutiliser avant
  d'écrire » et graphe de dépendances de `AGENT.md`, état du dépôt.

## Critères de fin

- Sur téléphone, un swipe rapide ou lent déplace le carré d'une case, sans geste
  perdu, doublé ou mal orienté, et sans que la page défile ou zoome.
- Au clavier et à la souris, même comportement.
- Quitter l'onglet ou la fenêtre met en pause.
- `just test` passe, y compris le test de déterminisme.

## Risques et questions ouvertes

- **Seuils de swipe** : les valeurs justes se trouvent à l'usage, sur un vrai
  téléphone. On part de valeurs classiques et on règle pendant T7.
- **Horodatage sur le web** : sokol_app ne fournit pas l'heure de chaque événement ;
  on utilise l'heure de réception (`sokol_time`), précise à la frame près, ce qui
  suffit pour un runner.
- **Safari iOS** : il peut encore intercepter certains gestes (retour arrière par
  glissement depuis le bord) ; à vérifier sur un appareil.

## Journal

- 2026-12-06 — Fiche rédigée, en attente de validation.
- 2026-12-06 — Fiche validée par l'utilisateur : chantier `Planifié`.
- 2026-12-06 — Chantier démarré : statut `En cours`, T1 à T6 confiées à un agent
  (arrêt à la pause ⏸ avant T7).
- 2026-12-06 — T1 à T6 faites (arrêt à la pause ⏸, T7 attend la validation).
  - Fait : module `engine/input` (événements, `GestureRecognizer`) ; `FixedQueue` dans
    `core` ; `platform` traduit sokol_app → `input::Event`, horodatés avec
    `sokol_time` (ajouté à l'unité d'implémentation sokol de
    `cmake/Dependencies.cmake`), livrés à `Application::frame(frame_time, now, events)` ;
    onglet masqué via `emscripten_set_visibilitychange_callback` dans
    `engine/platform/src/web/bridge.cpp` (premier fichier du pont) ; `sim::Command`,
    `sim::Controls` (table touches/gestes, focus perdu → `Pause`), `CommandClock`,
    `Simulation::push` et test de déterminisme ; coque web : `touch-action: none` et
    `overscroll-behavior: none` sur toute la page, pas de sélection, pas de menu
    contextuel, pas de pincement iOS (`gesture*`).
  - Provisoire dans `app/main.cpp` : `InputLog` journalise les événements bruts (sauf le
    survol de la souris) et chaque ordre (`command <t> <ordre> (sim <t>)`). À retirer
    ou à mettre derrière un réglage en T7.
  - Vérifié : tests, natif (événements souris et `FocusLost` → `Pause` en changeant
    d'application), compilation web-webgpu et web-webgl2, `bun run build`.
  - Reste à vérifier par l'utilisateur : clavier, souris et tactile dans un navigateur
    (console) et sur téléphone, onglet masqué, absence de défilement/zoom/menu.
  - Le `Pause` n'a encore aucun effet sur la simulation (il est seulement enregistré
    dans `State`) : l'effet visible viendra avec T7 ou C13.
  - Pièges : `cmake --preset web-*` lancé hors `just` (sans `EMSCRIPTEN_ROOT`) casse le
    cache du build web, supprimer `build/web-*` et repasser par `just compile` ;
    `FixedStepClock::advance` plafonne à 0,25 s, en tenir compte dans les tests ;
    clang-tidy exige des virgules finales dans les listes d'initialisation sur plusieurs
    lignes et refuse les `?:` imbriqués.
- 2026-12-06 — T1 à T6 validées par l'utilisateur, qui a vérifié en natif et sur
  iPhone (Safari, logs par Web Inspector) : swipes reconnus, pas de défilement ni de
  zoom, pause à la perte de focus. Les deux décisions de T4 sont validées. Remarque
  hors périmètre : le canvas ne couvre pas les zones sous la barre d'état et la barre
  d'outils de Safari (notée dans la roadmap §7, à traiter avec C20).
- 2026-12-06 — T7 et T8 faites. Statut laissé `En cours` : l'utilisateur valide le
  ressenti puis passe le chantier à `Terminé`.
  - Fait : `sim::GridDemo` dans `State`, pause réelle (`paused`, `play_time`), tests de
    la grille (bornes, une case par ordre, pause et reprise) ; troisième panneau du
    labo (à gauche en paysage, en haut en portrait) : grille 3×3, carré doré lissé par
    `smooth_damp`, deux barres blanches en pause, et dessous un petit pavé 3×3 qui
    allume le dernier geste (direction du swipe, centre pour un tap ; turquoise au
    doigt, violet à la souris), puis s'atténue. Le labo n'ayant pas de texte, le geste
    est montré par des formes. `InputLog` est désactivé par défaut (`kLogInput`).
  - Les trois panneaux rapetissent un peu par rapport aux deux d'avant (6 × 2 au lieu
    de 4 × 2).
  - Vérifié : tests, lint, format, natif qui démarre sans erreur ASan, web-webgpu et
    web-webgl2 compilent. Pas de capture d'écran possible ici : l'aspect est à vérifier.
  - Réglages de ressenti : `input::kSwipeDistance`, `kTapSlop`, `kTapMaxDuration`
    (`engine/input/include/g2t/input/gesture.hpp`) ; `AnimationLabView::kGridSmoothTime`
    (`game/view/include/g2t/view/animation_lab_view.hpp`) ; `kGestureFade` et tailles
    de la grille (`game/view/src/animation_lab_view.cpp`).
- 2026-12-06 — Démo validée par l'utilisateur en natif et sur téléphone (clavier,
  souris, swipes, pause et reprise), ainsi que la règle de pause de T7. Réglages de
  ressenti conservés. Chantier `Terminé`.
