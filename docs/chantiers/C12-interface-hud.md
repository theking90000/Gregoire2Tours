# C12 — Framework d'interface et HUD

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J4 | C01 (rendu), C03 (entrées tactiles), C04 (animation), C11 (pièces), C21 (zones sûres) |

## Objectif

Pendant la partie, le joueur voit enfin son **score**, son **multiplicateur** et ses
**pièces**, avec un **bouton pause**, dans un style de jeu mobile soigné, inspiré des
runners du genre. Le texte est net sur tous les écrans, en portrait comme en paysage,
et l'interface évite l'encoche des téléphones. Le chantier pose aussi la **charte
visuelle** de toute l'interface, que les menus de C13 réutiliseront : mêmes couleurs,
même police, mêmes formes de panneaux et de boutons.

## Périmètre

**Dans le périmètre :**
- la charte visuelle de l'interface (couleurs, police, panneaux, boutons, icônes),
  écrite dans un guide pour C13 ;
- une police libre (licence OFL), transformée en atlas par un outil du dépôt ;
- la boîte à outils d'interface dans le moteur : texte net, formes (panneaux
  arrondis, contours, icônes simples), mise en page ancrée sur la zone sûre, boutons
  touchables ;
- le HUD : score avec multiplicateur, compteur de pièces avec icône, bouton pause ;
- une pause simple : le jeu se fige, on touche l'écran (ou une touche) pour reprendre ;
- les petites animations du HUD.

**Hors périmètre** (et chantier qui s'en charge) :
- écran titre, menu pause complet, fin de partie, réglages, hangar, crédits (C13) ;
- jauges des power-ups (C25) : leur place est seulement réservée ;
- meilleur score, monnaie sauvegardée, missions (C14) ;
- numéro de version affiché (C13).

## Décisions de conception

**Décisions 1 à 10 validées par l'utilisateur le 2026-12-12.**

1. **Une seule charte pour le HUD et les menus.** Elle est définie ici et décrite dans
   `docs/GUIDE-INTERFACE.md`. C13 n'invente pas de nouveau style : il réutilise les
   briques et les couleurs de C12.
2. **Style inspiré des runners mobiles, sans rien copier** (ni police, ni logo, ni
   icône d'un jeu existant) :
   - des « pilules » bleu nuit, arrondies et légèrement transparentes, en haut à droite ;
   - de gros chiffres blancs, arrondis et épais, avec un contour sombre ;
   - le multiplicateur « ×N » en jaune, avec une étoile dorée ;
   - le compteur de pièces sous le score, avec l'icône de notre pièce à l'étoile ;
   - un bouton pause carré bleu vif, bord clair et léger reflet, en haut à gauche.
3. **Police libre, ronde et épaisse** (licence OFL, crédit discret). Trois candidates
   sont comparées en image et l'utilisateur choisit (pause après T1).
4. **Texte en « SDF »** : un atlas généré une fois par un outil du dépôt, avec un
   résultat identique à chaque génération. Le texte reste net à toutes les tailles, et
   le contour et l'ombre ne coûtent presque rien.
5. **Formes dessinées par le shader**, sans images : panneaux arrondis, contours,
   dégradés, et icônes simples comme l'étoile, la pièce ou les barres de pause. Le
   rendu est net partout et il n'y a pas d'image à maintenir.
6. **Mise en page ancrée sur la zone sûre** (coins, bords, centre), à une échelle
   calculée sur le petit côté de l'écran, pour le portrait comme pour le paysage.
7. **Rangement** :
   - le générique dans le moteur (`engine/ui` : texte, formes, mise en page, boutons) ;
   - le HUD dans le jeu (couche vue) ;
   - toute l'interface en un seul dessin groupé par image, sans allocation en jeu.
8. **Animations** (avec `engine/anim`) :
   - le compteur de pièces « saute » à chaque pièce ;
   - le score défile ;
   - le multiplicateur pulse quand il change.
9. **Pause simple** :
   - le bouton, ou P / Échap, fige la partie ;
   - « Touchez pour reprendre » s'affiche, et une touche ou un toucher reprend ;
   - un toucher sur le bouton ne compte jamais comme un swipe.
10. **La ligne de debug reste** réservée à `--debug`. Le HUD s'affiche dans une partie
    normale.

## Interfaces

*À remplir au fil des tâches.*

## Tâches

- [ ] T1 — **Charte et polices** :
  - outil qui génère l'atlas SDF d'une police libre ;
  - trois polices candidates ;
  - dans la galerie, une page « Interface » qui montre le HUD maquetté sur une vue de
    jeu, avec chaque police, en portrait et en paysage.

  *(critère : la page de la galerie ; deux générations donnent des atlas identiques)*
- ⏸ Pause : l'utilisateur choisit la police et valide le style.
- [ ] T2 — **Texte et formes dans le moteur** : rendu groupé du texte SDF (contour,
  ombre) et des formes, en natif et en WebGL2. Tests : mesure du texte, coupure des
  lignes, atlas. *(critère : tests verts)*
- [ ] T3 — **Mise en page et boutons** : ancrages sur la zone sûre, échelle, zones
  touchables, toucher sur un bouton distinct d'un swipe. Tests de mise en page en
  portrait et en paysage. *(critère : tests verts)*
- [ ] T4 — **HUD et pause** : score, multiplicateur, pièces, bouton pause, pause
  simple, animations, en natif et en web. *(critère : visible dans `just dev` et
  `just web`)*
- ⏸ Pause : l'utilisateur joue et valide le HUD.
- [ ] T5 — **Réglages et guide** : tailles, couleurs et animations ajustés avec
  l'utilisateur ; `docs/GUIDE-INTERFACE.md` (la charte pour C13) ; Interfaces.

## Critères de fin

- En jouant, on voit son score, son multiplicateur et ses pièces, qui réagissent à
  chaque pièce prise.
- Le texte est net sur un téléphone comme sur un grand écran, en portrait et en
  paysage, sans être caché par l'encoche.
- Le bouton pause fige la partie, et on reprend d'un toucher.
- Le jeu reste fluide sur téléphone.

## Risques et questions ouvertes

- **Outil SDF** : aucun générateur d'atlas n'est installé. Il faudra l'écrire dans
  l'atelier JS (lecture de la police, puis calcul de distance), ou en ajouter un.
- **Lisibilité** sur les ambiances claires : le contour sombre et la pilule doivent
  suffire, à vérifier dans chaque ambiance.
- **Tactile** : un toucher près du bouton pause pendant un swipe ; à tester sur
  téléphone.

## Journal

- 2026-12-12 — Fiche rédigée (Brouillon). L'utilisateur demande un style inspiré des
  interfaces des runners mobiles (captures fournies : pilules sombres du score et des
  pièces, bouton pause bleu, gros chiffres blancs), et que menus et HUD partagent la
  même charte.
- 2026-12-12 — **Planifié** : l'utilisateur valide les décisions 1 à 10. La mise en
  œuvre sera menée par un nouveau chef de projet, dans une autre session, en
  commençant par T1 (charte et polices dans la galerie, sans lancer le jeu).
- 2026-12-12 — **En cours** : T1 commence (outil d'atlas SDF, trois polices
  candidates, page « Interface » de la galerie), sans toucher au code du jeu.
