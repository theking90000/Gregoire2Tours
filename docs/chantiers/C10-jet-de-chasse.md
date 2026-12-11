# C10 — Le jet de chasse

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J3 | C04 (animation), C05 (pilotage, caméra), C06 (heurts, règles), C22 (atelier des modèles) |

## Objectif

Donner un **visage** à la règle des deux heurts. Aujourd'hui, un heurt de côté
ralentit l'avion, et un deuxième heurt dans les 8 s met fin à la partie, mais rien ne
le montre à l'écran. Quand le chantier est fini :

- au premier heurt, un **jet de chasse** surgit derrière l'avion et se cale dans le
  champ de la caméra : le joueur **voit** qu'il est en sursis ;
- tant que le jet est là, il suit l'avion avec un peu de retard et fait quelques
  manœuvres (il penche, il se décale), sans jamais gêner la lecture du parcours ;
- après un **vol propre** (pas de nouveau heurt pendant la fenêtre), il décroche,
  recule et disparaît ;
- au **deuxième heurt** pendant qu'il est là, il rattrape l'avion : courte animation
  de capture, puis fin de partie ;
- au décollage, il n'est pas là (décidé pendant C22 : le départ reste un décollage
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

À valider par l'utilisateur (les choix numérotés 1 à 4 lui sont présentés).

1. **Le jet est visible exactement pendant la fenêtre des deux heurts** (8 s
   aujourd'hui, `bump_window`). Une seule règle pour le joueur : *tant que le jet est
   là, un heurt de plus et c'est perdu*. Quand la fenêtre se ferme, il recule (≈ 1,5 s)
   et disparaît.
2. **Place à l'écran : derrière et au-dessus de l'avion, légèrement décalé sur le
   côté**, dans le haut de l'image. La caméra est basse et proche derrière l'avion :
   juste derrière, le jet serait hors champ ou masquerait l'avion. Au-dessus, il reste
   visible sans cacher les obstacles qui arrivent. Il arrive par le haut de l'image,
   depuis derrière la caméra.
3. **Capture : le jet remonte à hauteur de l'avion, se place à côté, et l'avion
   « se rend »** : il ralentit et descend doucement, escorté, puis la partie se
   termine. Plus lisible qu'un second crash : le joueur comprend que c'est le jet qui
   l'a eu. Durée proche du crash actuel (≈ 1,5 s).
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
  galerie **à côté de l'avion du joueur, sur la grille des couloirs et avec le décor**,
  à l'échelle. *(critère : le modèle est dans la galerie ; captures jointes)*
- ⏸ Pause : validation du modèle par l'utilisateur.
- [ ] T2 — **Poursuite dans les règles** : phases (absent, arrivée, présent, recul,
  capture) et leurs instants dans `GameState`, tirées des heurts et de la fenêtre ;
  la fin « deux heurts » passe par la capture. Tests : premier heurt → arrivée,
  vol propre → recul puis absent, second heurt → capture puis fin, pause, relance.
  *(critère : tests verts, une partie rejouée donne les mêmes phases)*
- [ ] T3 — **Affichage du jet** : placement (décision 2), arrivée par le haut, suivi
  avec retard, manœuvres (décision 7), recul ; touche ou option de debug qui provoque
  un heurt. *(critère : visible dans `just dev` et `just web` ; captures)*
- ⏸ Pause : validation par l'utilisateur (il provoque des heurts et regarde le jet
  arriver, le suivre, puis décrocher).
- [ ] T4 — **Capture** : animation du second heurt (décision 3), puis fin de partie
  et relance comme aujourd'hui. *(critère : visible, relance inchangée)*
- [ ] T5 — **Réglages et documentation** : durées et placement ajustés avec
  l'utilisateur, Interfaces, AGENT.md si un outil réutilisable est ajouté.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Au premier heurt, le jet apparaît et reste visible sans cacher le parcours.
- Après un vol propre, il recule et disparaît.
- Un second heurt pendant qu'il est là : il rattrape l'avion, la partie se termine.
- Au décollage, il n'est pas là.

## Risques et questions ouvertes

- **Lisibilité en portrait** : l'image est étroite et haute ; le jet doit rester
  visible sans masquer les obstacles. À vérifier dans les deux orientations (T3).
- **Le jet devant les tours** : au-dessus des toits, des tours hautes peuvent passer
  devant lui ; acceptable (il est en arrière-plan), à vérifier.
- **Fenêtre de 8 s** : peut paraître longue avec un jet à l'écran ; réglable en T5
  (ça change aussi la règle des deux heurts, donc à décider avec l'utilisateur).

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`).
