# C21 — Affichage bord à bord et zones sûres

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J1 | C03 |

## Objectif

Sur téléphone, le jeu occupe **tout l'écran**, y compris sous la barre d'état (heure,
batterie, encoche) et sous la barre d'outils du navigateur. Aujourd'hui, Safari iOS
laisse deux bandes bleu clair en haut et en bas : c'est la couleur de fond de la page,
visible là où le canvas ne va pas.

Le jeu connaît aussi les **zones sûres** : les marges de l'écran cachées par l'encoche,
la barre d'état ou la barre d'outils. Le décor est dessiné partout ; ce qui doit rester
lisible ou touchable (score, boutons, et dès maintenant les panneaux du labo) reste
dans la zone sûre.

Quand le chantier est fini, le labo couvre tout l'écran du téléphone, sans bande, et
ses panneaux évitent l'encoche et les barres, en portrait comme en paysage.

## Périmètre

**Dans le périmètre :**
- la coque web : le canvas couvre tout l'écran sur Safari iOS et Chrome Android, sans
  bande ni défilement, et s'adapte à la rotation et à l'apparition ou la disparition
  des barres du navigateur ;
- la mesure des zones sûres dans le navigateur et leur transmission au jeu par le pont
  web ;
- une fonction de `platform` qui donne au jeu la zone sûre courante ;
- une zone sûre simulée en natif, pour régler une mise en page sans téléphone ;
- l'usage dans le labo : fond partout, panneaux dans la zone sûre ;
- les crédits CC-BY qui restent lisibles dans la zone sûre.

**Hors périmètre** (et chantier qui s'en charge) :
- le cadrage de la caméra 3D (C01, qui utilisera la zone sûre) ;
- la disposition du HUD et des menus (C12, C13, qui l'utiliseront aussi) ;
- l'installation sur l'écran d'accueil, le plein écran et le verrouillage de
  l'orientation (C20) ;
- les performances, la résolution de rendu et la densité de pixels (C20).

## Décisions de conception

- **Le jeu dessine sur tout l'écran ; la zone sûre n'est qu'une information.** Le jeu
  ne rétrécit pas le rendu : il décide lui-même quoi garder dans la zone sûre. C'est
  ce qui permet d'avoir un ciel jusqu'en haut tout en gardant le score lisible.
- **Zone sûre = quatre marges (haut, bas, gauche, droite) en pixels du framebuffer**,
  avec une aide pour obtenir le rectangle sûr normalisé (0 à 1). Même unité que les
  dimensions de rendu, et même repère normalisé que les positions de `input`.
- **Mesure côté navigateur par CSS** (`env(safe-area-inset-*)`), relue seulement au
  redimensionnement et à la rotation, puis mise en cache : le jeu la lit chaque frame
  sans coût. Tout passe par `engine/platform/src/web/bridge.cpp`, comme le veut
  `AGENT.md` §8.
- **En natif, la zone sûre est vide par défaut** (une fenêtre de bureau n'a pas
  d'encoche), mais on peut en **simuler une** (par exemple celle d'un iPhone en
  portrait) pour vérifier une mise en page sur ordinateur. Le moyen exact (constante,
  variable d'environnement ou touche de debug) est choisi par l'agent et noté ici.
- **La couleur de fond de la page et `theme-color` restent la couleur du ciel**, comme
  aujourd'hui : si un navigateur ne laisse pas le canvas couvrir une zone, la bande qui
  reste se confond avec le décor plutôt que de trancher.

## Interfaces

À remplir au fil des tâches.

- `g2t/platform/app.hpp` (ou nouvel en-tête `g2t/platform/display.hpp`) : …

## Tâches

- [x] T1 — **Coque web bord à bord** : trouver pourquoi le canvas s'arrête avant les
  barres sur Safari iOS (la page déclare déjà `viewport-fit=cover` et le canvas est en
  `position: fixed; inset: 0`) et le faire couvrir tout l'écran, rotation comprise.
  Crédits dans la zone sûre. *(critère : rien ne régresse en natif ni sur ordinateur ;
  hypothèse et correctif notés dans le journal, vérification sur téléphone à la pause)*
- [ ] T2 — **Zone sûre transmise au jeu** : mesure dans le navigateur, pont web,
  fonction de `platform` (marges en pixels + rectangle normalisé), simulation en
  natif, journalisation de la zone sûre à chaque changement. *(critère : tests de la
  conversion marges → rectangle ; valeurs journalisées en natif simulé et dans le
  navigateur)*
- [ ] ⏸ **Pause : validation par l'utilisateur avant T3** (sur téléphone : plus de
  bandes, zone sûre journalisée correcte en portrait et en paysage).
- [ ] T3 — **Labo dans la zone sûre** : le fond couvre tout l'écran, les panneaux se
  rangent dans la zone sûre ; un contour discret de la zone sûre, désactivable, aide à
  vérifier. *(critère : agréable sur téléphone en portrait et en paysage, et en natif
  avec la zone simulée)*
- [ ] T4 — **Documentation** : « Interfaces », `AGENT.md` §8 (coque web) et tableau
  « Réutiliser avant d'écrire », état du dépôt.

## Critères de fin

- Sur iPhone (Safari), le jeu occupe tout l'écran, sans bande en haut ni en bas, en
  portrait comme en paysage.
- Les panneaux du labo ne passent jamais sous l'encoche ni sous les barres.
- En natif, la zone sûre simulée montre la même mise en page.
- Les gestes et le blocage du zoom et du défilement (C03) marchent toujours.
- `just test` passe.

## Risques et questions ouvertes

- **Safari iOS récent** : la barre d'outils flottante et la hauteur de l'écran qui
  change selon les barres affichées rendent le comportement de `position: fixed` et des
  unités `vh` / `dvh` / `lvh` délicat. Il faudra peut-être quelques essais sur le
  téléphone de l'utilisateur.
- **Chrome Android** (l'utilisateur peut vérifier sur un appareil Android) : le bord à bord dépend de la version et du réglage de
  navigation du téléphone. À vérifier si l'utilisateur a un appareil Android ;
  sinon, on s'assure seulement que rien ne casse.
- **Zone sous la barre d'outils** : le navigateur peut y intercepter les gestes (retour
  arrière, barre d'accueil). Le décor peut y aller, mais pas de geste important ni de
  bouton.

## Journal

- 2026-12-06 — Fiche rédigée, en attente de validation.
- 2026-12-06 — Fiche validée par l'utilisateur, qui vérifiera sur iPhone et sur
  Android : chantier `Planifié`.
- 2026-12-06 — Chantier `En cours` : début de T1 (coque web bord à bord).
- 2026-12-06 — T1 faite (à vérifier sur téléphone). **Hypothèse retenue** pour les
  bandes : sokol_app ne fixe que la taille interne du canvas (`width`/`height` en
  pixels du framebuffer), jamais sa taille CSS ; c'est donc le CSS qui décide. Depuis
  iOS 26, Safari découpe les éléments `position: fixed` à la zone comprise entre la
  barre d'état et la barre d'outils flottante (bug WebKit signalé : le contenu fixe
  n'est pas dessiné sous les contrôles) et remplit les barres avec la couleur de la
  page : d'où les deux bandes `--sky`. Le contenu du flux normal, lui, est dessiné
  derrière les barres. **Correctif** (`web/src/style.css`) : sur iOS seulement
  (`@supports (-webkit-touch-callout: none)`), le canvas passe en
  `position: absolute; top: 0; left: 0; height: 100lvh` (repli `100vh`). Ailleurs
  (Chrome Android, ordinateur), la règle `fixed; inset: 0` reste : la barre de Chrome
  ne flotte pas, un canvas en `100lvh` y cacherait son bas. Le fond `--sky` et
  `theme-color` ne changent pas. **Plans B**, si les bandes restent : (1) bande du bas
  seule : `html { height: 100lvh }` et canvas en `height: 100%` ; (2) bande du haut
  seule : c'est sans doute la teinte de la barre d'état de Safari, pas un trou dans le
  canvas ; essayer `top: calc(-1 * env(safe-area-inset-top))`, sinon l'accepter (elle
  a la couleur du ciel) jusqu'au mode installé (C20) ; (3) `position: fixed` avec
  `bottom: calc(-1 * env(safe-area-inset-bottom))`. Les mesures journalisées par T2
  (`innerHeight`, `visualViewport`, `screen`, rectangle du canvas) diront laquelle
  essayer. Natif inchangé ; `bun run build` passe.
