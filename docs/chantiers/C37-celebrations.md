# C37 — Célébrations des réussites

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J5 | C14, C17, C18, C31 |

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
- des **éclats d'interface** en 2D (confettis, étincelles, étoiles) dessinés avec
  l'interface, sans allocation, avec un budget ;
- **quatre sons courts** synthétisés comme ceux de C17 (`tools/audio/sounds.mjs`) ;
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

**Choix à valider par l'utilisateur** (recommandations du chef de projet) :

1. **Les moments fêtés, du plus petit au plus fort** :

   | Moment | Où | Force |
   |---|---|---|
   | Mission accomplie | en vol (le bandeau de C31) | petite : l'étoile du bandeau s'allume avec un éclat, petit son |
   | Objectif du défi du jour atteint | en vol (même bandeau, couleur du défi) | moyenne : étoile + pièces qui jaillissent, son |
   | Record dépassé | en vol, une seule fois par partie | moyenne : la pilule du score brille et lance des étincelles, « Record ! » bref sous le score, son |
   | Nouveau record | fin de partie (le ruban de C14) | forte : confettis quand le ruban frappe, son |
   | Missions faites dans la partie | fin de partie (panneau de C31) | petite : les étoiles s'allument l'une après l'autre, petit son chacune |
   | Série terminée | fin de partie (ruban vert de C31) | forte : le « ×N » grossit, passe de l'ancien au nouveau chiffre, confettis, son de fanfare |
   | Défi du jour payé | fin de partie | moyenne : « +250 » et des pièces qui volent vers le solde, son de pièces |
   | Nouveau multiplicateur | écran titre, au retour | petite : la pastille « ×N » du bouton Missions saute et change de chiffre |

   *Pourquoi :* ce sont toutes les réussites que le jeu connaît déjà ; la force de
   l'effet suit la rareté du moment, pour que les grands restent grands.

2. **En vol, rien ne s'arrête et rien ne cache la piste** : pas de ralenti, pas de
   pause, effets en haut de l'écran (zone du HUD et du bandeau), courts (≤ 1,5 s),
   confettis légers qui ne descendent pas au milieu de l'écran. *Pourquoi :* le joueur
   esquive à 275 m/s ; une fête qui gêne serait une punition.

3. **À la fin de partie, les réussites passent l'une après l'autre** (score qui
   défile → record → missions → défi → série), toute la suite tenant en **3 s au
   plus**, et **un toucher accélère** (tout se pose d'un coup, les boutons restent
   utilisables tout de suite). *Pourquoi :* chaque réussite a son instant sans que
   le joueur attende pour rejouer.

4. **Des éclats d'interface en 2D, pas des particules 3D** : confettis (petits
   rectangles colorés qui tournent et retombent), étincelles et étoiles, dessinés avec
   l'interface, à partir des mêmes calculs sans état que les particules de C11/C18
   (`anim::burst_spark`). *Pourquoi :* les fêtes sont sur l'interface (bandeau,
   carte de fin, titre), et la 3D serait cachée derrière les menus ; on réutilise ce
   qui existe.

5. **Quatre nouveaux sons, courts et dans le ton des sons de C17** : `sfx.mission`
   (deux notes claires qui montent), `sfx.record` (petit accord brillant),
   `sfx.series` (courte fanfare, ≈ 1 s), `sfx.reward` (pluie de pièces). La musique
   **baisse un instant** sous la fanfare de série. *Pourquoi :* le son fait la moitié
   du plaisir ; quatre suffisent, la pièce et le bonus ont déjà les leurs.

6. **Pas de fête pour les achats dans ce chantier** (noté au §7). *Pourquoi :* le
   hangar a ses propres animations (C15, C33) ; on garde ce chantier sur les
   réussites en jeu. Si tu le veux maintenant, il s'ajoute en une tâche.

Décisions techniques (le sous-agent peut les ajuster en le notant) :

7. **Maquette d'abord dans la galerie** (`just gallery`, page « Interface »), comme
   C13, C14, C31 : chaque moment rejouable seul (`?celebrate=mission|challenge|record-flight|record|missions|series|reward|title`) et la fin de partie complète ;
   réglages dans une charte `CELEBRATION_STYLE` qui passera dans `MENU_STYLE` (et
   `kMenuStyle`) une fois validée. Les sons s'écoutent sur la page `/sons.html` et, si
   c'est simple, avec la maquette.
8. **Le moteur ne connaît pas les fêtes** : la vue reçoit ce qui vient d'arriver
   (mission faite, record dépassé, série finie : déjà dans `app::GameMissions` et
   `app::GameProgress`) ; le son passe par `app::GameSound`, le seul endroit qui sait
   quel son va avec quoi. Le record en vol se lit en comparant le score de la partie
   au record d'avant la partie (aucune règle de plus).
9. **Budget** : éclats d'interface en mémoire fixe (≈ 128 au plus à l'écran), un seul
   lot de dessin de plus, aucune allocation en vol (testé comme le bandeau de C31).

## Interfaces

API publiques créées ou modifiées par ce chantier. Tenue à jour au fil des tâches.

- (à remplir)

## Tâches

- [ ] T1 — **Maquette animée dans la galerie** : éclats 2D (confettis, étincelles,
  étoiles) en JS, chaque moment de la décision 1 rejouable seul et la fin de partie
  enchaînée, en portrait et en paysage, toucher pour accélérer ; charte
  `CELEBRATION_STYLE`. *(critère : `just gallery` montre chaque cas ; `just test`
  passe)*
- [ ] T2 — **Les quatre sons** dans `tools/audio/sounds.mjs` (`just sounds`), écoutables
  sur `/sons.html` et, si simple, joués par la maquette au bon moment. *(critère : tests
  audio passent, total des sons toujours < 1 Mo)*
- ⏸ **Pause : validation par l'utilisateur** (il regarde la maquette et écoute les sons ;
  réglages demandés appliqués avant de continuer)
- [ ] T3 — **Briques C++** : éclats d'interface 2D (mémoire fixe, budget, un lot),
  charte passée dans `MENU_STYLE.celebration` ↔ `kMenuStyle` (`style-cpp.test.mjs`),
  sons ajoutés au catalogue. *(critère : tests unitaires des éclats, aucune allocation ;
  `just test`)*
- [ ] T4 — **En vol** : bandeau de mission enrichi, objectif du défi atteint, record
  dépassé (une fois par partie), sons. *(critère : tests de la vue et de l'app ; rien
  ne s'affiche au milieu de l'écran ; `just test`)*
- [ ] T5 — **Fin de partie et titre** : la suite des réussites (décision 3), toucher
  pour accélérer, pastille « ×N » du titre qui monte, baisse de la musique sous la
  fanfare. *(critère : tests ; `just check web` ; `just test`)*
- ⏸ **Pause : l'utilisateur joue** (`just dev` ou `just web`) et donne ses retours
- [ ] T6 — **Retouches** demandées après avoir joué ; fiche et `AGENT.md` à jour.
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
- **Lisibilité** : les confettis ne doivent pas passer sur le texte des boutons ;
  à juger en paysage sur petit téléphone.
- **Record en vol à la première partie** (aucun record d'avant) : pas d'annonce en
  vol, seulement « Premier record ! » à la fin (comme C14, décision 14).

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (statut Brouillon) ; choix 1 à 6 à
  valider par l'utilisateur.
