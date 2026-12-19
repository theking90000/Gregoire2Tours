# C33 — Nouveaux appareils

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J5 | C15, C22 |

## Objectif

Dans le hangar, on ne choisit plus seulement une livrée : on choisit d'abord son
**appareil**. À côté de l'avion de ligne actuel, trois nouveaux engins volants, tous
inventés, dont au moins un qui n'est pas un avion. Chacun a son allure, ses livrées
et quelque chose de vivant (hélice ou rotor qui tourne). On les achète avec ses
pièces, on vole avec, et **le jeu reste juste** : tous ont exactement la même boîte
de collision et la même conduite, seul le look change.

## Périmètre

**Dans le périmètre :**
- **3 nouveaux appareils** (liste proposée en T1, choisie par l'utilisateur), faits
  dans l'atelier C22 (modèles générés par script, comme l'avion actuel) ;
- **3 livrées par appareil** (une offerte avec l'appareil, deux à acheter) ;
- **parties qui tournent** (hélice, rotor) dans la vue ;
- les **effets attachés à l'appareil** (traînées au bout des ailes, explosion…) placés
  au bon endroit pour chacun ;
- la **rangée d'appareils** dans le hangar (prévue par la maquette de C15),
  l'achat d'un appareil, la sauvegarde de ce qui est possédé et porté ;
- les prix des appareils, calibrés comme ceux des livrées (C15).

**Hors périmètre** (et chantier qui s'en charge) :
- des appareils qui changent la conduite ou la difficulté (refusé : décision 2) ;
- d'autres livrées pour l'avion de ligne (C15 en a 8) ;
- de nouveaux décors (C24), missions (C31).

## Décisions de conception

1. **Liste choisie par l'utilisateur sur une planche** (comme les livrées de C15).
   Candidats proposés, ma recommandation en gras :
   - **biplan à hélice**, rétro, ailes doubles ;
   - **hélicoptère** (rotor), « pas un avion » ;
   - **aile volante futuriste**, sans queue, lumineuse ;
   - hydravion à flotteurs ; petit jet d'affaires ; planeur ; mini-dirigeable.
   *Trois silhouettes très différentes rendent le choix intéressant.*
   **Retenus le 2026-12-19, sans planche** (l'utilisateur fait T1 à T4 d'une traite
   et demandera des retouches) : **biplan, hélicoptère, aile volante**. T1 esquisse
   quand même les autres candidats sur la planche, pour garder la porte ouverte.
2. **Même boîte de collision et même conduite pour tous** : seul le modèle change.
   *Un appareil payé ne doit jamais rendre le jeu plus facile ; les records restent
   comparables.* Chaque modèle doit tenir dans la boîte de l'avion actuel (un test
   le vérifie) et en remplir l'essentiel, pour que le joueur ne soit pas surpris par
   une collision « dans le vide ».
3. **Jugés en contexte de jeu** : la planche montre chaque appareil sur la grille des
   couloirs, dans le décor des cimes, à côté de l'avion actuel et du jet de chasse
   (qui doit rester lisible derrière). *Un modèle seul sur fond gris trompe.*
4. **Une `.glb` par appareil et par livrée**, générée par script (comme C15), chargée à
   la demande. *Le moteur n'a rien de nouveau à apprendre pour les couleurs.*
5. **Parties qui tournent : un modèle séparé** (hélice, rotor) posé et tourné par la
   vue à chaque image. *Aucune animation de squelette à ajouter au moteur ; même
   méthode pour tout ce qui tourne.*
6. **Points d'attache par appareil, dans le catalogue** : bout des ailes (traînées),
   centre de l'explosion, position du rotor ou de l'hélice. *Aujourd'hui le bout des
   ailes est écrit en dur pour l'avion de ligne.* Un appareil sans ailes (hélicoptère)
   tire ses traînées depuis les bouts de pales ou n'en a pas : décidé sur la planche.
7. **Prix** : un appareil s'achète une fois (avec sa livrée de base), puis ses livrées
   comme aujourd'hui (paliers 400 / 1 200 / 3 500). Prix des appareils proposés en T1
   à partir de la même mesure que C15 ; ordre de grandeur : 2 000 à 6 000 pièces.
   Les prix proposés s'appliquent sans attendre, **à confirmer par l'utilisateur**.
8. **Sauvegarde** : appareils possédés, appareil porté, livrée portée par appareil.
   Une sauvegarde existante est reprise telle quelle (l'avion de ligne et ses livrées
   restent possédés et portés).

## Proposition de T1

Planche : `just gallery`, puis la page **Appareils** (`/appareils.html`). Chaque appareil
y vole au milieu de la grille des couloirs, au-dessus des cimes, l'avion de ligne dans
le couloir de gauche et les deux jets de chasse à leur place de C10 (24 m sur le côté,
15 m derrière, 6 m au-dessus) ; cadre rouge : la boîte de collision de l'avion de
ligne, la même pour tous ; points magenta : départ des traînées ; orange : centre de
l'explosion ; vert : axe d'une pièce qui tourne. Vues : jeu, derrière, trois quarts,
côté, dessus ; « Tous côte à côte » montre les 8 (avion de ligne, 3 retenus,
4 esquisses). Construits dans la page depuis `tools/assets/crafts.mjs`.

### Les appareils

| Appareil | Idée | Remplit (derrière, dessus, côté) | Triangles (avec pièces) |
|---|---|---|---|
| Avion de ligne (référence) | l'avion d'aujourd'hui | 46 %, 45 %, 83 % | 5 626 |
| **Biplan** | rétro, deux ailes haubanées, cockpit ouvert et pilote, capot rond, grosses roues, hélice bipale en bois | 47 %, 48 %, 56 % | ≈ 875 |
| **Hélicoptère** | une « libellule » : cabine-bulle vitrée à l'avant, poutre fine et fenestron (hélice carénée), petites ailes à nacelles, rotor tripale à bouts peints ; couleurs froides seulement | 44 %, 39 %, 58 % | ≈ 960 |
| **Aile volante** | chevron sans queue, corps central fondu, verrière fumée, deux réacteurs enfouis, winglets, bandes lumineuses | 54 %, 69 %, 58 % | ≈ 640 |
| Hydravion (esquisse) | aile haute, deux moteurs, deux gros flotteurs | 43 %, 67 %, 64 % | 310 |
| Jet d'affaires (esquisse) | fin, ailes en flèche, réacteurs à l'arrière, empennage en T | 46 %, 43 %, 61 % | 378 |
| Planeur (esquisse) | grandes ailes fines, une roue ; nacelles ajoutées pour remplir la boîte | 48 %, 42 %, 64 % | 298 |
| Mini-dirigeable (esquisse) | ballon allongé, nacelle et deux hélices dessous, quatre empennages | 53 %, 64 %, 74 % | 378 |

Tous à l'échelle de l'avion de ligne (≈ 44 m d'envergure, ≈ 44 m de long) : un biplan
de 9 m serait un point sur l'écran et laisserait la boîte presque vide.

**Critère chiffré** (`tools/assets/craft-fit.mjs`, testé par
`tools/assets/tests/crafts.test.mjs`) :
- **tient** : la boîte englobante du modèle, pièces tournantes balayées sur un tour
  complet, reste dans celle de l'avion de ligne (46,4 × 15,5 × 48 m) : aucun appareil
  ne déborde plus loin que l'avion que le joueur connaît ;
- **remplit l'essentiel** : la silhouette couvre au moins **40 %** de la face de la
  boîte de collision vue de derrière (la vue de la caméra, les chocs de face), **35 %**
  vue de dessus, **50 %** vue de côté (cases de 25 cm). L'avion de ligne lui-même en
  couvre 46 %, 45 % et 83 % (la boîte est indulgente : sans les bouts d'aile) : les
  seuils sont à environ 85 % des siens de derrière et de dessus ; de côté, son long
  tube est impossible à égaler pour un hélicoptère ou une aile volante.

### Prix proposés (**à confirmer par l'utilisateur**)

Même mesure que C15 T1 (fiche C15, « Mesure du gain ») : une **partie typique**
rapporte **≈ 140 pièces** (une minute de vol, la moitié des pièces prises ; mesure plutôt
basse : aimant et score ×2 de C25 non comptés). Pas de nouvelle mesure : rien n'a
changé depuis dans la pose des pièces.

| Appareil | Prix | Parties typiques | Ses deux livrées à acheter | Appareil complet |
|---|---|---|---|---|
| Avion de ligne | offert | — | 7 livrées (C15) | 10 600 (≈ 75 parties) |
| Biplan | **2 000** | ≈ 14 | Commune 400, Rare 3 500 | 5 900 (≈ 42) |
| Hélicoptère | **3 000** | ≈ 21 | Commune 400, Rare 3 500 | 6 900 (≈ 49) |
| Aile volante | **4 500** | ≈ 32 | Commune 400, Rare 3 500 | 8 400 (≈ 60) |

Logique : le premier appareil vient après une dizaine de parties (entre la commune et
la rare de l'avion de ligne), le plus cher après une trentaine ; ordre de la boutique
du moins au plus surprenant. Livrées : une commune bon marché pour changer tout de
suite de couleur, une rare pour l'envie (fuselage doré ou noir, comme Obsidia et
Dorane). Tout le hangar : 10 600 + 21 200 = 31 800 pièces (≈ 230 parties typiques).

## Interfaces

Tenue à jour au fil des tâches.

### Appareils et planche (T1)

- `tools/assets/crafts.mjs` : `CRAFTS` (ordre du hangar, l'avion de ligne d'abord :
  `{ id, name, price, idea, family, parts, liveries }`, chaque livrée
  `{ id, name, tier, idea, colors: { body, main, accent } }` en `#RRGGBB`),
  `SKETCHES` (les autres candidats, galerie seulement), `PLANE_BOX` (la boîte de
  collision de l'avion de ligne, reprise par `models.mjs`), `AIRLINER_BOUNDS`,
  `CENTRE` ; `craftMeshes(appareil, livrée)` et `sketchMesh(esquisse)` : les maillages
  en coordonnées finales (base centrée à l'origine, comme les `.glb`).
- Familles `tools/assets/families/craft-biplane.mjs`, `craft-helicopter.mjs`,
  `craft-flying-wing.mjs` (réglage `piece` : `body` ou une pièce qui tourne ; couleurs
  `body`, `main`, `accent` ; `rig()` : les points d'attache en coordonnées de
  construction), `craft-sketch.mjs` (réglage `kind`), pièces communes
  `craft-shapes.mjs`. `linearColor` accepte une couleur de livrée `#RRGGBB` à la place
  d'un rôle de la palette (les livrées seulement).
- `tools/assets/craft-fit.mjs` : `fill(triangles, boîte)` → `{ rear, top, side }`,
  `FIT` (les seuils), `swept` (une pièce balayée autour de son axe), `holds`.
- Planche `tools/gallery/appareils.html` / `.js` : `?craft=<id>&livery=<id>`,
  `?mode=all`, `#rear` / `#quarter` / `#side` / `#top` ; flèches gauche/droite :
  appareil, haut/bas : livrée. `meshObject(mesh)` (`render.js`) : un `Mesh` de
  l'atelier dans une page.

## Tâches

- [x] T1 — Proposition : 5 ou 6 appareils esquissés (formes simples, une livrée
  chacun) sur une planche de la galerie, en contexte de jeu (grille, décor, avion
  actuel, jet de chasse), avec leur boîte de collision visible ; prix proposés.
  *(critère : la planche s'ouvre avec `just gallery` ; chaque esquisse tient dans la
  boîte, test à l'appui)*
- [ ] T2 — Modèles finals des 3 appareils, 3 livrées chacun, dans le catalogue ;
  parties qui tournent en modèles séparés ; points d'attache. *(critère : tests de
  l'atelier ; planche à jour ; budget de triangles tenu)*
- [ ] T3 — Dans le jeu : l'appareil porté vole, ses parties tournent, les effets
  partent des bons points, le jet de chasse et le titre fonctionnent avec lui
  (option `--craft=<id>` pour l'essayer sans l'acheter). *(critère : captures en vol
  de chaque appareil avec `--screenshot`)*
- [ ] T4 — Progression et hangar : rangée d'appareils, achat d'un appareil, livrées
  de l'appareil choisi, sauvegarde (reprise d'une ancienne sauvegarde testée).
  *(critère : tests de la progression ; captures du hangar)*
- ⏸ Pause : validation par l'utilisateur (il achète et vole avec chaque appareil,
  `just dev` ou `just web`) ; retouches éventuelles en T5
- [ ] T5 — Retouches demandées à la pause, relecture, mode d'emploi pour ajouter un
  appareil plus tard (`docs/GUIDE-MODELES.md`). *(critère : `just check render`)*

## Critères de fin

- Dans le hangar, je choisis un appareil, je l'achète, je choisis sa livrée, et je
  vole avec.
- Chaque appareil a l'air vivant (hélice, rotor) et ses effets partent au bon endroit.
- Je ne me fais jamais toucher « dans le vide » ; un appareil ne rend pas le jeu plus
  facile.
- Ma sauvegarde d'avant est intacte.

## Risques et questions ouvertes

- **Forme et boîte** : une silhouette très différente (hélicoptère, dirigeable) peut
  remplir mal la boîte de l'avion ; d'où les boîtes visibles sur la planche.
- **Lisibilité** : un appareil petit ou sombre peut se perdre dans le décor ou devant
  le jet de chasse ; jugé en contexte (décision 3).
- **Hélicoptère joueur et hélicoptère obstacle** : les cimes ont déjà un hélicoptère
  obstacle (`families/helicopter.mjs`) ; un hélicoptère joueur doit s'en distinguer
  nettement (forme, couleurs), ou on en choisit un autre.
- **Poids** : 9 modèles de plus (+ parties) à ≈ 50 Ko, chargés à la demande ; sans
  effet sur le démarrage.
- **Coût de publication** : rien de particulier (mêmes workflows).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet.
- 2026-12-19 — Fiche validée (statut Planifié). L'utilisateur valide les décisions
  2 à 4 et demande **T1 à T4 sans pause** (« au pire je demanderai des retouches ») :
  appareils recommandés retenus d'office (biplan, hélicoptère, aile volante), prix
  proposés appliqués et à confirmer, une seule pause avant T5. Deux sous-agents :
  modèles (T1-T2), puis jeu et hangar (T3-T4).
