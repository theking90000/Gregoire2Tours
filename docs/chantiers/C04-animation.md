# C04 — Animation, lissage et transitions

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon (à valider) | J1 | — |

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
- **Lissage** : `damp` (décroissance exponentielle) et `smooth_damp` (ressort
  critiquement amorti, sans dépassement), pour scalaires, vecteurs, angles et
  quaternions.
- **Ressorts** : paramétrés par **fréquence** (Hz) et **taux d'amortissement**
  (< 1 = rebond, 1 = critique), résolus de façon stable même avec un grand `dt`.
- **Tweens et timelines** sans allocation pendant le jeu : capacité fixe, objets
  référencés par handle, annulables, enchaînables (séquence, parallèle, délai).
- **Courbes à points clés** (Hermite, tangentes réglables) pour les animations
  qu'aucune fonction d'easing ne décrit bien.

## Interfaces

À remplir au fil des tâches.

- `g2t/core/math/*.hpp` : …
- `g2t/anim/*.hpp` : …

## Tâches

- [ ] T1 — **Maths de base** : `Vec2`, `Vec3`, `Vec4`, `Quat`, `Mat4` ; `lerp`,
  `clamp`, `saturate`, `remap`, `smoothstep`, angles (`wrap_angle`, `lerp_angle`) ;
  quaternions (`slerp`, axe-angle, depuis des angles d'Euler) ; matrices (translation,
  rotation, échelle, `look_at`, `perspective`). *(critère : tests sur chaque opération,
  `constexpr` là où c'est possible)*
- [ ] T2 — **Module `anim` et easing** : création du module, toutes les fonctions
  d'easing, `cubic_bezier`, énumération `Ease`. *(critère : tests : f(0)=0, f(1)=1,
  symétrie in/out, monotonie là où elle est attendue)*
- [ ] T3 — **Lissage** : `damp` et `smooth_damp` pour `f32`, vecteurs, angles,
  quaternions. *(critère : test qui fait tourner le même lissage à 30, 60 et 144 Hz et
  vérifie que les trajectoires coïncident)*
- [ ] T4 — **Ressorts** : `Spring<T>` (fréquence, amortissement). *(critère : stable
  avec `dt` = 0,25 s ; amortissement 1 sans dépassement ; < 1 rebondit)*
- [ ] T5 — **Tweens et timelines** : `Tween<T>`, `Timeline` (séquence, parallèle,
  délai), stockage à capacité fixe et handles. *(critère : tests d'enchaînement,
  d'annulation, de dépassement de capacité ; aucune allocation après l'initialisation)*
- [ ] T6 — **Courbes à points clés** : `Curve` (Hermite). *(critère : tests de passage
  par les points et de continuité)*
- [ ] T7 — **Interpolation sim → rendu** : aide générique pour mélanger états précédent
  et courant (position par `lerp`, rotation par `slerp`, angles qui passent par ±π).
  *(critère : tests ; utilisée par la vue)*
- [ ] T8 — **Labo d'animation** : remplace `view::TriangleView` par une vue 2D
  provisoire (carrés instanciés, un seul shader) : une ligne par courbe d'easing qui
  fait des allers-retours, un suiveur `smooth_damp` et un suiveur ressort qui
  poursuivent une cible changeant de place toutes les 1,5 s. *(critère : visible en
  natif et sur le web, fluide, sans saccade)*
- [ ] T9 — **Documentation** : section « Interfaces » ci-dessus, graphe de dépendances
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
