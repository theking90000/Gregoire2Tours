# C04 — Animation, lissage et transitions

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 | — |

## Objectif

Donner au moteur les outils qui rendent **tout mouvement fluide et naturel** : l'avion
qui se penche et revient, la caméra qui suit avec souplesse, les menus qui glissent,
les chiffres du score qui gonflent. Ces outils sont la base mathématique de tout ce qui
bouge dans le jeu ; aucun autre chantier n'anime quoi que ce soit « à la main ».

Quand le chantier est fini, on voit à l'écran un **labo d'animation** : des formes qui
bougent avec chaque courbe d'easing, un objet qui suit une cible avec un lissage et un
autre avec un ressort, et le rendu reste identique que l'écran tourne à 30, 60 ou 120 Hz.

## Périmètre

**Dans le périmètre :**
- la bibliothèque mathématique de base (vecteurs, quaternions, matrices), qui n'existe
  pas encore et dont l'animation a besoin ;
- easing, lissage, ressorts, tweens et timelines, courbes à points clés ;
- l'interpolation simulation → rendu généralisée ;
- un labo d'animation visuel provisoire, qui remplace le triangle.

**Hors périmètre** (et chantier qui s'en charge) :
- la caméra 3D et le rendu de modèles (C01) ;
- les mouvements de l'avion eux-mêmes (C05) ;
- les transitions d'interface (C12, qui utilisera ces outils) ;
- le chargement des courbes depuis des fichiers (C02) : ici, les courbes sont définies
  dans le code ;
- le réglage en direct des courbes dans ImGui (C19).

## Décisions de conception

- **Bibliothèque mathématique maison**, dans `engine/core` (`g2t/core/math/…`) :
  petite, `constexpr`, au style du projet, testée. Pas de glm (lourd à compiler, style
  différent). Conventions : repère main droite, Y vers le haut, l'avion vole vers −Z ;
  matrices colonne-majeure (comme les shaders).
- **Espace de noms des maths : `g2t`** (pas `g2t::math`) : `Vec3`, `Quat`, `Mat4` sont
  du vocabulaire partagé par tout le moteur, comme `u32` ou `Seconds`.
- **Nouveau module `engine/anim`** (`g2t::anim`), qui ne dépend que de `core` et
  n'utilise ni GPU ni plateforme. `sim`, `view` et `ui` peuvent en dépendre : graphe de
  `AGENT.md` §4 à mettre à jour.
- **Le temps est toujours passé explicitement** (`dt`) : aucune horloge globale. Les
  fonctions de lissage donnent le même résultat quel que soit le découpage du temps
  (indépendance au framerate), ce que les tests vérifient.
- **Easing** : la série classique (sine, quad, cubic, quart, quint, expo, circ, back,
  elastic, bounce), en in / out / in-out, plus `cubic_bezier` (comme en CSS, pratique
  pour reprendre une courbe dessinée dans un outil). Sélectionnables par une énumération
  pour pouvoir les décrire en données plus tard.
  *Mise en œuvre (validée le 2026-12-06)* : chaque famille est définie par sa
  courbe In ; Out et InOut en sont déduites, donc exactement symétriques. Pour Back et
  Elastic, l'InOut diffère donc légèrement de celui de Penner / easings.net, qui ajuste
  ses constantes. `cubic_bezier` est un type appelable `CubicBezier`.
- **Lissage** : `damp` (décroissance exponentielle) et `smooth_damp` (ressort
  critiquement amorti, sans dépassement), pour scalaires, vecteurs, angles et
  quaternions.
  *Mise en œuvre (validée le 2026-12-06)* : `damp` se règle par une demi-vie (secondes), plus parlante qu'un
  taux. `smooth_damp` reprend la formule de Gems 4 mais avec la vraie exponentielle au
  lieu de son approximation polynomiale : le pas devient exact, donc indépendant du
  framerate au bit près, et le surcoût est négligeable. Le garde-fou anti-dépassement
  d'Unity n'est pas repris : depuis le repos, un ressort critique ne dépasse jamais.
- **Ressorts** : paramétrés par **fréquence** (Hz) et **taux d'amortissement**
  (< 1 = rebond, 1 = critique), résolus de façon stable même avec un grand `dt`.
- **Tweens et timelines** sans allocation pendant le jeu : capacité fixe, objets
  référencés par handle, annulables, enchaînables (séquence, parallèle, délai).
  *Mise en œuvre (validée le 2026-12-06)* : la `Timeline` est organisée en
  pistes, une par valeur animée, chacune avec sa file d'étapes (tween, attente). La
  séquence est la file d'une piste ; le parallèle, plusieurs pistes ; le délai, une
  attente ; `wait_for` enchaîne deux pistes. L'annulation porte sur une piste. Les
  valeurs sont stockées en `Vec4` pour qu'une seule `Timeline`, non générique, anime
  tous les types. Le temps restant à la fin d'une étape passe à la suivante : une file
  se joue à l'identique quel que soit le framerate.
- **Courbes à points clés** (Hermite, tangentes réglables) pour les animations
  qu'aucune fonction d'easing ne décrit bien.

## Interfaces

### Maths — `g2t/core/math.hpp` (namespace `g2t`)

`#include <g2t/core/math.hpp>` inclut tout. Repère main droite, Y en haut, l'avion vole
vers −Z ; angles en radians ; matrices colonne-majeure (téléversables telles quelles en
uniform GLSL).

- `math/scalar.hpp` : `kPi`, `kTau`, `radians`, `degrees`, `clamp`, `saturate`,
  `lerp(a, b, t)` (générique, non borné), `inverse_lerp`, `remap`, `smoothstep` ;
  angles : `wrap_angle` (→ [−π, π)), `angle_delta` (plus court chemin signé),
  `lerp_angle`.
- `math/vec.hpp` : `Vec2`, `Vec3`, `Vec4` (agrégats, `Vec3{}` = zéro), opérateurs
  composante par composante (`a * b` aussi), `dot`, `cross`, `length`,
  `length_squared`, `distance`, `normalize` (assert si nul), `normalize_or_zero` ;
  axes du monde `kRight`, `kUp`, `kForward` (= −Z) ; concept `Vector`.
- `math/quat.hpp` : `Quat` (défaut = identité), `Quat::from_axis_angle`,
  `Quat::from_euler(Euler{.pitch, .yaw, .roll})` (lacet, puis tangage, puis roulis, sur
  les axes de l'avion ; angles positifs : nez qui monte, virage à gauche, aile droite
  qui monte), `a * b` (b d'abord), `q * v`, `conjugate`, `normalize`, `slerp`,
  `angle_between`.
- `math/mat4.hpp` : `Mat4` (`columns[4]`, `m[c]`), `Mat4::identity`, `from_columns`,
  `translation`, `scale`, `rotation(Quat)`, `look_at(eye, target, up)`,
  `perspective(fov_y, aspect, z_near, z_far, ClipDepth)`, `m * v`, `a * b`,
  `transpose`, `transform_point`, `transform_vector`. `ClipDepth::ZeroToOne` (Metal,
  D3D11, WebGPU) ou `MinusOneToOne` (GL, WebGL2) : sokol ne normalise pas la profondeur,
  c'est à C01 de passer celle du backend.

```cpp
const Mat4 model = Mat4::translation(position) * Mat4::rotation(Quat::from_euler({.roll = bank}));
const Mat4 clip  = Mat4::perspective(radians(60.0f), aspect, 0.1f, 500.0f, depth) * view * model;
```

Tests : `tests/support/approx.hpp` fournit `g2t::testing::near(a, b)` pour tous ces
types (un quaternion et son opposé sont égaux).

### Animation — `g2t/anim/*.hpp` (namespace `g2t::anim`)

Module `g2t::anim`, dépend seulement de `g2t::core`.

- `anim/ease.hpp` : `enum class Ease : u8` (`Linear`, puis `SineIn`/`SineOut`/`SineInOut`,
  … jusqu'à `Bounce*` ; `kEaseCount`) et `ease(Ease, t)` (t borné à [0, 1]).
  `CubicBezier{x1, y1, x2, y2}` (comme `cubic-bezier()` en CSS), appelable :
  `curve(t)` ; constantes `kCssEase`, `kCssEaseIn`, `kCssEaseOut`, `kCssEaseInOut`.

```cpp
const f32 x = lerp(start, end, ease(Ease::BackOut, elapsed / duration));
const f32 y = kCssEaseInOut(progress);
```

- `anim/smooth.hpp` : lissage indépendant du framerate (solutions exactes, pas
  d'approximation par frame).
  - `damp(current, target, half_life, dt)` : décroissance exponentielle, la moitié de la
    distance restante toutes les `half_life` secondes ; pour tout type `Blendable`
    (`f32`, `Vec2/3/4` ; concept défini dans `core/math/scalar.hpp`) et `Quat` (slerp) ;
    `damp_angle` pour un angle.
  - `smooth_damp(current, target, velocity&, smooth_time, dt)` : ressort critiquement
    amorti (Game Programming Gems 4 / Unity, sans vitesse max) ; l'appelant garde
    `velocity` entre les frames. Versions `Blendable`, `smooth_damp_angle`, et `Quat`
    (vitesse en `Vec4`, à démarrer à zéro).

```cpp
camera = damp(camera, plane_position, 0.15f, dt);
bank   = smooth_damp_angle(bank, target_bank, bank_velocity, 0.3f, dt);
```

- `anim/spring.hpp` : `Spring<T>` (agrégat, `T` `Blendable`) : `value`, `velocity`,
  `target`, `frequency` (Hz, raideur), `damping_ratio` (< 1 rebondit, 1 critique,
  > 1 lent) ; `update(dt)`. Résolution par la solution exacte de l'oscillateur amorti
  (trois régimes) : stable pour tout `dt`, indépendante du découpage du temps.

```cpp
Spring<Vec3> follower{.value = start, .frequency = 1.5f, .damping_ratio = 0.6f};
follower.target = target_position;
follower.update(dt); // puis lire follower.value
```

- `anim/interpolate.hpp` : `interpolate(a, b, t)` (lerp pour `Blendable`, slerp pour
  `Quat`) et concept `Interpolable`. Un type du jeu s'y joint en déclarant son propre
  `interpolate` à côté de lui (trouvé par ADL) : `Tween` et `StateBlend` l'acceptent
  alors. `StateBlend{alpha}` mélange états précédent et courant de la simulation pour le
  rendu : `blend(prev, curr)` (lerp ou slerp selon le type), `blend.angle(prev, curr)`
  pour un angle en `f32` qui traverse ±π.

```cpp
const StateBlend blend{clock.alpha()};
const Vec3 position = blend(previous.position, current.position);
const f32  heading  = blend.angle(previous.heading, current.heading);
```

- `anim/tween.hpp` : `Tween<T>` (agrégat : `from`, `to`, `duration`, `ease`,
  `elapsed`) : `update(dt)`, `value()`, `progress()`, `finished()` ; pour les cas
  simples où son propriétaire le fait avancer lui-même.
- `anim/timeline.hpp` : `Timeline` (capacité fixe `TimelineCapacity{.tracks, .steps}`,
  allouée une fois dans le constructeur). Une **piste** (`Track<T>`, handle
  générationnel ; `T` = `f32`, `Vec2/3/4` ou `Quat`) porte une valeur et une file
  d'étapes jouées dans l'ordre : `tween(track, to, duration, ease)` (part de la valeur
  qu'aura la piste à ce moment-là), `wait(track, duration)`. Les pistes jouent en
  parallèle ; `wait_for(suiveuse, meneuse)` fait démarrer la suite de l'une à la fin de
  l'autre. `add(value)`, `remove`, `cancel` (la valeur s'arrête où elle est), `set`
  (annule et saute), `update(dt)`, `value(track)`, `remaining`, `is_playing`,
  `contains`. Plein : `add` rend une piste invalide (`!track`), `tween`/`wait` rendent
  `false`, avec un avertissement dans le log. Handle périmé : ignoré, `value` rend `T{}`.

```cpp
const Track<f32> scale = timeline.add(1.0f);
timeline.tween(scale, 1.3f, 0.12f, Ease::BackOut);
timeline.tween(scale, 1.0f, 0.25f, Ease::QuadInOut);   // enchaîné
timeline.update(dt);                                   // puis timeline.value(scale)
```

- `anim/curve.hpp` : `Curve`, courbe f32 à points clés reliés par des segments
  d'Hermite cubiques ; valeur simple, `constexpr`, au plus `Curve::kMaxKeys` (16) clés,
  sans allocation. `CurveKey{time, value, in_slope, out_slope}` (pentes en unités par
  seconde ; pentes différentes = cassure). Construction par liste de clés (temps
  croissants), ou `Curve::smooth({{t, v}, …})` (pentes Catmull-Rom, extrémités plates).
  `curve(time)` (tient la première / dernière valeur hors des clés), `keys()`,
  `start_time()`, `end_time()`.

```cpp
constexpr Curve kDip = Curve::smooth({{0.0f, 0.0f}, {0.2f, -1.0f}, {0.6f, 0.3f}, {1.0f, 0.0f}});
pitch = kDip(time);
```

### Labo d'animation (provisoire, T8)

À jeter quand C01 apportera la vraie scène ; rien d'autre ne doit en dépendre.

- `sim/animation_lab.hpp` : `sim::AnimationLab` (cible qui change de place toutes les
  `kTargetPeriod` = 1,5 s, suiveurs `smooth_damp` et `Spring`, séquence en boucle dans
  une `Timeline`), avancé par `Simulation::step` ; son instantané `sim::LabState` est
  dans `sim::State::lab`, et déclare `interpolate` pour passer par `StateBlend`.
- `view/animation_lab_view.hpp` : `view::AnimationLabView::render(simulation, alpha,
  aspect_ratio)`, qui remplace `TriangleView`. Deux panneaux carrés, côte à côte en
  paysage, empilés en portrait : une ligne par famille d'easing (In, Out, InOut en
  allers-retours) ; suiveurs (sarcelle : `smooth_damp`, corail : ressort) et cible
  (carré doré creux) ; séquence `Timeline` (carré violet) ; `Curve` « battement de
  cœur » tracée en pointillés, avec un marqueur qui la parcourt.
- Rendu : `view/src/quad_batch.hpp` (privé), rectangles colorés instanciés, un seul
  appel de dessin ; shader `shaders/quads.glsl` (le shader du triangle est supprimé).

Tests : `tests/support/allocations.hpp` (`g2t::testing::allocation_count()`) compte les
allocations du programme de test, pour prouver qu'un bloc n'alloue pas.

## Tâches

- [x] T1 — **Maths de base** : `Vec2`, `Vec3`, `Vec4`, `Quat`, `Mat4` ; `lerp`,
  `clamp`, `saturate`, `remap`, `smoothstep`, angles (`wrap_angle`, `lerp_angle`) ;
  quaternions (`slerp`, axe-angle, depuis des angles d'Euler) ; matrices (translation,
  rotation, échelle, `look_at`, `perspective`). *(critère : tests sur chaque opération,
  `constexpr` là où c'est possible)*
- [x] T2 — **Module `anim` et easing** : création du module, toutes les fonctions
  d'easing, `cubic_bezier`, énumération `Ease`. *(critère : tests : f(0)=0, f(1)=1,
  symétrie in/out, monotonie là où elle est attendue)*
- [x] T3 — **Lissage** : `damp` et `smooth_damp` pour `f32`, vecteurs, angles,
  quaternions. *(critère : test qui fait tourner le même lissage à 30, 60 et 144 Hz et
  vérifie que les trajectoires coïncident)*
- [x] T4 — **Ressorts** : `Spring<T>` (fréquence, amortissement). *(critère : stable
  avec `dt` = 0,25 s ; amortissement 1 sans dépassement ; < 1 rebondit)*
- [x] T5 — **Tweens et timelines** : `Tween<T>`, `Timeline` (séquence, parallèle,
  délai), stockage à capacité fixe et handles. *(critère : tests d'enchaînement,
  d'annulation, de dépassement de capacité ; aucune allocation après l'initialisation)*
- [x] T6 — **Courbes à points clés** : `Curve` (Hermite). *(critère : tests de passage
  par les points et de continuité)*
- [x] T7 — **Interpolation sim → rendu** : aide générique pour mélanger états précédent
  et courant (position par `lerp`, rotation par `slerp`, angles qui passent par ±π).
  *(critère : tests ; utilisée par la vue)* — testée, et utilisée par le labo (T8) :
  `StateBlend` sur `sim::LabState` et sur le temps de la simulation.
- [x] T8 — **Labo d'animation** : remplace `view::TriangleView` par une vue 2D
  provisoire (carrés instanciés, un seul shader) : une ligne par courbe d'easing qui
  fait des allers-retours, un suiveur `smooth_damp` et un suiveur ressort qui
  poursuivent une cible changeant de place toutes les 1,5 s. *(critère : visible en
  natif et sur le web, fluide, sans saccade)*
- [x] T9 — **Documentation** : section « Interfaces » ci-dessus, graphe de dépendances
  de `AGENT.md` à jour.

## Critères de fin

- Tu lances `just dev` ou `just web` et tu vois le labo : les mouvements sont fluides et
  agréables, sur ordinateur et sur mobile.
- `just test` passe, y compris les tests d'indépendance au framerate.
- Les autres chantiers (C05, C12…) n'ont besoin de rien d'autre pour animer.

## Risques et questions ouvertes

- **Déterminisme entre plateformes** : `sin`, `exp`, `pow` peuvent donner des résultats
  très légèrement différents entre natif et Wasm. Sans conséquence tant que les replays
  ne sont pas partagés entre plateformes ; à surveiller si on en fait (§7 de la
  roadmap).
- Le labo 2D est jetable : il sera retiré quand C01 apportera la vraie scène.

## Journal

- 2026-12-06 — Fiche rédigée, en attente de validation.
- 2026-12-06 — Fiche validée, chantier `En cours`. **Fait** : T1 à T7 (maths dans
  `core`, module `anim` : easing, lissage, ressorts, tweens et `Timeline`, courbes,
  `StateBlend`), documentation correspondante (T9 partiel). Tous testés (`just test`),
  `just lint` propre, `web-webgpu` compile. **Reste** : T8 (labo d'animation, attend la
  validation de l'utilisateur), fin de T9, puis les critères de fin. Décisions de mise
  en œuvre (InOut de Back / Elastic, `CubicBezier`, `smooth_damp` exact, `Timeline` en
  pistes) validées par l'utilisateur le jour même.
  **Pièges** :
  - clang lève `-Wmissing-designated-field-initializers` (donc une erreur) quand un
    initialiseur désigné omet un membre sans initialiseur par défaut, même d'un type qui
    en a un : écrire `Vec3 position{};`, jamais `Vec3 position;`, dans un agrégat.
  - clang-tidy : `readability-math-missing-parentheses` et
    `cppcoreguidelines-pro-bounds-avoid-unchecked-container-access` désactivés (ils
    signalaient chaque ligne de calcul) ; complexité cognitive mesurée hors macros
    (sinon les `CHECK` de doctest la font exploser).
  - Les en-têtes tout-template (`smooth`, `curve`, `tween`, maths) ne sont compilés que
    par les tests natifs tant que rien ne les utilise côté jeu : vérifiés une fois à la
    main avec `em++ -fsyntax-only`. T8 les fera entrer dans le build web.
  - `smooth_damp` sur un quaternion n'est indépendant du framerate qu'à 1e-3 près (la
    renormalisation n'est pas linéaire) ; les versions scalaires et vectorielles le
    sont au bit près, ou presque.
  - `Mat4::perspective` demande la convention de profondeur (`ClipDepth`) : sokol ne
    l'unifie pas, C01 devra passer celle du backend.
- 2026-12-06 — **Fait** : T8 et T9. Le labo remplace le triangle (`just dev`,
  `just web`) ; `sim` dépend désormais de `anim`. Vérifié : `just test`, `just lint`,
  `fmt-check`, natif sans warning, `web-webgpu` et `web-webgl2` compilent, l'appli
  native démarre sans erreur dans le log (Metal). **Non vérifié par l'agent** :
  l'aspect à l'écran (pas de capture possible) et l'exécution dans un navigateur,
  surtout sur mobile. **Reste** : validation visuelle par l'utilisateur, puis statut
  `Terminé`. **Pièges** :
  - sokol (cette version) n'a plus `SG_USAGE_STREAM` : un tampon réécrit à chaque frame
    se crée avec `usage.write_transient` et se remplit par `sg_write_buffer_transient`
    avant d'être lié.
  - `git rm` du seul fichier d'un dossier supprime le dossier : le recréer avant d'y
    écrire.
- 2026-12-06 — Labo validé par l'utilisateur : chantier `Terminé`.
