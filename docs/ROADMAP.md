# ROADMAP — Grégoire2Tours

Plan de réalisation du jeu. **Document vivant** : il évolue avec le projet, mais toute
modification d'une décision validée passe par l'utilisateur.

Ce fichier est le point d'entrée de tout agent qui reprend le travail (après `AGENT.md`,
qui décrit les conventions de code). Il dit **quoi faire** ; `AGENT.md` dit **comment
l'écrire**.

---

## 1. Comment travailler avec ce plan

Le **chat principal** pilote le projet sur `main`. Il tient cette roadmap,
coordonne les dépendances, fusionne les branches et gère les versions.
Chaque **chat de chantier** suit une seule fiche dans son propre dossier
de travail Git (worktree), sur une branche dédiée.

### Organisation

- Le jeu est découpé en **chantiers** (§4). Chaque chantier a un identifiant stable
  (`C01`, `C02`…) et, une fois planifié, une **fiche** dans `docs/chantiers/`
  (modèle : [`docs/chantiers/_TEMPLATE.md`](chantiers/_TEMPLATE.md)).
- Les chantiers sont regroupés en **jalons** (§5) : un jalon est un état jouable et
  montrable du jeu. Un chantier peut être réparti sur plusieurs jalons (ses tâches
  indiquent alors le jalon visé).
- Cycle de vie d'un chantier :

  | Statut | Sens |
  |---|---|
  | `À planifier` | seulement décrit dans ce fichier |
  | `Brouillon` | fiche écrite, en attente de validation |
  | `Planifié` | fiche écrite **et validée par l'utilisateur** |
  | `En cours` | chantier lancé, y compris pendant une pause de validation ou en attente de fusion |
  | `Terminé` | résultat intégré sur `main`, validé et clôturé |

- Plusieurs chantiers indépendants peuvent être `En cours` en parallèle.
  **Un chantier par chat, branche et worktree. Un seul sous-agent actif
  par chantier.** La priorité et les dépendances restent celles des §4 et §5.
- Le chat principal consigne les lancements au §4 et indique au §5, pour
  chaque chantier actif, sa branche et la prochaine validation attendue.
  Il tient les statuts à jour sur `main`. Pour le détail des travaux,
  consulter la fiche sur la branche concernée jusqu'à son intégration.

Voir [MANAGER.md](MANAGER.md) pour le lancement, le suivi et la fusion.
L’utilisateur demande explicitement chaque lancement et chaque fusion. Valider
un plan ne lance aucun travail.

### Protocole de reprise (à suivre au début de chaque session)

1. Vérifier le rôle du chat, le dossier et la branche avec `git worktree list`
   et `git status -sb`. Lire `AGENT.md`, le présent protocole et le journal
   de la fiche concernée. Comparer à `git log --oneline -20`.
2. **Chat principal.** Reprendre le suivi au §5 de `main`. Vérifier les
   travaux déjà engagés avant de proposer la suite. Si un chantier est
   `À planifier`, préparer sa fiche et la faire valider avant tout lancement.
3. **Chat de chantier.** Suivre uniquement la mission attribuée sur sa branche.
   Reprendre à la première tâche inachevée de cette mission en respectant les
   pauses de validation. En fin de mission, rendre le bilan accessible au
   chat principal dans la fiche de la branche.

### Protocole de fin de session (ou de tâche)

1. Sur la branche du chantier, cocher les tâches vérifiées selon `AGENT.md` §10.
   Dater le journal de la fiche, préciser les décisions, le reste à faire et
   les difficultés. Décrire les changements d'API dans « Interfaces ».
2. Réunir le code et sa documentation dans le même commit. Fournir la branche, le
   commit, les contrôles effectués, les fichiers partagés et les validations
   attendues. Signaler les idées hors périmètre au chat principal.
3. Le chat principal intègre une branche à la fois sur demande de l’utilisateur,
   vérifie le résultat combiné et met à jour les §4 et §5. Si l’utilisateur souhaite
   tester après fusion, le chantier reste `En cours` jusqu'à sa validation finale.

### Versions et journal des nouveautés

Le chat principal peut réunir plusieurs chantiers clôturés dans une même
version. Une modification invisible pour le joueur (outillage, coulisses)
se clôt sans entrée au changelog, sans étiquette et sans nouvelle version.

1. Vérifier sur `main` les changements depuis la dernière version, y compris
   les fusions encore en essai. Confirmer le périmètre à livrer avec l’utilisateur.
   Choisir le prochain numéro libre `0.N.0` pour la version entière. Une
   retouche peut donner une `0.N.P`. La date de la 1.0 reste ouverte.
2. Ajouter une entrée commune en tête de [CHANGELOG.md](../CHANGELOG.md),
   selon le modèle existant. Titre court, date JJ/MM/AAAA et une ou deux
   phrases au vouvoiement sur ce que le joueur voit ou peut faire.
   Éviter les termes techniques, les noms de chantier et les formules imagées.
3. Poser l'étiquette annotée `v0.N.0` sur le commit de version
   (« Grégoire2Tours 0.N.0 — <titre court> »). Envoyer `main` sans étiquette.
   **Publier uniquement sur accord distinct de l’utilisateur** en envoyant ensuite
   cette seule étiquette. Voir [PUBLIER.md](PUBLIER.md).

### Règles pour ne pas gêner les autres

- **Rester dans le périmètre** de la tâche. Seul le chat principal reporte
  au §7 (« Idées et dettes ») les sujets signalés par les chats de chantier.
- **Ne pas changer une décision validée** (§3, ou section « Décisions » d'une fiche)
  sans l'accord de l'utilisateur. Une fois l'accord obtenu, la consigner avec sa date.
- Une tâche doit tenir dans **une session** et laisser le dépôt dans un état qui compile,
  passe les tests et tourne. Si une tâche est trop grosse, la découper dans la fiche
  avant de commencer.
- Les fiches se planifient **au moment de commencer** le chantier, pas toutes d'avance :
  le plan s'appuie ainsi sur ce qui existe vraiment.

---

## 2. Vision

Un **infinite runner 3D** façon Subway Surfers (on reprend les mécaniques, pas les
personnages, les noms ni le look) : un avion de ligne vole dans un monde généré à
l'infini, esquive des obstacles de plus en plus rapides, ramasse des pièces et des
power-ups, poursuivi par un jet de chasse. Entre les parties : menus, boutique
d'avions et de livrées, missions.

Exigences de qualité :

- **Un vrai jeu vidéo, fluide et « naturel »** : animations soignées, lissages et
  transitions irréprochables, courbes d'accélération (easing) justes, aucune saccade.
  Tout ce qui bouge à l'écran (avion, caméra, interface) passe par les outils
  d'animation du chantier C04.
- **Performant sur mobile**, en web (WebGPU / WebGL2) comme en natif.
- **Obstacles intuitifs** (demandé par l'utilisateur, 2026-12-10) : un obstacle se
  comprend sans apprendre ; sa forme et un signe sur lui disent comment l'esquiver
  (flèche vers le bas sur ce qui se passe dessous, voir [C08](chantiers/C08-obstacles.md),
  décision 11).
- **Code C++ élégant et lisible** (voir `AGENT.md`).

### Boucle de jeu

Décollage (court, depuis la piste du biome de la partie, voir C13) → vol qui accélère → heurt léger (le chasseur se rapproche) ou crash
(fin de partie) → écran de score, pièces gagnées → boutique, missions → nouvelle partie.

| Subway Surfers | Grégoire2Tours |
|---|---|
| 3 voies, swipe gauche/droite | 3 couloirs, l'avion se penche pour changer |
| Sol et toits des trains | **Deux étages** : sol et étage haut, atteint par le monde |
| Swipe haut = saut | **Cabrer** : sauter en arc, retombée sur le sol porteur |
| Swipe bas = roulade | **Piquer** : se baisser un instant |
| Trains, barrières | Immeubles, grues, ponts, câbles, ballons, avions… |
| L'inspecteur et son chien | Un **jet de chasse** qui suit |
| Pièces, jetpack, aimant, x2, super-baskets | Pièces, postcombustion, aimant, x2, super-montée |
| Hoverboard | Hoverboard activable en vol (C46). Le bouclier reste un bonus à ramasser. |
| Clés | Jetons de relance |

---

## 3. Décisions validées

| Date | Décision |
|---|---|
| 2026-12-06 | Moteur C++23 → Wasm (Emscripten) et natif, sokol, voir `AGENT.md` |
| 2026-12-06 | Livrées d'avions **inventées uniquement** |
| 2026-12-06 | ~~Déplacement sur une grille 3 couloirs × 3 altitudes, retour automatique à la croisière~~ (remplacé le 2026-12-07) |
| 2026-12-07 | Pilotage **comme un coureur** : 3 couloirs (46 m) ; l'avion roule sur un **sol porteur** fourni par le monde (rue, rampes, toits ; étage haut atteint par le monde) ; haut = saut en parabole (~0,9 s), bas = se baisser ; choc contre la paroi au bord (voir [C05](chantiers/C05-pilotage.md), décisions 16–41) |
| 2026-12-06 | Direction artistique **low-poly à faces plates**, couleurs de sommets, peu de textures |
| 2026-12-06 | **Interface (menus, HUD) en C++**, identique en natif et en web ; pas d'UI HTML (la coque web ne sert qu'au chargement et aux crédits) |
| 2026-12-06 | Le moteur gère **plusieurs modèles** dès le départ (plusieurs avions, obstacles, décors), via un catalogue d'assets |
| 2026-12-06 | Le monde est généré en **assemblant des segments conçus à la main** (données), enchaînés de façon procédurale et seedée, avec garantie qu'un chemin existe toujours |
| 2026-12-06 | ~~Dear ImGui sert **uniquement au debug** (réglages en direct, inspection), absent des builds de release~~ (remplacé le 2026-12-08) |
| 2026-12-08 | **Pas d'ImGui ni de réglages en direct** : outils de debug par texte à l'écran (`sokol_debugtext`), options de lancement et touches, éteints par défaut ; ImGui reconsidéré seulement si un vrai besoin apparaît, voir [C19](chantiers/C19-debug.md) |
| 2026-12-06 | **Bibliothèque mathématique maison** dans `core` (`g2t/core/math/…`, pas de glm) ; nouveau module **`anim`** (easing, lissage, ressorts, tweens), voir [C04](chantiers/C04-animation.md) |
| 2026-12-14 | **100 % local** jusqu'au jalon J6 : aucun appel réseau autre que le téléchargement du jeu et de ses assets ; la sauvegarde reste sur l'appareil (voir [C30](chantiers/C30-stockage.md), décision 10) |
| 2026-12-26 | L’utilisateur autorise les envois directs sur `main` après chaque étape significative. Ne jamais forcer. Envoyer la branche seule sans étiquette. Toute publication de version reste soumise à un accord distinct. |
| 2026-12-26 | Le trophée de l’accueil ouvre directement le classement public. La gestion du compte et du pseudo se trouve dans les réglages. Il faut un compte lié pour inscrire un score et voir son rang personnel. |
| 2026-12-26 | L’utilisateur confirme les essais sur téléphone et valide la synchronisation du compte. |
| 2026-12-26 | Pour les appareils jouables et leurs livrées, l’utilisateur demande le niveau de détail du premier avion, sans aspect low-poly. La direction artistique des décors reste inchangée. |
| 2026-12-26 | C47 — Lancer ou rejouer une partie reste immédiat. Pendant les huit premières secondes de vol ordinaire, deux boutons en bas à droite permettent d'acheter le score ×2 (50 pièces) et la postcombustion (150 pièces). Ils affichent leur prix, restent grisés si le solde est insuffisant et clignotent avant de disparaître. Aucun solde ni compte à rebours à côté des offres. Les vols avec achat comptent pour le classement comme les autres. Aucune offre pendant le tutoriel ou le défi du jour. |
| 2026-12-26 | C46 — Commencer par des propositions visuelles. L'avion posé sur un tapis volant est volontairement absurde. Garder l'apparence du support indépendante de celle de l'avion pour accueillir plus tard plusieurs modèles de tapis ou de hoverboards. |
| 2026-12-26 | C46 — L’utilisateur choisit le nom « Hoverboard ». Il veut acheter des Hoverboards, en conserver un stock et en déployer plusieurs au cours du même vol. À zéro, le geste de déploiement achète et utilise immédiatement un Hoverboard si le solde le permet. |
| 2026-12-26 | C46 — Apprendre le double tap dans le tutoriel du premier vol. En partie, afficher le témoin uniquement quand il est actif, avec le temps restant avant son expiration. |
| 2026-12-27 | L’utilisateur valide les chantiers parallèles, chacun dans un chat, une branche et un worktree dédiés, avec un seul sous-agent actif par chantier. Le chat principal garde la roadmap et les envois sur `main`, fusionne sur demande et peut regrouper plusieurs chantiers par version. La publication reste soumise à un accord distinct. |

---

## 4. Chantiers

Dépendances : un chantier ne commence que si ceux dont il dépend ont livré ce dont il a
besoin (pas forcément terminés).

| ID | Chantier | Dépend de | Statut | Fiche |
|---|---|---|---|---|
| C01 | Rendu 3D et scène | — | Terminé | [C01](chantiers/C01-rendu.md) |
| C02 | Assets et catalogue multi-modèles | — | Terminé | [C02](chantiers/C02-assets.md) |
| C03 | Entrées unifiées | — | Terminé | [C03](chantiers/C03-entrees.md) |
| C04 | Animation, lissage et transitions | — | Terminé | [C04](chantiers/C04-animation.md) |
| C05 | Pilotage de l'avion | C03, C04 | Terminé | [C05](chantiers/C05-pilotage.md) |
| C06 | Collisions et règles de partie | C05 | Terminé | [C06](chantiers/C06-collisions.md) |
| C07 | Génération du monde | C06 | Terminé | [C07](chantiers/C07-monde.md) |
| C08 | Catalogue d'obstacles | C02, C07 | Terminé | [C08](chantiers/C08-obstacles.md) |
| C09 | Difficulté | C07, C08 | Terminé | [C09](chantiers/C09-difficulte.md) |
| C10 | Le jet de chasse | C05, C06 | Terminé | [C10](chantiers/C10-jet-de-chasse.md) |
| C11 | Pièces | C07 | Terminé | [C11](chantiers/C11-pieces.md) |
| C12 | Framework d'interface et HUD | C01, C04 | Terminé | [C12](chantiers/C12-interface-hud.md) |
| C13 | Menus et navigation | C12 | Terminé | [C13](chantiers/C13-menus.md) |
| C14 | Progression et sauvegarde | C06, C30 | Terminé | [C14](chantiers/C14-progression.md) |
| C15 | Cosmétiques et boutique | C02, C13, C14 | Terminé | [C15](chantiers/C15-boutique.md) |
| C16 | Direction artistique et biomes | C01, C02 | Terminé (cimes ; autres biomes en J5) | [C16](chantiers/C16-direction-artistique.md) |
| C17 | Audio | C06, C13, C25 | Terminé | [C17](chantiers/C17-audio.md) |
| C18 | Effets et sensations (« juice ») | C01, C04 | Terminé | [C18](chantiers/C18-effets.md) |
| C19 | Outils de debug | C01 | Terminé | [C19](chantiers/C19-debug.md) |
| C20 | Plateforme et performance | C30 | Terminé | [C20](chantiers/C20-plateforme.md) |
| C21 | Affichage bord à bord et zones sûres | C03 | Terminé | [C21](chantiers/C21-bord-a-bord.md) |
| C22 | Atelier de modèles 3D | C02 | Terminé | [C22](chantiers/C22-atelier-modeles.md) |
| C23 | Vérifications rapides (outillage) | C07, C09, C16 | Terminé | [C23](chantiers/C23-outillage.md) |
| C24 | Le socle des décors (plusieurs biomes) | C07, C08, C13, C16, C17 | Terminé | [C24](chantiers/C24-socle-decors.md) |
| C25 | Power-ups et objets rares | C11 | Terminé | [C25](chantiers/C25-power-ups.md) |
| C26 | Identité et appareils (en ligne) | C30, C27 | Terminé | [C26](chantiers/C26-appareils.md) |
| C27 | Serveur du jeu | C30 | Terminé | [C27](chantiers/C27-serveur.md) |
| C28 | Synchronisation de la sauvegarde | C14, C26, C27 | Terminé | [C28](chantiers/C28-synchronisation.md) |
| C29 | Classement en ligne | C26, C27 | Terminé | [C29](chantiers/C29-classement.md) |
| C30 | Stockage et sauvegarde | C13, C17 | Terminé | [C30](chantiers/C30-stockage.md) |
| C31 | Missions et défi du jour | C14 | Terminé | [C31](chantiers/C31-missions.md) |
| C32 | Réglages : qualité et volumes | C14, C17, C20 | Terminé | [C32](chantiers/C32-reglages.md) |
| C33 | Nouveaux appareils | C15, C22 | Terminé | [C33](chantiers/C33-appareils.md) |
| C34 | Publication web et sortie 1.0 | C20 | Terminé (serveur SSH, T7, plus tard) | [C34](chantiers/C34-publication.md) |
| C35 | Application Android native | C20, C21, C34 | Terminé | [C35](chantiers/C35-android.md) |
| C36 | Version ordinateur | C20, C34, C35 | Terminé | [C36](chantiers/C36-ordinateur.md) |
| C37 | Célébrations des réussites | C14, C18, C31 | Terminé | [C37](chantiers/C37-celebrations.md) |
| C38 | Décor : la ville portuaire | C24, C22, C08 | Terminé | [C38](chantiers/C38-ville-portuaire.md) |
| C39 | Décor : la campagne et ses éoliennes | C24, C22, C08 | Terminé | [C39](chantiers/C39-campagne.md) |
| C40 | Décor : le canyon désertique | C24, C22, C08 | Terminé | [C40](chantiers/C40-canyon.md) |
| C41 | Décor : la côte et ses falaises | C24, C22, C08 | Terminé | [C41](chantiers/C41-cote-falaises.md) |
| C42 | Tutoriel du premier vol | C03, C09, C14, C38 | Terminé | [C42](chantiers/C42-tutoriels.md) |
| C43 | Achat des améliorations des power-ups | C14, C15, C25 | Terminé | [C43](chantiers/C43-ameliorations.md) |
| C44 | Stabilisation des placements et des tests (0.35.1) | C09, C11, C25 | Terminé | [C44](chantiers/C44-stabilisation.md) |
| C45 | Accès aux améliorations et durée du jetpack | C43 | Terminé | [C45](chantiers/C45-bonus.md) |
| C46 | Hoverboard | C03, C06, C25, C28, C42, C43, C47 | Terminé | [C46](chantiers/C46-tapis.md) |
| C47 | Achat du score ×2 et du jetpack en début de vol | C28, C29, C42, C45 | Terminé | [C47](chantiers/C47-depart.md) |
| C48 | Refonte et extension de la flotte et des livrées | C15, C22, C33 | Terminé | [C48](chantiers/C48-flotte.md) |
| C49 | Boîtes de livrées et Brainrot rares | C11, C28, C44, C48, C53 | Brouillon | [C49](chantiers/C49-boites.md) |
| C50 | Finitions — Jauges des bonus en vol | C12, C25, C45 | Terminé | [C50](chantiers/C50-jauges-bonus.md) |
| C51 | Finitions — Transitions entre les mondes | C24, C38, C39, C40, C41, C54, C55 | Terminé | [C51](chantiers/C51-transitions-mondes.md) |
| C52 | Heurts latéraux contre les toits | C06, C07, C44 | Terminé | [C52](chantiers/C52-collisions-toits.md) |
| C53 | Skins 3D « Brainrot italien » | C15, C22, C33, C46 | Terminé | [C53](chantiers/C53-brainrot-italien.md) |
| C54 | Mons, des quais aux toits | C24, C22, C08 | Terminé | [C54](chantiers/C54-mons.md) |
| C55 | Bruxelles, de Flagey au Solbosch | C24, C22, C08 | Terminé | [C55](chantiers/C55-bruxelles.md) |
| C56 | Brainrot — Finitions, Brr Brr Patapim et Ballerina Cappuccina | C53 | Terminé | [C56](chantiers/C56-finitions-brainrot.md) |
| C57 | Classement — Reprendre le record invité à la création du compte | C26, C28, C29 | Terminé | [C57](chantiers/C57-record-invite.md) |
| C58 | Revoir le tutoriel du premier vol | C42, C46, C47 | Brouillon | [C58](chantiers/C58-revision-tutoriel.md) |
| C59 | Optimiser les performances en jeu et le chargement | C20, C32, C56 | Brouillon | [C59](chantiers/C59-performances.md) |
| C60 | Hauteur des sauts sur les rampes à grande vitesse | C05, C07 | À planifier | — |
| C61 | Bug visuel — Apparition d’eau entre les gratte-ciel des cimes | C16, C24 | À planifier | — |

### C01 — Rendu 3D et scène
Caméra perspective, éclairage simple (directionnel + ambiant teinté), brouillard de
distance, rendu low-poly à faces plates, **instancing** pour tous les objets répétés,
liste de rendu construite chaque frame à partir de l'état de la simulation (interpolé).
Plusieurs maillages et matériaux dans la même scène. Remplace le labo d'animation (`view::AnimationLabView`, `sim::AnimationLab`).
Grand monde : recentrage régulier de l'origine pour garder la précision des `f32`.

### C02 — Assets et catalogue multi-modèles
Chargement glTF (cgltf + meshopt), cache de ressources, chargement asynchrone
(`fetch` sur le web, disque en natif) avec progression. **Catalogue** décrit en
données : chaque modèle (avion, obstacle, décor) a un identifiant, un maillage, des
dimensions de collision, des variantes. Le jeu manipule des identifiants, jamais des
chemins de fichiers. Pipeline `tools/assets/` étendu pour générer plusieurs modèles.

### C03 — Entrées unifiées
Swipes tactiles, clavier (flèches / WASD), souris, traduits en **actions**
(`Left`, `Right`, `Up`, `Down`, `Pause`, plus les actions de menu). Détection des swipes
rapide et précise, file d'actions, entrées horodatées pour la simulation à pas fixe.

### C04 — Animation, lissage et transitions
Le cœur du « ressenti ». Bibliothèque dans `engine/core` (ou un module `anim`) :
- fonctions d'easing complètes (quad, cubic, expo, back, elastic…, in/out/in-out) ;
- lissage critique (*critically damped spring*, `smooth_damp`) indépendant du framerate ;
- ressorts paramétrés par fréquence et amortissement ;
- tweens et timelines (séquences, parallèle, délais), annulables et enchaînables ;
- courbes d'animation éditables en données (pour l'avion, la caméra, l'interface) ;
- interpolation simulation → rendu (déjà amorcée) généralisée, y compris pour les
  rotations (quaternions, `slerp`).
Tests unitaires sur les propriétés (bornes, continuité, indépendance au pas de temps).

### C05 — Pilotage de l'avion
Simulation (sans rendu) du déplacement : changement de couloir, saut en parabole et
baissé, sol porteur fourni par le monde (`sim::Ground` : rampes, toits ; rampe de
démonstration en attendant C07/C08), choc contre la paroi, vitesse croissante, file
d'ordres. Grille (46 m, hauteurs de l'avion) écrite dans `lanes.mjs` / `lanes.hpp`.
Côté vue : roulis, tangage, léger lacet, caméra qui suit avec retard (plus haute en
portrait), tout via C04.

### C06 — Collisions et règles de partie
Livré (fiche [C06](chantiers/C06-collisions.md)). Collisions par **boîtes balayées**
(plusieurs boîtes par modèle dans le catalogue, version 2 ; boîte de l'avion mesurée
sur le modèle), la face touchée décide : **de face** = l'avion est retenu, crash après
un délai de grâce de 0,15 s (tolérance d'entrée tardive : un ordre donné à temps est
pardonné) ; **de côté**, contre la **paroi** ou sous/sur un obstacle flottant =
**heurt** avec rebond et ralentissement (deux heurts en moins de 8 s = fin de partie,
voir C10 ; heurts à moins de 0,6 s fusionnés) ; **dessus d'un obstacle bas** =
l'avion s'y pose et continue (comme le toit d'un train). Module `game/rules` : phases
prêt / en vol / crash / fin, pause, relance par l'action (tap, Espace, Entrée), score =
distance × multiplicateur (à 1 ; 0,1 point par mètre depuis C12), option `--invincible` / `?invincible`. Animation de
crash simple (l'explosion est à C18). **Rythme réglé avec les obstacles de démo** à
l'essai : vitesse 150 → 275 m/s, saut de 27 m en 0,84 s, un obstacle tous les 110 m
(« tempo 1 », trois réglages comparés, décision 27 de la fiche).

### C07 — Génération du monde
Livré (fiche [C07](chantiers/C07-monde.md), en attente de la validation finale de
l'utilisateur). Premier monde : **les cimes**, au-dessus des toits d'une ville de
gratte-ciel, sans rue ; l'avion vole sur un plancher invisible, les tours ont trois
rôles selon leur hauteur (décor dessous, **toit** à +44 m où l'on roule, tour-obstacle).
Module `game/world` : **tronçons écrits à la main** dans une notation en grille
(`tools/world/`, 17 tronçons écrits, 32 avec les variantes miroir et décalage),
assemblés de façon **seedée** avec des raccords et des respirations, recyclés sans
allocation ; `World` est le sol et les obstacles de la simulation. Toits atteints par
une **rampe** (flancs en murs), un **escalier** (3 marches de 11 m) ou un saut depuis un
**appui** (mât, château d'eau), jamais d'un saut depuis le plancher. Prises de
face, rampes et marches se montent sans collision, même en vol baissé. Leurs
flancs et les murs de toit sans accès restent des obstacles. Baissé prolongé
tant qu'un obstacle est au-dessus. **Validateur** (`just segments`) : un chemin prouvé
pour chaque tronçon à 150 et 275 m/s et pour 2 000 seeds, rejoué dans la vraie
simulation, avec mesures (classe de réaction avec préavis, difficulté estimée, fenêtres
des changements de couloir). Tours de décor et brouillard en hauteur, modèles des
cimes, `SwitchFloor` retiré, option `--seed` / `?seed=`. Méthode réutilisable :
[`docs/GUIDE-TRONCONS.md`](GUIDE-TRONCONS.md).

*Description d'origine* : segments conçus à la main en données (obstacles, pièces, marqueurs de difficulté),
assemblés de façon seedée. **Validateur de faisabilité** testé sur des milliers de
seeds. Décor procédural sur les côtés, séparé des obstacles. **Étage haut** (C05,
décision 17) : rampes (courants ascendants) et toits sur lesquels l'avion se pose,
comme les trains de Subway Surfers.
**Précisé par l'utilisateur pendant C22** : des motifs procéduraux variés (enchaînements
d'obstacles à la Subway Surfers), et un décor de fond riche (le décor compte beaucoup
pour lui). Idée : prévisualiser les segments dans la vue couloirs de la galerie
(`tools/gallery/lanes.html`, C22 T4b) avant de les voir en jeu. Tronçons recyclés (pools),
zéro allocation en partie. Transitions entre biomes. Seed fixe pour le debug.

### C08 — Catalogue d'obstacles
| Obstacle | Esquive |
|---|---|
| Immeubles | changer de couloir (bloque toutes les hauteurs) |
| Ponts, passerelles, arches | piquer dessous |
| Câbles, lignes haute tension, banderoles | passer dessus ou dessous |
| Bras de grue | bloque le saut ou l'étage haut |
| Ballons, dirigeables | mobiles, dérivent entre couloirs |
| Avions en sens inverse | arrivent en face, avec avertissement |
| Nuées d'oiseaux | zones mobiles |
| Tunnels, canyons | couloirs imposés |
| Viaducs et trains aériens (l'équivalent des trains, demandé par l'utilisateur pendant C22) | longs obstacles sur un couloir et une ou deux hauteurs : changer de couloir, passer dessus ou dessous ; un train peut rouler |

**Ce que C07 laisse à C08** (fiche C07, A6 et question 11) : chaque type ajoute une
lettre à la notation des tronçons, sa règle dans le jeu et le validateur, son modèle
et sa vue dans la galerie (voir [`GUIDE-TRONCONS.md`](GUIDE-TRONCONS.md)) ; des
hélicoptères qui se déplacent d'un couloir à l'autre ; des **toits à deux étages**
(envisagés à +72 m) : depuis T7b le toit est à +44 m, et un saut depuis un toit monte
le ventre à 82,5 m, donc un étage à +72 m s'atteindrait d'un saut ; le placer vers
+88 m pour garder la règle « un étage se prend par une rampe ou un appui », ou
l'accepter (à trancher avec l'utilisateur).
Pour les **cimes** (C07), il faut surtout **plus d'obstacles « à passer dessous »**
(remarque de l'utilisateur après C07 T2 ; aujourd'hui seuls l'hélicoptère seul et la
flèche de grue s'esquivent en se baissant) : passerelles entre tours, câbles tendus,
enseignes ou panneaux suspendus, nacelles de laveurs de vitres…

Chaque type d'obstacle est une entrée du catalogue (C02) plus un comportement
(statique, mobile, annoncé).
**Livré** (fiche [C08](chantiers/C08-obstacles.md), T1 à T5 et T7, en attente de la
validation finale de l'utilisateur) : le **code visuel des esquives** (une flèche cyan
en relief sur l'obstacle, vers le bas pour se baisser, vers le haut pour sauter ;
outil `dodgeArrow`, rôle de couleur `dodge` ; pas de flèche sur la grue) ; la
**passerelle** `P` et ses variantes enseigne et nacelle (se baisser) ; les
**échafaudages** bas `s` (sauter) et haut `S` (se baisser), à la place des câbles
refusés ; tous venus du bord de la grille sur un à trois couloirs (saut ou baissé
obligatoire sur trois) ; trois lots de tronçons (68 avec les variantes, dont un lot de
mélange à deux routes), `just segments` sans alerte ; la recette « ajouter un type
d'obstacle » ([`GUIDE-TRONCONS.md`](GUIDE-TRONCONS.md), §11). La **flèche de grue
haute** (`J`) a été essayée puis **abandonnée** par l'utilisateur (2026-12-11).
**Plus tard** (conception gardée dans la fiche C08) : le **deuxième étage** de toits à
+88 m (repoussé par l'utilisateur le 2026-12-11, décision 9) ; les **obstacles
mobiles** (hélicoptère qui glisse d'un couloir à l'autre, train aérien qui arrive en
face ; décisions 6 et 7, tableau « Plus tard » ; plus compliqués, choix de
l'utilisateur). Les **avions en sens inverse**, **nuées d'oiseaux**, **ballons et
dirigeables**, **tunnels et canyons** du tableau ci-dessus appartiennent à d'autres
biomes (C16).
**Validation type par type** (demandé par l'utilisateur pendant C22) : chaque type a
une petite fiche (cases de la grille bloquées, esquive, façon de s'annoncer, collision
ajustée), est joué dans un tronçon d'essai et validé par l'utilisateur avant le type
suivant, pour vérifier qu'il sert bien la mécanique voulue (à la Subway Surfers). Les
dimensions de la grille viennent de la vue couloirs de C22 (T4b).

### C09 — Difficulté
Réglée en **temps de réaction** : l'espacement s'adapte à la vitesse. Paliers de
distance qui débloquent types d'obstacles et segments complexes. Phases de répit.
Courbes réglables en données.
**Point de départ** : la vitesse et le saut ont été réglés avec les obstacles de démo
en C06 (tempo 1 retenu par l'utilisateur : 150 → 275 m/s, saut de 27 m en 0,84 s,
126 à 231 m couverts, un obstacle tous les 110 m). Les deux autres réglages essayés
(plus rapides et plus serrés) sont notés dans la fiche C06 (décision 27) ; la courbe
de vitesse et l'espacement définitifs se règlent ici avec les vrais segments (C07,
C08), en gardant ce ressenti.
**Ce que C07 laisse à C09** : les tronçons portent leurs marqueurs (difficulté 1 à 5,
intensité calme / soutenu / intense, classe de réaction, motifs) ; les **quatre classes
de temps de réaction** (1,0 / 0,7 / 0,5 / 0,35 s, `WorldSettings::reaction_times`) et
les règles de fenêtre (0,5 s, 0,7 s après un autre changement forcé) sont à régler en
jeu ; la **courbe de difficulté** de C07 est provisoire (difficulté 1–2 au départ, 3
après 1 km, 5 après 3 km ; respirations selon l'intensité, `WorldSettings`) ; la
**formule de difficulté estimée** du validateur (1 + 2 × manœuvres par seconde du chemin
le plus simple + 1 par classe plus serrée que normal, mesurée avec préavis) est validée
comme repère, à recaler sur de vraies parties.
**Ce que C08 laisse à C09** (fiche C08, critères de fin et journal) : les nouveaux
types (`P`, `s`, `S`) sont déclarés dans les tronçons (difficulté 2 ou 3) mais aucun
palier ne les débloque encore ; doser le **baissé ou saut obligatoire sur toute la
largeur** (rare, classe large ou normale). Les **écarts** du lot 4 sont généreux (1,6 à
1,8 s d'un saut à un baissé, 1,5 s d'un baissé à un saut, 1,3 s entre deux gestes
pareils ; tous mesurés en classe large) : à régler avec les classes de réaction. Leçon
à garder : **le validateur prouve qu'un passage existe, pas qu'il paraît faisable**
(C08 T4 : « grue, saut, grue » à 0,35 s, accepté mais injouable) ; la difficulté et
les classes doivent s'appuyer sur des parties jouées. L'**appui** (se poser de la queue
sur un mât puis sauter sur un toit) est jugé jouable par l'utilisateur mais très
précis, et le validateur ne le trouve jamais : gardé tel quel (choix de l'utilisateur,
2026-12-11), à surveiller si la vitesse change.
**Ce que C09 laisse aux suivants** : la courbe tient dans
`assets/world/difficulty.json` (paliers en secondes de vol, tempo, respirations,
`spacing`, types débloqués, présentations) ; la retoucher : guide
[`GUIDE-DIFFICULTE.md`](GUIDE-DIFFICULTE.md), mesurer : `just world-check` (rapport de
progression, empreinte des mondes). Pour **C14** : se souvenir des types déjà
présentés (`presentations.enabled` existe, il faut la mémoire du joueur) et
raccourcir le début pour un joueur confirmé. Pour **C11** : les pièces ont leur place
dans les tronçons calmes (les respirations) et sur les routes bonus. Tout nouveau
tronçon finit sur une rangée pleine et donne un `lead` si sa première rangée ne tient
pas à sa classe au plateau (`GUIDE-TRONCONS.md` §12). Dette : §7, « difficulté
estimée sensible au chemin ».

### C10 — Le jet de chasse
Apparaît après chaque heurt (**pas au décollage** : décidé par l'utilisateur pendant
C22, le départ reste un décollage seul) ; deux heurts rapprochés = rattrapé, fin
de partie. Visible derrière l'avion, recule et disparaît après un vol propre.
Manœuvres scénarisées (C04), pas d'IA physique.

### C11 — Pièces
Pièces en ligne et en arc, qui guident vers le bon chemin ; ramassage et compteur.
Les power-ups et objets rares sont passés à **C25** (scission demandée par
l'utilisateur le 2026-12-12). Pistes proposées par le chef de projet (à valider à la
planification) : disque doré low-poly à tranche crantée, silhouette d'avion en relief,
≈ 6 m (lisible à 200-275 m/s), toutes les pièces tournent **en phase** (≈ 1 tour/s)
et flottent un peu ; ramassage : la pièce rétrécit et file vers l'avion (étincelles
C18, son C17) ; lignes (≈ une pièce tous les 15 m), arcs au-dessus des sauts et sous
les passerelles, pièces sur les routes bonus.
**Ce que C07 laisse à C11** : chaque case de la notation a une place pour un troisième
caractère (`o` pièces, `*` power-up, ex. `==o`), lu et vérifié par le jeu mais pas
encore utilisé ; par défaut, des pièces le long du **chemin trouvé par le validateur**
(il est dans le rapport) et sur les **routes bonus** (toits atteints par un appui,
`high-step`, `foothold-roofs`) ; la **postcombustion** demande soit des
tours-obstacles plafonnées sous son altitude (elles le sont à +220 m), soit un passage
sans obstacles pendant qu'elle dure (fiche C07, question 10).

### C12 — Framework d'interface et HUD
Interface en C++ : texte SDF net à toutes les résolutions, sprites, mise en page
adaptée aux formats mobile et bureau (zones sûres), boutons tactiles, **transitions
animées** via C04. HUD : score, pièces, multiplicateur, jauges de power-ups, pause.
Score = distance × 0,1 point par mètre (réglage des règles `points_per_metre`) ×
multiplicateur. Charte de l'interface, à reprendre par C13 :
[`docs/GUIDE-INTERFACE.md`](GUIDE-INTERFACE.md).

### C13 — Menus et navigation
Écran titre **dans le monde de la partie** (demandé par l'utilisateur pendant C22,
façon Subway Surfers) : derrière le menu, la scène du début de la partie est déjà
affichée et vivante (l'avion au départ, le biome tiré au sort, caméra de
présentation) ; les menus sont une surcouche. « Jouer » retire la surcouche et la
caméra rejoint sa place de jeu, sans écran de transition.
**Hangar à côté de la piste** (idée de l'utilisateur, à affiner en planifiant C13) :
sur l'écran titre, l'avion attend sur la piste, vu de côté. Un swipe (ou un bouton)
fait tourner la caméra vers un hangar voisin, dans la même scène, sans chargement :
changer d'avion, voir ses statistiques, livrées (C15). Le chemin inverse ramène sur la
piste, prêt à jouer.
**Décollage à chaque partie** (décidé par l'utilisateur) : la piste, et donc
l'« aéroport », appartient au biome tiré au sort ; chaque partie commence par un
décollage depuis cette piste, sans chasseur. Il doit être **court** (de l'ordre d'une à
deux secondes, à régler au ressenti), à la manière du coup de sifflet de Subway
Surfers : l'avion accélère, décolle, et le joueur a la main dès qu'il est en l'air.
Jouer, Hangar / Boutique, Missions,
Réglages (son, qualité graphique, contrôles), Crédits. Pause, game over (relance par
jeton, récapitulatif des gains). Transitions entre écrans.
**Touches à revoir** (C06, validé par l'utilisateur comme provisoire) : Espace est
devenu la touche « action » (lancer, relancer ; en vol elle ne fait rien depuis C07) et ne met plus
en pause ; revoir l'attribution des touches avec les menus et la pause.

### C14 — Progression et sauvegarde
Score = distance × points par mètre (0,1, réglage des règles depuis C12) ×
multiplicateur. Monnaie (pièces cumulées), meilleur score, statistiques, mémoire des
présentations d'obstacles vues, barre du haut de l'écran titre. Missions,
multiplicateur permanent et défi du jour sortis dans **C31** (validé par l'utilisateur
le 2026-12-14).
Inclut la **mémorisation des réglages** (interrupteurs Musique et Effets de C17) : reportée
de C17 par l'utilisateur le 2026-12-14, pour concevoir le stockage une seule fois, proprement
(natif et web). C17 laisse les réglages revenir à « activé » à chaque lancement.

### C15 — Cosmétiques et boutique
Plusieurs **modèles d'avions** générés par script (long-courrier, biplan, hydravion,
jet privé, cargo, avion-fusée…), **livrées** paramétriques (inventées), traînées,
effets de crash. Achat avec les pièces, déblocage par missions.

### C16 — Direction artistique et biomes
Palettes par biome, ciel (dégradé), nuages, brouillard teinté, ombres simples.
**Ce que C07 laisse à C16** : le **brouillard en hauteur** (`gfx::HeightFog`, réglé à
la main pour les cimes) à régler par biome, avec la lumière ; le générateur ne connaît
pas les biomes : un tronçon dit où il peut sortir (`biomes`) et `kind: "transition"`
est réservé aux tronçons de passage d'un biome à l'autre (fiche C07, B1) ; le biome
« ville » et le chargement par biome ci-dessous.
**Biome « ville »** (noté pendant C07) : l'ancienne ville de la démo est un biome
possible. Ses modèles (bâtiments, ballons, arbres, ancienne grue, antenne, château
d'eau) ont été retirés en C07 T6 : les récupérer depuis le commit `1e51307` ou les
refaire avec l'atelier, en suivant les leçons des cimes (obstacles gros, lisibles, un
seul rôle chacun).
**Chargement selon le biome** (demandé par l'utilisateur, voir aussi §7) : aujourd'hui
tous les modèles non indispensables partent en arrière-plan au démarrage (C02). À
changer : ne télécharger que ce que le monde demande pour le biome de la partie ; les
silhouettes restent toutes chargées d'emblée ; le catalogue dit à quel biome
appartient chaque modèle.
**Lumière soignée** (demandé par l'utilisateur pendant la planification de C01) : C01
pose une base propre (linéaire, sRGB, paramètres en données) ; C16 fait la lumière
complète et réglée par biome (ombres, ambiance, contour, exposition), avec une pause
de validation dédiée.
Répartition des tâches de production :
- **Généré par script (Opus)** : toute la géométrie (bâtiments, grues, ponts, arbres,
  rochers, avions, ballons…), les palettes.
- **ImageGen** : ciels, sprites de nuages, atlas de façades, icônes d'interface et de
  power-ups, logo, illustrations de menu.
**Textures facultatives** (demandé par l'utilisateur pendant C02) : si un modèle a une
texture, l'afficher, sinon sa couleur unie. Lecture dans `assets`, affichage dans le
rendu (C01). Aujourd'hui `load_glb` tolère les textures mais les ignore.
**Variété par les variantes** (précisé par l'utilisateur, 2026-12-06) : chaque biome
pourra avoir plusieurs variantes d'un même immeuble (jeux de réglages de l'atelier C22) ;
garder ce mécanisme.
**Ce que C08 laisse à C16** : les obstacles propres à d'autres biomes (avions en
sens inverse, nuées d'oiseaux, ballons et dirigeables, tunnels et canyons), à faire
avec la recette « ajouter un type d'obstacle » (`GUIDE-TRONCONS.md`, §11) et le code
visuel des esquives (flèche `dodge` en relief) ; le deuxième étage et les mobiles
restent à C08 « plus tard ».
Biomes candidats : voir §6.
**Ce que C16 laisse aux suivants** (2026-12-11 ; guide :
[`GUIDE-BIOMES.md`](GUIDE-BIOMES.md)) :
- **changer de biome en cours de partie** (décision 10 de C16) : un tronçon
  `kind: "transition"` et un **fondu d'une ambiance à l'autre** (la lumière
  s'interpole déjà ; le tirage d'une ambiance par biome existe : `pick_ambiance`) ;
  aujourd'hui le biome lu est en dur (`kBiomePath` dans `app/main.cpp`), comme le
  filtre des tronçons (`in_biome` dans `world.cpp`) et les hauteurs (`world::Heights`) ;
- le **chargement selon le biome** (ci-dessus) : l'étiquette `biomes` est dans le
  catalogue et lue par le jeu, pas encore utilisée pour charger ;
- les **nuages** low-poly, mis de côté (`SHELVED` de `tools/assets/models.mjs`, `.glb`
  dans `build/shelved-models/`) : mal affichés, retirés à la demande de l'utilisateur ;
- la **courbure** : le culling la connaît (`gfx::Bend`), pas les **lignes de debug**
  (C19), dessinées sur le monde droit ; la courbure latérale essayée en T7 (un
  cisaillement, abandonnée) dort dans un `git stash` « C16 T7 essais de courbure… »,
  **à jeter ou garder selon l'utilisateur** ;
- le coût des ombres sur téléphone n'a pas de chiffre relevé (l'utilisateur : « ça
  tourne ») : `?perf=1&shadows=…` si un téléphone peine.

### C17 — Audio
**Réglages et crédits** (décision 38 de C13) : l'écran des réglages, ouvert par le
bouton « réglages » de la barre du haut du titre (place gardée par C13), accueille
aussi les **crédits** (maquette dans la galerie, page « Interface », `?screen=credits`).
Musique en boucle (par biome ou unique), effets : couloir, pièce, heurt, crash,
power-up, chasseur, interface.

### C18 — Effets et sensations (« juice »)
Particules (traînée, pièces, crash), secousse de caméra, ralenti au crash,
sensation de vitesse (FOV qui s'élargit, lignes de vent), retours visuels sur chaque
action.
**Explosion au crash, prioritaire** (demandé par l'utilisateur pendant C06 : l'avion
qui pique du nez « vraiment nul ») : éclair, boule de feu, débris, l'avion disparaît ;
caméra qui secoue au crash (figée aujourd'hui). **Rappelé pendant C10 (2026-12-12)** :
retirer la plongée et l'inclinaison de l'avion au crash de face ; l'avion explose
(animation, particules). La capture par les jets (fin « deux heurts ») n'est pas
concernée.
**Avion vivant** (demandé par l'utilisateur à la fin de C05) : l'avion « gigote » en
vol comme un coureur qui court (roulis, tangage, houle, vibrations), dans la vue
seulement.

### C19 — Outils de debug
Compteur de performance à l'écran (`sokol_debugtext`), départ sur un tronçon choisi,
touches de debug (pause, ralenti, image par image), dessins des collisions, couloirs et
tronçons, capture d'écran pour les agents, mesure du lag au swipe sur iPhone. Sans
ImGui ni réglages en direct (choix de l'utilisateur, 2026-12-08).
**Fait (T1 à T6, 2026-12-09)** : `--perf` / `?perf=1` (compteur, tap à trois doigts,
mesures des touchers), `--debug` / `?debug=1` (touches `F`, `N`, `[`, `]`, `C`, `L`,
`T`), `--segment=` / `?segment=`, `--draw=collision,lanes,segments`,
`--screenshot=… --after=…` (natif Metal : image rendue hors écran, PNG). Lag au swipe :
reçu en moins de deux images, gel de l'app installée renvoyé à C20. En attente de la
validation finale de l'utilisateur.

### C20 — Plateforme et performance
Profils de qualité, budget de performance mobile mesuré, outils web (WebGL2, HTTPS
local), poids du `.wasm`, son plus réactif (fil dédié). Le stockage, la sauvegarde et
la pause automatique en arrière-plan sont passés dans **C30** (2026-12-14).
**Mode installé sur iPhone** (demandé par l'utilisateur à la clôture de C21) : vrai
plein écran une fois le jeu ajouté à l'écran d'accueil, sans le dégradé constaté sous
la barre d'état (fond de page vers canvas). Commencer par un fond de page de la couleur
du haut de la scène, envoyé par le jeu ; voir les deux idées « Mode installé » et
« Couleur de fond de la page » de §7, et le journal de la fiche C21. Gel au swipe en
mode installé non expliqué par le jeu (C19 T3) : cause probable côté iOS, à vérifier
par un enregistrement d'écran (saut du numéro `#N` du compteur `?perf=1`).

### C21 — Affichage bord à bord et zones sûres
Demandé par l'utilisateur pendant C03 : sur mobile (Safari iOS, Chrome Android), le
canvas couvre tout l'écran, y compris sous la barre d'état et la barre d'outils du
navigateur (`viewport-fit=cover`, hauteur dynamique de l'écran). La plateforme expose
les **zones sûres** (marges cachées par l'encoche et les barres) : le décor est dessiné
partout, l'interface (C12) et le cadrage de la caméra (C01) en tiennent compte.
Placé avant C01, dont le cadrage dépend de la vraie taille d'écran.

### C22 — Atelier de modèles 3D
Demandé par l'utilisateur pendant C02 : un environnement pour créer, modifier et
ajouter des modèles tout au long du projet. Bibliothèque de modelage par programme
(formes de base, palette, faces plates), modèles paramétrés avec variantes, liste
unique des modèles qui produit modèles, silhouettes et catalogue, garde-fous
(triangles, dimensions), **galerie** dans le navigateur, import d'un modèle fait à la
main. Livre les premiers immeubles et obstacles inventés et remplace la tour
temporaire. C16 et C15 s'en serviront.

### C23 — Vérifications rapides (outillage)
Demandé par l'utilisateur après C16 (2026-12-11) : les vérifications sont lentes
(`just test` ≈ 80 s, `just lint` ≈ 54 s, `just smoke` 2 à 3 min) et les sous-agents
les relancent à chaque commit, d'où des tâches d'une heure. But : **même exigence,
sans lourdeur inutile**. Trois niveaux : rapide à chaque commit (`just test`, moins de
15 s), ciblé selon ce que touche le travail (paires de tronçons, lancement du jeu,
web, lint des fichiers modifiés), complet en fin de tâche (`just check`, porte
obligatoire pour cocher une tâche). Tests et clang-tidy en parallèle ; aucun test,
aucune règle ni vérification retirés. Règles écrites dans `AGENT.md` et le brief de
`MANAGER.md`. Hors périmètre : performance du jeu (C20), CI en ligne.

### C24 — Le socle des décors (plusieurs biomes)
Terminé le 2026-12-25 sur la branche de travail, sans nouvelle version.
La seed détermine la suite des décors, y compris dans le défi du jour. Le
passage en vol mélange les ambiances pendant environ 3 s. Les modèles et la
musique suivent les décors courant et suivant. Les pistes de départ se
choisissent dans les données. Le décor `essai` permet de vérifier le passage et
les hélicoptères mobiles sans les ajouter aux parties normales. Voir
[le guide des biomes](GUIDE-BIOMES.md) et [la fiche C24](chantiers/C24-socle-decors.md)
pour les mesures et les limites de validation sur téléphone.
Les décors ont chacun leur chantier, dans l’ordre C38, C39, C40 et C41.

### C25 — Power-ups et objets rares
Séparé de C11 le 2026-12-12 (demande de l'utilisateur). **Propositions du chef de
projet, à revérifier avec l'utilisateur à la planification** : un style commun (objet
coloré dans une bulle ou un anneau lumineux, ≈ 10 m, qui tourne) ; durée qui repart à
zéro si on reprend le même ; plusieurs bonus différents actifs à la fois ; environ un
bonus toutes les 20 à 30 s de vol, jamais juste avant un passage difficile.

| Bonus | Modèle | Effet | Durée (niveau 1 → 6) |
|---|---|---|---|
| Postcombustion | tuyère et flamme, orange | monte au-dessus de tout, vole seul, pièces en altitude, invulnérable ; les jets (C10) décrochent | 6 → 12 s |
| Aimant | aimant en U, rouge et blanc | attire les pièces des trois couloirs | 10 → 20 s |
| Score ×2 | un « 2 » en volume, violet | double les points | 10 → 20 s |
| Super-saut | flèche vers le haut à ailettes, vert | sauts plus hauts, toits accessibles | 10 → 20 s |
| Bouclier | écu ou bulle, bleu | absorbe un choc (heurt ou crash) ; un heurt absorbé n'appelle pas les jets | 1 choc, au plus 15 → 30 s |

Les durées ci-dessus sont celles de C25 à sa clôture. C43 les a remplacées
par les [durées du Hangar](chantiers/C43-ameliorations.md#3-prix-et-durées-des-cinq-bonus).
Objets rares : jeton de
relance (continuer après un crash), boîte surprise (pièces, jeton ou bonus). La
**postcombustion** demande des tours plafonnées sous son altitude ou un passage sans
obstacles (« Ce que C07 laisse à C11 », ci-dessus).

Points d'accroche laissés par C11 (relecture T6, 2026-12-12) :
- `rules::coin_pickup(state, settings)` est le seul endroit qui donne le volume et la valeur d'une prise : l'aimant élargit le volume, le ×2 double la valeur ;
- `world::captures` est commun aux règles et au validateur ;
- à faire pour l'aimant : noter dans `TakenCoins::Taking` qu'une pièce a été attirée, pour que la vue la fasse voler vers l'avion au lieu d'un pop sur place ;
- `anim::burst_spark` et `BurstRing` (moteur) servent aux effets.

---

### C26 — Identité et appareils (en ligne)
J6. Le joueur choisit son pseudo public à la création du compte.
**Réglages → Compte** permet ensuite de le changer et de gérer les
appareils. Chaque appareil a sa propre clé Ed25519. La clé privée ne quitte
jamais l'appareil. Un code à six chiffres identifie la demande de liaison
pendant trois minutes. Un appareil déjà lié l'approuve par une demande signée.
On peut retirer un appareil perdu ou récupérer le compte avec le pseudo
actuel et un code de secours à huit chiffres, sans e-mail ni mot de passe.
Voir le [guide](EN-LIGNE.md).

### C27 — Serveur du jeu
J6. Un service Go et un fichier SQLite en mode WAL. Les requêtes utilisent
un défi à usage unique. Voir le [protocole et les consignes d'exploitation](../server/README.md).
L'hébergement public et la politique de conservation des copies restent à décider.

### C28 — Synchronisation de la sauvegarde
J6. Fusion du profil complet selon les quatre règles de C30 (décision 9).
Les réglages restent locaux. Deux achats hors ligne sont conservés même si
leur total dépasse le solde. Les prochains gains couvrent l'écart avant
que de nouvelles pièces soient disponibles.

### C29 — Classement en ligne
J6. Le trophée de l'accueil ouvre le classement sans passer par un sous-menu.
Les dix premiers sont publics. Le joueur connecté voit aussi son rang.
Chaque appareil signe ses résultats. Le serveur compare les points, la
distance, le temps de vol et le multiplicateur. Il conserve le meilleur
résultat accepté par compte. Une triche plausible reste possible. Le
serveur ne rejoue pas les parties.

### C30 — Stockage et sauvegarde
Séparé de C20 à la demande de l'utilisateur (2026-12-14). Stockage sur l'appareil
(fichier en natif, `localStorage` sur le web), module de sauvegarde (documents JSON
versionnés `settings` et `profile`, intégrité, secours, migrations, fusion simple prête
pour la synchronisation de J6), cycle de vie de l'app (pause, son et sauvegarde au
passage en arrière-plan). Le jeu reste 100 % local. Premier client : C14.

### C31 — Missions et défi du jour
Sorti de C14 à la demande de l'utilisateur (2026-12-14). Missions (par séries de 3),
multiplicateur permanent gagné en accomplissant des séries, défi du jour (seed du jour,
voir « Monde du jour » en §7), écran « Missions » (bouton prévu sur l'écran titre par
C13). S'appuie sur les statistiques et le profil de C14.

### C32 — Réglages : qualité et volumes
Demandé par l'utilisateur le 2026-12-16. Dans l'écran Réglages : choix de la qualité
graphique (Auto, Haut, Moyen, Bas ; Auto = le comportement de C20) et curseurs à
6 niveaux pour la musique et les effets à la place des interrupteurs, le tout
sauvegardé (anciens réglages repris). Avant C15.

### C33 — Nouveaux appareils
Demandé par l'utilisateur le 2026-12-16, séparé de C15. D'autres avions et d'autres
engins volants (pas seulement des avions), tous inventés, chacun avec ses livrées,
vendus dans la boutique de C15 ; même boîte de collision que l'avion actuel pour rester
juste ; modèles faits dans l'atelier C22. Juste après C15.

### C34 — Publication web et sortie 1.0
Sur envoi d'une étiquette de version, GitHub Actions publie le jeu sur
**GitHub Pages** sous `/Gregoire2Tours/`. L'application est installable et
peut revenir à une version précédente. À la demande de l’utilisateur (2026-12-26),
les releases incluent aussi un ZIP web pour `/greg2/`, le serveur Linux
x86-64 et ARM64 et son script d'installation systemd. L’utilisateur gère
l'hébergement. Voir le [guide](PUBLIER.md).

### C35 — Application Android native
Demandé par l'utilisateur le 2026-12-17 : un **APK natif** (le moteur C++ compilé pour
Android, sans navigateur). Une **appli emballant le site (TWA) est refusée** par
l'utilisateur (performances). Un agent a déjà réussi un APK natif qui marche, hors de ce
dépôt : point de départ à retrouver. Les signatures et le Play Store viennent plus
tard. **Construit seulement par GitHub Actions** (sur étiquette, Release GitHub avec
l'APK), rien d'Android sur l'ordinateur de l'utilisateur (2026-12-19). À prévoir : assets lus dans l'APK, tactile, son, pause et reprise de l'appli,
zones sûres (C21), sauvegarde (C30), construction de l'APK par GitHub Actions.

### C36 — Version ordinateur
Demandé par l'utilisateur le 2026-12-17 (objectif, après C35). Données copiées dans
l'exécutable (choix de l'utilisateur, 2026-12-19), `.app` macOS, puis Windows et
Linux ; archives construites par GitHub Actions et attachées à la Release. Signatures
plus tard.

### C37 — Célébrations des réussites
Demandé par l'utilisateur le 2026-12-19, à la clôture de C31. Des **animations** quand
le joueur réussit quelque chose : mission accomplie (bandeau en vol), série terminée
(nouveau multiplicateur), défi du jour réussi, écran de fin de partie, nouveau meilleur
score, etc. Mouvements, éclats, sons courts, en restant lisible et sans gêner le vol.
S'appuie sur les effets (C18), l'audio (C17), l'écran de fin et le record (C14) et les
missions (C31). Liste exacte des moments à animer à fixer en planifiant.

### C42 — Tutoriel du premier vol
Au début de la toute première partie, montrer le geste à faire devant quelques
obstacles simples. Le vol ralentit puis s’arrête si nécessaire pour attendre
le bon geste. Le tutoriel dure 30 secondes au maximum et ne revient jamais.

### C43 — Achat des améliorations des power-ups
Le joueur dépense ses pièces dans **Hangar → Bonus** pour améliorer chacun
des cinq bonus du niveau 2 au niveau 6. Le niveau est sauvegardé par bonus
et vaut pour tous les avions. Les durées de départ sont doublées. Les cinq
achats ajoutent respectivement 2, 4, 6, 8 et 10 secondes.

### C45 à C49 — Bonus et collection

L’utilisateur demande cinq chantiers le 26/12/2026. Il valide la grille de
l'accueil et les durées de C45. Les prix actuels sont conservés.
C47, C46 et C48 sont terminés. Les deux collections de C48 restent dans
la galerie en attendant le système de boîtes de C49.

- [C45](chantiers/C45-bonus.md) — Ouvrir les améliorations en un geste
  depuis l'accueil et réduire les gains de durée de la postcombustion (jetpack).
- [C46](chantiers/C46-tapis.md) — Acheter des Hoverboards à l'avance ou en vol
  et les déployer les uns après les autres pour se protéger d'un accident.
- [C47](chantiers/C47-depart.md) — Acheter le score ×2, la postcombustion
  ou les deux en pleine partie, pendant les premières secondes de vol.
- [C48](chantiers/C48-flotte.md) — Huit appareils et 33 livrées dans
  « Skins ». Les 17 livrées d’origine conservent leurs identifiants et prix.
- [C49](chantiers/C49-boites.md) — Ramasser des objets au fil des vols pour
  ouvrir des boîtes et obtenir des livrées exclusives. Dès leur lancement,
  les boîtes seront le seul moyen de débloquer de nouveaux Brainrot, avec
  une rareté supérieure à celle des livrées. Les joueurs gardent leurs achats.

### C50 et C51 — Finitions

- [C50](chantiers/C50-jauges-bonus.md) — Les jauges s’affichent pleines à la
  prise et au renouvellement. Le disque se vide en proportion du temps écoulé.
  Le bandeau de mission laisse les jauges dégagées en portrait.
- [C51](chantiers/C51-transitions-mondes.md) — Les 42 liaisons entre les
  sept mondes ont leur propre tracé. L’avion traverse une grotte, survole
  un viaduc ou longe un quai avant de rejoindre la nouvelle piste.
  Les commandes restent actives pendant toute la traversée.

### C52 — Heurts latéraux contre les toits

Le validateur applique désormais la même marge que la simulation à
l'approche des rampes. Les six raccords et la graine 21 passent avec
les cinq décors d'origine. Voir la [fiche C52](chantiers/C52-collisions-toits.md).

### C53 — Skins 3D « Brainrot italien »

La [fiche C53](chantiers/C53-brainrot-italien.md) décrit les cinq personnages
jouables, leurs mouvements et leur achat dans « Skins ». Les quatre appareils
et leurs livrées restent disponibles. Les cinq personnages de la 0.41.0
coûtent 5 000 pièces chacun. Les retouches visuelles relèvent de C56.

### C54 et C55 — Mons et Bruxelles

Les deux villes sont jouables depuis la 0.40.0, en partie ordinaire
et dans le défi du jour. Les [modèles de vol](MONS-BRUXELLES.md) reprennent
les repères de la galerie.

- [Mons](chantiers/C54-mons.md) — Passer sous un portique près de la gare,
  puis gagner les toits pour découvrir la cour de la Polytech et la cité Houzeau.
- [Bruxelles](chantiers/C55-bruxelles.md) — Longer les rails à Flagey,
  contourner les kiosques et retrouver les allées du Solbosch et les façades
  dorées de la Grand-Place.

### C56 — Brainrot, finitions, Brr Brr Patapim et Ballerina Cappuccina

Avec [C56](chantiers/C56-finitions-brainrot.md), Brr Brr Patapim et Ballerina
Cappuccina rejoignent les cinq premiers personnages. Chacun a ses mouvements
en vol et sur le Hoverboard. Les surfaces qui scintillaient sur le dessus
et le moteur de Bombardino Crocodilo ont été corrigées. Les sept personnages
coûtent 5 000 pièces chacun jusqu’à l’arrivée des boîtes de C49.

### C57 — Reprendre le record invité à la création du compte

[C57](chantiers/C57-record-invite.md) conserve le meilleur vol admissible
joué en invité sur cet appareil. Après création confirmée et rattachement
du profil, le jeu envoie le résultat au serveur et actualise le classement
sans exiger une nouvelle partie. Les anciens records incomplets restent
personnels. Voir le [guide du classement](EN-LIGNE.md#5-consulter-le-classement).

### C58 — Revoir le tutoriel du premier vol

La [fiche C58](chantiers/C58-revision-tutoriel.md) prévoit de revoir la
lisibilité des consignes, le rythme des quatre gestes et la reprise du vol.
Commencer par observer la séquence actuelle. Le chantier reste en brouillon.

### C59 — Optimiser les performances en jeu et le chargement

[C59](chantiers/C59-performances.md) reprend les mesures de C20 avec les
sept personnages et les sept décors. Repérer les saccades en vol, dans
« Skins » et au changement de monde, puis mesurer les gains sur les mêmes
parcours. Comparer les résultats avant et après l’extension de la flotte.

### C60 — Hauteur des sauts sur les rampes à grande vitesse

Sur une rampe, plus l’avion va vite, plus le saut semble haut, jusqu’à
atteindre une hauteur excessive à grande vitesse. Pour le vérifier, sauter
au même point de la rampe à plusieurs vitesses, sans bonus, et comparer
la hauteur au-dessus de la piste avec celle d’un saut sur le plat.

### C61 — Apparition d’eau entre les gratte-ciel des cimes

Une surface d’eau turquoise apparaît sous les obstacles, entre les
gratte-ciel, alors que le plancher des cimes devrait rester invisible.
L’eau est visible sur l’écran de fin de partie. Vérifier si elle apparaît
déjà pendant le vol.

## 5. Jalons

| Jalon | Résultat attendu | Chantiers (ou parties) |
|---|---|---|
| **J1 — Prototype gris jouable** | On vole sur les 3 couloirs (saut, baissé), on esquive des cubes, on s'écrase, on voit la distance. Animations déjà fluides. | C01, C02 (base), C22, C03, C04, C21, C05, C06, C07 (base), C19 (base) |
| **J2 — Le monde** | Génération par segments, plusieurs obstacles, difficulté, premier biome habillé | C07, C08, C09, C16 (1 biome) |
| **J3 — La poursuite** | Chasseur, pièces, premiers power-ups, effets | C10, C11, C25, C18, C17 (base) |
| **J4 — Le jeu complet** | Interface, menus, HUD, progression, sauvegarde | C12, C13, C30, C14, C20 |
| **J5 — Contenu** | Boutique, avions et livrées, missions, autres biomes | C32, C15, C33, C31, C37, C24 (socle des décors), C38, C39, C40, C41 (décors), C42 (tutoriel), C43 (améliorations des power-ups) |
| **Sortie 1.0** (insérée pendant J5, 2026-12-17) | Le jeu publié : site mis à jour automatiquement et installable, APK Android natif, puis version ordinateur | C34, C35, C36 |
| **J6 — En ligne** | Compte sans e-mail (clés par appareil), sauvegarde synchronisée, classement | C27, C26, C28, C29 |
| **J7 — Bonus et collection** | Choisir ses aides en vol, personnaliser ses appareils et gagner des livrées | C45 → C47 → C46 → C48 → C49 |

**Point au 27/12/2026.** J1 à J6 terminés. [C45](chantiers/C45-bonus.md),
[C47](chantiers/C47-depart.md) et [C46](chantiers/C46-tapis.md) sont terminés.
La [version 0.40.0](https://github.com/theking90000/Gregoire2Tours/releases/tag/v0.40.0)
réunit [C52](chantiers/C52-collisions-toits.md), [C54](chantiers/C54-mons.md)
et [C55](chantiers/C55-bruxelles.md), terminés hors de la séquence de J7.
Sept décors participent au vol ordinaire et au défi du jour.

La [version 0.41.0](https://github.com/theking90000/Gregoire2Tours/releases/tag/v0.41.0)
livre les cinq personnages de [C53](chantiers/C53-brainrot-italien.md).

La [version 0.42.0](https://github.com/theking90000/Gregoire2Tours/releases/tag/v0.42.0)
réunit la reprise du record invité [C57](chantiers/C57-record-invite.md)
et la correction des jauges [C50](chantiers/C50-jauges-bonus.md).

La [version 0.43.0](https://github.com/theking90000/Gregoire2Tours/releases/tag/v0.43.0)
livre les deux nouveaux personnages et les animations de [C56](chantiers/C56-finitions-brainrot.md).
Les mesures de fluidité sur téléphone physique restent à faire dans [C59](chantiers/C59-performances.md).

La [version 0.44.0](https://github.com/theking90000/Gregoire2Tours/releases/tag/v0.44.0)
livre les transitions de [C51](chantiers/C51-transitions-mondes.md).
Le contrôle sur téléphone physique des raccords au jetpack et de la
première esquive est repris dans [C59](chantiers/C59-performances.md).

La [version 0.45.0](https://github.com/theking90000/Gregoire2Tours/releases/tag/v0.45.0)
livre la flotte de [C48](chantiers/C48-flotte.md) avec huit appareils
et 33 livrées. Les 17 livrées d’origine conservent leurs identifiants
et leurs prix.

### Chantiers en cours

Aucun chantier actif.
Les 33 livrées et les sept personnages occupent les 352 emplacements
graphiques dans le test de chargement maximal. La suite recommandée est
[C59](chantiers/C59-performances.md) pour mesurer la fluidité sur téléphone
et préparer la place nécessaire aux seize livrées de C49.

### Versions proposées après la 0.45.0

| Version cible | Contenu | Condition de livraison |
|---|---|---|
| 0.46.0 | **Collection** — C49, objets à ramasser, boîtes et Brainrot rares | Vérifier le budget graphique, les déblocages sans doublon, la synchronisation et la conservation des sept Brainrot déjà achetés. |

Ce calendrier reste indicatif. [C58](chantiers/C58-revision-tutoriel.md)
reste en brouillon à la demande de l’utilisateur. [C59](chantiers/C59-performances.md)
comparera les versions 0.43.0, 0.44.0 et 0.45.0. Chaque fusion et chaque
publication attendent l’accord de l’utilisateur.

**Ordre validé pour J7** — C45 → C47 → C46 → C48 → C49.
La date de la 1.0 reste ouverte.

### Historique des jalons

J1 terminé le 2026-12-09 (C19 était le dernier chantier). J2 terminé le 2026-12-11
(ordre suivi : C08 → C09 → C16, biome des cimes). Jalon courant : **J3** ; ordre
validé par l'utilisateur le 2026-12-11 : C10 → C11 → C18 → C17 ; C11 scindé le
2026-12-12 (pièces en C11, power-ups en C25). Suite fixée par l'utilisateur le
2026-12-13 : **C18 → C25 → C17** (C12 et C13, de J4, ont été faits entre-temps). J3 terminé le 2026-12-14 (C17
était le dernier chantier ; version 0.20.0). Jalon suivant : **J4** (reste C30, C14, C20 ; C30 séparé de C20 le 2026-12-14). C30 terminé le 2026-12-14 (sans nouvelle version) ; C14 terminé le 2026-12-15 (version 0.21.0) ; C20 terminé le 2026-12-15 (version 0.22.0) : **J4 terminé**. Jalon suivant : **J5** (ordre à fixer avec l'utilisateur ; C32, demandé le 2026-12-16, passe en premier). C32 terminé le 2026-12-16 (version 0.23.0). C15 terminé le 2026-12-17 (version 0.24.0) ; suite prévue : **C33** (nouveaux appareils) ; ordre de C31 et C24 à fixer. Le 2026-12-19, l'utilisateur fait passer **C34** (publication) avant C33. C34 terminé le 2026-12-19 (version 0.25.0, premier site publié sur GitHub Pages) ; suite : C33 ou C35, à choisir. C35 terminé le 2026-12-19 (version 0.26.0, première Release GitHub avec l'APK ; pas encore essayé sur un téléphone). C36 terminé le 2026-12-19 (version 0.27.0) : **jalon « Sortie 1.0 » terminé** (le numéro 1.0.0 reste à décider avec l'utilisateur). Suite : C33, C31, C24 (J5). C33 terminé le 2026-12-19 (version 0.28.0) ; reste de J5 : C31, C24. C31 terminé le 2026-12-19 (version 0.29.0) ; C37 (célébrations des réussites) ajouté à J5 à la demande de l'utilisateur ; reste de J5 : C37, C24. C37 terminé le 2026-12-19 (version 0.30.0). Le 2026-12-19, l'utilisateur fait écrire un chantier par décor : reste de J5 : **C24** (socle) puis C38 → C39 → C40 → C41 (ordre validé par l'utilisateur le 2026-12-19 ; fiche C24 validée, fiches des décors à valider au moment de les lancer).

Le 2026-12-25, C24 est intégré à `main` et C38 est terminé (version 0.31.0).
Le même jour, C39 est terminé en version 0.32.0. Les parties ordinaires et
les défis du jour alternent entre les cimes, la ville portuaire et la campagne.
C41 ajoute la côte à ces deux modes de jeu pendant la pause de C40. Voir le
[guide des biomes](GUIDE-BIOMES.md#repartir-du-port).

Le 2026-12-25, ajout du brouillon C42 à la demande du propriétaire.

Le 2026-12-25, le propriétaire valide la fin de C40 en une passe. La version
0.33.0 réunit le canyon et la côte. Les cinq décors sont jouables en partie
ordinaire et en défi du jour. Tous les décors prévus pour J5 sont terminés.

Le 2026-12-25, ajout de C43 à la demande du propriétaire. Il reprend l’achat
des niveaux laissé en attente dans C25.

Le 2026-12-25, le propriétaire valide et lance C42 en une passe, avant C43.
C42 est terminé en version 0.34.0. Il reste à planifier C43 pour J5.

Le 2026-12-25, rédaction du brouillon C43. Dernier chantier de J5, il attend
la validation de l'accès depuis le Hangar, des prix et des règles d'achat.
L'accueil garde la place du futur classement (C29).

Le 2026-12-25, le propriétaire valide l'onglet « Bonus » du Hangar et les
prix de C43. Il demande de doubler les durées du niveau 1. La progression
des gains de +2 à +10 s reste à confirmer avant la maquette.

Le 2026-12-25, le propriétaire valide les gains de +2, +4, +6, +8 puis
+10 s et lance C43 en une passe, maquette comprise, sans pause.

Le 2026-12-25, **C43 et J5 terminés** en version 0.35.0. Achats et durées
vérifiés en natif et parcours d'achat essayé en WebGL2. Les échecs antérieurs
de vitesse et de placement restent à traiter (§7). J6 n'est pas lancé.

Le 2026-12-25, le propriétaire lance [C44](chantiers/C44-stabilisation.md)
pour la 0.35.1 avant J6. Les placements et le suivi des rampes sont
corrigés. La vitesse et la difficulté restent inchangées. Le travail de stabilisation est terminé sans publication ni étiquette.

Le 2026-12-25, l’utilisateur lance **J6** en autonomie, dans l'ordre C27 → C26 →
C28 → C29. Un seul chantier à la fois. Tests ciblés, sans partie manuelle
ni grande campagne combinatoire. Envoyer chaque étape sur `main` sans
étiquette. Aucun changement de version, aucune publication ni mise en ligne.
Les essais en jeu sont réservés à l’utilisateur.

Le 2026-12-26, **J6 terminé** sur `main`, sans nouvelle version ni
déploiement. Le serveur local, les comptes par appareil, la synchronisation
et le classement sont décrits dans le [guide d'essai](EN-LIGNE.md).
Le jeu reste hors ligne par défaut. Vérifications ciblées sur Fedora,
échanges avec un serveur temporaire, compilations natives avec et sans
service et compilations web WebGL2 et WebGPU. Aucun essai de jeu manuel,
sur téléphone physique ou sur un hébergement public.

Le 2026-12-26, l’utilisateur demande de préparer la **0.36.0** avec J6 et les
correctifs de C44 initialement prévus pour la 0.35.1. Après les corrections
des rampes et escaliers et l'ajout des fichiers d'hébergement, la 0.36.0
est publiée le même jour. Le site et le classement public répondent.

Le 2026-12-26, rédaction des cinq brouillons C45 à C49. L’utilisateur confirme
les essais sur téléphone et la synchronisation. Il valide l'ordre
C45 → C47 → C46 → C48 → C49 et demande de ne lancer aucun chantier pour l'instant.

Le 2026-12-26, l’utilisateur lance [C45](chantiers/C45-bonus.md). Il valide
le raccourci près du Hangar et les durées de postcombustion
de 12, 14, 16, 18, 20 et 22 s. Il autorise la maquette après les contrôles
de T1. Les prix restent à confirmer avant T3.

Le 2026-12-26, après la première maquette de C45, l’utilisateur demande de
nommer le raccourci « Améliorations » et de centrer verticalement les
libellés des quatre icônes de l'accueil. Il valide ensuite la grille de
quatre boutons identiques sur deux rangées et lance l'intégration.
Les achats gardent les prix de C43.

Le 2026-12-26, l’utilisateur demande deux finitions distinctes de C45.
Les fiches C50 et C51 restent en brouillon, sans date de lancement
ni place imposée dans l'ordre de J7.

Le 2026-12-26, l’utilisateur clôture C45 en **0.37.0**. « Skins » ouvre les
appareils et « Améliorations » ouvre les bonus. Le contrôle complet
échoue sur des heurts déjà observés avant C45. L’utilisateur demande de les
traiter séparément dans [C52](chantiers/C52-collisions-toits.md),
qui reste en brouillon. L'ordre de J7 est inchangé.

Le 2026-12-26, l’utilisateur lance [C47](chantiers/C47-depart.md). T1 compare
le prix du jetpack aux pièces accessibles en altitude et vérifie les
limites du classement avec les deux bonus au départ.

Le 2026-12-26, l’utilisateur valide les prix et les modes de C47. Après la première maquette, il
précise que l'accueil et « Rejouer » doivent rester inchangés. Les deux
offres apparaissent en bas à droite une fois la partie lancée. La nouvelle
maquette essaie une durée de 8 secondes dans la plage demandée de 5 à 10 s.

Le 2026-12-26, l’utilisateur valide la maquette en vol et demande de retirer
la barre du solde et du temps restant. Les boutons clignotent en fin
d'offre et restent grisés si les pièces manquent. Il revient sur la
restriction de classement initiale. Un achat laisse le score admissible
au classement public selon les règles de C29.

Le 2026-12-26, l’utilisateur clôture C47 en **0.38.0**. Les seize vols de
contrôle avec et sans achat sont acceptés par le serveur local. Les heurts
qui bloquent le contrôle complet restent suivis séparément dans [C52](chantiers/C52-collisions-toits.md).

Le 2026-12-26, l’utilisateur lance [C46](chantiers/C46-tapis.md). Il demande des
propositions visuelles avant de choisir le premier support et les règles de jeu.

Le 2026-12-26, l’utilisateur demande des supports plus petits et plus proches de
l'univers du jeu pour C46. Six modèles sont à l'essai dans la galerie locale.
À sa demande, [publication de la 0.38.0](https://github.com/theking90000/Gregoire2Tours/actions/runs/51987607350)
sur le commit de clôture de C47. Les essais de C46 restent hors de cette version.

Le 2026-12-26, l’utilisateur juge la posture de C46 encore peu crédible et demande
de poursuivre en autonomie. Les commandes et la protection sont mises à
l'essai avec le tapis brodé. Les six supports restent à l'étude pour les skins.

Le 26/12/2026, premier essai jouable de C46. Le joueur choisit quand
déployer son tapis. Il protège pendant 15 s contre une fin de partie.
Un premier heurt léger déclenche toujours la poursuite si le joueur
n'a pas de bouclier. Le bouclier ramassé en vol reste prioritaire.

Le 26/12/2026, l’utilisateur demande plusieurs déploiements par vol, un stock
achetable et l'achat au moment du geste si le stock est vide. Le tarif
proposé est de 50 pièces par Hoverboard dans les deux cas. L’utilisateur choisit
« Hoverboard » pour le nom affiché en jeu et retire l’indication E en vol.

Le 26/12/2026, l’utilisateur clôture C46 avec la version **0.39.0**. Le premier
vol enseigne le double tap avec un essai gratuit. En partie, la jauge et
le décompte apparaissent uniquement pendant la protection. L’utilisateur demande
de suspendre la suite de J7 jusqu'à son feu vert pour C48.

Le 26/12/2026, [mise en ligne de la 0.39.0](https://github.com/theking90000/Gregoire2Tours/actions/runs/52008580591)
sur `4bbd06c`. La compilation Linux nécessite un correctif de compatibilité
avec Clang 19 après l’étiquette. Les règles du tutoriel et le serveur
restent inchangés.

Le 26/12/2026, intégration de `mons-bruxelles` dans `main` par avance
rapide jusqu'à `dcba0b2`. L’utilisateur valide la clôture de C52, C54 et C55
et la publication commune **0.40.0 — Mons et Bruxelles** sur le site
et GitHub. Les six raccords et la graine 21 de C52 passent avec les
cinq décors d’origine. Le contrôle des sept décors couvre 213 tronçons,
45 369 raccords et 2 000 parcours sans blocage.

Le 26/12/2026, l’utilisateur autorise l’intégration de `main` à `abd6277` dans
`brainrot-3d` pour essayer ensemble C53, le Hoverboard et les sept décors.
La version publiée reste la 0.40.0.

Le 26/12/2026, l’utilisateur valide la fusion de `brainrot-3d` sur `main`
(`a27713e`) et demande de publier **0.41.0 — Brainrot italien** en l’état.
Il juge les animations insuffisantes. Le chantier distinct C56 reprend les
finitions des cinq personnages et l’ajout de Brr Brr Patapim.
L’utilisateur demande aussi de traiter le z-fighting de Bombardino dans C56 et
de faire des Brainrot des récompenses rares exclusives aux boîtes de C49.

Le 26/12/2026, l’utilisateur donne la priorité à C57 après le signalement d’un
joueur dont le record aurait pu atteindre le podium avant son inscription.
Le correctif est à préparer avant les finitions de C56 et la suite de J7.

Le 27/12/2026, l’utilisateur demande le lancement parallèle de C57, C50 et C56
dans trois chats Codex avec des worktrees distincts. Les fusions se feront
sur demande dans le chat principal.

Le 27/12/2026, C57 et C50 sont validés et intégrés sur `main` sans publication.
C56 reprend après T3 sur sa branche avec les mouvements de Chimpanzini,
Lirili et Bombardino, les finitions des cinq personnages et la maquette
du sixième. La prochaine pause précède T7.

Le 27/12/2026, Ballerina Cappuccina rejoint Brr Brr Patapim dans le
périmètre de C56. C58 est demandé pour revoir le tutoriel ultérieurement.
La publication **0.42.0 — Record invité et jauges de bonus** est autorisée
pour C57 et C50 uniquement.

Le 27/12/2026, reprise de C56 après validation des deux maquettes, de la
capacité de 352 maillages et du prix de 5 000 pièces par personnage.
Lancement parallèle de C48 et C51 dans deux chats dédiés. L’utilisateur
demande d’avancer au maximum en autonomie sur les worktrees.
Les versions 0.43.0 à 0.46.0 sont proposées.

Le 27/12/2026, ajout du chantier C59 en brouillon pour mesurer et améliorer
les performances. La cible proposée est la version de la nouvelle flotte.

Le 27/12/2026, intégration de C56 et publication de la 0.43.0 demandées.
C51 reprend la transition entre deux pistes d’orientations différentes.
C48 et C51 restent sur leurs branches.

Le 27/12/2026, après validation des traversées de la V5, l’utilisateur
demande l’intégration de C51 et la publication de la 0.44.0. Les visuels
de C48 restent à examiner avant toute fusion.

Le 27/12/2026, validation de la flotte et intégration de C48 sur `main`.
Les mesures sur téléphone physique sont reprises dans C59. Le second
site sous `/greg2/` a rejoint la 0.44.0. Sa mise à jour après chaque
publication est décrite dans [PUBLIER.md](PUBLIER.md).

Le 27/12/2026, publication de la 0.45.0 demandée pour la flotte de C48,
avec mise à jour du second site après la CI. C59 reste en brouillon.

Ordre suivi dans J1 : **C04** (il apporte aussi la bibliothèque
mathématique dont tout le reste a besoin) → C03 → C21 → C02 → C22 → C01 → C05 → C06 → C07 (base)
→ C19 (base). Les biomes (C16) attendent J2 : on habille le monde une fois qu'on sait
que le jeu est agréable à jouer.

---

## 6. Biomes candidats (choix à faire)

| Biome | Obstacles typiques | Intérêt |
|---|---|---|
| **Ville portuaire** (jouable depuis la 0.31.0) | grues portuaires, ponts, conteneurs, cheminées de cargo | deux hauteurs de vol entre les quais et les toits |
| **Campagne et éoliennes** (jouable depuis la 0.32.0) | mâts d’éoliennes, pylônes, lignes électriques, silos, montgolfières mobiles | rangées espacées, vol au-dessus des champs et des granges |
| **Canyon désertique** (jouable depuis la 0.33.0) | arches rocheuses, couloirs étroits, montgolfières | sensation de vitesse, peu d'objets à modéliser |
| Vallée alpine | téléphériques (câbles mobiles), sapins, barrages, ponts | contraste neige / ciel |
| **Côte et falaises** (jouable depuis la 0.33.0) | phares, ponts suspendus, voiliers, mouettes | couleurs vives |
| [Mons](chantiers/C54-mons.md) (jouable depuis la 0.40.0) | portiques ferroviaires, rampes, halles | du niveau des quais aux toits de brique, le beffroi en repère |
| [Bruxelles](chantiers/C55-bruxelles.md) (jouable depuis la 0.40.0) | kiosques, supports de caténaire | changements de voie entre les rues étroites et les espaces ouverts d’Ixelles et de l’ULB |
| Zone industrielle | cheminées, fumées, passerelles, tuyauteries | ambiance, obstacles en hauteur |
| Jungle et cascades | ponts de lianes, arbres géants, rochers | végétation dense |
| Ville néon (nuit) | dirigeables lumineux, enseignes, monorails | éclairage spectaculaire, plus cher en rendu |
| Mer de nuages / orage | autres avions, éclairs, cumulus | biome de transition ou bonus |

~~Recommandation : commencer par la **ville portuaire**~~ (remplacé le 2026-12-07) :
**premier monde : « les cimes »**, au-dessus des toits d'une ville de gratte-ciel, sans
rue (choisi par l'utilisateur, voir [C07](chantiers/C07-monde.md)). Ensuite : ville
portuaire, campagne, côte et canyon.

---

## 7. Idées et dettes

À trier lors de la planification des chantiers concernés.

- **Heurts latéraux contre des toits en 0.36.0** (26/12/2026). Au début
  de [C45](chantiers/C45-bonus.md), avec le même code de jeu que `v0.36.0`,
  les 177 tronçons passent seuls. À 275 m/s, la relecture des trajectoires
  touche le flanc d'un toit sur 6 des 31 329 raccords testés, aux cimes,
  au port, à la campagne et dans le canyon. Même constat sur 1 des 100
  parcours. La graine 21 reproduisait ce contact à 33 888,7 m.
  Ces cas bloquaient `just check` avant l'intégration du correctif de
  [C52](chantiers/C52-collisions-toits.md) sur `main`.
- **Contrôles de vitesse et de placement** (25/12/2026). Traités dans
  [C44](chantiers/C44-stabilisation.md). Le réglage de `0a944b4` est conservé.
  Les 2 000 départs de trois minutes passaient sans blocage à la clôture de C44.
- **Missions propres à un décor** (renvoyées par C31 à C24, 2026-12-19) : « Traversez
  le port », etc., quand il y aura au moins deux décors.
- **Fêter les achats du hangar** (écarté de C37, 2026-12-19) : une animation quand on
  achète un avion ou une livrée.
- **Livrées gagnées par les missions** (écartées de C31 par l'utilisateur, 2026-12-19) :
  des livrées exclusives, débloquées en finissant certaines séries de missions plutôt
  qu'achetées. Demande des modèles et touche au hangar (C15, C33) : un chantier à part.
- **Parties longues bloquées dans world-check** (vu pendant C15 T1, 2026-12-16) :
  `world-check --seeds 100 --seconds 300` trouve 31 seeds bloquées, 98 à 420 s ;
  d'habitude seules les 180 premières secondes sont vérifiées. **Pas un problème**
  selon l'utilisateur (2026-12-16) : l'outil ne connaît pas tous les gestes d'un
  joueur humain. Gardé pour mémoire.
- **Son sous 30 ms : un fil dédié au son** (demande de l'utilisateur pendant C17,
  2026-12-14). C17 mélange en mode « poussé » depuis la boucle du jeu : la file doit
  couvrir 2 à 3 images, d'où ≈ 30-40 ms en natif et ≈ 50-70 ms visés sur le web.
  **Natif** : passer sokol_audio en mode rappel (callback) ; le mélangeur (déjà sans
  allocation ni attente) tourne sur le fil du périphérique par blocs de ≈ 256 trames,
  le jeu lui poste ses ordres par une file sans verrou (un producteur, un
  consommateur) ; ≈ 10-20 ms, indépendant des images lentes. **Web** : remplacer le
  ScriptProcessorNode par un **AudioWorklet** (blocs de 128 trames), soit avec des
  threads Wasm (en-têtes COOP/COEP à servir), soit avec une seconde instance du
  mélangeur dans le worklet pilotée par messages ; ≈ 30-50 ms réalistes (le navigateur
  et l'OS ajoutent leur part). Les écouteurs Bluetooth ajoutent 100-200 ms quoi qu'on
  fasse (réglage de calibration possible). À décider après l'écoute de C17 ; natif ≈
  une tâche, web → **C20**. **Traité par C20 T6 (2026-12-15)** : mode rappel partout,
  le mélangeur sur le fil du périphérique en natif, file sans
  verrou (`SpscQueue`, `audio::LiveMixer`) ; sur le web, le rappel de la page mélange
  lui-même (≈ 35-70 ms estimés) et un AudioWorklet sans COOP/COEP (seconde instance du
  mélangeur, `?audio=worklet`) est à l'essai, à adopter ou retirer après l'écoute
  (fiche C20, « Son (T6) »). En natif, les blocs de 256 trames (≈ 10-20 ms) faisaient
  grésiller CoreAudio : blocs de 1 024 (décision 14 de C20), ≈ 35-80 ms jusqu'au
  haut-parleur, comme avant ; la cible de 10-20 ms n'est pas tenue en natif.
  **Plus tard** (clôture de C20, 2026-12-15) : retrouver un délai court en natif
  demanderait plus de tampons, plus petits, dans le backend CoreAudio de sokol_audio
  (il n'en garde que deux) ; et décider du worklet après une écoute sur iPhone.

- **Interrupteur silencieux de l'iPhone et son du jeu** (relecture de C17, 2026-12-14) :
  WebAudio se tait quand l'iPhone est en mode silencieux, comme la plupart des jeux ;
  si l'utilisateur veut l'inverse, `navigator.audioSession.type = "playback"` (Safari
  16.4+) dans la coque web. À trancher à l'écoute sur iPhone → **C20**. **Tranché
  (C20, décision 6, validée le 2026-12-15)** : on garde le comportement actuel, le
  jeu se tait en mode silencieux ; rien à coder (C20 T6).

- **Baisse vers 54 images/s en enchaînant haut/bas sur téléphone** (mesurée par
  l'utilisateur à la fin de C18, 2026-12-13, WebGL2 en `http://` sur le réseau local) :
  `scr0 vv0 foc0`, la page ne bouge pas ; cause inconnue (jeu ou navigateur). Légère,
  pas bloquante. → **C20**. **Cause connue (C20 T2 et T2b, 2026-12-15)** : le toucher
  sur iOS, un bug de WebKit non corrigé (149578, 273336 ; les jeux natifs iOS le
  subissent aussi) ; ni le GPU, ni le son, ni le jeu ; aucun correctif côté page.
  **Accepté par l'utilisateur** (fiche C20, « Toucher sur iPhone »).

- **`just web` ne construit que WebGPU** (constaté le 2026-12-13, mesure sur téléphone
  de C18) : un téléphone sur le réseau local est en `http://`, donc sans WebGPU, et la
  page charge la version WebGL2, que `just web` ne construit ni ne surveille. Erreur
  Vite « Failed to resolve import ./generated/g2t-webgl2.mjs » si elle manque, version
  périmée sinon. Contournement : `just compile web-webgl2` avant (et après chaque
  changement). Correction : faire construire et surveiller aussi WebGL2 par `just web`,
  ou servir en HTTPS (C20). **Résolu par C20 T1 (2026-12-15)** : `just web` construit
  et surveille les deux versions ; `just web-https` sert en HTTPS (WebGPU sur téléphone).

- **Faire exploser aussi l'obstacle percuté** (demande de l'utilisateur en validant
  l'explosion de C18, 2026-12-13, « plus tard ») : au crash de face, l'objet touché
  (immeuble, grue, ballon…) explose ou se brise lui aussi, pas seulement l'avion.
  Réutilisera l'outil de particules et l'explosion de C18 (`view/particles.hpp`,
  `view/explosion.hpp`). Chantier à choisir (fin de C18, C25 ou J5).

- **Ne pas refaire les présentations à chaque partie** (remarque de l'utilisateur en
  planifiant C09, 2026-12-11) : un joueur qui joue beaucoup ne veut pas revoir
  l'arrivée de chaque obstacle cent fois. C09 garde un début court et laisse un
  réglage pour éteindre les présentations ; se souvenir des types déjà vus (et
  raccourcir le début pour un joueur confirmé) → **C14**.

- **Numéros de version et journal des nouveautés** (demande de l'utilisateur pendant
  C09, 2026-12-11). **Fait** le 2026-12-11 : règle de numérotation (§1, « Versions et
  journal des nouveautés »), [`CHANGELOG.md`](../CHANGELOG.md) reconstitué
  rétroactivement pour le joueur, étiquettes `v0.1.0` à `v0.12.0` posées sur les
  commits de clôture (locales). **Reste** : afficher le numéro dans le jeu (menu,
  écran « à propos »), injecté à la compilation par CMake → **C12/C13**.

- **Lecture d'un dossier sous Linux** (vu pendant C09, 2026-12-11) : le test
  `file loader: a directory cannot be read` échoue sous Linux : `fopen` ouvre un
  dossier et `ftell` rend une taille absurde. Sans effet sur le jeu (macOS et web) ;
  à corriger si on construit un jour sous Linux (vérifier que le chemin est un
  fichier avant de le lire). **Corrigé par C36** (2026-12-19) : `read_disk_file`
  refuse un dossier avant de l'ouvrir ; les tests ne tournent toujours pas sous
  Linux (le workflow « Ordinateur » ne construit que le jeu).
  Deuxième souci Linux (vérifié par le chef de projet) : sous GCC/libstdc++,
  AddressSanitizer signale un `alloc-dealloc-mismatch` dans le validateur
  (`stable_sort` de `Search::thin_out`, code de C07) : le compteur d'allocations des
  tests (`tests/support/allocations.cpp`) remplace `operator new` mais pas sa version
  `nothrow`. Défaut des tests, pas du jeu. Sous Linux, en attendant :
  `ASAN_OPTIONS=alloc_dealloc_mismatch=0` (329 tests passent).

- **Un calme vraiment toutes les N secondes** (vu pendant C09, 2026-12-11) :
  `calmEvery` compte depuis la fin du dernier tronçon calme jusqu'au moment du choix ;
  le rapport mesure donc jusqu'à 32 s en moyenne (36 s au pire) entre deux calmes avec
  `calmEvery` à 25 s. À régler en T7 de C09 si les parties le font sentir (baisser la
  valeur, ou compter jusqu'au tronçon calme suivant). **Traité en C09 (T7, première
  partie)** : un tronçon non calme n'est plus choisi s'il finirait après
  `calmEvery` ; il reste quelques secondes (le raccord et le premier écart du calme).

- **Difficulté estimée sensible au chemin du validateur** (vu pendant C09, T6 et
  T7) : l'estimation part du chemin le plus simple trouvé à 150 m/s, qui commence
  parfois par un saut inutile ou un changement de couloir de trop, et qui change avec
  le raccord au rythme le plus serré de la courbe. Une retouche de la courbe fait donc
  apparaître ou disparaître des alertes sans que le tronçon change
  (`skybridge-trial.mirror`, estimé 4 puis 3 pour 2 déclaré ; `under-three-times`).
  Piste : estimer sur le chemin le plus simple des deux vitesses, ou ignorer les
  manœuvres hors des rangées du tronçon (à décider avec l'utilisateur : change les
  mesures de tous les tronçons).

- **Lag au swipe sur iPhone** (remarque de l'utilisateur pendant C07, 2026-12-08) :
  sur iPhone, un swipe fait parfois lagger le jeu, jamais sur ordinateur. Pas sûr que
  ce soit le jeu : peut-être la page ou le canevas qui « essaie de bouger » (défilement,
  rebond, geste du navigateur) et fait sauter des images. Pistes : `touch-action`,
  `overscroll-behavior`, `preventDefault` sur les événements tactiles, mesurer les
  images/s pendant un swipe. Pour C03/C21 ou C19 (outils de debug), plus tard.
  **Traité en C19 (T3, 2026-12-09)** : le lag n'existe que dans l'app installée ;
  le compteur (`?perf=1`) montre des touchers reçus en moins de deux images, une page
  immobile, aucune perte de focus ni image perdue : le gel n'est pas expliqué par le
  jeu (composition iOS probable). Canvas ramené à la hauteur de l'écran dans l'app
  installée ; suite en C20.

- **Modèles à étoffer** (remarque de l'utilisateur à la fin de C22) : les premiers
  modèles sont un peu « faibles » ; les améliorer et en ajouter selon les besoins, avec
  l'atelier C22 (`docs/GUIDE-MODELES.md`) : obstacles de C08 (ponts, viaducs, câbles…),
  décor et biomes de C16. Prévoir une tâche « modèles » dans ces fiches.

- **Largeur des couloirs et angles de caméra** (remarque de l'utilisateur à la pause
  de C01, 2026-12-06) : les couloirs semblent trop larges en jeu ; les angles de la
  caméra sont à revoir. Largeur : `tools/assets/lanes.mjs` et
  `game/sim/include/g2t/sim/lanes.hpp` ensemble (un test vérifie qu'ils sont
  identiques), à rejuger dans la galerie et en jeu. Caméra : avec C05 (caméra qui
  suit). → Les deux sont traités en **C05** (fait : 46 m, caméra « runner »).

- **Manque de dynamisme** (remarque de l'utilisateur à la fin de C05, 2026-12-07) :
  le jeu manque un peu de vie. Deux pistes : la **vitesse au départ** paraît un peu
  lente (→ réglée avec les obstacles en C06 : 150 → 275 m/s, saut plus haut et plus
  franc ; suite en C09) ; l'avion devrait
  **« gigoter » en vol**, comme un coureur qui court : petits mouvements vivants et
  continus (roulis, tangage, légère houle, vibrations), par les outils d'`anim`,
  dans la vue seulement (la position de la simulation ne bouge pas). → **C18**
  (choix de l'utilisateur, 2026-12-07).

- **Pics de frame sur iPhone** (mesuré à la fin de C01, 2026-12-07) : 60 images/s en
  moyenne, mais la frame la plus lente de chaque relevé de 5 s atteint 44 à 50 ms
  (saccade possible). Cause inconnue : l'inspecteur Safari branché, le toucher
  (swipes) ou le navigateur lui-même. À départager en mesurant sans toucher l'écran
  puis en swipant, idéalement sans inspecteur (affichage à l'écran, C19). Le jeu
  tournait en WebGL2 parce que la page était servie en `http://` sur le réseau local :
  WebGPU exige un contexte sécurisé (HTTPS ou `localhost`). Pour mesurer WebGPU sur
  téléphone, servir en HTTPS (C20). Depuis C20 T1-T2 (2026-12-15) : `just web-https`
  pour WebGPU, rapport de partie `?perf=1` sans inspecteur (pires images datées,
  images avec doigt sur l'écran à part). **Cause connue (C20 T2b)** : le toucher sur
  iOS (bug de WebKit 149578 / 273336) ; hors toucher, 60 images/s ; accepté par
  l'utilisateur le 2026-12-15.

- **Courbure du monde** (idée de l'utilisateur pendant la planification de C07,
  2026-12-07, « pas de suite ») : le monde lointain s'incurve vers le bas, façon
  Animal Crossing ou Subway Surfers, pour voir loin sans tout dessiner et donner du
  relief à l'horizon. Se fait dans le shader (vue seulement, sans toucher la
  simulation). Candidats : C16 (ambiance) ou C20 (performance).
- **Captures d'écran du jeu par l'agent** (constaté en C07 T6, 2026-12-08 ; **fait en
  C19 T5, 2026-12-09** : `--screenshot=chemin --after=3`) : l'agent ne
  peut pas faire de capture de la fenêtre native (pas d'autorisation d'enregistrement
  d'écran) ; il vérifie le rendu par les statistiques du journal seulement. Piste : une
  option `--screenshot=chemin --after=3` qui lit l'image rendue (sokol) et l'écrit en
  PNG, ou une capture dans la coque web. Candidat : C19 (outils de réglage).
- Classement en ligne (bien plus tard) → devenu le chantier **C29**.
- Éditeur de segments (si l'écriture des segments en données devient pénible).
- **Monde du jour** (idée née de la conception de C07, 2026-12-07) : puisqu'une seed
  redonne le même monde (`--seed`), une seed commune à tous les joueurs chaque jour,
  pour comparer les scores sur le même parcours. Avec le classement en ligne, ou en
  local d'abord (C14).
- Replays (rendus possibles par la simulation déterministe).
- Manette et reconfiguration des touches (après C03).
- **Mode installé sur iPhone** (pour C20, tiré de la recherche faite pendant C21) :
  depuis iOS 26, tout site peut s'installer comme web app (« Ouvrir comme web app »).
  `display: standalone` dans le manifest ; `fullscreen` n'apporte rien de plus sur
  iPhone. `apple-mobile-web-app-status-bar-style: black-translucent` est déprécié
  (ingénieur WebKit, bug 317153) mais sert encore à passer sous la barre d'état,
  avec des régressions selon la version d'iOS (bug 301994 : 26.1 cassé, 26.2
  corrigé, de nouveau signalé en 26.5). À garder pour la compatibilité, sans
  construire le jeu autour.
  Constaté pendant C21 (iOS 26, web app installée, portrait) : le bas va bien, mais
  la zone de la barre d'état montre un dégradé du fond de page (ciel) vers le canvas
  sombre du labo. Pistes : fond de page de la couleur du haut de la scène (voir
  l'idée suivante, et `@media (display-mode: standalone)`), puis seulement si
  nécessaire `black-translucent` pour faire passer le canvas sous la barre d'état.
- **Couleur de fond de la page pilotée par le jeu** (C20 ou C16) : Safari 26 peint
  ses barres avec le fond de la page. Le jeu pourrait transmettre au pont web la
  couleur du ciel du biome courant (à chaque changement, pas à chaque frame), pour
  que les bandes restantes se fondent dans la scène.
- **Affichage bord à bord sur mobile** (remarque de l'utilisateur pendant C03) : sur
  Safari iOS, le canvas laisse deux bandes vides sous la barre d'état et la barre
  d'outils. Idée : que le canvas couvre tout l'écran (`viewport-fit=cover`, hauteur
  dynamique de l'écran) et que la plateforme expose les **zones sûres** (marges
  occupées par l'encoche, la barre d'état, la barre d'outils) ; le décor est dessiné
  partout, l'interface (C12) reste dans la zone sûre. À vérifier sur Safari iOS et
  Chrome Android. → Devenu le chantier **C21**.
- **Paquet natif distribuable** — **traité par C36** (2026-12-19) autrement que
  prévu ci-dessous : les données sont copiées **dans** l'exécutable (choix de
  l'utilisateur), `.app` macOS universel signé ad hoc, `.exe` Windows, programme
  Linux, archives attachées à la Release par GitHub. Restent hors de C36 :
  signature et notarisation (voir « Version ordinateur, suites » plus bas).
  Note d'origine (question de l'utilisateur pendant C02) : en natif,
  le jeu trouve aujourd'hui `assets/` par le chemin absolu du dépôt, fixé à la
  compilation (C02 T1). Pour distribuer une version ordinateur : `assets/` copié à
  côté de l'exécutable (dans `Contents/Resources` d'un `.app` sur macOS), chemin
  trouvé au lancement à partir de l'exécutable, puis icône, signature et
  notarisation macOS, et une archive par système. Le web n'est pas concerné : Vite
  publie déjà `dist/`. Candidat pour C20, ou un chantier à part si le natif devient
  une vraie cible.
- **Poids du `.wasm`** (pour C20, constaté pendant C02 T5) : le programme web de
  release est passé d'environ 440 à 675 Ko avec cgltf, meshoptimizer et yyjson, plus
  que les assets indispensables (53 Ko), et son téléchargement n'est pas compté dans la
  barre de progression. Pas un problème pour l'utilisateur à ce stade : à mesurer et
  alléger si besoin en C20.
- **Plusieurs niveaux de détail par modèle** (demandé par l'utilisateur pendant C22,
  pas maintenant) : versions basse, moyenne et haute de chaque modèle, choisies selon
  le profil de qualité (C20) ou la distance (C01). Rien de prévu jusqu'ici, à part la
  silhouette (le niveau le plus bas) et les profils de qualité de C20. Piste : le
  pipeline de C22 génère les versions simplifiées, le catalogue les range par
  modèle. Le format v1 du catalogue n'a pas ce champ : le prévoir comme une évolution
  du format (version 2).
- **Chargement selon le biome** (question de l'utilisateur pendant C22, pour C07 et
  C13) : au lieu d'une liste fixe d'indispensables, le jeu tire la seed de la partie
  (et donc le biome de départ) dès l'écran titre, et demande en priorité les modèles
  de ce biome pendant que le joueur est dans le menu. Seuls l'avion et l'interface
  restent indispensables. Le streaming de C02 le permet déjà (`Library::request`
  avec priorité) ; il faudra que le catalogue sache quels modèles appartiennent à
  quel biome (C16), et que « Jouer » attende, avec une barre si besoin, les modèles
  du premier segment.
  **Précisé par l'utilisateur** : l'écran titre montre déjà le monde de la partie
  (voir C13). La seed est donc tirée **avant** l'écran titre, et les modèles du début
  de ce monde font partie du chargement de démarrage (la barre de progression les
  couvre) ; le reste du biome arrive en arrière-plan pendant le menu. Une nouvelle
  partie après un game over retire une seed et précharge pendant l'écran de fin.

- **Petites dettes de C30** (relecture T4, 2026-12-14 ; notées à la demande de
  l'utilisateur, sans urgence) : `tools::JsonWriter` (world-check) fait doublon avec
  le writer de yyjson, désormais compilé ; `bytes_of`/`text_of` répétés dans
  `saves.cpp` et deux fichiers de test ; `StorageData` identique à `FileData` ; clé de
  test `gregoire2tours/.probe` écrite en dur au lieu de suivre `browser_prefix` ;
  message « no X yet » trompeur après la mise de côté de deux documents abîmés ;
  `fopen(path.c_str())` ne compilerait pas sous Windows (pas une cible aujourd'hui) :
  **corrigé par C36** (`open_file`, `_wfopen` sous Windows ; dossier de données lu
  par `getenv`, donc encore limité à la page de code du système pour un nom
  d'utilisateur exotique).

- **Annonce du record en plein vol** (C14, décision 8, 2026-12-14) : signaler au moment
  où l'on dépasse son meilleur score ; à juger après avoir joué avec le badge de fin. → repris par **C37** (2026-12-19).
- **Début raccourci pour un joueur confirmé** (C14, décision 6, 2026-12-14) : la
  difficulté ne change pas dans C14 ; à reconsidérer en jouant.
- **Écran de statistiques** (C14, décision 9) : les compteurs existent, sans écran.
- **Qualité baissée à tort en mode économie d'énergie de l'iPhone** (C20 T7,
  proposition 3, notée par l'utilisateur le 2026-12-15 : à corriger seulement si on
  l'observe). iOS y bride `requestAnimationFrame` à 30 images/s : toutes les images
  font 33 ms, et `view::QualityWatch` baisserait la qualité à `medium` puis `low` sans
  rien gagner. Si le journal le montre (`graphics: … quality lowered`, `?perf=1` en
  mode économie d'énergie) : ne compter comme lentes que les images nettement au-delà
  de la cadence stable de l'écran.
- **Version ordinateur, suites hors périmètre de C36** (2026-12-19) : signature et
  notarisation macOS (compte développeur Apple, 99 $/an : plus d'avertissement au
  premier lancement), signature Windows (certificat payant, SmartScreen) ;
  installateurs (`.dmg`, `.msi`, AppImage, Flatpak) et stores (Steam, Mac App Store) ;
  Windows sur ARM (le `.exe` x64 y tourne en émulation) ; Linux pour des
  distributions plus anciennes que 2024 (construit sur Ubuntu 24.04 : glibc 2.38 au
  moins) ; Wayland natif (sokol passe par XWayland) ; le dossier de données Windows
  lu en UTF-16 (`_wgetenv`) pour un nom d'utilisateur hors de la page de code ;
  lancer les tests sous Windows et Linux dans un workflow (à décider : minutes) ;
  la moitié Intel du `.app` jamais lancée (aucun Mac Intel sous la main ; une machine
  GitHub `macos-*-intel` pourrait lancer `--version`) ; manette (idée déjà notée).
- **Appli Android, raffinements hors périmètre de C35** (2026-12-19) : vibrations
  (heurt, crash) ; icône adaptative d'Android 8+ (l'APK reprend l'icône 192 px du site,
  posée telle quelle) ; « retour prédictif » obligatoire quand le `targetSdk` passera
  à 36 (`OnBackInvokedCallback` côté Java, sokol ne le gère pas) ; reprise après un
  `EGL_CONTEXT_LOST` (vieux pilotes ; sokol ne recrée pas le contexte) ; Play Store,
  bundle `.aab` et signature de Google (hors périmètre, plus tard).
