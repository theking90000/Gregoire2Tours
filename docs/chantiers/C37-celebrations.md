# C37 — Célébrations des réussites

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C14, C17, C18, C31 |

## Objectif

Quand le joueur réussit quelque chose, **le jeu le fête** : un mouvement, des éclats,
un petit son. Aujourd'hui, une mission accomplie n'est qu'un bandeau de texte, une
série terminée qu'une ligne sur l'écran de fin, et un nouveau record n'est annoncé
qu'après le crash. Après ce chantier :

- en vol, une mission accomplie, le défi du jour réussi ou le record dépassé se voient
  et s'entendent **sur le coup**, sans gêner le pilotage ;
- l'écran de fin **déroule les réussites une par une** (score, record, missions, série,
  défi), chacune avec son petit effet, le plus beau gardé pour la fin ;
- au retour au titre, le « ×N » du bouton Missions **monte** sous les yeux du joueur
  quand une série vient d'être finie.

Le joueur doit sentir une **hiérarchie** : une mission est un petit plaisir, une série
ou un nouveau record est un moment fort.

## Périmètre

**Dans le périmètre :**
- les moments listés en décision 1 (en vol, fin de partie, titre) ;
- les **animations du score** et quelques étincelles 2D dessinées avec
  l'interface, sans allocation, avec un budget ;
- **cinq sons courts** synthétisés comme ceux de C17 (`tools/audio/sounds.mjs`) ;
- la maquette animée dans la galerie, puis le C++ ;
- l'idée « annonce du record en plein vol » notée en §7 (C14, décision 8) : elle est
  traitée ici et retirée du §7.

**Hors périmètre** (et chantier qui s'en charge) :
- fêter un **achat** dans le hangar (avion ou livrée) : choix 6, recommandé plus tard
  (§7) ;
- changer les règles, les récompenses ou la liste des missions (C31, terminé) ;
- vibrations du téléphone : idée déjà en §7 (réglages) ;
- célébrations liées au classement en ligne (C29, J6).

## Décisions de conception

Les décisions 1 à 6 sont **validées par l'utilisateur** (2026-12-19), après qu'il a
écarté les confettis au profit d'**animations du score**, dans l'esprit de Subway
Surfers (la mécanique, pas le look).

1. **Les moments fêtés, du plus petit au plus fort** :

   | Moment | Où | Animation |
   |---|---|---|
   | Mission accomplie | en vol (le bandeau de C31) | l'étoile du bandeau s'allume avec un rebond, petit son |
   | Objectif du défi du jour atteint | en vol (même bandeau, couleur du défi) | même rebond, son |
   | Record dépassé | en vol, une seule fois par partie | le score du HUD gonfle, passe au doré, « Record ! » bref dessous, son |
   | Score de la partie | fin de partie | le score **compte** de 0 au total, vite puis de plus en plus lent, avec un « tic » qui monte ; à l'arrivée il gonfle, revient, et un reflet le balaie |
   | Pièces de la partie | fin de partie | elles s'ajoutent au total : le compteur de pièces défile et tinte |
   | Nouveau record | fin de partie (le ruban de C14) | le score passe au doré, le ruban frappe avec une petite secousse, son |
   | Missions faites dans la partie | fin de partie (panneau de C31) | les étoiles s'allument l'une après l'autre avec un rebond, petit son chacune |
   | Série terminée | fin de partie (ruban vert de C31) | le « ×N » **vole** du panneau des missions jusqu'au score, s'y pose et passe de ×4 à ×5 avec un rebond, courte fanfare |
   | Défi du jour payé | fin de partie | « +250 » saute puis s'ajoute aux pièces, son de pièces |
   | Nouveau multiplicateur | écran titre, au retour | la pastille « ×N » du bouton Missions saute et change de chiffre |

   *Pourquoi :* ce sont toutes les réussites que le jeu connaît déjà ; la force de
   l'effet suit la rareté du moment, et tout tourne autour du score, ce que le joueur
   regarde.

2. **En vol, rien ne s'arrête et rien ne cache la piste** : pas de ralenti, pas de
   pause, effets dans la zone du HUD et du bandeau, courts (≤ 1,5 s). *Pourquoi :* le
   joueur esquive à 275 m/s ; une fête qui gêne serait une punition.

3. **À la fin de partie, les réussites passent l'une après l'autre** (score qui
   compte → pièces → record → missions → défi → série), toute la suite tenant en
   **3 s au plus**, et **un toucher accélère** (tout se pose d'un coup, les boutons
   restent utilisables tout de suite). *Pourquoi :* chaque réussite a son instant sans
   que le joueur attende pour rejouer.

4. **Pas de confettis** (choix de l'utilisateur). Seulement quelques **étincelles
   discrètes en 2D** autour du score quand il se pose et des étoiles quand elles
   s'allument, dessinées avec l'interface à partir des calculs sans état de C11/C18
   (`anim::burst_spark`). Les mouvements (gonfler, rebondir, voler, reflet) passent
   par `anim` (`Tween`, `Spring`, `Timeline`). *Pourquoi :* l'animation du score fait
   la fête ; les étincelles la soulignent sans charger l'écran.

5. **Cinq nouveaux sons courts, dans le ton de ceux de C17** : `sfx.tally` (le « tic »
   du score qui compte, joué de plus en plus aigu), `sfx.mission` (deux notes claires
   qui montent), `sfx.record` (petit accord brillant), `sfx.series` (courte fanfare,
   ≈ 1 s), `sfx.reward` (pluie de pièces). La musique **baisse un instant** sous la
   fanfare. *Pourquoi :* le son fait la moitié du plaisir ; la pièce et le bonus ont
   déjà les leurs.

6. **Pas de fête pour les achats dans ce chantier** (noté au §7). *Pourquoi :* le
   hangar a ses propres animations (C15, C33) ; on garde ce chantier sur les
   réussites en jeu.

Décisions techniques (le sous-agent peut les ajuster en le notant) :

7. **Maquette d'abord dans la galerie** (`just gallery`, page « Interface »), comme
   C13, C14, C31 : chaque moment rejouable seul (`?celebrate=mission|challenge|record-flight|score|record|missions|series|reward|title`) et la fin de partie complète ;
   réglages dans une charte `CELEBRATION_STYLE` qui passera dans `MENU_STYLE` (et
   `kMenuStyle`) une fois validée. Les sons s'écoutent sur la page `/sons.html` et, si
   c'est simple, avec la maquette.
8. **Le moteur ne connaît pas les fêtes** : la vue reçoit ce qui vient d'arriver
   (mission faite, record dépassé, série finie : déjà dans `app::GameMissions` et
   `app::GameProgress`) ; le son passe par `app::GameSound`, le seul endroit qui sait
   quel son va avec quoi. Le record en vol se lit en comparant le score de la partie
   au record d'avant la partie (aucune règle de plus).
9. **Budget** : étincelles d'interface en mémoire fixe (≈ 64 au plus à l'écran), un seul
   lot de dessin de plus, aucune allocation en vol (testé comme le bandeau de C31).

10. **Choix de T1–T2** (sous-agent, 2026-12-19 ; *validé par l'utilisateur à la pause, 2026-12-19*) :
    - les **3 s** de la décision 3 comptent depuis le premier compte du score (0,3 s après l'arrivée
      de l'écran) : au pire (record, trois missions, défi et série dans la même partie), la « ×5 » se
      pose à 2,95 s et tout est fini à 3,3 s ; les attentes entre les moments sont alors resserrées
      (×0,8), et une animation peut finir pendant que la suivante commence (les pièces volent encore
      quand le ruban du record frappe : elles ne sont pas au même endroit) ;
    - pour que les pièces « s'ajoutent au total », l'écran de fin montre le **solde** en haut à
      droite (la pilule des pièces du titre) ; en paysage le titre « Partie terminée » rétrécit pour
      lui laisser la place ; le « +250 » du défi (et les pièces de la série au plafond) y volent aussi ;
    - la « ×N » de la série vole vers une **pastille « ★ ×4 »** en haut à droite de la carte, montrée
      seulement quand la partie a fini une série ;
    - le **doré** du score de fin est un dégradé à lui (`#FFFBE6` → `#FFB300`, plus pâle et plus vif
      que celui des titres, déjà jaune), avec un reflet qui repasse toutes les 2,4 s ; celui du HUD
      est le jaune du « ×N » (`#FFD43B`) et **reste** jusqu'à la fin de la partie ;
    - en vol, le bandeau du défi : « Défi du jour réussi ! » en vert, notre pièce à la place de
      l'étoile, le même son que la mission (`sfx.mission`) ; la pastille du titre aussi ;
    - les pièces qui rejoignent le solde tintent avec `sfx.coin` (une par pièce qui vole, 6) ; le
      score qui se pose n'a pas de son à lui (le dernier « tic ») ;
    - la maquette rétrécit le panneau des missions de la fin quand il ne tient pas (décision 18 de
      C31, que le jeu fait déjà) : le cas « Tout à la fois » le demande en paysage.

11. **Choix de T3–T5** (sous-agent, 2026-12-19 ; *validé par l'utilisateur à la clôture, 2026-12-19*) :
    - les sons partent **une image après** ce qui les demande (≈ 16 ms : la vue les donne à
      `app::Interface`, l'app les passe à `GameSound` à l'image suivante) ;
    - le budget de 64 étincelles vaut **par écran et par image** (bandeau, HUD, fin, titre :
      chacun le sien ; ils ne se montrent pas ensemble) ;
    - en vol, le bandeau du défi n'apparaît que si le défi **n'est pas déjà gagné** ce jour-là
      (sinon il ne paie rien) ; le record en vol se compare à `best_score` d'avant la partie ;
    - le toucher qui pose tout à la fin est **muet** (aucun son de ce qui saute) ; l'écran qui
      part (« Rejouer », « Menu ») a tout posé ; un retour à la fin rejoue depuis le début ;
    - le solde de la fin est celui d'avant la partie (`standing.coins` moins les pièces, le défi et
      les pièces de la série de la partie), puis il monte à chaque pièce qui se pose ;
    - la pastille « ×N » du titre ne saute que quand le titre revient **de la fin** (« Menu »)
      après une série finie ; « Rejouer » l'oublie (on ne la voit pas en vol) ; le passage de 0 à
      1 (premier carnet) n'est pas une série finie ;
    - la musique baisse à 35 % sous la fanfare de la série, 1,1 s (`GameSoundSettings::series_music`,
      `series_dip`), revient dès qu'on quitte l'écran ;
    - `kMenuStyle.over.roll` et `missions.over.ribbon.delay` sont retirés de la charte (remplacés
      par `celebration.over.tally` et `view::over_plan`).

## Interfaces

API publiques créées ou modifiées par ce chantier. Tenue à jour au fil des tâches.

### Maquette (T1)

- **Galerie** (`just gallery`, page « Interface », `/interface.html`) : chaque moment seul avec
  `?celebrate=over|score|coins|record|missions|reward|series|mission|challenge|record-flight|title`
  (section « Célébrations (C37) » du panneau, bouton « Rejouer la célébration ») ; sans `?record=` ni
  `?missions=`, les cas « Record battu » et le nouveau cas de missions « Tout à la fois (C37) »
  (`?missions=all` : les trois missions et le défi dans la partie, la série 4 finie → ×5).
  `?screen=over` joue toujours la suite complète ; `&at=` fige un instant ; `?device=` comme avant.
  Toucher l'écran de fin hors des boutons pose tout d'un coup (`state.overSkip`).
  - `over` : la suite complète ; `score`, `coins`, `record`, `missions`, `reward`, `series` : ce moment
    seul (les autres déjà posés), il part à 0,5 s ;
  - `mission`, `challenge` : le bandeau en vol (écran `banner`), avec l'étoile qui rebondit, ou le
    bandeau du défi (titre « Défi du jour réussi ! » en vert, notre pièce au lieu de l'étoile) ;
  - `record-flight` : en vol, le score passe le record à 1 s ;
  - `title` : le titre au retour de la fin de partie, la pastille « ×4 » de « Missions » saute et passe
    à « ×5 » (aussi sans `?celebrate`, chaque fois que le titre vient de la fin d'une partie qui a fini
    une série).
- **Fonctions** (`tools/gallery/menus.js`) :
  - `overPlan(values)` : la suite planifiée, sans état : `{ tally, land, coins, record, stars: [],
    reward, series, end, cues, time(t, skip) }` (instants en secondes de l'écran ; `-Infinity` : déjà
    posé, `null` : absent). Chaque étape part `gap` après que la précédente a tenu la scène `hold`
    (son animation peut continuer) ; si la fin dépasse `tally.delay + budget`, les attentes sont
    resserrées d'un même facteur (au pire, tout à la fois : ×0,8). `cues` : `{ at, sound, pitch }`,
    les sons à jouer (T2) ; `time(t, skip)` : le temps lu par le dessin après un toucher à `skip`.
  - `drawOver(kit, t, values, look, held)` : `values` gagne `balance` (solde avant la partie), `only`
    (un moment seul), `skip` ; le solde en haut à droite (`balancePill`, qui gagne un gonflement),
    la pastille « ★ ×N » en haut à droite de la carte (série finie), le score dessiné chiffre par
    chiffre (`drawScore` : reflet, doré), la carte qui tremble, les pièces / « +250 » / « ×N » qui
    volent (`arcPoint`). En paysage le titre laisse la place du solde ; trop haut, le panneau des
    missions rétrécit jusqu'à 70 % (décision 18 de C31, comme le jeu : `missionsOverHeight(kit,
    missions, k)`, `drawMissionsOver(…, plan, at, a, k)`, qui rend `{ height, reward, ribbon }`).
  - `drawMissionBanner(kit, text, t, challenge = false)` ; `drawTitle(…, { …, badgeChange: { from,
    since } })` ; `drawHud` (`interface.js`) lit `values.recordSince`.
  - Briques : `swellOf(swell, since)` (gonfler puis revenir), `popOf(pop, since)` (arriver de
    grand ou de petit), `drawSparks(batch, scale, burst, seed, cx, cy, since, a)` (étincelles,
    petites étoiles pointues, plafonnées à `sparks.most` par image ; `takeSparkCount()`, affiché
    sous le panneau), `mixHex`.
- **Étincelles** : `tools/ui/burst.mjs` — `burstSpark(burst, seed, index, since)`, copie exacte
  de `anim::burst_spark` pour la forme `Ring` vue de face (`normal` = z, `gravity` le long de y),
  avec `burstDistance`, `burstFall`, `burstDuration` et `mix64` (BigInt, déplacé d'`interface.js`) ;
  testée (`tools/ui/tests/burst.test.mjs`). Le C++ (T3) n'a qu'à appeler `anim::burst_spark` avec
  les mêmes réglages et `offset.x`, `offset.y`.
- **Charte `CELEBRATION_STYLE`** (locale à `menus.js`, exportée ; passera telle quelle dans
  `MENU_STYLE.celebration` ↔ `kMenuStyle.celebration` en T3, membre à membre, courbes en
  `anim::Ease`) :
  - formes communes : un **gonflement** `{ amount, rise, duration }` (grandit de `amount` sur la
    part `rise` en quad-out, revient en back-out : un petit rebond sous 1) ; une **arrivée** `{ from,
    ease, duration }` ; une **gerbe** = membres de `anim::BurstSettings` (`lifeJitter` =
    `life_jitter`, `gravity` = y, en points) ;
  - `gold` (`top` `#FFFBE6`, `bottom` `#FFB300` : le score de fin ; `text` `#FFD43B` : le score du HUD ;
    `fade` 0,2 s) ; `sparks` (couleurs, `inner` 0,32, `most` 64, gerbes `land` 14, `star` 6, `chip` 10) ;
  - `over` : `budget` 3 s (depuis le premier compte), `solo` 0,5 s ; `tally` (0,3 s, 0,9 s,
    `quart-out`, 16 « tics » montant de 12 demi-tons) ; `land` (gonflement 0,28 sur 0,4 s) ;
    `sheen` (0,5 s, 1,6 chiffre de large, repris toutes les 2,4 s une fois doré) ; `coins` (6 pièces
    lancées toutes les 0,05 s, 0,32 s de vol en arc de 60) ; `record` (tremblement 5 points, 22 Hz,
    0,3 s) ; `stars` (une toutes les 0,13 s, arrivée de 0,2 en `back-out` 0,3 s, +2 demi-tons
    chacune) ; `reward` (saut 0,45, vol 0,36 s) ; `series` (vol 0,42 s `cubic-in-out`, arc 70, « ×N »
    de 34 qui grossit de 35 % à mi-chemin ; la pastille gonfle de 0,5) ; `chip` (pastille « ★ ×N ») ;
  - `flight` : `star` (0,18 s après l'arrivée du bandeau, de 0,2 en 0,35 s), `challenge` (titre,
    couleur), `record` (gonflement 0,35 sur 0,45 s, « Record ! » 20, 1,2 s puis fondu 0,25 s) ;
  - `title` : 0,55 s après l'arrivée, gonflement 0,6 sur 0,5 s, chiffres qui glissent en 0,25 s.
- **Durées** de la suite complète (cas « Tout à la fois » + record) : le score compte de 0,3 à 1,2 s,
  pièces 1,26 s, record 1,47 s, étoiles 1,76 / 1,86 / 1,97 s, « +250 » 2,12 s, ruban vert 2,38 s,
  « ×5 » posé à 2,95 s, fin 3,3 s depuis l'arrivée de l'écran (3 s depuis le premier compte).

### Sons (T2)

- **Cinq effets** synthétisés par `tools/audio/sounds.mjs` (comme ceux de C17 : `just sounds sfx.tally
  sfx.mission sfx.record sfx.series sfx.reward`, mêmes octets d'un lancement à l'autre), dans
  `assets/sounds/` et `assets/sounds.json` (le jeu les charge déjà avec les autres, sans s'en servir
  avant T3) :

  | Identifiant | Usage | Durée | Volume prévu |
  |---|---|---|---|
  | `sfx.tally` | « tic » du score qui compte ; le jeu le joue de plus en plus aigu (`pitch` 1 → 2 sur les 16 tics, `overPlan`) | 0,05 s | 0,35 |
  | `sfx.mission` | mission accomplie en vol, chaque étoile de la fin (+2 demi-tons par étoile) ; aussi la pastille du titre | 0,38 s | 0,5 |
  | `sfx.record` | record (en vol, et le ruban de la fin) : montée vers un accord majeur brillant | 0,59 s | 0,6 |
  | `sfx.series` | série terminée : fanfare « ta-ta-ta-taaa » (la musique baissera dessous, T5) | 1,07 s | 0,65 |
  | `sfx.reward` | défi du jour payé : pluie de 14 pièces tirée à graine fixe (`coinRain`) | 0,65 s | 0,55 |

  Les pièces de la partie qui rejoignent le solde reprennent `sfx.coin` (une par pièce qui vole).
  Poids total des sons : **954,7 Ko** (26 sons ; cible < 1 Mio).
- **Où les écouter** : `/sons.html` (`just gallery`, lien « Sons » du panneau) : chaque son, plus
  « Score qui compte » sur la carte de `sfx.tally` et la carte « Fin de partie fêtée (C37) » (toute la
  suite d'une fin qui fête tout, au rythme de `overPlan`). La maquette (`/interface.html`) les joue
  aussi au bon moment (case « Sons (C37) », après un premier clic dans la page) : `view.cues` de
  `compose`, joués par `playCues` au passage de leur instant (rien sur une image figée `?at=`, rien de
  ce qu'un toucher a sauté).
- **Code** : lecture des fichiers de sons partagée par les deux pages, `loadSound(sound)` de
  `tools/gallery/sound-files.js` (sorti de `sons.js`).

### Briques C++ (T3)

- **Charte** : `CELEBRATION_STYLE` est passé tel quel dans `MENU_STYLE.celebration`
  (`tools/ui/menu-style.mjs`) et sa copie `kMenuStyle.celebration` (`MenuStyle::Celebration`,
  `menu_style.hpp` : `Swell`, `SparkBurst`, `Gold`, `Sparks`, `Tally`, `Sheen`, `CoinsFlight`,
  `RecordStrike`, `Stars`, `Reward`, `Series`, `SeriesChip`, `FlightRecord`, `BadgeChange`…),
  comparées membre à membre par `style-cpp.test.mjs` ; `menus.js` garde le nom
  `CELEBRATION_STYLE` (= `M.celebration`). `style.test.mjs` admet une `gravity` nulle.
- **Briques** (`g2t/view/celebration.hpp`, sans état, tout suit du temps depuis le moment) :
  `swell_of(Swell, since)` (gonfler puis revenir, `swellOf`), `pop_of(Pop, since)` (arriver de
  grand ou de petit, `popOf`), `arc_point(from, to, u, arc)` (vol en arc, `arcPoint`),
  `mix_rgb(a, b, t)` (`mixHex`) ; `spark_burst(SparkBurst)` → `anim::BurstSettings` (anneau
  plat face à l'écran, `gravity` en y) ; `SparkBudget` (`begin` à chaque image, `draw(batch,
  échelle, gerbe, graine, centre, since, alpha)` : petites étoiles pointues dans le lot de
  l'écran, au plus `sparks.most` par image, `drawn()`), mêmes nombres que `burst.mjs` (testé).
- **Sons demandés par la vue** : `view::Cheer` (`Tally`, `Coin`, `Mission`, `Record`, `Series`,
  `Reward`), `view::Cue{cheer, pitch}`, liste fixe `view::Cues` (32, le reste est perdu).
- **Plan de la fin** : `view::over_plan(OverMoments{coins, record, stars, reward, series})` →
  `OverPlan` (instants `tally`, `land`, `coins`, `record`, `stars[]`, `reward`, `series`, `end`,
  les « tics » `ticks[]` ; `coin_lands(i)`, `reward_lands()`, `series_lands()` ; `cues(de, à,
  Cues&)` : les sons dont l'instant passe dans `]de, à]`, « tic » de plus en plus aigu, +2
  demi-tons par étoile). Mêmes instants que `overPlan` (testé sur le cas « tout à la fois »).
- **Son** (`app::GameSound`) : les cinq sons trouvés par identifiant (`sfx.tally`, `sfx.mission`,
  `sfx.record`, `sfx.series`, `sfx.reward`) ; `SoundScene::cues` (et le dernier argument de
  `sound_scene`) : chaque `Cue` joue son son à sa hauteur ; sous `sfx.series` la musique baisse
  à `GameSoundSettings::series_music` (0,35) pendant `series_dip` (1,1 s) sur le même écran.
- **Tests** : `tests/view/celebration_tests.cpp` (gonflement, arrivée, arc, couleurs, étincelles
  égales à `burst.mjs`, budget de 64 sans allocation, plan et sons de la fin),
  `tests/app/game_sound_tests.cpp` (les sons des célébrations, la baisse de la musique).

### En vol (T4)

- **Bandeau** (`view::MissionBanner`) : `push(texte, challenge = false)` ; `view::BannerItem{text,
  challenge}` (texte copié) ; l'étoile arrive de petit `flight.star.delay` après le bandeau, avec
  ses étincelles (graine 61), terne avant ; le bandeau du défi : « Défi du jour réussi ! » en vert,
  notre pièce au lieu de l'étoile. `challenge()` (celui montré), `cues()` : `Cheer::Mission` quand
  l'étoile se pose, une fois par bandeau (rien en pause : son temps attend).
- **Défi en vol** (`app::GameMissions::step`) : dans la partie du défi, l'objectif atteint en vol
  donne un `BannerItem` `challenge` (une fois par partie), seulement si le défi n'est pas déjà
  gagné ce jour-là (il ne paierait rien). `fresh()` rend des `view::BannerItem`, comme
  `app::Records::banners`.
- **Record en vol** (`view::Hud`) : `HudFrame` gagne `record` (le record d'avant la partie, 0 :
  aucun, jamais d'annonce à la toute première partie), `game` (l'index de la partie) et `held`
  (pause, compte à rebours : la fête attend). Le score dépasse `record` : une fois par partie, le
  score gonfle (`flight.record.swell`, la pilule suit sa largeur) et passe au jaune du « ×N »
  jusqu'à la fin de la partie, « Record ! » arrive de grand sous la pilule des pièces 1,2 s puis
  s'efface, étincelles autour du score (graine 29), `Cheer::Record`. `record_since()`, `cues()`.
  L'app donne `Records::standing.best_score` (le record ne change qu'à la fin de la partie).
- **Sons** : `app::Interface::take_cues()` rend les sons demandés par le HUD et le bandeau au
  dernier `build` (une fois) ; `main.cpp` les passe à `sound_scene(…, cues)` à l'image suivante
  (une image de retard, ≈ 16 ms).
- **Tests** : `hud_tests.cpp` (une fois par partie, jamais sans record d'avant, tenu en pause,
  rien au milieu de l'écran, sans allocation), `missions_screen_tests.cpp` (son de l'étoile une
  fois, bandeau du défi), `game_missions_tests.cpp` (bandeau du défi une fois, aucun s'il est
  déjà gagné).

### Fin de partie et titre (T5)

- **Écran de fin** (`view::OverScreen`) : `OverFrame::balance` (le solde d'avant la partie ;
  l'app : `Records::standing.coins` moins ce que la partie a payé). La suite suit
  `view::over_plan` (`plan()`, `celebration_time()`) : le score compte (`celebration.over.tally`,
  tics), se pose (gonfle, reflet, étincelles graine 37), six pièces volent de la carte au solde
  (pilule en haut à droite, `OverLayout::balance`, qui gonfle à chaque pièce posée ;
  `balance_text()`), le ruban du record frappe et secoue la carte, le score devient doré (reflet
  toutes les 2,4 s), les étoiles des missions se posent une à une (graines 53 + i), le « +250 »
  du défi saute puis vole au solde, le ruban de la série frappe et sa « ×N » vole à la pastille
  « ★ ×N » en haut à droite de la carte (étincelles graine 41 ; au plafond, les pièces de la
  série volent au solde). `cues()` : les sons de l'image (`Cheer::Tally`, `Coin`, `Record`,
  `Mission`, `Reward`, `Series`). Un toucher hors des boutons (`feed`, `PointerDown` non pris)
  pose tout, sans son ; les boutons marchent toujours. `OverTuning::widest_balance` (le titre en
  paysage lui laisse la place), `chip_right`, `chip_top`, `reward_size`.
- **Titre** (`view::TitleScreen`) : la multiplication montée hors du titre attend ; le titre qui
  revient de la fin (`Title` après `Over`) fait sauter la pastille (`celebration.title` : gonfle,
  l'ancien nombre sort par le haut, le nouveau entre, étincelles graine 71, `Cheer::Mission` à
  0,55 s). `badge_change()` (le nombre d'avant), `cues()`.
- **App** : `Interface::take_cues()` rend aussi ceux de la fin et du titre ; `GameSound` baisse la
  musique sous `Cheer::Series`.
- **Tests** : `over_screen_tests.cpp` (sons une fois chacun, le solde qui monte, toucher qui pose
  tout et boutons, solde à l'écart en portrait et paysage, sans allocation),
  `title_screen_tests.cpp` (pastille au retour de la fin, son une fois, oubliée après
  « Rejouer », pas au premier carnet), `celebration_tests.cpp` (`over_plan` comme la maquette).

## Tâches

- [x] T1 — **Maquette animée dans la galerie** : animations du score (compte, rebond,
  reflet, doré, « ×N » qui vole), étoiles, étincelles discrètes en JS, chaque moment de la décision 1 rejouable seul et la fin de partie
  enchaînée, en portrait et en paysage, toucher pour accélérer ; charte
  `CELEBRATION_STYLE`. *(critère : `just gallery` montre chaque cas ; `just test`
  passe)*
- [x] T2 — **Les cinq sons** dans `tools/audio/sounds.mjs` (`just sounds`), écoutables
  sur `/sons.html` et, si simple, joués par la maquette au bon moment. *(critère : tests
  audio passent, total des sons toujours < 1 Mo)*
- ⏸ **Pause : validation par l'utilisateur** (il regarde la maquette et écoute les sons ;
  réglages demandés appliqués avant de continuer)
- [x] T3 — **Briques C++** : animations du score et étincelles d'interface 2D (mémoire fixe, budget, un lot),
  charte passée dans `MENU_STYLE.celebration` ↔ `kMenuStyle` (`style-cpp.test.mjs`),
  sons ajoutés au catalogue. *(critère : tests unitaires des animations et des étincelles, aucune allocation ;
  `just test`)*
- [x] T4 — **En vol** : bandeau de mission enrichi, objectif du défi atteint, record
  dépassé (une fois par partie), sons. *(critère : tests de la vue et de l'app ; rien
  ne s'affiche au milieu de l'écran ; `just test`)*
- [x] T5 — **Fin de partie et titre** : la suite des réussites (décision 3), toucher
  pour accélérer, pastille « ×N » du titre qui monte, baisse de la musique sous la
  fanfare. *(critère : tests ; `just check web` ; `just test`)*
- ⏸ **Pause : l'utilisateur joue** (`just dev` ou `just web`) et donne ses retours
- [x] T6 — **Retouches** (aucune demandée) demandées après avoir joué ; fiche et `AGENT.md` à jour.
  *(critère : l'utilisateur valide)*

## Critères de fin

- En vol, finir une mission, réussir le défi ou dépasser son record se voit et
  s'entend tout de suite, sans gêner l'esquive.
- L'écran de fin déroule les réussites une par une en 3 s au plus, et un toucher
  permet de passer.
- Une série finie se fête plus fort qu'une mission ; le « ×N » du titre monte au
  retour.
- Le jeu reste fluide sur téléphone (aucune saccade pendant une fête).

## Risques et questions ouvertes

- **Trop d'effets à la fois** (mission + record + bonus au même instant) : file comme
  le bandeau de C31, et les sons d'une même seconde ne s'empilent pas.
- **Lisibilité** : le « ×N » qui vole et les étincelles ne doivent pas passer sur le
  texte des boutons ; à juger en paysage sur petit téléphone.
- **Record en vol à la première partie** (aucun record d'avant) : pas d'annonce en
  vol, seulement « Premier record ! » à la fin (comme C14, décision 14).

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (statut Brouillon) ; choix 1 à 6 à
  valider par l'utilisateur.
- 2026-12-19 — L'utilisateur écarte les confettis au profit d'animations du score
  (façon Subway Surfers) et valide les décisions 1 à 6 : statut Planifié.
- 2026-12-19 — T1 et T2 faites (sous-agent ; statut En cours). **Fait** : la maquette animée dans
  la galerie (`?celebrate=…`, section « Célébrations (C37) » du panneau, toucher pour tout poser), la
  charte `CELEBRATION_STYLE` (locale à `menus.js`), les étincelles en JS copiées de
  `anim::burst_spark` (`tools/ui/burst.mjs`, testées), les cinq sons (`just sounds`, 954,7 Ko en
  tout), écoutables sur `/sons.html` et joués par la maquette. Choix à confirmer : décision 10.
  **Reste** : la pause ⏸ (l'utilisateur regarde et écoute, réglages demandés), puis T3 à T6 (aucun
  C++ du jeu touché ici ; les sons sont déjà dans `assets/sounds.json`, le jeu les charge sans les
  jouer ; seul le test `tests/audio/sound_files_tests.cpp` compte maintenant 26 sons).
  **Pièges** : la maquette appelle `compose` deux fois par image (pas d'effet de bord dans
  `compose`, les sons partent de `playCues`) ; un instant `-Infinity` (« déjà posé ») donne `NaN`
  dans un modulo : le reflet répété ne part que d'un record vraiment joué ; Chrome sans écran ne
  décode pas les sons de `/sons.html` (page vide en capture : normal, pas une erreur).
- 2026-12-19 — Pause T2 : l'utilisateur valide la maquette, les cinq sons et les choix
  de la décision 10. Suite : T3 à T5 (C++), avec un nouvel agent.
- 2026-12-19 — T3 à T5 faites (sous-agent). **Fait** : la charte `MENU_STYLE.celebration` ↔
  `kMenuStyle.celebration`, les briques (`g2t/view/celebration.hpp` : gonflement, frappe, arc,
  étincelles 2D à budget, `over_plan`, `Cue`), les cinq sons branchés (`GameSound`, baisse de la
  musique sous la fanfare), le bandeau (étoile qui se pose, défi réussi en vol), le record en vol
  dans le HUD, l'écran de fin qui déroule tout (solde, pastille, pièces et nombres qui volent,
  toucher qui pose tout), la pastille du titre qui saute au retour. Choix à confirmer : décision 11.
  **Reste** : la pause ⏸ (l'utilisateur joue), puis T6. **Pièges** : les étincelles du C++ doivent
  rester identiques à la maquette (mêmes graines, nombres comparés au test) ; les sons d'une image
  sont relevés après `build` (une image de retard) ; un instant « pas encore » vaut −1 (`since`),
  jamais NaN ; l'écran de fin mesure le solde de sa pilule avant de placer le titre en paysage.
- 2026-12-19 — L'utilisateur a joué et valide le résultat sans retouche (décision 11
  validée) : chantier **Terminé**, version 0.30.0.
