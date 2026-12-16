# C15 — Boutique et livrées

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C02 (catalogue), C13 (menus), C14 (pièces, profil), C22 (atelier de modèles), C30 (sauvegarde) |

## Objectif

Les pièces servent enfin à quelque chose. Quand le chantier est fini :

- un bouton **« Hangar »** en bas de l'écran titre, à gauche de « Nouveautés », ouvre
  la boutique ;
- on y fait défiler des **livrées** inventées pour l'avion, et l'avion du titre la
  porte aussitôt : on la voit en vrai, en 3D, avant de l'acheter ;
- on **achète** avec ses pièces, puis on **équipe** la livrée de son choix ; on vole
  avec en partie ;
- tout est gardé d'un lancement à l'autre.

## Périmètre

**Dans le périmètre :**
- 8 livrées inventées pour l'avion actuel (dont celle d'aujourd'hui, offerte),
  fabriquées par le script de l'avion (`tools/assets/plane-model.mjs`) ;
- leurs prix, calibrés sur ce que gagne un joueur par partie ;
- l'écran boutique (maquette dans la galerie, puis le jeu), l'achat, l'équipement ;
- la sauvegarde de ce qui est acheté et porté (déjà prévue par C30 et C14).

**Hors périmètre** (et chantier qui s'en charge) :
- **les nouveaux appareils** (autres avions, et pas seulement des avions) : nouveau
  chantier **C33**, juste après (décision 1) ; la boutique de C15 est faite pour les
  accueillir ;
- traînées et effets de crash aux couleurs choisies : idée en §7 de la roadmap ;
- les livrées débloquées par les missions : **C31** ;
- tout achat en argent réel : jamais (pas prévu au projet) ;
- la synchronisation en ligne des achats : **C28**.

## Décisions de conception

Validées par l'utilisateur le 2026-12-16 (décisions 1 et 6 revues avec lui).

### Contenu

1. **La boutique est faite pour plusieurs appareils, pas seulement des avions** (demandé
   par l'utilisateur le 2026-12-16) : on choisit un appareil, puis une de ses livrées.
   C15 livre la boutique et les livrées de l'avion actuel ; **C33 — Nouveaux
   appareils** (avions et autres engins volants, tous inventés) vient juste après et
   les ajoute à la même boutique. *Chaque appareil est un vrai travail de
   modélisation (atelier C22) et d'équilibre (même boîte de collision pour rester
   juste) : séparer garde C15 d'une taille raisonnable.*
2. **8 livrées**, toutes inventées (décision du projet, 2026-12-06) : nom de compagnie,
   couleur principale, couleur d'accent, couleur du fuselage, monogramme sur la
   dérive. Celle d'aujourd'hui (« Aerolis ») reste offerte et portée par défaut. Une
   ou deux « rares » se distinguent par le fuselage (noir mat, doré…). La liste est
   proposée en T1, sur une planche, et **choisie par l'utilisateur** (validé le
   2026-12-16 : les 8 livrées de la proposition de T1, telles quelles).
   **Dérive peinte pour les communes** (validé par l'utilisateur le 2026-12-16) : la
   dérive des livrées communes prend leur couleur principale au lieu du métal
   (paramètre `tail` de `plane-model.mjs`, ajouté en T3) ; *sur le métal, liserés et
   lettres seuls restaient trop discrets en vue de jeu.* Sur la dérive peinte, le
   monogramme est écrit couleur du fuselage puis accent (T3, **à confirmer par
   l'utilisateur** : la couleur principale n'y aurait plus été lisible, et l'accent
   rouille de Sapinia tranche peu sur son vert sapin).
3. **Une `.glb` par livrée**, générée par le script existant (`buildPlaneMesh(livery)`),
   environ 50 Ko chacune avant compression. *Le moteur n'a rien à apprendre ; changer
   les couleurs à la volée demanderait du code de rendu nouveau pour un gain de poids
   faible.* Chargées à la demande (C02), pas au démarrage.

### Prix

4. **Prix par paliers, calibrés sur la mesure** : T1 mesure les pièces gagnées par une
   partie typique (simulation des parties de `world-check` et statistiques du profil).
   Cible : la première livrée après environ 3 parties, la plus chère après environ
   25. Trois paliers (ex. commune, belle, rare), chiffres proposés en T1. **Validé le
   2026-12-16** : commune 400, belle 1 200, rare 3 500 pièces.
5. **Pas de vente, pas de remboursement**, pas d'argent réel. *Simple et sans piège.*

### Écran

6. **Ouverture par un bouton « Hangar »** dans la rangée du bas de l'écran titre, à
   gauche de « Nouveautés » (demandé par l'utilisateur le 2026-12-16 ; la maquette de
   C13 le prévoyait déjà : bleu, icône avion) ; « Retour » revient au titre. Le « + »
   à côté des pièces, prévu par C13 et C14, n'est pas utilisé.
7. **Aperçu en vrai** : l'avion du titre porte la livrée regardée et tourne doucement ;
   l'interface montre une rangée de cartes (nom, pastilles de couleur, prix, ou
   « Équipée » / « Possédée ») qu'on fait défiler (doigt, flèches). *On juge une
   livrée sur l'avion, pas sur une vignette.* Avec un seul appareil, le choix de
   l'appareil n'apparaît pas encore ; C33 l'ajoute (onglets ou rangée d'appareils,
   prévus dans la maquette de T2).
8. **Achat en deux temps** : toucher le prix → « Acheter ? » → confirmer. Trop peu de
   pièces : le prix est grisé et dit combien il manque. *Pas d'achat par erreur.*
9. **Équiper** : toucher une livrée possédée la porte tout de suite. En quittant la
   boutique sans équiper, l'avion reprend la livrée portée.
11. **La boutique est un vrai hangar** (demandé par l'utilisateur le 2026-12-16, après
    la maquette de T2) : un hangar en 3D attend **sur la piste, loin derrière**
    l'avion du titre, hors du champ de l'écran principal (on ne le voit pas depuis le
    titre). Toucher « Hangar » fait une **coupure de caméra franche et rapide** vers
    ce hangar ; l'avion y est **légèrement entré** (le nez ou la moitié sous le toit,
    porte ouverte), le hangar sur le côté de l'image. « Retour » coupe de la même façon
    vers le titre. *On entre dans un lieu, pas dans un menu ; la coupure évite un long
    trajet de caméra.* L'interface de T2 se pose par-dessus cette scène. Modèle fait
    avec l'atelier de C22 ; forme, cadrage et lumière proposés en T2b.
    **Validé par l'utilisateur le 2026-12-16** (après T2b) : la piste ne fait que 180 m et
    l'avion du titre attend à 40 m de son bout, que la caméra du titre voit (elle
    regarde vers l'arrière) : le hangar ne peut pas être sur la piste même. Il est
    sur **son propre sommet, à la hauteur de la piste**, 220 m à gauche de son axe et
    180 m derrière l'avion, porte tournée vers la piste ; caché par le côté du champ,
    pas par la distance (voir « Interfaces », T2b). Les menus coupent avec la caméra
    (le titre ne glisse pas dehors sur la scène du hangar). **L'avion est garé la queue
    dans le hangar, le nez dehors** (comme un vrai avion, sorti en marche arrière ;
    correction de l'utilisateur, 2026-12-16). Retenus : hangar `a` (voûte), cadrage
    `right`, légère oscillation (les autres restent dans la planche pour comparer).
    **Demandé par l'utilisateur le 2026-12-16 : glissement ≈ 1,2 s au lieu de la
    coupure** (après avoir essayé T5). La caméra part d'où elle est au titre
    (oscillation comprise) et glisse en **1,2 s** jusqu'au cadrage `right` du hangar,
    dont l'oscillation continue ; courbe douce (`SineInOut`, accélère puis freine) ;
    trajet en **arc** : ligne droite d'un sommet à l'autre, montée de 14 m au milieu.
    « Retour » fait le chemin inverse. Le titre glisse dehors au début (comme vers les
    Nouveautés), la boutique arrive vers la fin (à 60 % du trajet) ; au retour la
    boutique sort au début et le titre arrive à 70 %. Un « Retour » pendant l'aller
    repart d'où en est la caméra, sans saut ; au retour, les boutons du titre et le
    toucher « jouer » attendent la fin du glissement (pas de départ de partie depuis le
    milieu du trajet). Les deux avions (piste et hangar) sont dessinés pendant le
    glissement. Réglages : `HangarCameraSettings::glide`, `glide_ease`, `arc`.

12. **Petits choix de T5** (dans l'esprit de la maquette, **à confirmer par
    l'utilisateur**) : la molette fait défiler d'une carte par cran sans regarder (la
    maquette suivait les pixels du navigateur) ; les flèches haut et bas font comme
    gauche et droite ; Entrée ou Espace ouvre « Acheter ? » puis confirme, Échap
    annule puis quitte ; la question « Acheter ? » arrive avec l'animation des
    panneaux ; l'avion garé a ses roues sur
    le pont (la maquette posait son centre 8 m au-dessus) ; au lancement, l'avion porte
    Aerolis le court temps que sa livrée arrive (chargée à la demande) ; sur un écran
    très large (21:9), le hangar reste caché mais avec moins de marge que sur les
    écrans de la maquette.

### Sauvegarde

10. **Ce qui est déjà prévu par C30 et C14** : les livrées achetées dans un ensemble
    qui ne fait que grandir (`IdSet`), la livrée portée en « dernier choix »
    (`Latest`), la dépense en `coins_spent` (solde = gagné − dépensé). *Rien de
    nouveau à inventer, et prêt pour la synchronisation de J6.*

## Proposition de T1 (à choisir par l'utilisateur)

### Les 8 livrées

Planche : `just gallery`, puis la page **Livrées** (`/livrees.html`). Toutes inventées.
Couleurs : principale (nom sur le fuselage, liseré du haut), accent (liseré du bas,
monogramme d'une lettre), fuselage (fuselage, dérive, nacelles ; les ailes restent
grises). Source : `tools/assets/liveries.mjs`.

| Identifiant | Nom | Monogramme | Principale | Accent | Fuselage | Palier | Prix |
|---|---|---|---|---|---|---|---|
| `aerolis` | Aerolis | A | `#0E7C86` bleu-vert | `#C22314` rouge (calculé) | `#C8CCD2` métal | Offerte | 0 |
| `pivoine` | Pivoine | P | `#C2185B` framboise | `#3A0CA3` indigo | métal | Commune | 400 |
| `altivo` | Altivo | AV | `#E8590C` orange | `#1D3557` bleu nuit | métal | Commune | 400 |
| `sapinia` | Sapinia | S | `#2D6A4F` vert sapin | `#B5562B` rouille | métal | Commune | 400 |
| `lavandine` | Lavandine | L | `#5B3FA8` violet | `#2E1A47` aubergine | `#E4DDF2` lilas pâle | Belle | 1200 |
| `cerisaie` | Cerisaie | C | `#C1121F` cerise | `#1F2A44` marine | `#F6ECEE` blanc rosé | Belle | 1200 |
| `obsidia` | Obsidia | O | `#D9A62E` or | `#F4F1E8` ivoire | `#2A2B30` noir mat | Rare | 3500 |
| `dorane` | Dorane | D | `#6D1A36` bordeaux | `#1E2A44` bleu nuit | `#C9A23F` doré | Rare | 3500 |

Logique des paliers : **commune** = deux couleurs sur le métal d'aujourd'hui ;
**belle** = fuselage teinté ; **rare** = fuselage noir mat ou doré. Tout acheter :
3 × 400 + 2 × 1200 + 2 × 3500 = 10 600 pièces (≈ 75 parties typiques).

Questions pour l'utilisateur (tranchées le 2026-12-16) :
- Sur le métal, les communes ne diffèrent que par les liserés, le nom et la lettre de
  la dérive : discret en vue de jeu (de dos). **Retenu** : la **dérive** peinte dans
  leur couleur (paramètre `tail`, en T3 ; décision 2).
- Un monogramme d'une lettre est peint dans l'accent : l'accent doit trancher sur le
  fuselage (c'est pourquoi l'or de Pivoine et le jaune de Lavandine ont été écartés).

### Mesure du gain (pièces par partie)

**Pièces posées** : `world-check` (C11 : chaque pièce sur un chemin praticable),
100 seeds, depuis le départ, pour plusieurs durées de partie (`--seconds`) ; aucune
option ajoutée :

```sh
for s in 15 30 45 60 90 120 180 240 300; do
  ./build/native-release/tools/world-check/world-check --seeds 100 --pairs 0 --seconds $s --report /tmp/wc.json
done   # « N coins in R runs flown » ÷ 100
```

| Durée de vol | 15 s | 30 s | 45 s | 60 s | 90 s | 120 s | 180 s | 240 s | 300 s |
|---|---|---|---|---|---|---|---|---|---|
| Distance (vitesse de C09) | 2,4 km | 5,2 km | 8,4 km | 11,8 km | 19,4 km | 27,5 km | 44 km | 61 km | 77 km |
| Pièces posées (moyenne des seeds) | 60 | 123 | 203 | 284 | 441 | 612 | 968 | 1319 | 1670 |

Environ 5,5 pièces par seconde une fois lancé (≈ 25 par km). D'une seed à l'autre
l'écart est faible (60 s, 30 seeds : 245 à 331, médiane 283) : c'est le joueur qui
fait la différence, par la durée de sa partie et la part des pièces qu'il prend.

**Part prise** : le profil de l'utilisateur (seules données réelles, 2026-12-15) :
3 parties dont une abandonnée, 229 pièces, 20,2 km, record 19,1 km (≈ 89 s). Pour
≈ 440 pièces posées sur ces parties, il en a pris **≈ 50 %**. Les aimants et la
postcombustion (C25) ajoutent des pièces non comptées ici : la mesure est plutôt basse.

**Pièces par partie** (posées × part prise) :

| Partie | 35 % (débutant) | 50 % (habitué) | 65 % (adroit) |
|---|---|---|---|
| 30 s (5 km) | 43 | 62 | 80 |
| 60 s (12 km) | 99 | **142** | 185 |
| 90 s (19 km) | 154 | 221 | 287 |
| 120 s (28 km) | 214 | 306 | 398 |
| 180 s (44 km) | 339 | 484 | 629 |

**Partie typique** (hypothèse, faute de statistiques de joueurs) : une minute de vol,
la moitié des pièces : **≈ 140 pièces** (médiane supposée d'un joueur régulier).
Débutant : ≈ 45 (30 s, 35 %) ; adroit : ≈ 400 (2 min, 65 %).

**Paliers proposés** (cible de la décision 4 : la première après ≈ 3 parties, la plus
chère après ≈ 25) :

| Palier | Calcul | Prix | Parties typiques | Débutant | Adroit |
|---|---|---|---|---|---|
| Commune | 3 × 140 = 420 | **400** | 2,9 | 9 | 1 |
| Belle | entre les deux (≈ √(400 × 3500) ≈ 1180) | **1200** | 8,5 | 27 | 3 |
| Rare | 25 × 140 = 3500 | **3500** | 25 | 78 | 9 |

À revoir avec les statistiques du profil quand plus de parties seront jouées (clés
`games`, `coins_taken`, `distance` : pièces par partie = `coins_taken` ÷ `games`).

## Interfaces

### Livrées (T1, proposition)

- `tools/assets/liveries.mjs` : `LIVERIES` (dans l'ordre de la boutique, Aerolis
  d'abord : `{ id, tier, idea, livery }`, `livery` = l'argument de
  `buildPlaneMesh` / `generatePlane` : `text`, `color`, `accent`, `body`,
  `monogram`), `TIERS` (`free`, `common`, `fine`, `rare` → `{ name, price }`),
  `priceOf(entrée)`. Testé par `tools/assets/tests/liveries.test.mjs` (8 livrées,
  Aerolis = `LIVERY` offerte, prix croissants, noms dessinables, même forme d'avion).
  T3 en tirera les `.glb` et le catalogue.
- Planche `tools/gallery/livrees.html` / `livrees.js` : `planeObject(livery)` construit
  l'avion dans la page à l'échelle commune (comme `fitModel`) ; `?livery=<id>`,
  `?mode=all` (les 8 côte à côte), `#quarter` / `#side` / `#top` (caméra ; de jeu
  par défaut), flèches du clavier pour passer d'une livrée à l'autre.

### Maquette de la boutique (T2)

Page « Interface » de la galerie (`just gallery`, `/interface.html`), écran
« Hangar (C15) » ; adresse : `?screen=shop&device=portrait|landscape|small|small-landscape|desktop`,
`&shop=start|some|rich` (ce qui est possédé et porté, le solde), `&livery=<id>` (la carte
regardée), `&confirm` (« Acheter ? »), `&loading` (l'attente d'une livrée), `&devices`
(la rangée d'appareils de C33), `&at=2` (fige l'écran arrivé).

- `drawShop(kit, shop, look, held)` (`menus.js`) → `{ buttons, strip, plane }` : le solde
  en haut à droite (comme la barre du titre), le titre « Hangar », (C33 : les appareils),
  le nom et le palier de la livrée regardée, la bande de cartes (`shop.scroll` : la carte
  au milieu, en index), « Retour » et l'action (le prix en vert, grisé avec « Il manque
  N » au-dessus, ou « Équipée ») ; sous un voile, « Acheter ? » (`drawConfirm`).
  `plane` : la hauteur où mettre l'avion en portrait (part de l'écran) ; la page lève
  l'image d'autant (`rise` des caméras de `interface.js`).
- `SHOP_STYLE` (`menus.js`) : tailles et couleurs de l'écran, proposées ; **T5 les met
  dans la charte** (`MENU_STYLE.shop`, puis `kMenuStyle`), comme `SETTINGS_LAYOUT`.
  Couleurs reprises de la charte (panneau, boutons vert, violet, bleu, piste des
  réglages pour le prix grisé, ruban rose du record pour la marque « C33 »).
- Ce que la page fait comme le jeu le fera (`interface.js`) : toucher une carte la
  regarde, une livrée possédée est portée aussitôt (`lookAt`) ; glisser sur la bande la
  fait défiler sans rien regarder, la carte la plus proche revient au milieu ; molette,
  flèches ; acheter = toucher le prix puis confirmer (`shopAct`), le solde baisse, la
  livrée est portée ; « Retour » : le titre revient, l'avion reprend la livrée portée
  (`shownLivery`) ; « Chargement simulé » : une livrée pas encore là fait attendre
  0,8 s, l'avion garde la précédente. La caméra tourne autour de l'avion à 10°/s
  (`shopRig`), plus près que celle du titre.
- Titre : « Hangar » (bleu, icône avion) toujours dans la rangée du bas, à gauche de
  « Nouveautés » ; plus de « + » à côté des pièces (décision 6) ; « Missions » reste
  derrière « Montrer les boutons à venir ».

### Scène du hangar (T2b, proposition)

**Modèle** `hangar.cimes` (`tools/assets/families/cimes-hangar.mjs`, catégorie
`building`, **non indispensable** : il arrive en arrière-plan après le démarrage,
comme les obstacles ; T5 peut le demander en priorité au titre). Inventé, sans marque.
Deux variantes à choisir :

| Variante | Toit | Triangles | Taille (l × h × L) |
|---|---|---|---|
| `a` | voûte, deux bandes vitrées | 904 | 78 × 187 × 130 m |
| `b` | sheds (4 dents, vitrage vers la porte), murs de 24 m | 828 | 78 × 189 × 130 m |

- Un pont de 78 × 130 m à la hauteur de la piste (`CIMES.runway.top`, 100 m sous le
  plancher de vol), sur la même tour que la piste (`shaft`, `crown` de
  `cimes-runway.mjs`, désormais exportés), jusque dans le brouillard ; base à la
  coupe (`CIMES.cut`), comme toutes les tours des cimes.
- Le hangar au fond du pont (66 × 52 m), porte vers +z (54 × 18 m ; l'avion fait
  46,4 × 15,5 m), linteau rayé ambre et graphite, vantaux rangés dans deux
  caissons sur les côtés (feux rouges dessus) ; dedans, murs et plafond d'un gris
  chaud plus sombre, sol de béton chaud, rampes de lampes visibles par la porte,
  panneaux lumineux au fond. Devant, une aire de 76 m : ligne de guidage ambre
  jusqu'à la barre d'arrêt dedans, lignes blanches de bout d'aile et de bord, feux
  ambre. Rôles de palette ajoutés : `hangar.inside`, `hangar.floor`, `hangar.lamp`.
- `doorway(params)` → `{ z, y, width, height, depth }` : le plan de la porte et le sol,
  dans les coordonnées finales du modèle ; un avion entré de `inside` m a le nez en
  `z - inside`. `collision(params)` : le pont seul (rien n'y touche en jeu).
  Testé (`modeling.test.mjs` : pont à la hauteur de la piste, porte assez grande,
  aire devant, budget ; porte trop haute refusée).

**Placement** (dans la maquette, `HANGAR` de `interface.js` ; T5 le reprend) : centre
du pont **220 m à gauche** de l'axe de la piste (+x, vu de derrière l'avion) et
**180 m derrière** l'avion qui attend au titre (140 m derrière le bout de la piste),
tourné d'un quart de tour (`yaw` −90° : porte vers la piste, −x). Aucune tour de
décor à moins de 60 m de son pont (`HANGAR_CLEARING`) : T5 ajoute cette clairière
à celle de la piste.

- **Invisible depuis le titre**, vérifié dans la page (`hangarSeen`, texte sous
  « Hangar (C15 T2b) ») : la boîte entière du modèle (tour comprise, brouillard non
  compté) n'entre jamais dans le champ de la caméra du titre, sur les 5 écrans
  (portrait, paysage, petits, ordinateur), sur toute l'oscillation (35° ± 18°) et
  pendant le glissement du départ ; vérifié aussi à part pour des rapports
  intermédiaires (carré, tablette, 21:9). La caméra du titre regarde vers l'arrière
  (avion de trois quarts avant) : droit derrière l'avion, le hangar serait vu
  jusqu'au brouillard (1,4 km) ; il se cache donc **par le côté**, du côté de la
  caméra, là où le champ est le plus étroit (l'image est décalée à droite en
  paysage). Marge : il resterait caché 40 m plus près de l'axe, ou 170 m plus loin.
  « Vue de dessus » montre la piste, le hangar et ce champ.
- En vol, la caméra de course regarde devant : le hangar, derrière, ne se voit jamais.

**Coupure** (T2b ; remplacée le 2026-12-16 par un glissement de 1,2 s, décision 11 :
voir « Écran boutique (T5) ») : « Hangar » met tout de suite la caméra au hangar, l'avion dans la porte
(la queue dedans, le nez dehors vers la piste, cap −x), la livrée regardée sur lui ; le menu du titre
disparaît avec la coupure et la boutique arrive aussitôt. « Retour » : caméra du titre,
avion au début de la piste avec la livrée portée, le titre arrive. Rien n'est animé
entre les deux.

**Cadrages** (`SHOTS`, réglages `[portrait, paysage]` ; angle compté depuis le nez,
avion la queue dedans ; **`right` retenu**, par défaut) :

| Cadrage | Avion entré | Caméra | Effet |
|---|---|---|---|
| `right` « Hangar à droite, queue dedans » | 12 m | +38° (de l'avant gauche), 80 / 64 m, 5 / 4 m au-dessus du centre | nez, flanc, dérive vers la porte ; en paysage le hangar à droite, loin des cartes |
| `left` « Hangar à gauche, à moitié dedans » | 22 m | −44°, 80 / 64 m, 3 / 2 m | flanc droit, contre-jour selon l'ambiance ; en paysage le hangar passe sous les cartes |
| `high` « Plus haut, de trois quarts » | 16 m | +28°, 92 / 74 m, 26 / 20 m | dessus de l'avion et marquages de l'aire, plus « maquette » |
| `orbit` « T2 » | — | l'ancienne boutique (tour complet sur la piste) | pour comparer |

**Mouvement de la caméra** (`SWAYS`) : fixe ; **légère oscillation** ±4° en 14 s
(retenue, par défaut ; la caméra reste à plus de 60 m du hangar) ; rotation limitée ±20° en 30 s. *Un tour complet comme en T2 n'est
plus possible : la caméra passerait dans les murs et le hangar sortirait de l'image.*

**Planche** : page « Interface », écran « Hangar (C15) » ; adresse
`?screen=shop&hangar=a|b&shot=right|left|high|orbit&sway=fixed|sway|turn`, `&view=top`
(vue de dessus) ; panneau : variantes, cadrages, mouvements, « Titre ↔ Hangar »,
« Alterner (2,5 s) », « Vue de dessus » ; choix gardés dans le navigateur.

### Livrées en modèles (T3)

- **Dérive peinte** : paramètre `tail` de la livrée (`plane-model.mjs`, `just plane
  --tail "#hex"`) : la couleur de la dérive, `body` par défaut. Les trois communes
  (`liveries.mjs`) la peignent dans leur couleur principale. Sur une dérive peinte, le
  monogramme prend la couleur du fuselage (1re lettre) puis l'accent (2e) : la couleur
  principale y disparaîtrait (choix de T3, **à confirmer par l'utilisateur**, voir
  « Décisions », 2).
- **Un modèle par livrée** (`models.mjs`, tiré de `LIVERIES`) : Aerolis reste
  `plane.airliner` (`models/plane.glb`, mêmes octets qu'avant) ; les sept autres sont
  `plane.airliner.<id>` (`models/plane-<id>.glb`, ≈ 50 Ko, 5 626 triangles comme
  l'avion), constructeur `plane` avec le champ `livery` (id de `liveries.mjs`),
  catégorie `plane`, **`onDemand: true`**. `liveryModel(entrée)` donne l'id du modèle.
  Collisions : celles de `plane.airliner` (même forme).
- **Chargement à la demande** (C02) : champ `on_demand` du catalogue (`onDemand` de la
  liste ; refusé avec `essential`) → `assets::Entry::on_demand` ; la `Library` ne
  télécharge pas ces modèles d'elle-même après le démarrage, seulement à
  `request(id, priorité)`. Testé (`library_tests.cpp`, `catalog_tests.cpp`).
- **Catalogue des livrées** : `just assets` écrit `assets/liveries.json` depuis
  `liveries.mjs` (`liveryCatalog()`, version `LIVERY_CATALOG_VERSION` = 1) :

  ```json
  { "version": 1, "liveries": [
    { "id": "pivoine", "name": "Pivoine", "tier": "common", "tier_name": "Commune",
      "price": 400, "model": "plane.airliner.pivoine",
      "colors": { "main": "#C2185B", "accent": "#3A0CA3", "body": "#C8CCD2" } } ] }
  ```

  Dans l'ordre de la boutique ; la première (Aerolis) doit être gratuite ; champ
  inconnu refusé. Côté jeu : `progress::LiveryCatalog::parse(texte, source)`
  (`g2t/progress/liveries.hpp`) → `liveries()`, `find(id)`, `index_of(id)`,
  `standard()` (la première) ; `progress::Livery{id, name, tier, tier_name, price,
  model, model_id, colors}` (couleurs `0xRRGGBB` : principale, accent, fuselage).
  Erreurs d'une ligne : `liveries.json: liveries[1] "pivoine": price: expected a whole
  number of coins`. Tests : `tests/progress/liveries_tests.cpp` (le vrai fichier, les
  modèles présents au catalogue et à la demande, refus), `liveries.test.mjs`
  (dérives, modèles, fichier écrit = liste).

### Achat et équipement (T4)

`g2t/progress/shop.hpp` (module `progress`, sans rendu ni stockage : l'app lui passe
le profil de `save::Saves`) :

- **Clés du profil** : `keys::kLiveries` = `"liveries"` (`IdSet` : les livrées
  achetées ; les gratuites sont possédées sans y être), `keys::kLivery` = `"livery"`
  (`Latest` : la livrée portée). La dépense va dans `coins_spent` (C14, compteur par
  appareil) ; solde = `standing(profil).coins`. Aucun changement de format (familles
  génériques de C30).
- `owns(profil, livrée)` : gratuite ou achetée. `worn(profil, catalogue)` → la livrée
  portée si le catalogue la connaît et qu'elle est possédée, sinon `standard()`
  (Aerolis) ; l'identifiant inconnu (jeu plus récent) ou non possédé (sauvegarde
  abîmée, retouchée) reste tel quel dans le profil. Sans allocation.
- `wear(profil, appareil, livrée, maintenant)` : seulement une livrée possédée (sinon
  `false`, rien d'écrit) ; `maintenant` = horloge murale (Unix) ; jamais plus ancien
  que le choix qu'il remplace (horloge reculée, choix d'un autre appareil fusionné) :
  le dernier toucher du joueur gagne.
- `buy(profil, appareil, livrée)` → `Purchase::Bought` (prix ajouté à `coins_spent`
  de l'appareil, livrée ajoutée à `liveries`), `AlreadyOwned` ou `TooPoor` (rien ne
  change). Ne la porte pas : la boutique appelle `wear` aussitôt. Ni vente ni
  remboursement (décision 5).
- Tests : `tests/progress/shop_tests.cpp` (achat unique, solde juste suffisant,
  dépenses de deux appareils, porter seulement le possédé, choix plus récent,
  inconnu et non possédé → Aerolis sans rien perdre, écriture-lecture et fusion, sans
  allocation) ; aides de test `tests/support/shop_data.hpp` (`game_liveries()`,
  `game_asset(chemin)`).

### Écran boutique (T5)

- **Charte** : `SHOP_STYLE` est entré dans la charte des menus : `MENU_STYLE.shop`
  (`tools/ui/menu-style.mjs`), copié dans `view::kMenuStyle.shop` (`menu_style.hpp`),
  vérifié par `style-cpp.test.mjs` ; la maquette lit `M.shop` (`SHOP_STYLE` n'y ajoute
  que l'étiquette « C33 » de la rangée d'appareils).
- **Flux** : `GameScreen::Shop`, `FlowIntent::Shop` (bouton « Hangar » du titre, bleu,
  icône avion, à gauche de « Nouveautés ») ; « Retour » ou Échap → titre. La caméra :
  `CameraShot::Hangar` (`app::GameFlow::shot`).
- **Glissement titre ↔ hangar** (décision 11, 2026-12-16) : `view::HangarGlide` (avancée
  0 → 1 en temps réel, vers 1 sur `Hangar`, vers 0 sur `Title`, remise à 0 en partie ;
  retournée en route, elle repart d'où elle est) et `view::glide_camera` (œil sur la
  ligne entre les deux caméras, levé de `arc` × sin(π·t), visée glissant d'une ligne
  de mire à l'autre, objectif mélangé ; à 0 la caméra du titre, à 1 celle du hangar).
  Réglages dans `HangarCameraSettings` : `glide` = 1,2 s, `glide_ease` = `SineInOut`,
  `arc` = 14 m. `SceneView` dessine l'avion de la piste tant que le glissement n'est
  pas fini et l'avion garé dès qu'il commence ; l'ombre suit la caméra de l'un à
  l'autre. Menus : le titre sort au début (comme vers les Nouveautés) et revient à
  `TitleTuning::after_shop` (0,84 s) ; la boutique arrive à `ShopTuning::enter`
  (0,72 s) et sort au début du retour ; leurs boutons n'agissent qu'une fois arrivés.
  `FlowSettings::shop_glide` : pas de partie lancée par un toucher pendant le retour.
  Test (`hangar_camera_tests.cpp`) : sur 8 écrans et trois moments de l'oscillation,
  le trajet échantillonné (121 points) reste à 3 m au moins de la tour de la piste, du
  pont du hangar et de son bâtiment (toit à −73 m), dans les dégagements (aucune tour
  de décor), sans saut (< 6 m et < 4° par pas de 10 ms). La galerie montre le même
  glissement (`HANGAR_GLIDE`, `setGlide` dans `interface.js`) ; elle n'a qu'un avion,
  posé là où la caméra est le plus près (bascule à mi-chemin).
- **Hangar** (`g2t/world/runway.hpp`) : `world::Hangar` dans `Runway::hangar`
  (`HangarSettings::variant` = 0, la voûte : seule demandée par le jeu ; le modèle est
  **à la demande** au catalogue, et `assets::Library::request(id, priorité, variante)`
  ne demande que cette variante ; la `b` reste dans `assets/` pour la galerie, jamais
  téléchargée par le jeu, 2026-12-17)
  (`HangarSettings` dans `RunwaySettings` : 220 m à gauche de l'axe, 180 m derrière
  l'avion qui attend, porte à 11 m du centre vers la piste, cap −90°, pont 130 × 78 m) ;
  `Runway::in_clearing` écarte aussi les tours de décor à moins de 60 m de son pont.
  La vue le dessine avec la piste (`hangar.cimes`, variante a). Test : jamais dans le
  champ de la caméra du titre (8 écrans, oscillation sur 40 s, glissement du départ depuis
  10 points), et encore caché 40 m plus près de l'axe ou 170 m plus loin sur les 5
  écrans de la maquette (`tests/view/hangar_camera_tests.cpp`).
- **Caméra du hangar** (`g2t/view/title_camera.hpp`) : `hangar_orbit(temps, aspect,
  zone sûre, plane_at, HangarCameraSettings)` → `Orbit`, `orbit_camera(avion, orbite,
  base)` → `CameraRig` ; chiffres de `interface.js` (`right` : 38°, 80/64 m, 5/4 m,
  visée 2 m vers la porte et 2 m plus haut, champ 64/50°, décalage 0/0,2 ; oscillation
  ±4° en 14 s). L'avion : la queue 12 m dans le hangar, cap −x, roues sur le pont.
  `FrameContext::plane_at` (portrait) le place entre le titre et le nom.
- **Livrée de l'avion** : `FrameContext::plane_model` (l'avion de la piste : la livrée
  portée) et `FrameContext::parked_model` (l'avion garé au hangar : la livrée regardée) ;
  tant qu'un modèle n'est pas sur le GPU, l'avion garde celui d'avant (T6 : deux
  avions, deux livrées, pour que l'avion garé garde la livrée regardée pendant le
  retour).
- **Écran** (`g2t/view/shop_screen.hpp`) : `view::ShopScreen` (`feed` → `ShopInput
  {claimed, intent, wear, buy}`, `update(écran, précédent, ShopFrame, dt)`, `build`,
  `looked()`, `layout()`) ; `ShopCard{name, tier_name, tier, price, colors, owned}`,
  `ShopFrame{balance, cards, worn, loading, unavailable}`. Chaque visite part de la livrée portée.
  Toucher une carte : la regarder, et la porter si possédée ; glisser fait défiler sans
  regarder (au lâcher, sur une carte) ; molette : une carte par cran, sans regarder ;
  flèches : précédente, suivante ; Entrée ou Espace : « Acheter ? » (puis confirme) ;
  Échap : annule, sinon retour. Sous le voile, seuls « Annuler » et le prix répondent.
  Avant que l'écran soit arrivé (`ShopTuning::enter`), seul Échap agit (la caméra fait
  demi-tour) ; le reste est pris sans rien faire (T6). La bande s'arrête toujours sur une
  carte, même après les petits pas d'un pavé tactile (T6).
  Portrait, paysage (cartes à gauche, avion, nom et palier à droite), petit écran, zone
  sûre. La rangée d'appareils de C33 viendra sous le titre (`ShopLayout::below_title`
  marque où ; la place de l'avion part de là). Tests : `tests/view/shop_screen_tests.cpp`.
- **App** (`app/game_shop.hpp`) : `app::GameShop` lit `assets/liveries.json`, tire les
  cartes du profil, applique les ordres de l'écran (`GameFlow::take_shop` →
  `ShopOrders{wear, buy}` : `buy` achète puis porte), donne les modèles à dessiner
  (`update` → `PlaneModels{plane, parked}`) : la livrée portée pour l'avion de la piste
  (titre et partie, natif et web), la livrée regardée dans la boutique pour l'avion
  garé, gardée après (pendant le glissement de retour) jusqu'à la visite suivante ;
  demandées à la `Library` en priorité (regardée 200, portée et hangar 100) ;
  « Chargement… » tant que la livrée regardée n'est pas arrivée, « Indisponible »
  (charte : `kShop.loading.unavailable`, sans pulsation) si son modèle n'a pas pu être lu
  (fichier absent, fetch qui échoue : la `Library` ne réessaie pas) ; l'avion garde
  alors la livrée d'avant, et la livrée reste en vente (2026-12-17). En quittant sans
  porter, l'avion de la piste a la livrée portée. `save::Saves::wall_time()` date le
  choix. Tests : `tests/app/game_shop_tests.cpp` (T6).

## Tâches

- [x] T1 — **Livrées et prix** : 8 livrées proposées sur une planche de la galerie
  (l'avion sur la grille, avec le décor des cimes, comme en jeu) ; mesure du gain par
  partie et paliers de prix proposés. *(critère : la planche s'ouvre dans la galerie ;
  chiffres du gain dans la fiche)*
- ⏸ Pause : l'utilisateur choisit les livrées (noms, couleurs) et valide les prix.
- [x] T2 — **Maquette de la boutique** dans la galerie (portrait, paysage, petit écran ;
  carte possédée, équipée, trop chère, confirmation d'achat). *(critère : la page
  « Interface » s'affiche sans erreur)*
- ⏸ Pause : l'utilisateur valide la forme de la boutique.
- [x] T2b — **Scène du hangar** : modèle du hangar (atelier C22) et planche de la
  galerie montrant le titre (hangar invisible), puis la coupure vers le hangar avec
  l'avion légèrement dedans et l'interface de la boutique par-dessus (portrait,
  paysage) ; 2 ou 3 variantes de hangar ou de cadrage. *(critère : `just assets` deux
  fois, mêmes octets ; la planche s'ouvre dans la galerie)*
- ⏸ Pause : l'utilisateur choisit le hangar et le cadrage. *(franchie le 2026-12-16 :
  voûte, cadrage `right`, légère oscillation, avion la queue dedans)*
- [x] T3 — **Livrées en modèles** : une `.glb` par livrée, catalogue (identifiant,
  nom, prix, palier), chargement à la demande. *(critère : `just assets` deux fois,
  mêmes octets ; tests du catalogue)*
- [x] T4 — **Achat et équipement** dans `progress` : acheter (solde suffisant, une
  seule fois), équiper (seulement ce qu'on possède), lecture d'une sauvegarde abîmée.
  *(critère : `just test`)*
- [x] T5 — **Écran boutique** dans le jeu, glissement vers le hangar, aperçu de la
  livrée sur l'avion, livrée portée en partie. *(critère : tests de l'écran ; `just check web`)*
- ⏸ Pause : l'utilisateur essaie (`just dev`, `just web`) : acheter, équiper,
  relancer, jouer avec sa livrée.
- [x] T6 — **Relecture qualité** par un sous-agent neuf. *(critère : rapport,
  corrections faites ou proposées)*
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Le bouton « Hangar » ouvre la boutique ; j'y vois chaque livrée sur l'avion.
- J'achète une livrée avec mes pièces, mon solde baisse, je l'équipe et je vole avec.
- Après une relance, mes livrées et celle que je porte sont toujours là.
- Les prix me semblent justes : la première vite, la plus chère est un objectif.

## Risques et questions ouvertes

- **Poids du web** : 8 `.glb` d'environ 50 Ko ; chargées à la demande, elles ne
  ralentissent pas le démarrage, mais la boutique doit montrer un court chargement
  si une livrée n'est pas encore là.
- **Économie** : des prix mal calibrés rendent la boutique vide d'intérêt ou
  frustrante ; c'est pour ça que T1 mesure avant de proposer.
- **Place à l'écran en paysage** : l'avion à droite, les cartes à gauche, comme les
  autres menus ; la maquette le dira.

## Journal

- 2026-12-16 — Fiche écrite par le chef de projet (Brouillon), à la demande de
  l'utilisateur. Décisions 1 à 10 à valider ; nouveaux avions proposés en C33.
- 2026-12-16 — Retours de l'utilisateur : bouton « Hangar » à gauche de « Nouveautés »
  plutôt que le « + » des pièces (décision 6) ; livrées inventées validées ; prévoir
  des appareils différents, pas seulement des avions (décision 1 : boutique prête
  pour plusieurs appareils, C33 juste après).
- 2026-12-16 — Décisions 1 à 10 validées par l'utilisateur ; C33 (nouveaux appareils)
  ajouté à la roadmap, juste après C15. Statut Planifié. Ne pas lancer de sous-agent
  sans sa demande.
- 2026-12-16 — Chantier passé En cours ; T1 commencée (livrées et prix) par un
  sous-agent.
- 2026-12-16 — T1 faite : 8 livrées proposées (`tools/assets/liveries.mjs`, testées)
  sur la planche `/livrees.html` de la galerie (l'avion construit dans la page par
  `buildPlaneMesh`, sur la grille au-dessus du décor des cimes ; une à une ou les 8
  côte à côte, vue de jeu, trois quarts, côté, dessus). Mesure : pièces posées par
  `world-check --seconds` (aucune option ajoutée) × part prise lue dans le profil de
  l'utilisateur (≈ 50 %) : ≈ 140 pièces par partie typique ; paliers proposés 400,
  1200, 3500. Reste : l'utilisateur choisit les livrées et valide les prix (pause),
  puis T2. Pièges : la galerie lancée régénère les modèles quand `tools/assets/`
  change (mêmes octets ici, `assets/` inchangé) ; un monogramme d'une lettre est
  peint dans l'accent, un accent pâle sur le métal ne se lit pas. Vu en passant :
  `world-check --seeds 100 --seconds 300` (ou 420) depuis 0 s donne des seeds
  bloquées (31 et 98), hors des 180 s vérifiées d'habitude ; non creusé (C15 ne
  touche pas au monde).
- 2026-12-16 — Pause après T1 : l'utilisateur garde les 8 livrées proposées et les
  prix 400 / 1 200 / 3 500 (« go sur la suite ») ; la piste recommandée pour les
  communes, **dérive peinte** dans leur couleur (paramètre `tail` de
  `plane-model.mjs`, en T3), est retenue par défaut. Blocages de world-check au-delà
  de 180 s : pas un problème pour l'utilisateur. Suite : T2.
- 2026-12-16 — T2 faite : maquette de la boutique dans la page « Interface »
  (`drawShop` et `SHOP_STYLE` dans `menus.js`, écran « Hangar (C15) » dans
  `interface.js`) : bouton « Hangar » au titre, solde, bande de cartes qui défile
  (possédée, équipée, prix, prix grisé et « Il manque N »), « Acheter ? » sous un voile,
  chargement simulé, rangée d'appareils marquée « C33 » ; portrait, paysage, petits
  écrans ; l'avion du titre porte la livrée regardée, construite dans la page
  (`liveryPlane`, sorti de la planche dans `render.js`). Livrées et prix lus dans
  `liveries.mjs`. Vérifié par un build Vite et des captures sans fenêtre (servies par la
  galerie déjà ouverte de l'utilisateur, sans la relancer). Reste : l'utilisateur valide
  la forme (pause), puis T3. Choix de forme à valider : voir le rapport de T2 (achat
  par fenêtre « Acheter ? », livrée portée après l'achat, « Équipée » en bas, glisser
  sans choisir, palier sous le nom, rotation continue, appareils en pilules).
  Piège : `SHOP_STYLE` n'est pas encore dans la charte (le test `style-cpp` comparerait
  avec le C++) : T5 l'y met.
- 2026-12-16 — Pause après T2 : la forme de la maquette convient, mais l'utilisateur
  veut un **vrai hangar** (décision 11) : sur la piste, loin derrière l'avion du titre
  et invisible depuis le titre, avec une coupure de caméra franche et rapide, l'avion
  légèrement dedans. Tâche **T2b** ajoutée avant T3, avec sa pause. Les choix 1 à 5
  du rapport de T2 (fenêtre « Acheter ? », livrée portée après achat, toucher pour
  regarder, caméra, pilules C33) suivent les recommandations, à confirmer avec la
  scène du hangar.
- 2026-12-16 — T2b faite : modèle `hangar.cimes` (famille `cimes-hangar`, deux
  variantes : voûte 904 triangles, sheds 828 ; non indispensable ; trois rôles de
  palette `hangar.*`), sur la tour de la piste (pièces de `cimes-runway.mjs`
  exportées). Scène dans la page « Interface » : hangar sur son sommet, 220 m à gauche
  et 180 m derrière l'avion du titre, invisible depuis le titre (contrôle dans la page
  sur tous les écrans, l'oscillation et le départ) ; coupure franche dans les deux
  sens ; trois cadrages et trois mouvements de caméra ; vue de dessus. `just assets`
  deux fois : mêmes octets. Recommandation : hangar `a` (voûte), cadrage `right`,
  légère oscillation. À confirmer par l'utilisateur : hangar hors de la piste (sur son
  propre sommet, décision 11), menus coupés avec la caméra, choix du hangar, du
  cadrage et du mouvement. Pièges : la caméra du titre voit derrière l'avion jusqu'au
  brouillard (le hangar se cache par le côté, pas par la distance) ; les faces
  intérieures du hangar sont faites à part, tournées vers l'intérieur ; la galerie de
  l'utilisateur régénère les modèles quand `tools/assets/` change. Suite : pause, puis
  T3.
- 2026-12-16 — Pause après T2b : l'utilisateur valide le hangar `a` (voûte), le cadrage
  `right`, la légère oscillation, le hangar sur le sommet voisin (220 m à gauche, 180 m
  derrière) et les menus coupés avec la caméra (décision 11, points « à confirmer »
  validés) ; correction : l'avion garé **la queue dans le hangar, le nez dehors**. Fait
  dans la maquette (cap −x, mêmes positions de caméra, angles comptés depuis le nez) ;
  modèle inchangé (`just assets` deux fois, mêmes octets : la ligne de guidage et la
  barre d'arrêt valent dans les deux sens). Les 5 choix de forme de T2 (fenêtre
  « Acheter ? », livrée portée après achat, toucher pour regarder, caméra, pilules
  C33) suivent les recommandations. Suite : T3.
- 2026-12-16 — T3, T4 et T5 faites par un sous-agent. T3 : une `.glb` par livrée
  (dérive peinte des communes), chargées à la demande (`on_demand` du catalogue C02),
  `assets/liveries.json` et `progress::LiveryCatalog` ; `just assets` deux fois, mêmes
  octets. T4 : achat et port dans `progress` (`shop.hpp`), sauvegarde abîmée ou
  identifiant inconnu → Aerolis sans rien perdre. T5 : `SHOP_STYLE` dans la charte
  (`kMenuStyle.shop`), bouton « Hangar » au titre, `view::ShopScreen`, hangar placé
  dans le monde avec son dégagement, coupure de caméra vers l'avion garé (cadrage
  `right`, oscillation), livrée regardée sur l'avion avec « Chargement… », livrée
  portée au titre et en partie, `app::GameShop` (voir « Interfaces », T3 à T5).
  `just check web` passé. Vu en captures (`--screenshot`, bricolage local non gardé
  pour forcer la scène du hangar) : portrait, paysage, petit écran, livrée Pivoine.
  Choix à confirmer : décision 2 (monogramme sur dérive peinte) et décision 12.
  Reste : l'utilisateur essaie (pause), puis T6. Pièges : `ScreenClock` repart à zéro
  quand l'écran *précédent* change (dans les tests, garder `previous` = titre) ; les
  champs `std::optional` sans initialiseur d'un agrégat initialisé par désignation
  font échouer la compilation (`-Wmissing-designated-field-initializers`) et un `{}`
  ajouté déplaît à clang-tidy : tout désigner, ou passer par une fonction ; aucune
  option de debug ne donne des pièces (il faut jouer pour en gagner).
- 2026-12-16 — Correction de l'utilisateur après essai : la coupure vers le hangar
  devient un **glissement de caméra de 1,2 s** (`SineInOut`, en arc montant de 14 m),
  à l'aller comme au retour (décision 11 mise à jour). Menus : le titre sort au début,
  la boutique arrive vers la fin, et l'inverse au retour ; « Retour » en route repart
  sans saut ; pas de départ de partie pendant le retour. Test du trajet (aucune tour,
  ni relief, ni mur du hangar traversé, pas de saut). Galerie fidèle (même glissement,
  un seul avion qui change de place à mi-chemin). Reste à juger par l'utilisateur :
  la durée et l'arc, et le moment d'arrivée des menus. Petit défaut connu : en
  quittant la boutique sur une livrée non portée, l'avion garé reprend la livrée
  portée dès le début du retour (le changement se voit au début du glissement).
- 2026-12-16 — Pause après T5 : l'utilisateur a essayé la boutique et le glissement de
  caméra (1,2 s, arc de 14 m) et valide. Petits choix de T5 (décision 12 : molette,
  clavier, monogramme sur dérive peinte, Aerolis le temps du chargement) acceptés
  selon les recommandations. Reste : T6 (relecture qualité, avec le défaut connu de
  la livrée qui change au début du retour), puis validation finale.
- 2026-12-16 — T6 faite (relecture qualité par un sous-agent neuf, commits de 1ee479c à
  2085622). **Corrigé** : (1) le défaut connu : l'avion de la piste et l'avion garé ont
  chacun leur livrée (`PlaneModels{plane, parked}`, `FrameContext::parked_model`) ;
  en quittant la boutique sur une livrée non portée, l'avion garé la garde pendant tout
  le retour, l'avion de la piste a la livrée portée (test `game_shop_tests.cpp`, qui
  échoue sans la correction ; `app::GameShop` n'avait aucun test : cartes, achat, solde
  trop bas, port, retour) ; (2) avant que la boutique soit arrivée (0,72 s du
  glissement), toucher la bande invisible regardait et **portait** une livrée (écrit
  dans la sauvegarde), flèches et Entrée agissaient aussi : seul Échap répond désormais
  (demi-tour), le reste est pris sans effet ; (3) la molette d'un pavé tactile (pas d'un
  dixième de cran) laissait la bande entre deux cartes : elle s'arrête toujours sur une
  carte ; (4) commentaires « coupure » → « glissement ». Vérifié : `just test`,
  `just lint-changed` (0 avertissement), `just assets` deux fois (mêmes octets, rien ne
  change), `just check web`. Relu sans défaut : achat (une fois, solde suffisant,
  `coins_spent` par appareil), port (seulement possédée, date jamais plus ancienne),
  identifiant inconnu gardé, aucun changement de format (C30, C28), chargement à la
  demande (demandé chaque image sans relance : la `Library` ne réessaie jamais un
  échec, l'avion garde sa livrée, « Chargement… » disparaît), pas d'allocation par
  image (tests), charte `kMenuStyle.shop` et chiffres du hangar et du glissement
  identiques à la galerie. **Proposé, non fait** : (a) la variante `b` du hangar est
  téléchargée en jeu (la `Library` demande toutes les variantes), ≈ 14 Ko pour rien :
  la retirer du catalogue du jeu (garder la planche) ou ne demander que la variante
  `a` ; (b) une livrée dont le `.glb` ne se charge pas (web : fetch qui échoue) ne dit
  rien au joueur : la carte reste regardée sur l'ancienne livrée, sans message ; un
  petit « Indisponible » à la place de « Chargement… » serait plus clair ; (c) les
  cartes des tests de l'écran (`shop_screen_tests.cpp`) ont des noms et des prix
  inventés (Lagon, 1 500) : sans effet, à aligner un jour sur le catalogue.
  Reste : validation finale par l'utilisateur (pause).
- 2026-12-17 — L'utilisateur valide les trois propositions de T6 ; faites. (a) Le jeu
  ne demande que la variante `a` du hangar : `hangar.cimes` passe **à la demande**
  (`onDemand`, catalogue régénéré, `just assets` deux fois : mêmes octets),
  `Library::request` prend une variante facultative, `HangarSettings::variant` ; la
  `b` reste dans `assets/` et dans la galerie (tests : `library_tests.cpp`,
  `game_shop_tests.cpp`). (b) Une livrée dont le `.glb` ne se lit pas (natif ou fetch
  web) affiche « Indisponible » (fixe) à la place de « Chargement… » ; l'avion garde la
  livrée d'avant ; l'achat reste possible (`ShopFrame::unavailable`,
  `kShop.loading.unavailable` dans la charte ; tests : `game_shop_tests.cpp` avec un
  miroir des assets sans `plane-altivo.glb`, `shop_screen_tests.cpp`) ; maquette :
  `&unavailable` sur l'écran « Hangar (C15) » de la page « Interface ». (c) Les cartes
  des tests de l'écran viennent du vrai catalogue (`assets/liveries.json`).
- 2026-12-17 — Validation finale par l'utilisateur, sans smoke test (à sa demande). Statut
  Terminé, version 0.24.0. Suite : C33 (nouveaux appareils).
