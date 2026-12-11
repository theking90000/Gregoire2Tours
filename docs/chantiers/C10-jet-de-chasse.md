# C10 — Le jet de chasse

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J3 | C04 (animation), C05 (pilotage, caméra), C06 (heurts, règles), C22 (atelier des modèles) |

## Objectif

Donner un **visage** à la règle des deux heurts. Aujourd'hui, un heurt de côté
ralentit l'avion, et un deuxième heurt dans les 8 s met fin à la partie, mais rien ne
le montre à l'écran. Quand le chantier est fini :

- au premier heurt, **deux jets de chasse** surgissent de derrière et se calent de
  part et d'autre de l'avion, un peu en retrait : le joueur **voit** qu'il est en
  sursis ;
- tant qu'ils sont là, ils suivent l'avion avec un peu de retard et font quelques
  manœuvres (ils penchent, ils se décalent), sans jamais gêner la lecture du parcours ;
- après un **vol propre** (pas de nouveau heurt pendant la fenêtre), ils décrochent,
  reculent et disparaissent ;
- au **deuxième heurt** pendant qu'ils sont là, ils rattrapent l'avion et l'encadrent :
  courte animation de capture, puis fin de partie ;
- au décollage, ils ne sont pas là (décidé pendant C22 : le départ reste un décollage
  seul).

## Périmètre

**Dans le périmètre :**
- le **modèle 3D** du jet de chasse, inventé, dans l'atelier des modèles (C22) ;
- l'**état de la poursuite** dans les règles de partie (`game/rules`) : absent,
  arrivée, présent, recul, capture ; calculé à partir des heurts, déterministe et
  testé ;
- son **affichage** : placement par rapport à l'avion et à la caméra, arrivée,
  suivi avec retard, manœuvres scénarisées (module `anim` de C04), recul ;
- l'**animation de capture** au deuxième heurt (remplace le crash actuel pour la fin
  « deux heurts ») ;
- de quoi l'essayer sans attendre un heurt : une touche ou une option de lancement
  de debug (C19) qui provoque un heurt ;
- le réglage des durées par l'utilisateur (temps visible, vitesse d'arrivée et de
  recul).

**Hors périmètre** (et chantier qui s'en charge) :
- le son du réacteur, l'alarme (C17) ;
- traînées, secousses de caméra, éclats à la capture (C18) ;
- un indicateur dans l'interface (« un heurt de plus et c'est perdu ») (C12) ;
- d'autres poursuivants, des livrées du jet (C15) ;
- toute IA physique : le jet ne pilote pas, il est mis en scène (décision de la
  roadmap).

## Décisions de conception

Validées par l'utilisateur le 2026-12-11.

1. **Le jet est visible exactement pendant la fenêtre des deux heurts** (8 s
   aujourd'hui, `bump_window`). Une seule règle pour le joueur : *tant que le jet est
   là, un heurt de plus et c'est perdu*. Quand la fenêtre se ferme, il recule (≈ 1,5 s)
   et disparaît.
2. **Deux jets, même modèle, un à gauche et un à droite, un peu en retrait** de
   l'avion *(proposé par l'utilisateur, 2026-12-11)*. Ils encadrent l'avion comme une
   escorte : la menace se lit tout de suite et ils ne cachent ni l'avion ni le couloir
   devant lui. Ils volent un peu plus haut que l'avion pour ne pas masquer les
   obstacles des couloirs voisins, et suivent ses changements de couloir (au bord de
   la grille, celui du côté extérieur survole le vide : pas de collisions,
   décision 5). Ils arrivent de derrière la caméra, par les bords de l'image.
3. **Capture : les deux jets remontent à hauteur de l'avion et le serrent de chaque
   côté, et l'avion « se rend »** : il ralentit et descend doucement, escorté, puis la
   partie se termine. Plus lisible qu'un second crash : le joueur comprend que ce sont
   les jets qui l'ont eu. Durée proche du crash actuel (≈ 1,5 s).
4. **Modèle : un jet de chasse inventé, low-poly à faces plates, sombre (gris acier)
   avec une touche de couleur vive**, silhouette très différente de l'avion du joueur
   (ailes en flèche, deux dérives) pour qu'on le reconnaisse d'un coup d'œil. Aucune
   vraie armée, aucun vrai modèle d'avion.
5. **Le jet ne touche rien** : il n'a pas de collisions. Il vole au-dessus des toits,
   derrière l'avion, là où le parcours est déjà passé. Pas d'interaction physique
   (décision de la roadmap : pas d'IA physique).
6. **L'état de la poursuite vit dans les règles, l'animation dans la vue.** Les
   règles disent *où en est* la poursuite (phase, depuis quand), ce qui se teste sans
   rendu et reste identique d'une partie rejouée à l'autre ; la vue en tire la
   position et les manœuvres (ressorts, tweens, timeline de C04). Même découpage que
   l'avion (simulation / attitude).
7. **Les manœuvres sont scénarisées et discrètes** : petit balancement, inclinaison
   quand l'avion change de couloir, décalage d'un côté à l'autre de temps en temps.
   Elles servent à le rendre vivant, pas à distraire du parcours.
8. **Un modèle par rôle dans le catalogue** (`chaser`), comme l'avion : C15 pourra
   ajouter des variantes sans toucher au code.

## Interfaces

*(À remplir pendant le chantier.)*

## Tâches

- [ ] T1 — **Modèle du jet** : dans l'atelier (C22), ajouté au catalogue, vu dans la
  galerie **de part et d'autre de l'avion du joueur, sur la grille des couloirs et avec le décor**,
  à l'échelle. *(critère : le modèle est dans la galerie ; captures jointes)*
- ⏸ Pause : validation du modèle par l'utilisateur.
- [ ] T2 — **Poursuite dans les règles** : phases (absent, arrivée, présent, recul,
  capture) et leurs instants dans `GameState`, tirées des heurts et de la fenêtre ;
  la fin « deux heurts » passe par la capture. Tests : premier heurt → arrivée,
  vol propre → recul puis absent, second heurt → capture puis fin, pause, relance.
  *(critère : tests verts, une partie rejouée donne les mêmes phases)*
- [ ] T3 — **Affichage du jet** : placement des deux jets (décision 2), arrivée par les bords, suivi
  avec retard, manœuvres (décision 7), recul ; touche ou option de debug qui provoque
  un heurt. *(critère : visible dans `just dev` et `just web` ; captures)*
- ⏸ Pause : validation par l'utilisateur (il provoque des heurts et regarde les jets
  arriver, le suivre, puis décrocher).
- [ ] T4 — **Capture** : animation du second heurt (décision 3), puis fin de partie
  et relance comme aujourd'hui. *(critère : visible, relance inchangée)*
- [ ] T5 — **Réglages et documentation** : durées et placement ajustés avec
  l'utilisateur, Interfaces, AGENT.md si un outil réutilisable est ajouté.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Au premier heurt, les deux jets apparaissent et restent visibles sans cacher le parcours.
- Après un vol propre, ils reculent et disparaissent.
- Un second heurt pendant qu'ils sont là : ils encadrent l'avion, la partie se termine.
- Au décollage, ils ne sont pas là.

## Risques et questions ouvertes

- **Lisibilité en portrait** : l'image est étroite ; les deux jets sur les côtés
  risquent d'en sortir en partie. Les rapprocher de l'avion en portrait si besoin. À
  vérifier dans les deux orientations (T3).
- **Les jets traversent les tours** : sans collisions, une tour haute du couloir
  voisin peut passer à travers un jet ; à voir en jeu (T3), sinon les faire monter
  au-dessus quand une tour arrive.
- **Fenêtre de 8 s** : peut paraître longue avec un jet à l'écran ; réglable en T5
  (ça change aussi la règle des deux heurts, donc à décider avec l'utilisateur).

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`).
- 2026-12-11 — Deux jets de part et d'autre de l'avion (idée de l'utilisateur) ;
  fiche **validée par l'utilisateur** (statut `Planifié`).
- 2026-12-11 — Chantier commencé (statut `En cours`) : T1, le modèle du jet.
