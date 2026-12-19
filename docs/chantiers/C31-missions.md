# C31 — Missions et défi du jour

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C14 (C13, C15, C25 pour l'écran, la boutique et les bonus) |

## Objectif

Donner au joueur **une raison de relancer une partie** au-delà du record :

- **Missions** : trois objectifs à la fois (« Ramassez 50 pièces en une partie »,
  « Prenez 3 bonus », « Volez 5 km au total »…). Quand les trois sont faits, la série
  est finie : le **multiplicateur de score permanent** monte d'un cran (×1 → ×2 →
  ×3…) et une nouvelle série de trois arrive. Le joueur voit donc ses scores grimper
  à mesure qu'il joue.
- **Défi du jour** : chaque jour, un **monde du jour** (le même parcours pour tout le
  monde ce jour-là, grâce à la seed) et un objectif. Réussi une fois dans la journée,
  il rapporte des pièces.
- Un **écran « Missions »**, ouvert par le bouton prévu depuis C13 sur l'écran titre.
  En vol, un **bandeau** annonce une mission accomplie, et l'écran de fin la rappelle.

## Périmètre

**Dans le périmètre :**
- la logique des missions : compteurs, séries, multiplicateur permanent, sauvegarde
  dans le profil (C30, C14) ;
- la **liste des missions** (données, écrites à la main, en français) ;
- le défi du jour : seed du jour, objectif du jour, récompense, une fois par jour ;
- l'écran « Missions », le bouton de l'écran titre, le bandeau en vol, la ligne sur
  l'écran de fin ;
- les missions dans le **menu pause** (ajout du 2026-12-19, décision 15) ;
- le multiplicateur permanent appliqué au score et affiché dans le HUD (« ×N »).

**Hors périmètre** (et chantier qui s'en charge) :
- classement du défi du jour entre joueurs, défi identique sur tous les appareils
  garanti par un serveur : **C29**, **C27** (J6) ; ici, tout reste local ;
- synchronisation de la progression des missions entre appareils : **C28** (le format
  est prévu pour la fusion, décision 8) ;
- livrées gagnées par les missions : voir choix 6 (recommandé : plus tard, §7) ;
- missions propres à un biome : **C24** (les nouveaux décors).

## Décisions de conception

Les décisions 1 à 7 sont **validées par l'utilisateur** (2026-12-19).

1. **Séries de 3 missions, multiplicateur +1 par série, plafonné à ×30** (plafond
   choisi par l'utilisateur le 2026-12-19, au lieu de ×10 proposé).
   Une série finie donne +1 au multiplicateur de score permanent. Au-delà de ×30, une
   série finie rapporte des pièces (500) au lieu du cran. *Pourquoi :* c'est la
   récompense la plus visible (le score monte) et elle ne touche ni à la boutique ni à
   la difficulté. Le plafond évite des scores absurdes.
2. **Le multiplicateur permanent s'ajoute au ×2 du bonus** (×4 et ×2 → ×8).
   Le « ×N » du HUD affiche le total. *Pourquoi :* c'est ce que le joueur attend en
   prenant le bonus, et `rules::Score::multiplier` existe déjà.
3. **Deux sortes de missions** : « en une partie » (50 pièces, 1 500 m, 3 bonus sans
   heurt…), qui repartent de zéro à chaque partie, et « au total » (500 pièces,
   10 parties, 20 km), qui s'additionnent d'une partie à l'autre. Tout est compté à
   partir des **événements** des règles (`rules::Events` : pièce, saut, bonus, heurt,
   crash) et de l'état de fin de partie. *Pourquoi :* aucune règle du jeu n'a besoin
   de connaître les missions (C17 a prévu ces événements pour ça).
4. **Missions écrites à la main dans un fichier de données** (`assets/progress/missions.json`
   ou voisin), par séries fixes et dans l'ordre (la série 1 est facile, puis ça
   monte). **10 séries (30 missions) pour commencer** (validé le 2026-12-19 ; on verra
   ensuite pour en écrire plus), et après la dernière, des séries tirées au hasard
   dans la liste, plus dures, jusqu'au plafond. *Pourquoi :* on maîtrise la progression comme
   pour les tronçons (C07), et on peut retoucher les objectifs sans recompiler.
5. **Défi du jour = monde du jour + un objectif, récompense 250 pièces, une fois par
   jour.** La seed vient de la **date locale de l'appareil** (année-mois-jour). On
   lance le défi depuis l'écran Missions (« Jouer le défi »). L'objectif est tiré
   d'une courte liste (distance, pièces, bonus), avec la même seed. Les parties du
   défi comptent aussi pour les missions et le record. *Pourquoi :* 100 % local (§3) ;
   changer l'heure de son téléphone ne gêne personne tant qu'il n'y a pas de
   classement (J6 refera la seed côté serveur).
6. **Pas de livrée à gagner par les missions dans ce chantier.** L'idée est notée au
   §7. *Pourquoi :* le multiplicateur suffit comme récompense. Des livrées
   exclusives demandent de nouveaux modèles et touchent au hangar (C15, C33), ce qui
   ferait un chantier à part.
7. **Une mission accomplie l'est tout de suite, en vol** : bandeau discret en haut
   (≈ 2 s, sans arrêter le jeu), puis rappel sur l'écran de fin (« Mission
   accomplie : … », et « Série terminée : ×3 ! » quand c'est le cas). Le nouveau
   multiplicateur vaut **à partir de la partie suivante**. *Pourquoi :* le joueur
   comprend ce qu'il vient de faire sans que le score change en cours de route.

Décisions techniques (le sous-agent peut les ajuster en le notant) :

8. **Sauvegarde dans le profil, prête pour la fusion (J6)** : missions finies dans un
   `save::IdSet` (`missions_done`, déjà prévu par le commentaire de `mergeable.hpp`) ;
   progression des missions « au total » dans des compteurs qui ne font que monter
   (`DeviceCounter`) ; jours de défi réussis dans un `IdSet` (`"2026-12-19"`). Le
   multiplicateur et la série en cours **se recalculent** à partir de ces données et
   ne sont jamais écrits. Une mission « en une partie » n'a rien à garder.
9. **Logique dans `game/progress`** (nouvel en-tête `missions.hpp`), sans rendu ni
   stockage, testée seule, comme `progress.hpp` et `shop.hpp`. Branchement dans l'app
   à côté de `app::GameProgress`. Aucune allocation pendant le vol (des compteurs de
   taille fixe).
10. **Écran Missions et bandeau conçus d'abord dans la galerie** (`just gallery`, page
    « Interface », comme C13, C14 et C15), validés, puis écrits en C++ avec la charte
    (`tools/ui/style.mjs` ↔ `ui_style.hpp`, `menu_style`).
11. **La date** est lue par la plateforme : heure locale en natif, `Date` sur le web
    (par le pont JS), une seule fonction dans `engine/platform`. Option `--day=AAAA-MM-JJ`
    (et `?day=` sur le web) pour essayer un autre jour : elle garde la sauvegarde en
    mémoire, comme les autres options qui faussent une partie (C14).
12. **Séries finies gardées à part** (T1, sous-agent ; *validé par l'utilisateur,
    2026-12-19*) :
    en plus de `missions_done`, un `IdSet` `series_done` (« 1 », « 2 »…) dit quelles
    séries sont finies ; le multiplicateur et la série en cours se recalculent de lui.
    *Pourquoi :* si on réécrit ou complète la liste plus tard (décision 4 : « on verra
    ensuite pour en écrire plus »), une série déjà finie le reste et le
    multiplicateur ne redescend jamais. Les missions faites portent le numéro de leur
    série (`"4.coins-80"`) : une série tirée reprend des missions écrites sans les
    confondre. Rien n'est écrit qui ne se fusionne (réunion d'ensembles).
13. **Mesures des missions** (T1) : pièces, distance, bonus (tous ou un précis), sauts,
    baissés, chasseurs semés (ils repartent sans que la partie finisse, postcombustion
    comprise), parties (au total seulement) ; « sans heurt » compte jusqu'au premier
    heurt de la partie. Pas de mission de **score** : le multiplicateur la rendrait de
    plus en plus facile.
14. **Maquette (T3 ; *validé par l'utilisateur, 2026-12-19*)** : chaque mission a une étoile
    (celle du score, éteinte puis allumée quand elle est faite) plutôt qu'une case à
    cocher ; « ×N » est rappelé en petit sur le coin du bouton « Missions » du titre ;
    sous les trois missions, ce que donne la série (« Les trois finies : ×5 », ou
    « +500 pièces » au plafond) ; le bandeau en vol se place **après le bouton pause en
    paysage** (entre les pilules il chevauchait le score) ; à la fin de partie, les
    missions forment un panneau sous la carte (portrait) ou sous les boutons
    (paysage), avec « Série terminée : ×5 ! » sur un ruban vert comme « Nouveau
    record ! ». Le jour du défi est écrit « Samedi 19 décembre ». `MISSIONS_STYLE`
    passe dans `MENU_STYLE.missions` (et `kMenuStyle`) en T4.
15. **Missions dans le menu pause** (2026-12-19, demandé par l'utilisateur ; *validé
    par l'utilisateur, 2026-12-19*) : le menu
    pause montre la série en cours, « ★ ×N » et les trois missions avec leur barre, **la
    partie en cours comprise** (ce que compte `MissionRun` jusque-là), et, si la partie
    est le défi du jour, son objectif et sa barre. Un panneau compact (une ligne de
    texte par mission) : en portrait sous le titre et la rangée, remontés sous les
    pilules du HUD, il **cache l'avion** (pas la place pour les deux, accepté) ; en paysage à droite sous le HUD, le titre et la rangée à gauche.
    Espacements aérés à la demande de l'utilisateur (`MISSIONS_STYLE.pause` : `gap`,
    `padding`, `header`, `rowHeight`, `barGap`, `split`), réduits ensemble jusqu'à
    `least` (60 %) quand la place manque. Le C++ va en **T5** : il lit la progression de la partie en cours (`MissionRun`)
    et sait si la partie est un défi, ce que T5 branche.
16. **« un » pour un objectif de 1** (2026-12-19, choix de l'utilisateur) :
    `describe` écrit « Prenez un aimant » ; `{e}` dans le texte donne « une » (« Semez
    les chasseurs une fois », « Prenez une postcombustion ») ; une distance garde son
    chiffre (« 1 m »).

## Liste des missions (T2, validée par l'utilisateur le 2026-12-19)

Fichier `assets/progress/missions.json` (retouchable sans recompiler). « En une
partie » repart de zéro à chaque partie ; « au total » compte à partir du moment où la
mission est en cours. « Sans heurt » : avant le premier heurt de la partie.

**Chiffres réels** sur lesquels s'appuient les objectifs :
- vitesse de 150 à 275 m/s en 2 min (`difficulty.json`) : une partie de 30 s ≈ 5 km,
  1 min ≈ 12 km, 1 min 30 ≈ 19 km, 2 min ≈ 27 km ;
- pièces : ≈ 108 par minute sur le chemin du validateur (`just test` : 19 522 pièces en
  20 parties de 3 min), 158 par minute posées (C11) ;
- bonus : un premier vers 8 s, puis un toutes les 22 s environ (`world-check`, C25) ;
- la sauvegarde de l'utilisateur sur l'ordinateur : 11 parties, **5,4 km et 57 pièces
  par partie en moyenne**, record 19,1 km (1 912 points) ;
- un heurt fait venir les chasseurs ; ils repartent 9,5 s plus tard sans second heurt.

**Logique de difficulté** : la série 1 se fait en une ou deux parties moyennes (30 s) ;
chaque série demande un peu plus long ou plus propre, jusqu'à la série 10 qui demande une
partie de 1 min 30 (le record actuel). Les missions « au total » suivent, en gros, de 3 à
8 parties de la longueur visée par la série.

| Série | Mission 1 | Mission 2 | Mission 3 |
|---|---|---|---|
| 1 (→ ×2) | Ramassez 30 pièces en une partie | Volez 3 km en une partie | Jouez 3 parties |
| 2 (→ ×3) | Prenez 2 bonus en une partie | Sautez 10 fois en une partie | Ramassez 150 pièces au total |
| 3 (→ ×4) | Volez 5 km en une partie | Baissez-vous 10 fois en une partie | Prenez un aimant en une partie |
| 4 (→ ×5) | Ramassez 70 pièces en une partie | Volez 3 km sans heurt | Volez 30 km au total |
| 5 (→ ×6) | Prenez 3 bonus en une partie | Semez les chasseurs une fois en une partie | Jouez 8 parties |
| 6 (→ ×7) | Volez 8 km en une partie | Prenez une postcombustion en une partie | Ramassez 500 pièces au total |
| 7 (→ ×8) | Ramassez 100 pièces en une partie | Volez 6 km sans heurt | Prenez 10 bonus au total |
| 8 (→ ×9) | Volez 12 km en une partie | Sautez 25 fois en une partie | Semez les chasseurs 3 fois au total |
| 9 (→ ×10) | Prenez 4 bonus en une partie | Ramassez 80 pièces sans heurt | Volez 80 km au total |
| 10 (→ ×11) | Volez 18 km en une partie | Ramassez 150 pièces en une partie | Ramassez 1 500 pièces au total |

**Au-delà de la série 10** (à partir de la 8ᵉ : validé par l'utilisateur, 2026-12-19) : trois missions de mesures différentes tirées des séries 8 à
10, objectifs relevés de 5 % par série (× 1,05 à la série 11, × 1,5 dès la série 20),
arrondis à deux chiffres. Exemples : série 11 « Prenez 4 bonus en une partie », « Volez
19 km en une partie », « Semez les chasseurs 3 fois au total » ; série 30 « Semez les
chasseurs 5 fois au total », « Ramassez 120 pièces sans heurt », « Volez 27 km en une
partie ». Le ×30 arrive à la fin de la série 29 ; ensuite, chaque série rapporte 500
pièces.

**Défi du jour** (250 pièces, une fois par jour), un objectif parmi : Volez 10 km en
une partie · Ramassez 90 pièces en une partie · Prenez 3 bonus en une partie · Volez
5 km sans heurt · Sautez 20 fois en une partie (≈ une partie d'une minute).

Textes : `{n}` est remplacé par l'objectif (« 1,5 km », « 1 500 ») ; un objectif de 1
s'écrit « un », « une » avec `{e}` (décision 16) : « Prenez un aimant », « Semez les
chasseurs une fois » ; `{s}` met le pluriel (« 2 aimants »).

17. **Choix de T4–T5** (sous-agent, 2026-12-19 ; validé par l'utilisateur à la clôture, 2026-12-19) :
    « Jouer le défi » est aussi le bouton principal de l'écran Missions (Espace,
    Entrée) ; **« Rejouer » après une partie du défi rejoue le défi** (même monde, celui
    du jour où il a été lancé) ; « Menu » puis une partie ordinaire retrouvent les
    mondes habituels. Un défi déjà payé se rejoue sans rien rapporter. Les bandeaux
    pas encore montrés quand la partie finit sont oubliés (l'écran de fin les
    rappelle) ; en pause, le bandeau attend. Le multiplicateur d'une série finie vaut
    tout de suite si la partie suivante n'a pas encore volé (« Rejouer » : l'abandon
    est vu au pas où la nouvelle partie décolle déjà).
18. **Écarts à la maquette** (validé par l'utilisateur à la clôture, 2026-12-19) : à la fin, avec plus de lignes que les cas
    de la galerie (trois missions, le défi et la série), tout remonte (jamais sur le
    titre), puis le panneau rétrécit jusqu'à 70 % (paysage) ; en paysage, l'écran
    Missions plafonne son resserrement à `least` (0,7). Le monde du jour remplace
    celui qui attendait au moment où l'on touche « Jouer le défi » (même piste
    d'élan au départ : à vérifier en jouant).

## Interfaces

API publiques créées ou modifiées par ce chantier. Tenue à jour au fil des tâches.

### Logique des missions (T1)

`g2t::progress` (`g2t/progress/missions.hpp`, `game/progress/src/missions.cpp`), sans
rendu ni stockage ; le module garde ses dépendances (`core`, `save`, `world`, `rules`).
Les règles ne connaissent pas les missions.

- **Fichier** `assets/progress/missions.json`, écrit à la main, lu par
  `MissionBook::parse(json, source)` → `std::expected<MissionBook, std::string>` (erreur
  qui nomme la mission et le champ : `missions.json: series[1][0] "jumps-4": goal:
  expected a whole number above 0`). Champs : `version` (1), `multiplier_cap` (30),
  `coins_past_cap` (500), `drawn` (`from_series`, `step`, `most`), `series` (listes de
  3 missions), `challenge` (`reward`, `goals`). Une mission : `id` (unique), `text`
  (avec `{n}` pour l'objectif, `{s}` pour le « s » du pluriel), `count` (`coins`,
  `distance`, `power-ups`, `jumps`, `ducks`, `escapes`, `games`), `in` (`game` : en une
  partie, `total` : au total), `goal`, et au besoin `power_up` (un bonus précis) ou
  `clean` (avant le premier heurt de la partie, « sans heurt »). Lu par le même chemin
  que les autres données (`assets/` est copié tel quel pour le web, Android et les
  constructions `dist-*`).
- **Séries** : `MissionBook::written()`, `series(n)` (n à partir de 1) : écrite, ou, au-delà,
  tirée des séries « dures » (à partir de `drawn.from_series`) : trois missions de
  mesures différentes, toujours les mêmes pour un même numéro (`mix64`), objectifs
  relevés de `step` par série au-delà de la dernière écrite, au plus × `most`,
  arrondis à deux chiffres significatifs.
- **Texte** : `describe(mission)` (« Volez 1,5 km en une partie », « 1 000 », « Prenez
  2 aimants », « Prenez un aimant » ; marqueurs `{n}`, `{e}`, `{s}`).
- **Profil** (clés `progress::keys`, aucun changement de format, version 1 inchangée) :
  `missions_done` (`IdSet`, `"<série>.<id>"`, ex. `"4.coins-80"`), `series_done`
  (`IdSet`, `"1"`, `"2"`… : voir décision 12), `challenge_days` (`IdSet`,
  `"2026-12-19"`), compteurs `mission.<série>.<id>` (`DeviceCounter`) pour les missions
  « au total » (comptées depuis qu'elles sont en cours).
- **Recalculés, jamais écrits** : `series_done(profil)` (séries finies à la suite depuis
  la 1), `multiplier(profil, réglages)` = 1 + séries finies, au plus `multiplier_cap`.
  En T5, l'app le multiplie à `rules::Score::multiplier` (le ×2 du bonus compris) à
  partir de la partie suivante.
- **Missions en cours** : `current_missions(profil, livre)` → `Missions{series,
  multiplier, tasks[3]}` ; chaque `Task` a sa `mission`, son `done_id`, son `counter`
  (« au total »), son `text` (fait d'avance : rien à allouer en vol), `counted` (le
  total lu), `done`.
- **En vol** : `MissionRun` — `begin(missions)` (au démarrage et après chaque partie
  enregistrée), `step(état, événements)` après chaque pas de `rules::Game` → les
  missions accomplies à ce pas (`MissionSlots`, un bit par mission, chacune une seule
  fois : le bandeau), `progress(i)` (où en est la mission, au plus son objectif),
  `done(i)`, `done_now()`, `tally()`. Compteurs de taille fixe (`GameTally` : tout, et
  la part avant le premier heurt ; `Tally` : pièces, distance, bonus et chacun, sauts,
  baissés, chasseurs semés, parties) ; **aucune allocation** (testé). Rien n'est plus
  compté une fois la partie finie (crash) : sa fin est enregistrée.
- **Fin de partie** : `finished_tally(run.tally(), FinishedGame)` (pièces et distance de
  l'écran de fin, une partie de plus), puis `record_missions(profil, appareil,
  run.missions(), tally, réglages)` → `MissionOutcome{done, series, series_done,
  multiplier, coins}` (missions faites, série finie, multiplicateur de la partie
  suivante, 500 pièces au-delà du plafond, versées à `coins_earned`). Ordre dans l'app
  (T5) : un abandon est vu au pas où la partie suivante commence, il s'enregistre
  **avant** `run.step` ; un crash, **après**. Puis `run.begin(current_missions(…))`.
- **Défi du jour** (logique, T2 la complète) : `day_seed(jour)` (`mix64` de 20261219),
  `challenge_of(livre, jour)` → `Challenge{day, seed, goal, text, reward}` (objectif tiré
  avec la même seed), `challenge_won(profil, jour)`, `meets(défi, tally)`,
  `record_challenge(profil, appareil, défi, tally)` (paie une fois par jour).
- **Jour** : `g2t::Day` (`g2t/core/calendar.hpp`) : `is_valid`, `day_number`
  (20261219), `format_day` (« 2026-12-19 », sans allocation), `parse_day`.

### Liste, date et option du jour (T2)

- `assets/progress/missions.json` : les 10 séries ci-dessus, `drawn.from_series` 8,
  `step` 0,05, `most` 1,5 ; cinq objectifs du défi. Testé : chaque sorte de mission
  demande au moins autant d'une série à la suivante ; les séries tirées ont trois
  mesures ; une même date donne la même seed et le même objectif, 365 jours donnent 365
  seeds.
- **Monde du jour** : `progress::day_seed(jour)` est la seed à donner à la partie
  (`rules::Game`, `world::World::reset`) ; même seed, même monde (déjà prouvé par les
  tests du monde, C07). Le branchement est pour T5.
- **Date de l'appareil** : `platform::today()` → `Day` (`g2t/platform/calendar.hpp`) :
  heure locale (`localtime_r`, `localtime_s` sous Windows, Android compris), `new
  Date()` du navigateur par le pont (`g2t_today` dans `bridge.cpp`). À lire quand on en a
  besoin (écran ouvert, partie lancée), pas à chaque image.
- **Option `--day=AAAA-MM-JJ`** (`?day=` sur le web, passé par `web/src/main.ts`) :
  `Options::day` d'`app/main.cpp`, parmi les options qui faussent une partie
  (`unfair_option` : sauvegarde en mémoire, sauf `--save-dir=`) ; un jour invalide est
  ignoré avec un avertissement. Au démarrage, le journal dit `missions: today is
  2026-12-19` (ou `(--day=)`). L'app s'en servira en T5 (le jour du défi = `Options::day`
  ou `platform::today()`).

### Maquette (T3)

- Page « Interface » de la galerie (`just gallery`) : écran `?screen=missions`, bandeau
  en vol `?screen=banner`, lignes de fin sur `?screen=over` ; cas
  `?missions=start|mid|finished|challenge|capped` (boutons « Missions (C31) » du
  panneau) ; jour `?day=2026-12-25`. Le bouton « Missions » du titre est toujours là
  (la case « boutons à venir » est retirée) ; il ouvre l'écran, « Retour » ramène au titre,
  « Jouer le défi » enchaîne sur le départ comme « Toucher pour jouer ».
- `tools/gallery/menus.js` : `drawMissions(kit, frame, look, held)` (frame : `series`,
  `multiplier`, `cap`, `coinsPastCap`, `missions: [{ text, count, share, done }]`,
  `challenge: { date, text, reward, won }`) ; `drawMissionBanner(kit, text, t)` ;
  `drawMissionsOver(kit, missions, cx, top, w, t, at, a)` et `missionsOverHeight`
  (`missions: { done: [texte], challenge, series, coins }`, aussi passé à `drawOver`
  par `values.missions`) ; `drawTitle` montre « ×N » si `values.multiplier`. Look et
  mise en page dans `MISSIONS_STYLE`, **local à `menus.js`** : il passera dans
  `MENU_STYLE.missions` (et sa copie C++ `kMenuStyle`) en T4, une fois validé.
- **Menu pause** (décision 15) : `?screen=pause&missions=…` ; `drawPause(kit, look,
  held, veil, missions)` (`missions` : `series`, `multiplier`, `missions: [{ text,
  count, share, done }]`, `challenge` : `{ text, count, share, done }` ou null) ;
  réglages dans `MISSIONS_STYLE.pause`. Sans `missions`, le menu pause d'avant.
- `tools/gallery/interface.js` lit `assets/progress/missions.json` et refait en JS ce
  que fait le jeu pour l'affichage : `describe` (« 1,5 km », « 1 500 », « un »), le défi du
  jour (`mix64` sur BigInt, même seed et même objectif que `progress::challenge_of`).

### Écran Missions (T4)

- **Charte** : `MISSIONS_STYLE` est passé dans `MENU_STYLE.missions` (`tools/ui/menu-style.mjs`) et
  sa copie `kMenuStyle.missions` (`MenuStyle::Missions`, `menu_style.hpp`), comparées membre à
  membre par `style-cpp.test.mjs` ; `menus.js` garde le nom `MISSIONS_STYLE` (= `M.missions`).
- **Écrans** (`view::Flow`) : `GameScreen::Missions` (« missions »), ouvert par
  `FlowIntent::Missions` depuis le titre, refermé par `Back` ; `FlowIntent::Challenge` (« Jouer
  le défi », aussi Espace et Entrée, le bouton principal de l'écran comme dans la maquette) donne
  `FlowOrder::Challenge` (« challenge ») et le départ, comme `Start`. Caméra du titre sur
  l'écran (`GameFlow::shot`), HUD caché (`hud_presence`).
- **Briques** (`g2t/view/mission_bricks.hpp`, partagées avec la pause, la fin et le bandeau) :
  `MissionLine{text, value, goal, distance, done}` (une mission telle que l'app la donne à la
  vue) ; `count_text` (« 45 / 70 », « 1 500 / 2 000 », « 450 / 800 m », « 1,8 / 3 km »),
  `share_of`, `day_text` (« Samedi 19 décembre », « Lundi 1er mars ») ; `mission_star`,
  `progress_bar`, `mission_row` (`MissionRowLook` : taille du texte, colonne des comptes, une
  ligne, pièce au lieu de l'étoile, écart texte → barre), `count_width`, `missions_header`
  (« Série N », « ★ ×M »). Le jour de la semaine : `g2t::weekday(Day)` (`core/calendar.hpp`).
  Texte aligné à gauche ou à droite, capitales centrées : `view::left_text`, `right_text`
  (`ui_bricks.hpp`).
- **Écran** (`g2t/view/missions_screen.hpp`) : `view::MissionsScreen` (`feed` → `Back`,
  `Challenge` ; `update(écran, précédent, MissionsFrame, dt)`, `build`, `layout()`,
  `series_text`, `hint_text`, `day_text`) ; `MissionsFrame{ready, series, multiplier, cap,
  coins_past_cap, missions[3], challenge{day, text, reward, won}}` ; `MissionsTuning` (les
  nombres de la maquette hors charte), `MissionsLayout`. Arrive 0,1 s après l'écran, repart
  vers le titre, jeté vers le bas sans fondu par « Jouer le défi ». Sans livre (`ready`
  faux) : le titre et « Retour » seuls.
- **Titre** : bouton « Missions » (vert, drapeau) à gauche de « Hangar », « ×N » dans une
  petite pilule sur son coin (`TitleFrame::multiplier`, 0 : aucune ; `TitleLayout::missions`,
  `badge` ; réglages `TitleTuning::badge_*`).
- **App** (`app/game_missions.hpp`) : `app::GameMissions(saves, jour forcé)` — `load(files)`
  (lit `progress/missions.json` une fois), `read(json)`, `update(écran)` (le jour lu à
  l'ouverture de l'écran Missions), `frame()` (série, missions depuis le profil : « en une
  partie » à 0 entre deux parties, « au total » leur compte ; le défi du jour et s'il est
  gagné), `multiplier()`, `day()`. `app::Records::missions` porte le cadre à `Interface`, qui
  a l'écran (`MissionsScreen`) et donne le « ×N » au titre. `GameFlow::take_launch()` →
  `Launch::Challenge` ou `Launch::Replay` : la partie que les écrans viennent de lancer, pour
  que l'app la prépare (T5).
- « Jouer le défi » lance en T4 une partie ordinaire ; le monde du jour vient en T5.

### Missions en jeu (T5)

- **Règles** (génériques, elles ne connaissent toujours pas les missions) :
  `rules::Score::base` (le multiplicateur sans les bonus) et
  `rules::Game::set_score_base(f)` : `Score::multiplier` = `base` × (×2 du bonus s'il
  agit) ; tout de suite tant que la partie n'a pas volé (Ready, TakingOff), sinon à
  partir de la suivante. `rules::Game::play_seed(seed)` : le monde de la partie
  suivante, une fois ; tout de suite si la partie attend (Ready : elle repart sur ce
  monde, même numéro). Testés (`rules:`, `power-ups:`).
- **App** (`app::GameMissions`, en plus de T4) : `launch(GameFlow::take_launch(), game)`
  avant les pas (« Jouer le défi » : le défi du jour lu à ce moment, `play_seed(day_seed)` ;
  « Rejouer » après une partie du défi : le même défi ; un « Rejouer » ordinaire ne
  change rien) ; `step(game)` après chaque pas, à côté de `GameProgress::step` (compte
  sans allouer, note les missions faites pour le bandeau, enregistre une partie finie
  — abandon avant `run.step`, crash après — avec `record_missions` et, si c'est la
  partie du défi, `record_challenge` ; puis la série suivante et
  `set_score_base(multiplicateur)`) ; `close(game)` (comme `GameProgress::close`) ;
  `challenge_game()`, `pause()` → `view::PauseMissions`, `over()` →
  `view::OverMissions`, `fresh()` / `clear_fresh()` (textes copiés pour le bandeau).
  `app::Records` porte `pause_missions`, `over_missions`, `banners`. Sauvegarde en
  lecture seule (C30) : tout compte en mémoire pour la session, rien n'est écrit (testé).
- **Vue** : `view::MissionText` (texte copié, taille fixe, coupé sur un caractère) ;
  `PauseScreen::update(…, std::optional<PauseMissions>, dt)` (`PauseMissions{series,
  multiplier, missions[3], challenge}`, textes copiés tant que le menu est là ;
  `PauseLayout::missions`, `squeeze`) ; `OverFrame::missions` (`OverMissions{done[3],
  done_count, challenge, series, coins}` ; `OverLayout::missions`, `missions_scale` ;
  `challenge_text()`, `series_text()`) ; `view::MissionBanner` (`push`, `update(écran,
  dt)`, `build` ; file de 4, l'un après l'autre, `show` + sortie + 0,15 s ; tenu en
  pause, vidé à la fin de partie) dans `g2t/view/mission_banner.hpp`, dessiné avec le
  HUD sous les menus.
- **HUD** : « ×N » montre `Score::multiplier`, donc le total (×4 et ×2 → ×8) sans
  changement de la vue.
- `--day=AAAA-MM-JJ` / `?day=` : le jour du défi (`GameMissions(saves, options.day)`) ;
  la sauvegarde reste en mémoire (option qui fausse une partie, T2).

## Tâches

- [x] T1 — **Logique des missions** : `g2t/progress/missions.hpp` (types de
  missions, compteurs à partir des événements et de la fin de partie, séries,
  multiplicateur permanent, missions finies dans le profil), lecture du fichier de
  missions avec 2 ou 3 séries d'essai. *(critère : tests `missions:` qui jouent des
  parties simulées, finissent une série et retrouvent le même multiplicateur après
  relecture du profil ; `just test` vert)*
- [x] T2 — **Liste des missions et défi du jour (logique)** : les 10 séries
  écrites (proposées dans la fiche pour relecture), les séries tirées au-delà ;
  seed et objectif du jour à partir d'une date, récompense une fois par jour, date
  lue par la plateforme, option `--day=`. *(critère : tests ; une même date donne le
  même monde et le même objectif ; liste des missions recopiée dans la fiche)*
- [x] T3 — **Maquette dans la galerie** : bouton « Missions » de l'écran titre, écran
  Missions (3 missions avec leur barre, multiplicateur actuel, défi du jour et son
  bouton), bandeau en vol, ligne de l'écran de fin, en portrait et en paysage.
  *(critère : `?screen=missions` et les cas utiles s'ouvrent dans la galerie ;
  captures pour l'utilisateur)*
- [x] T3b — **Missions dans le menu pause (maquette)** (ajout du 2026-12-19, décision
  15) : panneau des missions dans le menu pause de la galerie, en portrait, paysage et
  petit écran. *(critère : `?screen=pause&missions=…` s'ouvre ; captures)*
- **⏸ Pause : validation par l'utilisateur** (la liste des missions de T2 et la
  maquette de T3) — liste et maquette T3 validées le 2026-12-19 ; reste à valider la
  maquette du menu pause (T3b)
- [x] T4 — **Écran Missions en C++** et bouton de l'écran titre, avec ses
  transitions, comme la maquette validée. *(critère : on ouvre et ferme l'écran, les
  barres reflètent la sauvegarde ; `just check` vert)*
- [x] T5 — **Missions en jeu** : multiplicateur permanent appliqué au score et
  affiché dans le HUD, bandeau en vol, ligne de l'écran de fin, **missions dans le menu
  pause** (décision 15, comme la maquette T3b), lancement du défi du
  jour depuis l'écran Missions (monde du jour), pièces du défi versées.
  *(critère : une série finie donne ×2 à la partie suivante ; le défi rapporte une
  seule fois par jour ; tests de l'app ; `just check world` vert)*
- [x] T6 — **Relecture** (clôture demandée par l'utilisateur le 2026-12-19 sans
  retouche des objectifs : ils se retoucheront dans `missions.json` si besoin) : réglage des objectifs après essai par l'utilisateur,
  textes, cas limites (sauvegarde en lecture seule, changement de jour pendant une
  partie, plafond ×30), mise à jour de `AGENT.md` §5 si un outil réutilisable est né.
  *(critère : l'utilisateur a joué et valide)*

## Critères de fin

- Sur l'écran titre, « Missions » ouvre un écran clair : mes trois missions, où j'en
  suis, mon multiplicateur, le défi du jour.
- En jouant, je vois quand j'accomplis une mission ; l'écran de fin me le rappelle.
- Une série finie fait monter mon multiplicateur, et mes scores suivants le montrent.
- Le défi du jour me fait voler sur le parcours du jour et me paie une seule fois.
- Tout est gardé si je ferme le jeu, sur le web comme dans les applications.

## Risques et questions ouvertes

- **Équilibre** : des missions trop faciles font monter le multiplicateur en une soirée, trop dures
  découragent. Les objectifs sont des données et se retouchent en T6 après essai.
- **Records gonflés** par le multiplicateur : un record d'avant C31 (à ×1) devient
  facile à battre. C'est voulu (c'est la récompense), mais le record ne compare plus
  deux joueurs à égalité : à revoir avec le classement (C29).
- **Le monde du jour peut être bloqué** pour un joueur qui ne connaît pas encore
  certains obstacles : il garde les présentations d'obstacles comme une partie
  normale (C14). Le monde reste vérifié par `world-check` (toute seed est jouable).
- **Changement de jour en pleine partie** : le défi en cours compte pour le jour où
  il a commencé.

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon). Décisions 1 à 7 à
  valider par l'utilisateur.
- 2026-12-19 — **Planifié** : décisions 1 à 7 validées par l'utilisateur, avec un
  plafond du multiplicateur à **×30** (au lieu de ×10) et 10 séries écrites pour
  commencer (d'autres plus tard si besoin).
- 2026-12-19 — **En cours** : T1 à T3 confiées à un sous-agent, pause avant T4.
- 2026-12-19 — T1 à T3 faites (sous-agent), **pause avant T4**. Fait : logique et tests
  `missions:` (T1), 10 séries, défi du jour, `platform::today()` et `--day=` (T2),
  maquette dans la galerie (T3). Reste : validation de la liste et de la maquette par
  l'utilisateur, puis T4 à T6. À confirmer : décisions 12 et 14, « 1 aimant » ou « un
  aimant », séries tirées à partir de la 8ᵉ. Pièges : `MENU_STYLE` est vérifié membre
  à membre contre `kMenuStyle` (`style-cpp.test.mjs`) — n'y mettre `missions` qu'en T4
  avec la copie C++ ; `-Wmissing-designated-field-initializers` refuse les
  initialisations désignées partielles ; un abandon se compte au pas où la partie
  suivante commence (`finished`), avec les valeurs d'avant.
- 2026-12-19 — Retour de l'utilisateur : liste des missions et maquette T3 **validées**
  (décisions 12 et 14, séries tirées à partir de la 8ᵉ). Fait ensuite : « un »/« une »
  pour un objectif de 1 (décision 16, `describe` et la galerie, test) ; « Missions »
  toujours sur le titre de la galerie (case « boutons à venir » retirée) ; **missions
  dans le menu pause** ajoutées au périmètre (décision 15), maquette T3b, C++ prévu en
  T5. Reste : validation de la maquette du menu pause, puis T4. Piège : en portrait, le
  panneau du menu pause cache l'avion (à confirmer).
- 2026-12-19 — Maquette du menu pause (T3b) **validée** (décision 15), avec plus
  d'espacement : écarts HUD → titre → rangée → panneau 12 → 24, marge du panneau
  13,5 → 20, en-tête 34 → 46, ligne de mission 48 → 64 (texte → barre 8 → 10),
  séparation avant le défi 10 → 22. Faute de place (petit écran, paysage avec le
  défi), tous ces écarts se réduisent ensemble, jusqu'à 60 %. Reste : T4.
- 2026-12-19 — **T4 et T5 faites** (sous-agent), **pause avant T6** : l'utilisateur joue.
  Fait : écran Missions et bouton « Missions » du titre avec « ×N » (T4) ; charte
  `MENU_STYLE.missions` ↔ `kMenuStyle.missions` ; multiplicateur permanent dans le
  score (×2 du bonus par-dessus, « ×N » du HUD = total), bandeau en vol, panneau de fin
  et ruban « Série terminée », missions dans le menu pause avec la ligne du défi, défi
  lancé sur le monde du jour et payé une fois par jour, `--day=` branché, sauvegarde
  en lecture seule comptée en mémoire (T5). `just check world` vert. Reste : T6
  (objectifs, textes, cas limites). À confirmer : décisions 17 et 18. Pièges :
  `-Wmissing-designated-field-initializers` exige un `{}` sur un membre `std::optional`
  ou `std::span` d'une structure remplie par noms, que clang-tidy dit redondant
  (`NOLINTNEXTLINE(readability-redundant-member-init)` comme `sound_bank.hpp`) ; les
  textes des missions de l'app changent quand une partie est enregistrée (série
  suivante) : les écrans les copient (`MissionText`) ; un remplacement Python
  silencieux après `just fmt` ne s'applique pas : vérifier chaque remplacement.
- 2026-12-19 — **Terminé** (validé par l'utilisateur, « cloture » ; version 0.29.0).
  Décisions 17 et 18 confirmées par cette validation ; T6 sans retouche des objectifs.
  Le chef de projet n'a pas lancé `just smoke` (l'utilisateur a joué). Demande de
  l'utilisateur à la clôture : animer les réussites (missions, série, défi, fin de
  partie, record), confiée au nouveau chantier **C37**.
