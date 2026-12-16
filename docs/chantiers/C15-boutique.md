# C15 — Boutique et livrées

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J5 | C02 (catalogue), C13 (menus), C14 (pièces, profil), C22 (atelier de modèles), C30 (sauvegarde) |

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
   lettres seuls restaient trop discrets en vue de jeu.*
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
- [ ] T2b — **Scène du hangar** : modèle du hangar (atelier C22) et planche de la
  galerie montrant le titre (hangar invisible), puis la coupure vers le hangar avec
  l'avion légèrement dedans et l'interface de la boutique par-dessus (portrait,
  paysage) ; 2 ou 3 variantes de hangar ou de cadrage. *(critère : `just assets` deux
  fois, mêmes octets ; la planche s'ouvre dans la galerie)*
- ⏸ Pause : l'utilisateur choisit le hangar et le cadrage.
- [ ] T3 — **Livrées en modèles** : une `.glb` par livrée, catalogue (identifiant,
  nom, prix, palier), chargement à la demande. *(critère : `just assets` deux fois,
  mêmes octets ; tests du catalogue)*
- [ ] T4 — **Achat et équipement** dans `progress` : acheter (solde suffisant, une
  seule fois), équiper (seulement ce qu'on possède), lecture d'une sauvegarde abîmée.
  *(critère : `just test`)*
- [ ] T5 — **Écran boutique** dans le jeu, coupure vers le hangar, aperçu de la
  livrée sur l'avion, livrée portée en partie. *(critère : tests de l'écran ; `just check web`)*
- ⏸ Pause : l'utilisateur essaie (`just dev`, `just web`) : acheter, équiper,
  relancer, jouer avec sa livrée.
- [ ] T6 — **Relecture qualité** par un sous-agent neuf. *(critère : rapport,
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
