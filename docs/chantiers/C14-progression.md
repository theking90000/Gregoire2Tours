# C14 — Progression et sauvegarde

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J4 | C06 (règles, score), C11 (pièces), C13 (écrans), C17 (réglages), C30 (sauvegarde) |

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

## Tâches

Un sous-agent pour T1 à T4, un neuf pour T5.

- [x] T1 — **Module `game/progress`** : clés du profil et des réglages, « une partie
  finie → changements du profil » (record, pièces, statistiques, présentations vues),
  valeurs à montrer (record, solde). *(critère : tests sans fenêtre, dont une
  sauvegarde exemple chargée et une fusion de deux profils)*
- [ ] T2 — **Branchement dans l'app** : réglages lus au démarrage et écrits au
  basculement ; fin de partie (et abandon) écrite ; présentations vues données au
  monde. *(critère : tests ; `just world-check` inchangé quand aucun type n'est vu ;
  `--save-dump` montre les valeurs après une partie simulée en test)*
- ⏸ Pause : le chef de projet montre à l'utilisateur la maquette de la galerie (barre
  du haut, nouveau record) ; validation avant le visuel.
- [ ] T3 — **Barre du haut de l'écran titre** (meilleur score, pièces), comme la
  maquette validée. *(critère : tests de mise en page sur quatre écrans, zéro
  allocation)*
- [ ] T4 — **Nouveau record sur l'écran de fin**. *(critère : tests ; `just check
  web`)*
- ⏸ Pause : l'utilisateur joue (`just dev`, `just web`) et valide.
- [ ] T5 — **Relecture qualité** par un sous-agent neuf : AGENT.md, cas limites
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
