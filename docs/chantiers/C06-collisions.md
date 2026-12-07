# C06 — Collisions et règles de partie

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J1 | C05 (livré), C02 (boîtes de collision du catalogue) |

## Objectif

Transformer la démo en **partie** : les obstacles comptent enfin. Quand le chantier
est fini, dans `just dev` et `just web` :
- foncer **de face** dans un obstacle, c'est le **crash** : l'avion s'écrase, la
  partie s'arrête, la distance parcourue s'affiche dans le journal, un tap (ou
  Espace) relance une partie ;
- toucher un obstacle **de côté** en changeant de couloir (ou heurter la paroi au
  bord de la grille), c'est un **heurt** : l'avion rebondit vers son couloir de
  départ et ralentit un instant ; **deux heurts rapprochés** mettent fin à la partie ;
- un obstacle **bas** se saute, un obstacle **en hauteur** se passe en se baissant,
  un obstacle qui bouche le couloir s'évite en changeant de couloir ;
- les collisions sont **justes** : l'avion n'est jamais puni pour une aile qui frôle
  le couloir voisin, et un ordre donné un poil trop tard est pardonné ;
- on **règle ensemble la durée du saut et la vitesse** (C05, décision 40), maintenant
  qu'il y a de vrais obstacles à franchir.

## Périmètre

**Dans le périmètre :**
- **collisions** (`sim`, sans rendu, déterministes, testées) : boîte de l'avion,
  boîtes des obstacles, contact de face ou de côté, flanc des toits (sol porteur de
  C05) ;
- **règles de partie** (nouveau module `game/rules`) : états de la partie, heurts et
  crash, fenêtre des deux heurts, ralentissement, score minimal (distance),
  relance ;
- **tolérance d'entrée tardive** (déplacée de C05, décision 8 de C05) ;
- obstacles de la **démo** revus pour qu'on puisse tout essayer : à sauter, à éviter
  de côté, sous lequel se baisser (motif simple, provisoire jusqu'à C07) ;
- à l'écran : rebond au heurt, **crash simple** (l'avion pique et s'arrête), état
  « prêt » et « fin de partie » visibles sans interface (avion figé, journal) ;
- option de lancement **invincible** pour essayer sans perdre ;
- réglage du **saut et de la vitesse** avec les obstacles (C05, décision 40).

**Hors périmètre** (et chantier qui s'en charge) :
- le jet de chasse qui se rapproche après un heurt (C10) : C06 fournit les heurts
  et la règle des deux heurts ;
- génération du monde, vrais obstacles et vrais toits (C07, C08) ;
- difficulté et courbe de vitesse définitive (C09) ;
- affichage du score, écran de fin, menus, décollage (C12, C13) ;
- explosion, particules, ralenti au crash (C18) ;
- l'avion qui « gigote » en vol (backlog, roadmap §7) ;
- réglage en direct (C19).

## Décisions de conception

À valider par l'utilisateur ; les valeurs chiffrées sont des points de départ.

1. **Collisions par boîtes, pas par cases.** L'avion bouge en continu (arc du saut,
   rampes, choc contre la paroi) : des boîtes suivent ce mouvement exactement, des
   cases « couloir × hauteur » tomberaient faux entre deux cases. Les boîtes des
   obstacles viennent du **catalogue** (`collision`, mesurées par les outils et
   réglables par modèle), passées à la simulation au démarrage : `sim` ne dépend pas
   des assets, et la règle « les collisions ne dépendent jamais du chargement » de
   C02 tient.
2. **La boîte de l'avion est indulgente** : le fuselage et le début des ailes
   seulement (largeur ~40 % d'un couloir, à régler), pas l'envergure entière. À 46 m,
   les ailes frôlent le couloir voisin (C05) : le joueur ne doit jamais perdre pour
   un bout d'aile. Réglée en données, visible dans la galerie.
3. **De face = crash, de côté = heurt.** Si l'avion entre dans l'obstacle par sa
   face avant (ou par-dessus / par-dessous), c'est un crash ; s'il y entre par le
   côté en changeant de couloir, c'est un heurt : il rebondit vers son couloir de
   départ (comme dans le genre). Le **flanc d'un toit** (changer de couloir vers un
   toit plus haut, C05 décision 32) est un heurt ; la **paroi** au bord de la grille
   aussi (déjà signalée par C05).
4. **Deux heurts en moins de ~8 s = fin de partie**, et un heurt **ralentit**
   l'avion (~−15 % de vitesse, retrouvée en ~2 s). Réglable en données ; C10 y
   accrochera le jet de chasse, qui recule après un vol propre.
5. **Tolérance d'entrée tardive : un court délai de grâce (~0,1 s).** Au contact de
   face, le crash est retenu un instant : si un ordre arrivé pendant ce délai sort
   l'avion de l'obstacle (changement de couloir, saut, baissé), pas de crash. Les
   ordres sont datés au toucher (C03), donc c'est déterministe. Plus simple et plus
   prévisible qu'un retour en arrière de la simulation.
6. **États de la partie dans `game/rules`** : prêt (l'avion attend, le premier ordre
   lance la partie) → en vol → crash (animation ~1,5 s) → fin (un tap ou Espace
   relance avec une nouvelle seed) ; pause par-dessus. `sim` reste la physique,
   `rules` décide de ce qui compte : c'est le découpage prévu par `AGENT.md`.
7. **Score minimal : la distance**, en mètres, écrite dans le journal à la fin de la
   partie (pas d'affichage à l'écran avant C12).
8. **Obstacles de démo revus**, toujours provisoires jusqu'à C07, avec les modèles
   existants : un obstacle **bas** à sauter, un obstacle **en hauteur** (ballon
   placé pour qu'on passe dessous en se baissant), un obstacle qui **bouche le
   couloir** (immeuble). Ils servent à juger l'équité et à régler saut et vitesse.
9. **Option `--invincible`** (`?invincible` dans le navigateur) : les contacts sont
   comptés et visibles dans le journal, mais la partie ne s'arrête pas. Provisoire,
   en attendant les outils de debug (C19).
10. **Saut et vitesse réglés ensemble à la pause** (C05, décision 40), avec les
    obstacles de démo : on mesure ce que le saut permet de franchir à chaque
    vitesse.

## Interfaces

À compléter au fil des tâches.

## Tâches

- [ ] T1 — **Collisions** (`sim`) : boîte de l'avion en données, obstacles de la démo
  avec leur boîte (fournie par le catalogue au démarrage), contact de face ou de
  côté, flanc des toits, paroi ; obstacles de démo revus (décision 8). *(critère :
  tests sans rendu : sauter un obstacle bas, passer sous un obstacle haut, heurt de
  côté, crash de face, aile qui frôle sans contact, flanc de toit, déterminisme)*
- [ ] T2 — **Règles de partie** (`game/rules`, nouveau module) : états, heurts et
  ralentissement, fenêtre des deux heurts, crash, délai de grâce, distance, relance,
  pause. *(critère : tests sans rendu de chaque transition, de la tolérance (ordre
  juste à temps, juste trop tard) et du déterminisme d'une partie rejouée)*
- [ ] T3 — **À l'écran** (`view`, `app`) : rebond au heurt, crash simple, avion figé
  en « prêt » et en « fin », relance au tap ou à Espace, option `--invincible` ;
  boîte de l'avion visible dans la vue couloirs de la galerie. *(critère : `just dev`
  et `just web` (WebGPU et WebGL2) ; une partie complète jouable)*
- [ ] ⏸ **Pause : validation par l'utilisateur** : équité des collisions, heurts et
  crash, tolérance, et réglage du saut et de la vitesse (ordinateur et téléphone).
- [ ] T4 — **Réglages** suivant les retours : boîte de l'avion, délai de grâce,
  ralentissement, fenêtre des deux heurts, durée du saut et vitesse. *(critère :
  `just test` passe ; l'utilisateur valide)*
- [ ] T5 — **Documentation** : « Interfaces », `AGENT.md` (§1, §3 graphe des modules,
  §5, §9), roadmap.

## Critères de fin

- Tu fais une partie complète : tu évites, sautes et passes sous les obstacles ; un
  choc de face t'arrête, un heurt de côté te fait rebondir, deux heurts rapprochés
  te font perdre ; tu relances d'un tap.
- Tu ne te sens jamais puni injustement (aile qui frôle, ordre donné juste à temps).
- La durée du saut et la vitesse te conviennent avec les obstacles.
- `just test` passe, y compris une partie rejouée à l'identique.

## Risques et questions ouvertes

- **Équité** : la boîte de l'avion et le délai de grâce se règlent à l'œil ; trop
  indulgents, le jeu paraît mou ; trop stricts, injuste.
- **Boîtes du catalogue** : une boîte englobante est grossière pour une grue ou une
  antenne (beaucoup de vide) ; si c'est injuste à la pause, réduire la boîte de
  collision de ces modèles dans le catalogue (le champ existe), ou attendre C08.
- **Sans jet de chasse ni interface**, l'état « un heurt de plus et c'est perdu »
  ne se voit pas encore : journal seulement, jusqu'à C10 et C12.

## Journal

- 2026-12-07 — Fiche rédigée (Brouillon), en attente de validation par
  l'utilisateur.
