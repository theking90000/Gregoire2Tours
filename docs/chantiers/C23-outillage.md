# C23 — Vérifications rapides (outillage de développement)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | transverse (avant J3) | C07, C09 (`world-check`), C16 (`just smoke`) |

## Objectif

Rendre les vérifications **rapides sans les rendre moins exigeantes** *(demandé par
l'utilisateur, 2026-12-11 : « il faut que ça reste du code propre mais exécuté sans la
lourdeur inutile » ; une tâche d'une heure devrait en prendre dix minutes)*. Quand le
chantier est fini :

- `just test` donne sa réponse en **moins de 15 s** après un petit changement
  (aujourd'hui ≈ 80 s) ;
- chaque vérification lourde a **sa propre commande**, lancée quand le travail touche
  ce qu'elle vérifie, et **toujours** avant de clore une tâche ;
- les règles « quoi lancer, quand » sont écrites dans `AGENT.md` et dans le modèle de
  brief de `docs/MANAGER.md`, pour que les sous-agents ne relancent plus tout à
  chaque commit ;
- rien n'est retiré : aucun test supprimé, aucune règle de lint assouplie, aucune
  vérification de faisabilité affaiblie.

## Mesures de départ (2026-12-11, Mac 10 cœurs, rien à recompiler)

| Étape | Temps | Remarque |
|---|---|---|
| `ctest` (native-debug, ASan + UBSan) | 30 s | un seul exécutable de tests, lancé seul : rien en parallèle |
| `world-check --seeds 100` (dans `just test`) | 47 s | dont ≈ 42 s pour les 10 816 paires de tronçons ; demande aussi un build native-release |
| `world-check --seeds 100 --pairs 0` | 5 s | tronçons seuls et parties |
| `just lint` (clang-tidy) | 54 s | tous les fichiers, un seul processus |
| `just fmt-check`, `just test-assets` | ≈ 1 s | — |
| `just smoke` (C16) | 2 à 3 min | AGENT.md le demande avant chaque commit de rendu |

### Détail (T1)

- **Binaire de tests** : 346 cas, 102 707 assertions, 29 s lancé seul (`-O0`, ASan +
  UBSan + LeakSanitizer). Deux fichiers font 90 % du temps :
  `tests/world/feasibility_tests.cpp` (11 cas, 20,4 s) et
  `tests/world/world_tests.cpp` (18 cas, 6,1 s) ; les 54 autres fichiers tiennent en
  ≈ 2,5 s. Cas les plus lents : « the game's segments are read, and the first of each
  family passes » 9,6 s, « each motif has a way through, replayed in the simulation »
  5,1 s, « junctions keep the routes and the rhythm, over many seeds » 3,4 s, puis
  1,6 s, 1,5 s, 1,3 s ; tous les autres sous la seconde.
- **Coût d'un processus de test** : ≈ 0,06 s seul, mais ≈ 0,4 s de CPU (dont ≈ 0,25 s
  pour LeakSanitizer à la sortie) quand dix démarrent ensemble. Un processus par cas
  (346) coûte donc plus qu'il ne rapporte (essayé : 25 à 35 s).
- **Niveau d'optimisation** : le même binaire en `-O1` (sanitizers gardés) passe les
  346 cas en 5,9 s au lieu de 29 s (cas le plus lent : 1,5 s au lieu de 9,6 s).
- **Petit changement** (un `.cpp` de `game/world` touché) : recompilation
  native-debug 2,6 s + native-release 1,3 s.
- **`world-check --pairs 0`** : 1,4 s pour 10 seeds, 2,1 s pour 30, 4,3 s pour 100
  (les tronçons seuls : 1,1 s).
- **clang-tidy** : 116 fichiers, 52 s en un processus ; `run-clang-tidy -j 10` (fourni
  avec LLVM) : 17 s, mêmes avertissements. Le lint n'est **pas propre** aujourd'hui :
  19 avertissements distincts (`readability-trailing-comma`, `bugprone-signed-bitwise`,
  `bugprone-float-loop-counter`, `cppcoreguidelines-pro-bounds-pointer-arithmetic`)
  dans `game/world`, `tests/world` et `tools/world-check` ; `WarningsAsErrors` est
  vide, donc `just lint` ne fait jamais échouer.
- `just test-assets` 0,5 s, `just fmt-check` 0,5 s.

### Temps avant / après (T4, 2026-12-11, Mac 10 cœurs : 4 performants + 6 économes)

| Étape | Avant | Après | Remarque |
|---|---|---|---|
| `ctest` (native-debug, sanitizers) | 30 s | 3 s | découpé en 43 tests `ctest -j 10`, et `-O1` (décision 5) ; parallélisme seul : ≈ 13 s |
| `just test`, rien à recompiler | ≈ 80 s | ≈ 7 s | les paires et les 100 seeds sont passées dans `just check` |
| `just test` après un petit changement (un `.cpp` de `game/world`) | ≈ 85 s | 7,9 s | recompilation debug + release comprise ; un en-tête très inclus coûte plus |
| `just lint` (116 fichiers) | 52 s | 16,5 s | `run-clang-tidy -j 10`, mêmes 19 avertissements |
| `just lint-changed` (un en-tête de `game/world` modifié) | — | 8 s | 3 fichiers |
| `just world-check` complet (2 000 seeds) | — | 1 min 55 | inchangé, à part |
| `just smoke` | 2 à 3 min | 1 min 40 | inchangé ; le jeu en `-O1` démarre plus vite |
| `just build` (deux builds web + Vite, déjà configurés) | — | 20 s | — |
| `just check` (sans option) | — | 1 min 36 | `just test`, `world-check --seeds 100` avec paires (≈ 50 s), lint complet, `web-webgpu` |

## Périmètre

**Dans le périmètre :**
- découper `just test` : tests + vérification rapide des tronçons par défaut ; la
  vérification complète (paires, centaines de seeds) dans une commande à part
  (`just world-check` existe : en faire la vérification « monde » officielle) ;
- **paralléliser** ce qui tourne en série : tests (découpage du binaire doctest en
  morceaux lancés en parallèle par `ctest`, ou options de doctest), clang-tidy
  (plusieurs processus) ;
- `just lint` sur les **fichiers modifiés** (par rapport au dernier commit ou à
  `main`) en plus de la version complète ;
- une commande de **fin de tâche** (`just check`, par exemple) qui lance tout ce qui
  est requis, avec des options selon la nature du travail (monde, rendu, web) ;
- les règles écrites (AGENT.md §10, §11 ; MANAGER.md, modèle de brief) ;
- un tableau des temps avant/après.

**Hors périmètre :**
- la performance du jeu lui-même (C20) ;
- l'intégration continue (CI) en ligne : rien n'est poussé sans accord ;
- changer le contenu des tests ou des règles de lint (seulement leur façon de
  tourner).

## Décisions de conception

Validées par l'utilisateur le 2026-12-11.

1. **Trois niveaux de vérification.**
   - **Rapide** (`just test`, à chaque commit, < 15 s visé) : tous les tests C++ et
     JS, la vérification de chaque tronçon seul et quelques seeds, `fmt-check`.
   - **Ciblée** (selon ce que la tâche touche) : `just world-check` complet si
     tronçons, difficulté ou génération du monde ; `just smoke` si rendu, shaders ou
     ambiances ; compilations web si shaders ou coque web ; `just lint` sur les
     fichiers modifiés.
   - **Fin de tâche** (`just check`, avant de cocher une tâche) : tout, lint complet
     compris. Une tâche n'est jamais cochée sans.
2. **Les tests restent en native-debug** (ASan + UBSan) : c'est ce qui attrape les
   erreurs de mémoire. On gagne en les lançant en parallèle, pas en retirant les
   sanitizers.
3. **Rien n'est supprimé ni affaibli** : même nombre de tests, mêmes règles, même
   vérification des paires ; un test compte le nombre de cas avant/après.
4. **Les règles sont écrites là où les agents les lisent** (AGENT.md et le brief) :
   c'est la vraie cause des tâches d'une heure (tout relancé à chaque commit).
5. **native-debug compile en `-O1`** (C23 T2, validé par l'utilisateur le 2026-12-11) : le
   parallélisme seul laisse `ctest` à ≈ 13 s (le cas le plus lent fait 9,6 s, et plus
   quand tous les cœurs sont pris) : l'objectif de 15 s pour tout `just test` n'était
   pas tenable. `-O1` est le niveau conseillé par AddressSanitizer : mêmes
   sanitizers, mêmes vérifications, tests ≈ 5 fois plus rapides. Revers : dans un
   débogueur, quelques variables apparaissent « optimized out » ; `just dev` tourne
   plus vite. Pour revenir en arrière : retirer `add_compile_options(-O1)` du
   `CMakeLists.txt` racine.
6. **Niveau de base de `just check`** (C23 T3, validé par l'utilisateur le
   2026-12-11) : `just world-check --seeds 100` paires comprises (l'ancien contenu de
   `just test`, rien n'est retiré) ; l'option `world` le remplace par le
   `world-check` complet.

## Interfaces

### Tests découpés pour `ctest -j` (T2)

- `cmake/DoctestCases.cmake`, lu par `ctest` à chaque lancement (`TEST_INCLUDE_FILES`
  de `tests/CMakeLists.txt`) : enregistre le binaire `g2t_tests` en **plusieurs tests
  ctest**. Les cas des fichiers lents (`g2t_test_slow_files` dans
  `tests/CMakeLists.txt` : `feasibility_tests.cpp`, `world_tests.cpp`) tournent un
  par processus (`g2t_tests/feasibility_tests/009 <nom>`) ; les autres par groupes de
  24 (`g2t_tests/001-024 from <premier nom>`). 43 tests ctest.
- Un cas est choisi par son **rang** (`--order-by=file --first=N --last=N`, avec
  `--source-file` / `--source-file-exclude`), jamais par son nom (les noms contiennent
  `,` `;` `[`). Le script vérifie que les morceaux couvrent exactement le compte du
  binaire, sinon `ctest` échoue au démarrage.
- **Ajouter un fichier de tests lent** (des cas de plusieurs secondes) : l'ajouter à
  `g2t_test_slow_files`. Sinon rien à faire : un nouveau cas est pris automatiquement.
- `ctest -R feasibility` lance les cas dont le nom contient « feasibility ».
- **Nombre de cas** : 346 avant, 346 après (vérifié : l'union des listes
  `--list-test-cases` de chaque test ctest est exactement la liste du binaire, chaque
  cas une fois). Les assertions passent de 102 707 à 102 771 : certains cas, lancés
  seuls, font deux vérifications de plus (le chargement partagé des fichiers du monde,
  refait dans chaque processus) ; aucune n'en fait moins.
- `just test` lance `ctest -j <cœurs>` (`jobs` du justfile : `sysctl -n hw.ncpu`, sinon
  `nproc`).

### Commandes (T3)

| Commande | Niveau | Ce qu'elle lance |
|---|---|---|
| `just test` | rapide, avant chaque commit | `fmt-check` ; compile native-debug et native-release ; `just test-assets` (`bun test`) ; `ctest -j <cœurs>` ; `world-check --seeds 20 --pairs 0` (chaque tronçon seul aux deux vitesses et tempos, 20 seeds, rapport dans `build/world/test-report.json`) |
| `just world-check [options]` | ciblé : tronçons, difficulté, génération | inchangé : chaque tronçon, les 10 816 paires, 2 000 seeds, progression ; `build/world/segments-report.json` |
| `just smoke` | ciblé : rendu, shaders, ambiances | inchangé |
| `just lint [fichiers]` | complet (fin de tâche) | `run-clang-tidy -j <cœurs>` sur toutes nos sources, ou sur les fichiers donnés ; chaque avertissement une fois (un en-tête vu par plusieurs fichiers) ; copie dans `build/lint.log` ; dernière ligne `lint: N files, K warnings` |
| `just lint-changed [base]` | ciblé, en cours de tâche | `just lint` sur les sources modifiées depuis `base` (défaut `HEAD` ; fichiers non committés et nouveaux compris) et sur les sources qui incluent directement un en-tête modifié |
| `just check [kinds]` | fin de tâche : porte pour cocher | toujours : `just test`, `just world-check --seeds 100` (paires comprises, l'ancien contenu de `just test`), `just lint` complet, `just compile web-webgpu`. `world` : `just world-check` complet (2 000 seeds) au lieu des 100 ; `render` : `just smoke` et `just compile web-webgl2` ; `web` : `just build` (deux builds web + Vite) ; `all` : tout. Ex. `just check world render`. Échoue au premier échec ; dernière ligne `check: all passed (…)` |

- `jobs` (justfile) : nombre de cœurs, `sysctl -n hw.ncpu` (macOS) ou `nproc`.
- `run-clang-tidy` est fourni avec LLVM (Homebrew : `/opt/homebrew/opt/llvm/bin`).
- Le lint ne fait **pas** échouer sur un avertissement (`WarningsAsErrors` vide,
  inchangé) : il faut lire sa dernière ligne. Les 19 avertissements existants sont
  notés dans les mesures (T1), corrigés en T5 : 0 aujourd'hui.

## Tâches

- [x] T1 — **Mesurer** : temps de chaque étape, et le détail du binaire de tests
  (suites les plus lentes). *(critère : tableau dans la fiche)*
- [x] T2 — **Tests en parallèle** : découper l'exécution des tests pour que `ctest`
  les lance sur plusieurs cœurs, sans en perdre un. *(critère : même nombre de cas,
  temps divisé)*
- [x] T3 — **Trois niveaux** : `just test` rapide, `just world-check` complet à part,
  `just lint` complet et sur fichiers modifiés (en parallèle), `just check` de fin de
  tâche avec ses options. *(critère : `just test` < 15 s après un petit changement ;
  `just check` lance tout)*
- [x] T4 — **Règles écrites** : AGENT.md §9, §10, §11 et modèle de brief de MANAGER.md ;
  tableau avant/après. *(critère : un agent sait quoi lancer et quand sans
  demander)*
- ⏸ Pause : validation par l'utilisateur (il lance `just test` et `just check` et
  regarde les temps).
- [x] T5 — **Corriger les 19 avertissements clang-tidy existants** (demandé par
  l'utilisateur le 2026-12-11, retouches autorisées dans `game/world`, `tests/world`,
  `tools/world-check`, sans changer le comportement ; `WarningsAsErrors` reste vide :
  le lint reste non bloquant). *(critère : `just lint` affiche 0 warnings,
  comportement inchangé)*

## Critères de fin

- `just test` répond en moins de 15 s après un petit changement.
- Les vérifications complètes tournent toujours avant de clore une tâche.
- Aucun test, aucune règle ni aucune vérification n'a disparu.

## Risques et questions ouvertes

- **Les tests qui partagent un état** (fichiers, globales) peuvent casser une fois
  lancés en parallèle : à repérer en T2, à corriger plutôt qu'à remettre en série.
- **Un agent qui ne lance que le rapide** et oublie la fin de tâche : d'où la règle
  écrite et `just check` comme seule porte pour cocher une tâche.

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`) à la demande
  de l'utilisateur, après C16 ; mesures de départ ci-dessus.
- 2026-12-11 — Fiche **validée par l'utilisateur** (statut `Planifié`).
- 2026-12-11 — Chantier démarré (statut `En cours`) par un sous-agent : T1 à T4, pause avant validation.
- 2026-12-11 — **T1 à T4 faites**, pause ⏸ : l'utilisateur valide en lançant
  `just test` et `just check`. Fait : mesures (T1) ; tests découpés en 43 tests
  `ctest` par `cmake/DoctestCases.cmake` et native-debug en `-O1` (T2 : 30 s → 3 s,
  346 cas avant et après) ; `just test` rapide, `just lint` parallèle,
  `just lint-changed`, `just check [world|render|web|all]` (T3) ; règles « quoi lancer,
  quand » dans AGENT.md §9, §10, §11 et le brief de MANAGER.md, tableau avant/après
  (T4). Reste : validation, puis clôture. À confirmer : décision 5 (`-O1`). Pièges :
  un processus de test sous LeakSanitizer coûte ≈ 0,4 s de CPU quand dix démarrent
  ensemble (un processus par cas, 346, était plus lent qu'en série) ; les noms de cas
  contiennent `,` `;` `[`, d'où le choix des cas par rang et non par nom
  (`doctest_discover_tests` filtre par nom) ; certains cas font deux assertions de
  plus lancés seuls (chargement partagé refait), ce n'est pas un cas perdu ; le lint
  a 19 avertissements existants (dans `game/world`, `tests/world`,
  `tools/world-check`, hors périmètre : code du jeu et des tests ; corrigés en T5) et
  ne fait jamais échouer ; le premier `just compile native-debug` après ce chantier recompile tout
  (≈ 30 s, `-O1`).
- 2026-12-11 — **Pause validée par l'utilisateur** (T1 à T4, temps, décisions 5 et 6).
  **T5 faite** : les 19 avertissements clang-tidy existants sont corrigés, `just lint`
  affiche `116 files, 0 warnings` ; `WarningsAsErrors` reste vide (lint non bloquant,
  voulu par l'utilisateur). Aucun NOLINT. Corrections : virgules finales (clang-format
  passe alors les listes à un élément par ligne ; les `std::array` en `{{ … }}`
  deviennent `std::to_array<Tier>({ … })`, même type) ; opérations de bits gardées en
  `ObstacleTypes` (non signé) par `static_cast` comme ailleurs dans `world.cpp`, et
  une petite lambda `bits({…})` dans `difficulty_tests.cpp` ; boucles à pas flottant
  remplacées par un compteur entier (`at = 400 × step`, et `start + 400 × step` dans
  `progression.cpp`) ; le décalage de `recent_families_` passe par un `std::span`
  au lieu de `end() - 1` (`modernize-use-ranges` refuse `std::shift_right`, et
  `std::ranges::shift_right` manque à certaines bibliothèques). Comportement
  inchangé : 346 cas passent ; `just world-check` complet donne le même rapport
  (seul `wallSeconds` change) et la même empreinte des mondes (0x5bf266c8e16de1e5).
  `just check world` : 2 min 54, passe.
- 2026-12-11 — **Chantier validé par l'utilisateur** (statut `Terminé`). Pas de
  nouvelle version : rien ne change pour le joueur (exception ajoutée à la règle des
  versions, ROADMAP §1).
