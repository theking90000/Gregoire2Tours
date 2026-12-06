# C22 — Atelier de modèles 3D

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J1 (atelier et premiers modèles), servira en J2 et J5 | C02 |

## Objectif

Donner au projet un **atelier** pour créer, modifier et ajouter des modèles 3D tout au
long du jeu, pas seulement pour les premiers. Un nouveau modèle se décrit dans un petit
fichier lisible (« un bloc de 10 étages, deux retraits, une antenne ») ; ses variantes
sont des réglages ; une seule commande produit tout ce dont le jeu a besoin ; une
**galerie** dans le navigateur montre tous les modèles pour les juger et les valider.

Quand le chantier est fini :
- `just gallery` ouvre une page qui montre tous les modèles, qui tournent, avec leurs
  variantes, leurs triangles, leur poids et leur taille à côté de l'avion ; elle se met
  à jour quand on modifie un modèle ;
- les premiers immeubles et obstacles **inventés** existent et ont été validés dans
  la galerie ;
- ajouter un modèle se fait en suivant un court guide (un fichier, une ligne dans la
  liste, `just assets`) ;
- plus aucun asset tiré du World Trade Center dans le dépôt.

On ne voit toujours pas les modèles dans le jeu : c'est C01.

## Périmètre

**Dans le périmètre :**
- une **bibliothèque de modelage** dans `tools/assets/` : formes de base (boîte,
  cylindre, prisme, extrusion d'un contour, rétrécissement en hauteur, répétition),
  palette de couleurs du jeu, faces plates et couleurs de sommets, fusion en un
  maillage ;
- des **modèles paramétrés** : un fichier par famille (immeuble bas, moyen, haut,
  grue…), des réglages, et une variante = un jeu de réglages ;
- la **liste des modèles** (créée en C02 T4), étendue : réglages, variantes,
  indispensable, collision ajustée ; `just assets` produit modèles, silhouettes et
  catalogue ;
- des **garde-fous** : plafond de triangles par catégorie, dimensions plausibles,
  même entrée = mêmes octets, erreurs lisibles ;
- la **galerie** `just gallery` (outil de développement, jamais livré avec le jeu) ;
- les **premiers modèles inventés** pour J1, et le remplacement de la tour temporaire
  (`building.tall`) puis sa suppression avec sa source ;
- un **chemin d'import** pour un modèle fait à la main (Blender ou autre), documenté ;
- un guide « ajouter ou modifier un modèle ».

**Hors périmètre** (et chantier qui s'en charge) :
- l'affichage dans le jeu, l'éclairage, le brouillard (C01) ;
- la direction artistique complète et l'habillage des biomes, textures comprises
  (C16, qui utilisera cet atelier) ;
- le catalogue complet des obstacles et leurs comportements (C08) ;
- les autres avions et livrées (C15) ;
- un éditeur de modèles interactif (non prévu ; à noter en §7 si le besoin apparaît).

## Décisions de conception

Validées par l'utilisateur le 2026-12-06, avec les précisions notées.

1. **Les modèles sont construits par programme**, comme l'avion aujourd'hui : c'est
   reproductible, facile à retoucher par un agent, et adapté au style low-poly en
   aplats. **La porte reste ouverte aux modèles extérieurs** (faits à la main ou
   récupérés un jour) : ils passent par la même liste, la même mise à l'échelle et les
   mêmes garde-fous (T6). Ne rien construire qui suppose que tout modèle vient d'un
   script.
2. **L'avion garde son script actuel** (`plane-model.mjs`), simplement branché sur la
   liste des modèles : il fonctionne, le réécrire coûterait sans rien apporter au
   joueur. La bibliothèque sert aux nouveaux modèles.
3. **La galerie est une page de développement** (Vite + three.js, dans `tools/`),
   séparée du jeu : rapide à faire, et l'utilisateur n'a besoin que d'un navigateur.
   Son rendu est proche de celui du jeu, pas identique ; afficher les modèles avec le
   vrai moteur viendra avec les outils de debug (C19) si utile.
4. **Palette pastel** : lisible, et les obstacles se détachent du décor.
5. **Low-poly, mais avec des détails** (précisé par l'utilisateur) : les modèles ne
   sont pas de simples blocs. Fenêtres en bandes de couleur par défaut, et des détails
   de forme qui donnent du caractère (corniches, balcons, édicules, réservoirs,
   climatiseurs, haubans…), dans les plafonds de triangles. Le niveau de détail se
   juge à la première pause, sur l'immeuble d'essai, et s'ajuste au besoin.
6. **Premiers modèles** :
   - `building.low` : bloc de 3 à 4 étages, toit plat avec édicule (2 variantes) ;
   - `building.mid` : bureaux d'une dizaine d'étages, bandes de fenêtres (2 variantes) ;
   - `building.tall` : tour élancée à retraits, antenne (1 à 2 variantes), remplace la
     tour temporaire ;
   - `obstacle.crane` : grue de chantier ;
   - `obstacle.antenna` : pylône radio rouge et blanc ;
   - `obstacle.balloon` : montgolfière ou dirigeable ;
   - `scenery.tree`, `scenery.water-tower` : facultatifs.
7. **Indispensables au démarrage** : l'avion, `building.low` et `building.mid`.
   **Temporaire** : plus tard, les modèles d'un biome seront demandés selon le monde
   tiré au sort (voir l'idée « Chargement selon le biome » de la roadmap §7) ; seuls
   resteront indispensables ceux dont tout départ a besoin (avion, interface).

## Interfaces

À remplir au fil des tâches.

- **Bibliothèque de modelage** (T1, `tools/assets/modeling/`, tout s'importe depuis
  `modeling/index.mjs`) : mètres, y en haut, avant vers +z, triangles dans le sens
  trigonométrique vus de l'extérieur. Les couleurs sont des **rôles de la palette**,
  jamais des codes.

  ```js
  import { box, cylinder, extrude, prism, repeat, merge } from "../modeling/index.mjs";
  const block = merge(
    box({ size: [20, 30, 15], color: "facade", top: "roof" }),     // base centrée sur `at` (origine par défaut)
    box({ size: [20, 30, 15], topScale: 0.8 }),                    // rétrécit avec la hauteur
    cylinder({ radius: 1.6, height: 3, sides: 8, at: [6, 30, 0], color: "metal" }),
    extrude([[0, 0], [10, 0], [10, 6], [4, 6], [0, 10]], { height: 12 }), // contour [x, z] vu du dessus, concave permis
    prism([[-5, 0], [5, 0], [0, 3]], { length: 12 }),              // profil [x, y] poussé le long de z (toit à deux pans)
    repeat(10, (i) => box({ size: [21, 1.6, 16], at: [0, 4 + 3.3 * i, 0], color: "glazing", top: false })),
  ).rotateY(Math.PI / 2).translate([0, 0, 5]);                     // aussi scale(k | [kx, ky, kz]), map(fn), paint(rôle)
  ```

  - `color` peint les côtés, `top` / `bottom` les faces du haut et du bas, ou les
    retirent avec `false` ; **pas de fond par défaut** (une face invisible coûte des
    triangles). Le sens de parcours d'un contour est indifférent ; un contour qui se
    croise est refusé.
  - `Mesh` (`mesh.mjs`) : une liste de triangles `{ p: [a, b, c], color }` ;
    `triangle`, `quad`, `map`, `translate`, `rotateY`, `scale` (un facteur négatif
    retourne les faces pour qu'elles restent vers l'extérieur), `paint`, `bounds()`,
    `triangleCount`. Les opérations rendent un nouveau maillage.
  - `toArrays(mesh)` : positions, **une normale par face** (faces plates), couleurs
    de sommets **linéaires** tirées de la palette, indices. Les coins partagés par des
    faces coplanaires de même couleur sont fusionnés, les autres dupliqués.
  - `modeling/glb.mjs` : `writeMesh(io, mesh, chemin, nom)` → `{ triangles, bytes }`
    (un nœud, un matériau blanc, puis réordonnancement, quantification et compression
    meshopt comme les autres modèles) ; `createIO()`, `meshDocument`, `writeGlb`,
    `triangleCount`. Même maillage, mêmes octets.
  - **Palette** (`modeling/palette.mjs`) : `PALETTE[rôle] = { hex, group, note }`
    (sRGB) ; `linearColor(rôle)` ; un rôle inconnu est une erreur qui liste les rôles
    connus. Rôles : `facade` (+ `.blue`, `.rose`, `.mint`, `.lilac`), `glazing`,
    `glazing.dark`, `trim`, `roof`, `rooftop`, `metal` (immeubles) ; `obstacle`,
    `obstacle.yellow`, `obstacle.white`, `beacon` (obstacles, vifs) ; `foliage`,
    `trunk`, `water`, `ground` (décor).
  - **Familles** (`tools/assets/families/<famille>.mjs`) : `DEFAULTS` (réglages
    commentés) et `build(params) → Mesh`, en mètres. Première famille :
    `building-mid.mjs` (immeuble d'essai).
  - Un modèle construit en mètres n'a pas de `size` dans la liste :
    `fitModel(io, chemin)` le recentre seulement (échelle 1).
  - Tests : `just test-assets` (`bun test` dans `tools/assets/tests/`), lancé aussi
    par `just test`.

## Tâches

- [x] T1 — **Bibliothèque de modelage** : formes de base, palette, faces plates,
  fusion ; un modèle d'exemple. *(critère : tests `bun test` sur les formes et le
  déterminisme ; le modèle d'exemple passe `load_glb` côté C++)*
- [ ] T2 — **Liste des modèles et garde-fous** : réglages, variantes, plafonds,
  dimensions ; l'avion et la tour temporaire y passent. *(critère : un modèle trop
  lourd ou mal réglé est refusé avec un message clair ; mêmes octets à chaque
  génération)*
- [ ] T3 — **Galerie** `just gallery` : tous les modèles et variantes, rotation,
  chiffres, échelle, rechargement automatique. *(critère : la page s'ouvre sur
  ordinateur et sur téléphone, sur le réseau local)*
- [ ] ⏸ **Pause : validation par l'utilisateur** de la galerie, de la palette et d'un
  premier immeuble d'essai.
- [ ] T4 — **Premiers modèles** (liste du choix 6). *(critère : validés un par un par
  l'utilisateur dans la galerie)*
- [ ] ⏸ **Pause : validation des modèles par l'utilisateur** avant de supprimer la tour.
- [ ] T5 — **Remplacement de la tour** : `building.tall` pointe sur le modèle inventé,
  `tower.glb` et `assets-src/models/worldtradecenter/` supprimés, ainsi que sa copie
  de test `tests/data/streaming/models/box.glb` (remplacée par un modèle inventé),
  crédits vérifiés.
  *(critère : `rg -i "trade|wtc|tower"` ne trouve plus que des mentions historiques
  dans la documentation)*
- [ ] T6 — **Import d'un modèle fait à la main** : chemin documenté, essayé sur un petit
  fichier. *(critère : le modèle importé apparaît dans la galerie et dans le catalogue)*
- [ ] T7 — **Documentation** : guide « ajouter ou modifier un modèle » (`docs/`),
  `AGENT.md` §7 et « Réutiliser avant d'écrire », « Interfaces ».

## Critères de fin

- La galerie montre tous les modèles ; l'utilisateur les a validés.
- Ajouter un modèle en suivant le guide prend quelques minutes.
- `just assets` produit modèles, silhouettes et catalogue à l'identique.
- Plus aucun asset tiré du World Trade Center dans le dépôt (sources comprises).
- `just test` passe.

## Risques et questions ouvertes

- **Rendu de la galerie différent du jeu** : couleurs et lumière peuvent varier un peu
  par rapport à C01 ; on ajustera la palette après C01 si besoin.
- **Variété** : des modèles paramétrés peuvent sembler répétitifs ; la variété
  viendra aussi du placement et des couleurs (C07, C16).
- **Historique git** : supprimer la tour ne l'efface pas de l'historique ; à décider
  avec l'utilisateur avant toute publication du dépôt.

## Journal

- 2026-12-06 — Fiche rédigée à la demande de l'utilisateur (la création de modèles
  sort de C02). En attente de validation ; commence après la fin de C02.
- 2026-12-06 — Fiche validée par l'utilisateur (statut Planifié), avec trois
  précisions : modèles low-poly mais détaillés (choix 5), porte ouverte aux modèles
  extérieurs (choix 1), indispensables temporaires (choix 7). À lancer dans une
  nouvelle conversation.
