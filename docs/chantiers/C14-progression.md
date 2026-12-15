# C14 — Progression et sauvegarde

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J4 | C06 (règles, score), C11 (pièces), C13 (écrans), C17 (réglages), C30 (sauvegarde) |

## Objectif

Le jeu **se souvient du joueur** d'une partie et d'un lancement à l'autre. C'est le
premier chantier qui se sert de la sauvegarde de C30. Quand il est fini :

- les **interrupteurs Musique et Effets** gardent leur position après une relance ;
- le **meilleur score** est retenu ; l'écran de fin annonce un **nouveau record** ;
- les **pièces s'accumulent** d'une partie à l'autre (la future monnaie de la boutique,
  C15) ;
- l'**écran titre** montre enfin sa barre du haut : meilleur score et pièces ;
- un obstacle **déjà présenté** au joueur ne lui est plus présenté à chaque partie
  (remarque de l'utilisateur pendant C09) ;
- quelques **statistiques** (parties jouées, distance et pièces totales) sont
  comptées, sans écran, pour les missions et la boutique à venir.

## Périmètre

**Dans le périmètre :**
- le **contenu** des documents `settings` et `profile` de C30 (clés, valeurs) et un
  petit module de jeu qui le lit et l'écrit ;
- la mémorisation des réglages Musique et Effets (`Interface::set_switches`,
  `InterfaceInput::flipped`, voir C17 « Pour C14 ») ;
- meilleur score, meilleure distance, pièces cumulées, statistiques ;
- la mémoire des présentations d'obstacles vues (C09, `presentations`) ;
- la barre du haut de l'écran titre (maquette de C13 : `drawTopBar`, sans le « + ») et
  le « nouveau record » de l'écran de fin, maquettés d'abord dans la galerie.

**Hors périmètre** (et chantier qui s'en charge) :
- **missions, multiplicateur permanent, défi du jour** : voir décision 1 (chantier C31, J5) ;
- dépenser les pièces, boutique, « + » de la barre du haut, jeton de relance : C15 ;
- un écran de statistiques : plus tard (§7) ;
- synchronisation en ligne : C28 ;
- difficulté changée pour un joueur confirmé (début raccourci) : décision 6.

## Décisions de conception

Validées par l'utilisateur le 2026-12-14, telles que recommandées.

1. **Missions, multiplicateur permanent et défi du jour sortent de C14** (recommandé)
   vers un **nouveau chantier C31 « Missions et défi du jour »**, rangé en J5 avec la
   boutique (la roadmap y place déjà les missions). Raison : c'est de la conception de
   jeu à part entière (liste de missions, écran, récompenses, seed du jour) qui
   mérite sa propre fiche ; C14 reste la « mémoire » du joueur, rapide à livrer.
2. **Le record, c'est le score** (points, ce que le HUD montre), pas la distance. La
   meilleure distance est gardée aussi (pour plus tard), sans être affichée.
3. **Les pièces s'accumulent** : chaque partie ajoute ses pièces au compteur
   « gagnées » ; le solde affiché = gagnées − dépensées (toujours 0 dépensée avant
   C15). Rangement de C30 décision 9 : compteurs par appareil, fusionnables.
4. **Quand écrire** : à la fin de chaque partie (record, pièces, statistiques,
   présentations vues) et à chaque interrupteur basculé. Une partie abandonnée depuis
   la pause **compte** comme une partie finie (ses pièces sont gardées), comme dans
   les runners du genre.
5. **Présentations** : un type d'obstacle déjà présenté une fois n'est plus présenté.
   La liste des types vus vient de la sauvegarde et est donnée à la génération du
   monde au début de la partie (le monde reste déterministe : même seed + même liste
   = même monde). La partie du joueur confirmé est donc naturellement plus courte à
   « démarrer ».
6. **Pas de début raccourci pour un joueur confirmé** dans C14 (recommandé) : la
   difficulté ne change pas ; on en reparlera en jouant (noté en §7).
7. **Barre du haut de l'écran titre** comme la maquette de C13 : à gauche le bouton
   réglages et le meilleur score (coupe), à droite les pièces. **Sans le « + » vert**
   tant que la boutique (C15) n'existe pas. Si aucune partie n'a été jouée : 0.
8. **Nouveau record** : sur l'écran de fin, un badge « Nouveau record ! » qui arrive
   avec le score, et l'ancien record en petit sinon (« Record : 18 250 »).
   (recommandé : seulement sur l'écran de fin ; une annonce en plein vol au moment où
   on dépasse son record est notée en §7, à juger après.)
9. **Statistiques** comptées sans écran : parties jouées, distance totale, pièces
   ramassées au total, crashs. Coût nul, utiles pour les missions (C31) et C15.
10. **Code** : un petit module de jeu `game/progress` (sans rendu) traduit une partie
    finie en changements du profil, et le profil en valeurs à montrer ; l'app ne fait
    que brancher. Testé sans fenêtre, comme `rules`.
11. **Remettre à zéro** : pas de bouton dans le jeu (risque de fausse manœuvre) ;
    `--save=memory` ou `--save-dir=` de C30 suffisent pour essayer « comme un
    nouveau joueur ».

### Précisions de mise en œuvre (T1, T2, validées par l'utilisateur le 2026-12-14)

- **Quand une partie est comptée** : au pas où elle se termine (début du crash ou de
  la capture par les jets), pas à l'écran de fin : quitter pendant l'animation du
  crash ne la perd pas. Une partie **abandonnée avant d'avoir volé** (sur la piste,
  pendant le décollage de 1,2 s) n'est **pas** comptée : rien n'a été volé. Une
  partie abandonnée en vol ou pendant son crash (avant la fin) compte, ses pièces
  gardées (décision 4).
- **« Crashs »** compte les parties perdues : crash **et** capture par les jets
  (pas les abandons).
- **Types « rencontrés »** : ceux des tronçons dont l'avion a atteint la première
  rangée (pas seulement ceux présentés) : un type rencontré sans présentation (aucun
  tronçon ne peut le présenter) n'est pas présenté ensuite non plus. Les types de
  base (`presentations.known`, la tour) sont aussi rangés dans le profil, sans effet.
- **Dans une même session**, les types d'une partie sont connus de la suivante tout
  de suite (`rules::Game` les passe au monde), même après un abandon où la partie
  suivante est créée dans le même pas.
- **Interrupteurs** : écrits quand ceux de l'interface diffèrent de ceux gardés,
  plutôt qu'en relayant `InterfaceInput::flipped` (consommé par `GameFlow`) : même
  effet, un seul endroit, sans toucher au flux des écrans.
- **Record « nouveau »** : strictement plus que l'ancien et plus de 0 point ; la
  première partie est donc un nouveau record (T4 peut s'en servir ou non avec
  `Outcome::first_game`).
- **Quitter le jeu en plein vol** (option B de l'utilisateur) : à la fermeture
  (signal `Closing` de C30 : onglet fermé ou quitté, `pagehide` ; app fermée,
  `QUIT_REQUESTED`), la partie en cours compte comme **abandonnée** (pièces, score et
  record, statistiques, types rencontrés), puis la sauvegarde est écrite tout de
  suite. Seulement si l'avion a décollé et que la partie n'est pas déjà finie ;
  jamais deux fois la même (si la page revient du cache du navigateur, `pageshow`, la
  partie continue mais sa fin n'est plus comptée ; ce qu'elle gagne ensuite est
  perdu). Le simple **arrière-plan** (`Hidden` : onglet caché, app en arrière-plan)
  ne compte rien : le joueur peut revenir et continuer. Un vrai plantage n'est pas
  couvert (aucune écriture pendant le vol). Sur le web, l'écriture est synchrone
  depuis `pagehide` : l'écouteur appelle `Application::lifecycle` tout de suite,
  qui appelle `Saves::flush()`, qui écrit par `localStorage.setItem` (synchrone).

### Choix de la maquette (pause avant T3), validés par l'utilisateur le 2026-12-15

12. **Barre du haut** : comme celle de C13 (`drawTopBar`), le « + » vert retiré : la
    pilule des pièces finit sur son nombre. Le « + » reste dans la galerie avec « Montrer
    les boutons à venir » (`?future`, aperçu de C15). Valeurs : le record et le solde
    gardés (`Standing`), 0 et 0 avant toute partie. Nombres sans séparateur de milliers
    (« 18250 »), comme le score du HUD et de la carte de fin.
13. **Le record sur la carte de fin, sous le score** (une ligne de plus dans la carte,
    `slot` de 44 points) :
    - **record battu** : un **ruban « Nouveau record ! »** (la forme du ruban
      « C++ Édition », rose-rouge chaud `#FF7A9C` → `#E0245E`, aucune couleur des
      boutons ; lettres blanches au contour de la charte ; incliné de 4° comme les
      titres) qui **frappe quand le score s'arrête de défiler** : il arrive de ×2 en
      0,2 s (`back-out`), en même temps que la pulsation du score, comme les chiffres du
      compte à rebours ;
    - **record gardé** : « Record : 18250 » en petit (bleu pâle des libellés, 20), une
      coupe devant (celle de la barre du haut), là dès l'arrivée de la carte ;
    - **score de 0** (aucun record ni ancien record) : rien, la carte garde sa taille
      d'avant C14.
14. **Toute première partie** (`Outcome::first_game`, record « nouveau » selon la
    précision « Record nouveau » de T1) : **« Premier record ! »** sur le même ruban (recommandé) : la
    partie est fêtée sans prétendre battre quoi que ce soit, et le joueur apprend que son
    record est gardé (il le retrouve ensuite dans la barre du haut). Autres choix
    montrés dans la galerie : « Nouveau record ! » comme tout record (le plus simple, ce
    que font beaucoup de runners), ou rien.
15. **Paysage** : la carte, plus haute d'une ligne, ne remonte jamais sous le titre
    « Partie terminée » (elle se cale dessous).
16. **Charte** : ces valeurs vivent à part, dans `RECORD_STYLE`
    (`tools/ui/menu-style.mjs`), tant que la maquette n'est pas validée : `MENU_STYLE`
    doit rester identique à `kMenuStyle` (`style-cpp.test.mjs`). T4 les range dans
    `MENU_STYLE.over.record` et `kMenuStyle` (fait : `RECORD_STYLE` n'existe plus).

## Interfaces

### Module `game/progress` (T1)

`g2t::progress` (`g2t/progress/progress.hpp`), dépend de `core`, `save`, `world`,
`rules` ; sans rendu ni stockage : l'app lui passe les documents de `save::Saves`.

- **Clés** (`progress::keys`) — profil : `best_score` (record, en points, `Highest`),
  `best_distance` (mètres, `Highest`, pas montré), `coins_earned` / `coins_spent`
  (`DeviceCounter`), statistiques `games`, `distance` (mètres), `coins_taken`,
  `crashes` (`DeviceCounter`), types rencontrés `met_obstacles` (`IdSet`, noms de
  `world::name(ObstacleType)` : `"crane"`, `"skybridge"`…). Réglages : `music`,
  `effects` (booléens, allumés s'ils manquent). Aucun changement de format (les
  familles de C30 sont génériques) : version 1 inchangée.
- **Partie finie** : `finished(previous, state)` → `std::optional<FinishedGame>`
  (`score` et `distance` arrondis comme à l'écran, `coins`, `abandoned`, `met`), à
  appeler après chaque pas avec `game.previous()` et `game.state()`. Fin = le pas où
  `ending` passe de `None` à `Crash` ou `Bumps` (valeurs de `state`) ; abandon = une
  nouvelle partie alors que la précédente volait ou s'écrasait sans être finie
  (valeurs de `previous`). Comptée une seule fois, sans allocation.
- **Changements** : `record(profil, appareil, partie)` → `Outcome` (`score`,
  `previous_best`, `new_best` : strictement au-dessus de l'ancien record et plus de
  0 point, `first_game`). Ajoute les pièces à `coins_earned` et `coins_taken`, une
  partie, la distance, un crash si elle n'est pas abandonnée, les types rencontrés.
- **À montrer** (T3, T4) : `standing(profil)` → `Standing` (`best_score`,
  `best_distance`, `coins` = gagnées − dépensées, jamais négatif, `games`) ;
  l'`Outcome` de la dernière partie dit « nouveau record » et l'ancien record.
- **Monde** : `met_types(profil)` → `world::ObstacleTypes` (les noms inconnus, d'une
  version plus récente, sont ignorés mais gardés dans le profil).
- **Son** : `sound(réglages)` → `SoundSettings{music, effects}` ; `set_sound(réglages,
  valeurs)` n'écrit que ce qui diffère (vrai si changé).

### Monde et règles (T1, pour la décision 5)

- `world::World::set_known_types(types)` / `known_types()` : types déjà rencontrés,
  ajoutés aux `presentations.known` au prochain `reset` (ou `restart`), jamais
  présentés. 0 par défaut : le monde de C09 à l'identique (`just world-check`
  inchangé). Même seed + mêmes types = même monde.
- `world::World::met_types()` : types des tronçons dont l'avion a atteint la
  première rangée depuis le `reset` (calculé dans `advance`, sans allocation).
- `rules::GameState::met` : la copie de `met_types()` à chaque pas (survit dans
  `previous()` au pas d'un abandon) ; `rules::Game` ajoute les types d'une partie
  qui se termine aux `known_types()` du monde avant de lancer la suivante : un type
  rencontré n'est plus présenté dans les parties suivantes de la même session, sans
  attendre la sauvegarde.

### Branchement dans l'app (T2)

`app::GameProgress` (`app/game_progress.hpp`, dans `g2t_app`, testé par
`tests/app/game_progress_tests.cpp`) ; `app/main.cpp` ne fait que l'appeler :

- au démarrage, juste après `save::Saves::load()` : `interface_.set_switches(
  progress_.switches())`, avant `start_audio()` (qui lit `interface_.switches()` pour
  `GameSoundSettings::music_on` / `effects_on`) : rien n'est entendu d'un son coupé ;
- chaque image : `progress_.keep_switches(interface_.switches())` écrit les réglages
  seulement si les interrupteurs diffèrent de ceux gardés (un basculement), sans
  allocation sinon ;
- à la création du monde, avant la première partie : `progress_.prepare(*world_)`
  (types rencontrés de la sauvegarde → `World::set_known_types`) ;
- après chaque pas : `progress_.step(game)` enregistre la partie qui vient de finir
  (crash, capture, ou abandon depuis la pause) et en garde l'`Outcome`
  (`progress_.last()`), avec une ligne au journal (« progress: game 2 abandoned:
  score 49 (record 399), 497 m, 4 coins (balance 40), 2 games ») ;
- au signal `Closing` (`App::lifecycle`) : `progress_.close(*game_)` compte la
  partie en cours comme abandonnée (`progress::left(state)`), juste avant le
  `flush()` déjà fait là ; une partie comptée ainsi ne l'est plus à sa fin ;
- pour T3/T4 : `progress_.standing()` (record, solde) et `progress_.last()`
  (nouveau record, ancien record), à lire à chaque image (sans allocation).

### Maquette de la galerie (pause avant T3)

Page « Interface » (`just gallery`, puis `/interface.html`), rangée « Progression
(C14) » ou `?record=beaten|kept|first|first-new|first-none` (record battu, gardé,
première partie avec « Premier record ! », avec « Nouveau record ! », sans rien), avec
`?screen=title` (barre du haut) ou `?screen=over` (carte de fin ; `&at=3` la fige
après l'arrivée du ruban, `&at=1.45` en pleine frappe), `?device=portrait|landscape`.
Chaque cas donne le record et le solde d'avant la partie (barre du haut), le score et
les pièces de la partie (carte) : `RECORDS` et `overValues` d'`interface.js` calculent
`newBest` comme `progress::record`. « Menu » depuis la fin compte la partie : le
titre montre alors le nouveau record et le solde. `drawTopBar(…, shop)` : le « + »
seulement avec la boutique ; `drawOver` lit `previousBest`, `newBest`, `firstGame`
(`recordNote`, `drawRecord` dans `menus.js`).

### Barre du haut de l'écran titre (T3)

- `view::TitleFrame{best, coins}` : ce que la barre montre, donné par l'app à
  `TitleScreen::update(écran, précédent, frame, dt)` à chaque image
  (`app::Records::standing` : `best_score` et `coins` de `GameProgress::standing()`).
  Nombres écrits sans allocation (`text_line("{}", …)`), sans séparateur de milliers.
- Comme `drawTopBar` sans le « + » : bouton rond des réglages, pilule du record (coupe
  `trophy_style`, nombre calé à droite), pilule des pièces au bord droit (pièce
  `coin_style`, nombre après). Les nombres rétrécissent ensemble si les deux pilules
  ne tiennent pas (`TitleLayout::number_size`) ; places dans `TitleLayout::best`,
  `coins`.
- La barre a sa propre présence, comme dans la galerie (`looks.bar`) : elle arrive
  d'en haut à 0 s (glissement de la charte), est jetée de 140 points vers le haut au
  départ (`TitleTuning::bar_enter`, `bar_throw`) ; le bouton des réglages la suit
  (il suivait le logo depuis C17).
- `app::Records{standing, last}` (`app/interface.hpp`) : dernier argument avant
  `flash` d'`Interface::build`, rempli dans `main.cpp` depuis `progress_.standing()`
  et `progress_.last()` (copies, sans allocation).

### Record sur l'écran de fin (T4)

- `view::OverFrame` porte aussi `previous_best`, `new_best`, `first_game` (copiés de
  `app::Records::last`, l'`Outcome` de la partie, connu dès le début du crash) ;
  `view::record_note(frame)` → `RecordNote` : `Beaten` (« Nouveau record ! »),
  `First` (« Premier record ! », `new_best` et `first_game`), `Previous`
  (« Record : N », dès qu'un record existe et n'est pas battu), `None` (aucun record :
  une première partie de 0 point). `OverScreen::record()`, `record_text()`.
- La ligne du record prend `MenuStyle::Over::Record::slot` (44 points) sous le score,
  la carte grandit d'autant (`OverLayout::record`, vide pour `None`) ; en paysage la
  carte ne remonte jamais sous le titre (choix 15).
- Le ruban frappe au moment où le score s'arrête (même instant que sa pulsation) : de
  ×2 à ×1 en 0,2 s (`anim::ease(BackOut)`), opacité sur le premier quart ; en
  partant (« Rejouer », « Menu ») il est posé. « Record : N » : coupe
  (`trophy_style`), bleu pâle des libellés, là dès l'arrivée de la carte.
- Charte : `MENU_STYLE.over.record` / `kMenuStyle.over.record` (`badge`,
  `previous`, `slot`), `RECORD_STYLE` retiré de `menu-style.mjs`.

Une sauvegarde plus récente ou illisible reste en lecture seule (C30) : les parties
comptent en mémoire pour la session, le fichier n'est jamais réécrit (testé ; des
réglages plus récents aussi : un interrupteur basculé vaut pour la session, rien n'est
écrit, ni à chaque image).

### Relecture (T5)

- `view::fitted_size(font, texte, voulu, place)` (ou `(voulu, largeur, place)`) :
  taille d'un texte rétrécie pour tenir dans une largeur, jamais agrandie ; remplace la
  même formule écrite six fois (barre du haut, ruban, « Record : N », titre « Partie
  terminée », « Touchez pour jouer », libellés des boutons carrés).
- `save::DeviceCounter` s'arrête au plus grand `u64` au lieu de repartir de 0 (lignes et
  total) ; les records s'arrêtaient déjà au plus grand `i64` (`progress::record`).
- **Options qui faussent une partie** (validé par l'utilisateur le 2026-12-15) :
  `--screenshot`, `--start-km`, `--start-time`, `--segment`, `--bonus`,
  `--invincible`, `--bump-at`, `--crash-at`, `--moves`, `--debug` (et `?start_km`…
  sur le web) gardent la sauvegarde en mémoire, sauf avec `--save-dir=` (natif) : leurs
  parties ne comptent jamais dans la vraie progression ; une ligne du journal le dit au
  lancement (`save: kept in memory, nothing written (… changes the game …)`).
  `--seed`, l'ambiance, les ombres, la courbure, le son ne faussent rien et comptent.

## Tâches

Un sous-agent pour T1 à T4, un neuf pour T5.

- [x] T1 — **Module `game/progress`** : clés du profil et des réglages, « une partie
  finie → changements du profil » (record, pièces, statistiques, présentations vues),
  valeurs à montrer (record, solde). *(critère : tests sans fenêtre, dont une
  sauvegarde exemple chargée et une fusion de deux profils)*
- [x] T2 — **Branchement dans l'app** : réglages lus au démarrage et écrits au
  basculement ; fin de partie (et abandon) écrite ; présentations vues données au
  monde. *(critère : tests ; `just world-check` inchangé quand aucun type n'est vu ;
  `--save-dump` montre les valeurs après une partie simulée en test)*
- ⏸ Pause : le chef de projet montre à l'utilisateur la maquette de la galerie (barre
  du haut, nouveau record) ; validation avant le visuel.
- [x] T3 — **Barre du haut de l'écran titre** (meilleur score, pièces), comme la
  maquette validée. *(critère : tests de mise en page sur quatre écrans, zéro
  allocation)*
- [x] T4 — **Nouveau record sur l'écran de fin**. *(critère : tests ; `just check
  web`)*
- ⏸ Pause : l'utilisateur joue (`just dev`, `just web`) et valide.
- [x] T5 — **Relecture qualité** par un sous-agent neuf : AGENT.md, cas limites
  (sauvegarde illisible, version plus récente, première partie), aucune écriture à
  chaque image.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Après une relance, Musique et Effets sont comme je les ai laissés.
- Mon meilleur score et mes pièces s'affichent sur l'écran titre et survivent à une
  relance, sur ordinateur et dans le navigateur.
- Battre mon record l'annonce sur l'écran de fin.
- Je ne revois pas la présentation d'un obstacle déjà rencontré.
- Nouvelle version au `CHANGELOG.md` (le joueur voit la différence).

## Risques et questions ouvertes

- **Navigation privée ou Safari** (7 jours sans visite) : la progression peut être
  perdue sur le web (C30, risques) ; le jeu reste jouable.
- **Déterminisme** : le monde dépend maintenant aussi des présentations vues ; à
  garder en tête pour le défi du jour (C31) et les replays (§7).

## Journal

- 2026-12-14 — Fiche écrite par le chef de projet (Brouillon). Décisions 1 à 11 à
  valider ; décision 1 propose de sortir missions, multiplicateur permanent et défi du
  jour dans un nouveau chantier C31 (J5).
- 2026-12-14 — Décisions 1 à 11 validées par l'utilisateur telles quelles ; statut
  Planifié. C31 « Missions et défi du jour » créé dans la roadmap (J5) ; idées des
  décisions 6, 8 et 9 notées en §7.
- 2026-12-14 — T1 et T2 faites (sous-agent ; statut En cours). Module `game/progress`
  (clés, partie finie → profil, valeurs à montrer), types connus et rencontrés dans
  le monde et les règles, `app::GameProgress` branché dans `main.cpp` (interrupteurs
  lus et gardés, parties enregistrées, types rencontrés donnés au monde). `just check
  world web` passe ; rapport de `just world-check` identique octet pour octet à celui
  d'avant C14 (hors temps mesurés). Choix à confirmer : « Précisions de mise en
  œuvre ». Reste : pause ⏸ (maquette de la galerie : barre du haut, nouveau record),
  puis T3, T4, T5. Pièges : l'abandon lance la partie suivante dans le même pas (le
  monde est déjà refait : d'où `GameState::met` et le passage des types par
  `rules::Game`) ; `just lint-changed` refuse `reinterpret_cast` et l'accès à un
  `optional` sans vérification, même après `REQUIRE`, dans les tests.
- 2026-12-14 — Précisions de mise en œuvre 1 à 5 validées par l'utilisateur, plus son
  option B : quitter le jeu en plein vol (`Closing`) compte la partie comme
  abandonnée, une fois, écrite tout de suite ; l'arrière-plan ne compte rien.
  `progress::left`, `GameProgress::close`, appelé par `App::lifecycle` avant le
  `flush()`. Chemin web vérifié synchrone (`pagehide` → `lifecycle` → `flush` →
  `localStorage.setItem`). Tests : fermeture en vol comptée une fois, sur la piste
  non, arrière-plan puis retour sans double compte, retour du cache sans double
  compte, aucune allocation par image. Toujours à la pause ⏸ avant T3.
- 2026-12-14 — Maquette de la galerie pour la pause ⏸ avant T3 (sous-agent) : barre du
  haut sans « + » (record et solde, 0 avant toute partie), record sur la carte de fin
  (ruban « Nouveau record ! » qui frappe avec le score, « Record : … » sinon, « Premier
  record ! » proposé pour la première partie), cas `?record=` en portrait et paysage.
  Choix 12 à 16 à confirmer. Aucun code du jeu touché ; `just test` passe.
- 2026-12-15 — Maquette validée par l'utilisateur telle quelle : choix 12 à 16, dont
  « Premier record ! » pour la toute première partie. T3 et T4 confiées à un
  sous-agent neuf (passage de la maquette au code du jeu).
- 2026-12-15 — T3 et T4 faites (sous-agent), fidèles à la maquette validée. Barre du
  haut : bouton des réglages, record (coupe) et solde (pièce), 0 et 0 avant toute
  partie, nombres qui rétrécissent ensemble sur un petit écran ; elle arrive et part
  avec sa propre présence comme dans la galerie (le bouton des réglages la suit ; il
  suivait le logo depuis C17). Écran de fin : ruban « Nouveau record ! » / « Premier
  record ! » qui frappe quand le score s'arrête, « Record : N » sinon, rien sans
  record ; carte plus haute d'une ligne, sous le titre en paysage. Valeurs passées par
  `app::Records` (`standing()`, `last()`) à `Interface::build`. Briques `coin_style`,
  `trophy_style` (aussi pour le HUD). Tests sur quatre écrans, cas battu / gardé /
  première partie / 0 point, zéro allocation ; `just check web` passe. **À confirmer
  par l'utilisateur** : un score de 0 alors qu'un record existe montre « Record : N »
  (comme `recordNote` de la maquette ; « rien » seulement sans aucun record).
  Pièges : une partie comptée à la fermeture (`close`) puis continuée (retour du
  cache du navigateur) montre à sa fin l'`Outcome` compté à la fermeture (cas rare,
  laissé tel quel) ; une capture `--screenshot` lance la partie tout de suite (l'écran
  titre ne s'y voit pas, la police n'est pas encore là). Reste : pause ⏸
  (l'utilisateur joue et valide), puis T5.
- 2026-12-15 — L'utilisateur a joué et valide T3 et T4, ainsi que les deux écarts à
  la maquette : « Record : N » même pour une partie à 0 point quand un record existe ;
  barre du haut avec sa propre arrivée, la roue des réglages la suit. T5 (relecture)
  confiée à un sous-agent neuf.
- 2026-12-15 — T5 faite (sous-agent neuf). **Vérifié** : AGENT.md (nommage, en-têtes,
  graphe `progress → core, save, world, rules`, aucun include de `platform` ni de `gfx`,
  documentation et tableau des outils à jour) ; zéro allocation par image (HUD, titre,
  fin, `step`, `keep_switches`, testés) ; cas limites : première partie, sauvegarde
  plus récente ou illisible (en mémoire, jamais réécrite), profil abîmé (mis de côté,
  la partie suivante est une première partie), abandon sur la piste (non compté), en
  vol ou pendant le crash (compté une fois), fermeture en vol (comptée une fois, écrite
  tout de suite), arrière-plan puis retour (rien), pièces jamais négatives ; écritures
  seulement en fin de partie, au basculement et à la fermeture, regroupées par C30 ;
  monde déterministe (seed + types connus), types d'une partie connus de la suivante
  dans la session ; `MENU_STYLE` = `kMenuStyle`, la galerie dessine comme le jeu (mêmes
  formules : barre, ruban, « Record : N », carte sous le titre). **Corrigé** : une
  capture `--screenshot` (agents, `just smoke`) comptait sa partie, quittée en vol, dans
  la vraie sauvegarde du joueur (parties, pièces, record, types rencontrés jamais
  présentés ensuite) : elle reste désormais en mémoire ; compteurs du profil qui
  repartaient de 0 au-delà du plus grand `u64` ; formule « rétrécir pour tenir » en six
  exemplaires (`fitted_size`) ; commentaires restés « jusqu'à C14 » (son, réglages),
  guide de la difficulté (présentations retenues ; `--save=memory` pour les revoir),
  ligne vide en fin de `menu-style.mjs`. Tests ajoutés : réglages plus récents,
  profil abîmé, record de 19 chiffres sur la carte, nombres géants dans le profil.
  `just check world web` passe. **Proposé** (choix de l'utilisateur) : les options de
  debug qui changent la partie (`--start-km`, `--start-time`, `--segment`, `--bonus`,
  `--invincible`, `--crash-at`) comptent encore dans la vraie sauvegarde. **Pièges** :
  `sapp_request_quit` (fin d'une capture) passe par `QUIT_REQUESTED`, donc par
  `Closing` comme une vraie fermeture ; la formule de taille divisait par zéro pour un
  texte vide (sans effet aujourd'hui : la barre est toujours mise à jour avant d'être
  construite). Reste : pause ⏸ (validation finale par l'utilisateur).
- 2026-12-15 — Proposition 1 de la relecture validée par l'utilisateur : les options
  de debug qui faussent une partie (voir « Relecture (T5) ») mettent la sauvegarde en
  mémoire, sauf avec `--save-dir=`, et le journal le dit au lancement (comme les
  captures). Proposition 2 (résultat compté à la fermeture puis partie reprise depuis
  le cache du navigateur) laissée telle quelle, validé. Toujours à la pause ⏸.
- 2026-12-15 — Validation finale par l'utilisateur : chantier **Terminé**, version
  **0.21.0** « Sauvegarde des scores et des pièces » (titre choisi par l'utilisateur).
