# C33 — Nouveaux appareils

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Planifié | J5 | C15, C22 |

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

## Interfaces

Tenue à jour au fil des tâches.

## Tâches

- [ ] T1 — Proposition : 5 ou 6 appareils esquissés (formes simples, une livrée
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
