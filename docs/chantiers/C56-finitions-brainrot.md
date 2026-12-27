# C56 — Brainrot, finitions, Brr Brr Patapim et Ballerina Cappuccina

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Hors jalon | C53 |

## Objectif

Reconnaître chaque personnage de dos à sa manière de bouger. Enchaîner un
virage, une esquive et un saut sans glissement des appuis ni changement
brusque de pose. Ajouter Brr Brr Patapim et Ballerina Cappuccina aux cinq
personnages de [C53](C53-brainrot-italien.md) après validation de leurs maquettes.

## Périmètre

Priorité aux animations en partie. Revoir aussi les modèles, les matériaux,
les ombres, les effets des bonus, le cadrage et la présentation dans « Skins ».
Vérifier la lisibilité des contacts à vitesse réelle et sur téléphone.
Conserver les commandes, les trajectoires et les collisions communes aux avions.
[C48](C48-flotte.md) garde la refonte de la flotte. [C49](C49-boites.md)
gère l’obtention exclusive des Brainrot comme récompenses rares dès
l’arrivée des boîtes, y compris les deux nouveaux personnages.

**Défaut signalé sur Bombardino Crocodilo** — T1 reproduit le scintillement
derrière l’hélice droite dans « Skins ». Le signalement porte aussi sur le
dessus de l’appareil vu de dos en partie.

## Décisions de conception

- Comparer les mouvements à la 0.41.0 dans la même scène, à vitesse réelle
  puis au ralenti. La caméra de jeu permet de juger les gestes utiles au joueur.
- Commencer par Tung et Tralalero. Les jambes de Tung et les trois baskets
  du requin imposent deux façons différentes de prendre appui et de tourner.
- Adapter les gestes à chaque silhouette. Donner du retard aux peaux de
  Chimpanzini et à la trompe de Lirili. Faire sentir le poids de Bombardino
  en virage. Sur le Hoverboard, ancrer les appuis et laisser le corps réagir.
- Valider deux silhouettes et deux démarches distinctes avant de finaliser
  les modèles. Pour Brr Brr Patapim, rendre visibles le singe, le feuillage,
  les racines et les très grands pieds. Pour Ballerina Cappuccina, conserver
  la lecture de la tasse, de l’anse et du tutu pendant les pas et les tours.

## Interfaces

Partir des sources de C53, du catalogue `tools/assets/crafts.mjs` et des
poses de `g2t/view/craft_look.hpp`. Comparer la pose du personnage à celle
du Hoverboard dans `scene_view.cpp`. Conserver les identifiants des cinq
personnages déjà achetés.

T1 observe les poses envoyées à WebGL2 et les sommets des modèles chargés
par le jeu. Aucun changement d’interface.

T3 — `craft_pose` remplace `craft_parts` et renvoie aussi la pose du corps.
`runner_motion` règle la transition entre course, Hoverboard et jetpack.
`SceneView::ride_carpet` donne le même repère au plateau et aux appuis.
La vue et le catalogue acceptent sept pièces mobiles par modèle. Les cinq
identifiants, les achats, les commandes et la simulation restent inchangés.

T4 — Les cinq silhouettes utilisent `craft_pose` et `runner_motion`. Deux
valeurs lissées sur l’horloge de jeu conservent le mouvement du virage et
de l’impulsion pour les pièces qui suivent le corps. La trompe de Lirili
est découpée dans le modèle source, sous la mâchoire, à la génération.

T5 — `craft_nozzles` transforme les points de départ des flammes avec la
pose déjà dessinée. `Particles::Emission::relative_x` garde les étincelles
sur le flanc touché pendant le recul. `gfx::Shadow` transmet au shader
la position et le rayon de l’ombre de contact dans le hangar.

T7 — Les sources GLB de T6 rejoignent `assets-src/models/brainrot-italien/`.
`plane.patapim` et `plane.cappuccina` réutilisent le catalogue, les clés
de sauvegarde et les points d’attache de C53. `CraftMotion::jump_phase`
distingue la montée de la descente pour le tour de Cappuccina. La vue
calcule cette phase sur l’horloge de jeu, sans modifier la simulation.
La capacité de `gfx::Device` passe à 352 maillages et 712 tampons.

## Tâches

- [x] T1 — Filmer les cinq personnages dans « Skins » et sur le même parcours.
  Relever les défauts de mouvement, d’échelle et de contact. Pour Bombardino,
  garder une séquence reproductible avec l’angle, la distance et la zone qui scintille.

**Validation du 27/12/2026** — Diagnostic et gestes de T1 validés.

- [x] T2 — Corriger le z-fighting de Bombardino à sa source. Comparer les mêmes
  angles avant et après dans « Skins », en virage et en vol avec les hélices
  en mouvement. Vérifier les distances proches et lointaines sur le web et en natif.
- [x] T3 — Montrer Tung et Tralalero en mouvement, de la foulée à la réception,
  avec et sans Hoverboard, puis lors du passage au jetpack et du retour.

**Validation du 27/12/2026** — Reprise demandée après les comparaisons de
T2 et T3. Conserver les corrections de Bombardino et les appuis de Tung et
Tralalero. Prochaine pause après les deux maquettes de T6.

- [x] T4 — Reprendre Chimpanzini, Lirili et Bombardino séparément. Présenter
  une séquence par personnage avec changement de voie, saut, esquive et réception.
- [x] T5 — Ajuster les cinq silhouettes, les matières, le cadrage de la boutique,
  les ombres et les effets. Comparer les contacts latéraux de Tung à ceux de l’avion.
- [x] T6 — Rechercher des références visuelles et en noter les sources.
  Présenter Brr Brr Patapim et Ballerina Cappuccina de face, de profil et
  de dos, avec une courte maquette animée par personnage à l’échelle de
  la piste. Évaluer le budget graphique pour sept personnages.

**Validation du 27/12/2026** — Les deux maquettes, les gestes, la capacité
de 352 maillages et le prix de 5 000 pièces par personnage sont validés.
Poursuivre T7 et T8. La sortie des boîtes reste du ressort de C49.

- [x] T7 — Intégrer les deux personnages dans « Skins » et en partie. Vérifier
  sélection, équipement, sauvegarde, reprise et compatibilité avec les anciens achats.
- [x] T8 — Comparer les sept en portrait et paysage sur ordinateur et en
  format téléphone émulé, contrôler les ressources graphiques et la
  fluidité, puis passer `just check web`.

**Suivi sur appareil** — Les mesures de T8 en rendu logiciel ne valident
pas la cible de fluidité sur téléphone. [C59](C59-performances.md) reprend
cette mesure sur appareil physique.

## Critères de fin

- Chaque personnage a une démarche identifiable et réagit aux changements de voie.
- Les appuis ne patinent pas sur le Hoverboard. Les transitions restent fluides
  quand on enchaîne deux gestes ou qu’un bonus prend fin.
- Les surfaces de Bombardino restent stables dans les scènes de reproduction.
- Les deux nouvelles silhouettes restent reconnaissables de dos sur la piste.
  Leurs maquettes, leurs mouvements et leur obtention sont validés avant T7.
- Brr Brr Patapim et Ballerina Cappuccina sont jouables, les cinq personnages
  déjà acquis restent disponibles et les sept tiennent dans le budget vérifié.

## Risques et questions ouvertes

Les mesures de T8 concernent le rendu logiciel sur une machine partagée.
Il reste à vérifier la fluidité sur GPU matériel, les contacts de Tung sur
téléphone physique et la marge graphique après réunion avec C48. C56
mobilise 336 des 352 emplacements graphiques au pic. La flotte de C48
occupe les seize restants lors de l’essai sur copie.

## T1 — Diagnostic de la 0.41.0

### Comparaison

Les cinq personnages volent à Mons, graine 41, ambiance `mons-morning`.
Dans chaque prise de 5 s, le temps part du début du vol après décollage.
La seconde prise ajoute seulement le Hoverboard (E à 0,40 s). Gauche à
1,20 s, retour au centre à 1,90 s, saut à 2,50 s et esquive à 3,70 s.
Les dix vols franchissent le même portique. Les prises et les films
restent dans `build/c56/`, hors Git. Ouvrir `index.html` dans ce dossier
pour les lire ensemble ou image par image. Le menu « Cadrage complet »
affiche les deux vols d’un personnage à côté de sa vue dans « Skins ».

Dans « Skins », la caméra oscille et seules les hélices tournent. Les
modèles assemblés font tous environ 15,4 m de haut. En portrait, le cadrage
donne pourtant 272 px de haut à Tung et 76 à Bombardino sur la première
image. Au départ du vol, ils occupent respectivement 44 et 277 px de large.
En virage, l’aile de Bombardino sort du cadre pendant sept images de
chaque côté. De dos au repos, la silhouette de Tung couvre 9 % de la face
de la boîte de collision, contre 46 % pour l’avion (`craft-fit.mjs`).
En T5, vérifier si le joueur comprend les heurts latéraux de Tung.

À l’altitude normale de l’avion, les pieds sont environ 10 m au-dessus
de la piste. En vol libre, suggérer une course dans les airs avec un
appui et une poussée lisibles. Les quatre personnages sans hélices
rebondissent et s’inclinent en bloc. Le Hoverboard annule la foulée en
0,12 s alors qu’il se déroule en 0,52 s. Le saut, l’amorti et l’esquive
réutilisent ensuite les poses du vol libre, qui déplacent les pieds
par rapport au plateau.

### Gestes proposés

| Personnage | Ce qui se voit | Geste à essayer |
|---|---|---|
| Tung | Les jambes oscillent tendues. Sur la planche, les pieds sont posés en ligne droite, se lèvent de 4,0 et 2,6 m au saut puis s’enfoncent de 0,57 et 0,47 m à la réception. | Dérouler le pied porteur, plier le genou libre et pousser sur la jambe extérieure au virage. Contrebalancer avec la batte. Sur la planche, garder les deux pieds fixes et amortir avec les genoux. |
| Tralalero | La basket arrière bat deux fois plus vite que les deux autres. Les semelles avant traversent les bords relevés de la planche en ligne droite et débordent à l’esquive. | Alterner les deux appuis avant et finir la poussée sur le troisième, décalé et visible. Sur la planche, fixer les trois semelles plus au centre, fléchir les nageoires et équilibrer avec la queue. |
| Chimpanzini | Les peaux battent à la cadence de Tung puis se figent sur le Hoverboard. La banane quitte le plateau au saut. | Donner l’impulsion avec la banane, laisser suivre la tête puis les peaux. Sur la planche, garder la base en appui et faire retomber les peaux après l’amorti. |
| Lirili | De dos, une sandale masque presque l’autre. La trompe est solidaire du corps. La sandale avant quitte la planche d’environ 3 m au saut. | Décaler les talons latéralement, transférer le poids d’une sandale à l’autre et laisser la trompe suivre le virage. Sur la planche, plier les jambes au-dessus des semelles. |
| Bombardino | Les ailes dominent la vue de dos. Le museau et la charge se lisent peu. L’appareil bascule vivement avec la planche. | Amorcer le virage par une inclinaison progressive des ailes, retarder le retour à plat et laisser la charge suivre sans traverser le plateau. |

### Reproduire le scintillement de Bombardino

1. Utiliser un profil de test équipé de Bombardino. Ouvrir « Skins » en
   1 920 × 1 080, rapport de pixels 1, avec
   `?webgl2&mute&shadows=off&quality=medium&biome=mons&seed=41&craft=bombardino`.
   Laisser la caméra osciller. Dans `films/moteur.mp4`, elle passe de 28,4°
   à 31,1° depuis le nez, à 86,9 m du centre et 4 m plus haut.
2. Regarder la grille du moteur droit du pilote, à gauche de l’image, sous
   le moyeu du côté du museau. Dans `bombardino-skins-hd/0002.png` à
   `0006.png`, le pixel (1320, 583), origine (0, 0) en haut à gauche,
   alterne à chaque image entre les gris RVB (121, 130, 147) et
   (151, 155, 172). Aucune pale ne couvre ce pixel sur ces cinq images.
3. Dans `assets/models/plane-bombardino.glb`, les triangles 2315 et 2324
   (numérotés depuis zéro) couvrent le même pixel. Les faces 2313–2315 et
   2324–2326 se recouvrent à la même profondeur, z ≈ 6,9321 m dans le
   personnage assemblé. Dans le modèle source de C53, les disques
   `Duralumin` et `Polished edge` du moteur droit étaient séparés de
   0,0005 unité. **Proposition T2** — évider le centre du rebord à la
   source et contrôler les deux moteurs après optimisation.

De dos à 34° au-dessus de l’horizontale et à environ 90,5 m du centre,
`films/verriere.mp4` montre les taches de la verrière. Le métal traverse
la vitre (notamment les triangles 1837 et 1947). Les disques du moteur
sont alors cachés. Le même scintillement reste à confirmer sous cet angle.

### Limites

Chromium sans fenêtre, WebGL2, qualité moyenne, anticrénelage 4×, profils
de test hors ligne. Captures en 384 × 816 avec ombre simplifiée
(`shadows=blob`), sauf le gros plan du moteur. L’horloge avance par pas
de 1/30 s pour comparer les images. Ces films ne mesurent pas la fluidité.
Les distances aux appuis sont mesurées sur les poses dessinées, dans le
repère du plateau (images 87 et 103 pour Tung). Les essais visuels en
natif, sous WebGPU et sur téléphone réel restent à faire, ainsi que les
passages au jetpack et les heurts latéraux.

## T2 — Bombardino, deux défauts distincts

Sur le dessus, la verrière continuait sous le toit. En simplifiant ces
deux surfaces séparément, le verre traversait la tôle. Des montants
recoupaient aussi la vitre et les anneaux du fuselage coupaient la coque.
Les taches bougeaient dès le léger roulis du vol en ligne droite, y compris
avec les ombres désactivées. Sur le moteur, deux disques arrivaient au
contraire exactement dans le même plan.

Le modèle source assemble désormais le toit, les montants et la vitre
bord à bord. Les bandes du fuselage et les lèvres des nacelles font partie
de la coque. Chaque moteur n’a plus qu’un fond derrière sa grille.
`tools/assets/character.mjs` protège ces jonctions de couleurs pendant
la simplification. Sur le corps chargé par le jeu, les six recouvrements
coplanaires mesurés et les 59 croisements verre-métal relevés autour du
toit, montants compris, disparaissent. Les hélices, la tête et la charge
restent inchangées. Le corps gagne 4 120 octets et huit triangles, soit
7 978 triangles pour l’ensemble sur un budget de 8 000.

### Comparaison en mouvement

Les films dans `build/c56/t2/clips/` comparent la 0.41.0 à la correction
sur le parcours de T1. WebGL2 en haut, OpenGL natif Linux en bas. Les
deux prises d’une paire utilisent les mêmes commandes à 30 images/s.

- `vol.mp4` — Vue arrière à 34° en portrait (90,5 m), puis à 12° en
  paysage (76,7 m), virage à gauche, retour au centre et détail du toit.
  Sur les 20 premières images web en 576 × 1 224, au point (279, 806)
  de la verrière, la composante rouge oscillait entre 159 et 194 sur 255.
  Elle reste entre 191 et 192 après correction, ombres coupées.
  La comparaison web avec ombres à 1 024 texels confirme la disparition
  des taches sur la verrière et le fuselage.
- `skins.mp4` — Rotation des hélices, vue depuis le nez entre 28° et
  31°, à environ 87 m et 115 m, puis détail du moteur droit. Les pales
  passent toujours devant la grille.

Ces essais utilisent Chromium sans fenêtre et un écran virtuel avec
Mesa llvmpipe. Les films natifs relisent le tampon OpenGL du jeu avec
une horloge et des entrées pilotées depuis un outil local de capture.
La comparaison porte sur les surfaces visibles à ces angles. La fluidité
sur téléphone et le rendu sur GPU matériel restent à vérifier.

## T3 — Tung et Tralalero

### Gestes et appuis

Tung avance le genou libre, lève le talon et pousse sur la jambe extérieure
en virage. La batte accompagne la rotation des épaules en sens inverse de
la foulée. Le pied et le tibia forment toujours une seule pièce. Sur le
Hoverboard, les deux pieds sont décalés. La flexion se fait entre les
genoux et le bassin, qui descend à la réception.

Tralalero enchaîne trois appuis sur le même cycle. La basket arrière
termine la poussée. Les trois nageoires sont séparées des baskets au
niveau des chevilles. Elles suivent le mouvement du corps pendant que la
queue fait contrepoids. La longueur des nageoires s’adapte à la distance
entre les deux articulations. Dans le virage le plus marqué de la prise
sans planche, l’une d’elles se raccourcit à 64 % de sa longueur au repos.
Le modèle complet passe de 7 974 à 7 978 triangles.

Sur le plateau ouvert, la position de chaque sommet des deux pieds de
Tung et des trois baskets de Tralalero varie de moins de 1 mm dans le
repère du tissu. Le point bas de chaque semelle reste au niveau du tissu
à cette même précision. La basket la plus excentrée atteint 5,624 m du
centre, avant la remontée des bords à 5,9 m. Mesure sur les matrices et
les maillages effectivement dessinés par WebGL2, images 28 à 149 incluses,
avec les deux virages, le saut, la réception et l’esquive. Les broderies
en relief ne font pas partie du plan de mesure.

### Relecture

Ouvrir `build/c56/validation.html` dans le worktree. Le lecteur regroupe
les deux films de T2 et les trois films de `build/c56/t3/clips/`. Les
prises sont synchronisées par paire à 30 images/s sur la scène de T1.
Le menu « Les deux » permet d’agrandir un personnage avec son avant/après.

- `vol.mp4` — WebGL2, 5 s sans planche, puis 5 s avec. Comparer les
  appuis au sommet du saut (7,9 s) puis à la réception (8,43 s).
- `appuis.mp4` — Détail de la foulée, puis du saut et de l’esquive sur
  la planche au tiers de la vitesse réelle.
- `jetpack.mp4` — OpenGL natif, montée et retour sans puis avec planche.
  Les huit vols de test activent le bonus à 285,2 m et redescendent à
  7 711,1 m. La partie centrale du bonus de 12 s est coupée au montage.
  Profil en mémoire avec crédits et invincibilité pour ces prises.

La foulée cesse pendant le vol au jetpack. Au retour, elle reprend si
le personnage est libre. Avec le Hoverboard, les semelles reviennent en
appui à mesure que le plateau réapparaît. Au départ du jetpack, les flammes
restent écartées des baskets rapprochées de Tralalero. À revoir avec les
effets en T5. En portrait, le bord de l’image peut encore couper le bout
d’un membre au changement de voie. Le cadrage reste également à vérifier
en T5. Ces films à horloge pilotée ne mesurent pas la fluidité sur téléphone.

## T4 — Trois gestes sur la même piste

Chaque film de `build/c56/t4/clips/` compare cinq secondes de jeu avant
et après la reprise des gestes, côte à côte, sans puis avec
Hoverboard. Mêmes commandes et même parcours qu’en T1.

- `chimpanzini.mp4` — La banane donne une impulsion courte, la tête
  remonte ensuite et les deux pans de peau finissent de se déployer.
  Sur la planche, la base reste fixe pendant que la tête et les peaux
  absorbent la réception.
- `lirili.mp4` — Les sandales décalées restent visibles de dos. Le poids
  passe d’une jambe à l’autre avant que le talon se lève. La trompe
  poursuit le mouvement en sortie de virage. Le buste la masque encore
  de dos. Ajuster l’orientation en T5.
- `bombardino.mp4` — Dans le premier virage, l’inclinaison maximale passe
  de 33° à 16° et arrive deux images plus tard. La charge suit le roulis
  et remonte sous le fuselage à l’esquive. Les deux hélices restent
  animées. Les maillages de T2 sont inchangés.

Sur les 122 images du plateau ouvert, la base de Chimpanzini et les deux
sandales de Lirili se déplacent de moins de 1 mm dans le repère du tissu.
Le point bas de la charge reste au moins 0,72 m au-dessus. En portrait,
les ailes sortent encore de l’image pendant 14 des 150 images du vol libre.

## T5 — Lisibilité en partie et dans « Skins »

Le lecteur local `build/c56/comparaisons.html` présente les trois gestes de
T4 avec les finitions de T5. Il contient aussi les chocs, les jetpacks
et les deux planches de la boutique. Films et images dans `build/c56/t5/clips/`.

### Cadrage, matières et ombres

En portrait, la caméra rattrape le déplacement latéral quand son retard
risque de faire sortir un membre ou une aile du cadre. La trajectoire et
les collisions restent celles de l’avion. Sur le même premier virage et
le retour, les ailes de Bombardino restent visibles pendant les 150
images du vol libre en 384 × 816. Lirili tourne les épaules vers la
sandale avant. La trompe se détache du corps pendant une partie du pas.

Dans « Skins », la largeur de la silhouette à son angle de présentation
et son centre visuel règlent le cadrage. La hauteur apparente de Tung
passe de 271 à 365 px en portrait. En 1 024 × 576, le museau de Tralalero
se dégage de la flèche de gauche. Les teintes séparent l’érable de la
batte du chêne du corps, éclaircissent le dos du requin, la banane et
le cactus, et renforcent les écailles du museau. Le fuselage de T2 est
conservé octet pour octet. Une ombre de contact au sol, active avec les
ombres, reste lisible sous le toit du hangar. Elle ne consomme aucun
maillage supplémentaire.

### Chocs et jetpack

Comparer l’avion et Tung avec un profil en mémoire à Mons, graine 41.
En WebGL2, deux commandes gauche à 0,43 s et 1,13 s provoquent un choc
au bord de la piste à 227,8 m. En natif, sur `--segment=gate-carrier`,
`--moves=left@3.02` donne un choc latéral contre la tour 257 à 623,9 m.
Les distances sont identiques pour les deux modèles. Les étincelles de
Tung marquent le flanc de la boîte de collision à 9 m du centre et
suivent le rebond. Le bois reste plus étroit que cette boîte. L’indice
visuel explique le côté du choc sans prédire les contacts à l’avance.

Les dix points d’émission du jetpack suivent les talons, la banane ou
les moteurs. Les jets proches du plateau sont plus fins pour laisser
voir les appuis quand le Hoverboard disparaît, puis revient.

## T6 — Deux maquettes à l’échelle de la piste

### Références et silhouettes

Le 27/12/2026, Google Images a demandé un CAPTCHA pour les deux recherches.
Les illustrations de Wikimedia Commons ont servi de références visuelles.
Les notices de Know Your Meme donnent le contexte des deux personnages.
Les maillages et les animations sont originaux. Les couleurs sont portées
par les sommets, sans texture empruntée aux images.

- [Brr Brr Patapim](../../assets-src/models/brainrot-italien/brr-brr-patapim.glb) —
  Le long nez du singe et les favoris clairs ressortent sous la couronne
  de feuilles. De dos, les racines descendent jusqu’aux talons. Le poids
  passe d’un grand pied à l’autre en 0,44 s. Sur le Hoverboard, un pied
  passe devant l’autre et les bras compensent le virage.
  [Illustration](https://commons.wikimedia.org/wiki/File:Brr_brr_patapim.jpg)
  et [notice](https://knowyourmeme.com/memes/brr-brr-patapim).
- [Ballerina Cappuccina](../../assets-src/models/brainrot-italien/ballerina-cappuccina.glb) —
  Le bord doré de la tasse encadre le dessin de mousse. L’anse, le nœud
  sombre et les deux étages du tutu se détachent de dos. Les pas sur
  demi-pointes alternent. Un tour complet accompagne le premier saut,
  puis un plié amortit la réception. Sur le plateau, les chaussons se
  fixent et les bras s’ouvrent.
  [Illustration](https://commons.wikimedia.org/wiki/File:Ballerina_Cappuccina.png)
  et [notice](https://knowyourmeme.com/memes/ballerina-cappuccina-italian-brainrot).

### Relecture

Ouvrir `build/c56/maquettes.html` pour faire tourner les modèles, choisir
un angle, ralentir ou avancer image par image. Le menu « Foulée » isole
un cycle (`Stride` dans le GLB). « Parcours » enchaîne les gestes sur place
pendant 8 s (`Runway`).
Les vues face, profil et dos sont dans `build/c56/t6/patapim.png` et
`cappuccina.png`. Les films de même nom en MP4 rejouent les deux GLB à
30 images/s dans une scène indépendante avec le décor de Mons. À gauche,
la vue de poursuite à 34° en portrait. À droite, le détail du même instant.

Les films gardent la vitesse de départ de 150 m/s, les voies de 46 m,
le changement de voie en 0,20 s et le saut de 27 m en 0,84 s au tempo 1.
Le premier saut commence à 2,50 s. Le plateau se déroule de 4,14 à 4,66 s.
Un deuxième saut à 6,46 s permet de comparer les réceptions. Sur les 100
dernières images, tous les sommets des quatre appuis restent fixes à moins
de 1 mm dans le repère du tissu et le point bas de chaque pied reste à sa
surface. Les pieds atteignent au plus 5,13 m du centre pour Patapim et
2,18 m pour Cappuccina. Les bords se relèvent à 5,90 m.

La piste et le Hoverboard sont reconstitués pour ces essais. Le jeu ne
charge aucune des deux maquettes. L’éclairage, les raccords des membres
en flexion et les transitions entre bonus restent à vérifier dans le moteur.

### Budget pour sept personnages

| Maquette | Hauteur | Triangles sur 8 000 | Sommets | Maillages | Fichier animé |
|---|---:|---:|---:|---:|---:|
| Brr Brr Patapim | 15,45 m | 7 974 | 9 051 | 8 | 473 672 octets |
| Ballerina Cappuccina | 15,42 m | 7 018 | 4 213 | 8 | 290 212 octets |

Chaque modèle a un corps et sept pièces mobiles, la limite de `CraftLook`.
Avant optimisation, les sommets et les indices des deux modèles occupent
environ 538 Kio au format GPU du jeu (28 octets par sommet et 12 par
triangle). À l’export, orienter les jambes pour que leur longueur varie
sur l’axe local Z du moteur. Les pieds de Patapim comptent 1 186 triangles
chacun. Prévoir un plafond spécifique de 1 200 au lieu des 600 par défaut
pour ces deux pièces, en gardant la limite de 8 000 par personnage.

Le test de résidence du catalogue compte 298 variantes, un remplacement
et 21 maillages d’effets. Deux tampons par maillage et cinq autres tampons
donnent le pic suivant si chaque pièce ajoute une variante.

| Catalogue | Maillages | Tampons |
|---|---:|---:|
| Cinq personnages après T5 | 320 sur 320 | 645 sur 648 |
| Projection avec les deux maquettes | 336 | 677 |
| Capacité proposée pour T7 | 352 | 712 |

La proposition laisse 16 maillages et 35 tampons libres. Conserver la
formule de `gfx::Device` et vérifier la marge dans
`tests/view/model_cache_tests.cpp` avec le catalogue final. Aucune
capacité du moteur n’a changé en T6.

### Décision avant T7

Valider séparément les deux silhouettes et leurs gestes. Si les boîtes de
C49 ne sont pas encore disponibles, proposer chaque nouveau personnage à
5 000 pièces comme les cinq premiers. Dès la sortie des boîtes, réserver
les nouveaux déblocages aux récompenses rares et conserver les achats
antérieurs. Aucun changement de boutique, de sauvegarde ou de règle en T6.

## T7 — Sept personnages dans « Skins » et en jeu

### Passage des deux maquettes au jeu

Les deux sources sont les fichiers validés en T6, conservés octet pour
octet. La génération prend les huit surfaces de chaque modèle dans leur
pose de repos. Le corps garde les triangles inutilisés par les pièces.
Les deux grands pieds de Patapim ont un plafond de 1 200 triangles chacun.
La longueur minimale du tronc isolé passe à 4 m pour les personnages,
celle de l’avion reste à 5 m. Les sept modèles assemblés tiennent dans
les dimensions de référence et la limite de 8 000 triangles chacun.

| Personnage | Triangles | Maillages | Fichiers du jeu | Sommets et indices sur le GPU |
|---|---:|---:|---:|---:|
| Patapim | 7 974 | 8 | 122 868 octets | 349 116 octets |
| Cappuccina | 7 018 | 8 | 72 984 octets | 202 180 octets |

Les animations réagissent aux commandes de la partie. Les grands pieds
roulent du talon aux orteils. Cappuccina tourne en saut libre, garde les
deux chaussons posés sur le Hoverboard et plie les jambes à la réception.
La liaison entre hanche et appui réutilise la mise à l’échelle uniforme
des nageoires de Tralalero. L’épaisseur change aussi quand la jambe
fléchit, à la différence des maquettes. Les jets partent des talons.
Le temps de récupération des deux personnages est de 0,29 s.

### Achat, sauvegarde et reprise

Avec un profil de test crédité de 40 000 pièces, acheter les cinq premiers
dans la boutique de la 0.41.0 et fermer la page sur Lirili. La sauvegarde
écrite par ce jeu est reprise telle quelle par C56. Dans « Skins », acheter
Patapim et recharger, puis acheter Cappuccina et recharger. Les soldes
successifs sont 15 000, 10 000 et 5 000 pièces. Chaque fois, le dernier
personnage équipé revient au titre. Repasser sur les six autres et repartir
avec Tung après un dernier rechargement. Les sept achats sont conservés.
Essai local dans Chromium, sans l’option d’essai gratuit `--craft` et sans
compte distant. Les tests natifs vérifient aussi chaque achat et relecture.

Pendant le chargement, le titre pouvait déjà désigner le personnage
suivant alors que le précédent restait affiché. L’indication de chargement
reste désormais active jusqu’à la lecture de toutes les pièces du modèle.
Le rendu attend ensuite leur transfert au GPU avant de remplacer le
personnage d’un seul bloc. Le prix et la confirmation suivent toujours
le choix dans le catalogue. Le fonctionnement des boîtes reste hors C56.

## T8 — Comparaison et limites de validation

### Voir les sept personnages

Ouvrir `build/c56/finale.html` dans le worktree. Les films, les planches et
les rapports de mesure restent locaux dans `build/c56/t8/`. Choisir un
personnage, puis « Détail » pour agrandir les deux vols synchronisés.
Les boutons de temps arrêtent la lecture sur le virage, le sommet du saut,
la réception ou le passage sous le portique.

| Essai | Portrait | Paysage | Contenu |
|---|---|---|---|
| Chromium, WebGL2, mobile émulé | 384 × 816 | 816 × 384 | Sept vues de « Skins » dans chaque orientation. Vol libre et Hoverboard en portrait, vol libre en paysage. |
| Linux, OpenGL natif, écran virtuel | 648 × 1 080 | 1 152 × 648 | Sept vues avant achat et six instants de vol par personnage dans chaque orientation. Hoverboard en portrait, vol libre en paysage. |

Les prises reprennent Mons, graine 41, au rythme de T1. Les films montrent
le rendu réel du jeu, à horloge pilotée pour synchroniser les commandes.
Les projections des sommets confirment qu’aucun des sept personnages ne
sort latéralement du cadre au cours des 21 vols web de 150 images.
Sur les 122 images du plateau ouvert, les appuis des six personnages
posés sur la planche varient de moins de 1 mm dans le repère du tissu.
La charge de Bombardino reste à au moins 0,72 m au-dessus. Le buste de
Cappuccina fait un tour pendant le saut libre. Sur la planche, il termine le
même saut à moins d’un degré de son orientation de départ.

### Paquet web

Le paquet local de T7 contient les mêmes catalogues et
les seize mêmes GLB que les essais. Sur Chromium 158 sans fenêtre, la
sélection automatique choisit WebGL2 et les deux nouveaux personnages
décollent. Activer WebGPU de force avec le seul réglage
`--enable-unsafe-webgpu` provoque une perte du périphérique avant le premier
avion, également reproduite sur la 0.41.0. Les mesures de ce lancement
sont écartées.

En sélectionnant aussi Vulkan et SwiftShader dans Chromium, les sept
personnages sont visibles en vol dans le paquet WebGPU sans perte du
périphérique ni erreur de tampon. Voir `t8/clips/webgpu.png` et
`t8/bench/verified-vk.log`. Les prises sont indépendantes et ne sont
pas synchronisées. Ce contrôle reste logiciel.

### Ressources

Le test de résidence charge les 314 variantes du catalogue, puis alterne
les biomes. En comptant un remplacement et les 21 maillages des effets,
il faut **336 maillages sur 352 et 677 tampons sur 712**. La marge de C56
seule est donc de 16 maillages et 35 tampons. Les deux nouveaux personnages
ajoutent 195 852 octets de modèles compressés et 551 296 octets de sommets
et d’indices une fois décodés. Les achats ne modifient ni les commandes,
ni la simulation, ni la boîte de collision commune.

### Fluidité et appareils

Les mesures sont distinctes des films. Exécutable natif de production,
OpenGL logiciel Mesa, écran virtuel en 816 × 384, deux processeurs logiques
autorisés, qualité moyenne, ombres simplifiées, son coupé. Un outil de test
appuie sur Entrée et attend le rapport `--perf`, sans changer l’horloge ni
lire les pixels. Profil en mémoire, Mons, graine 41, `--moves=updown`,
`--invincible` et choc programmé à 180 s de vol pour les deux longues prises.

Les essais courts des sept personnages vont de 23,6 à 58,6 images/s en
natif. Dans Chromium en 384 × 816, WebGL2 sur SwiftShader et quatre
processeurs logiques, ils vont de 1,9 à 9,1 images/s. La commande de choc
intervient à 8 s de vol pour ces deux séries. Voir `t8/bench/native.log`
et `t8/bench/gl2.log`.

Au cours des essais longs, le processeur était aussi sollicité par les
validations parallèles du monde. Le temps réel inclut le décollage et la
fin du vol. Les ralentissements allongent le temps nécessaire pour atteindre
les 180 s de jeu.

| Prise longue | Durée du rapport | Images/s | Images au-delà de 20 ms | 95ᵉ centile | Pic mémoire |
|---|---:|---:|---:|---:|---:|
| Patapim | 231 s | 18,9 | 98,5 % | 148,0 ms | 129 Mo |
| Cappuccina | 373 s | 8,1 | 99,9 % | 474,2 ms | 128 Mo |

La cible de C20 (au moins 59 images/s, au plus 1 % au-delà de 20 ms)
n’est pas atteinte dans ces conditions. La charge varie trop pour classer
les personnages. Les rapports bruts sont dans `t8/bench/*-180.log`.
Aucune mesure sur téléphone physique ni sur GPU matériel. Les formats
mobiles émulés servent à juger le cadrage et la lecture des gestes.

Pour un essai sur appareil, ouvrir le jeu de test avec
`?perf=1&seed=41&biome=mons&craft=patapim&invincible&moves=updown&crash_at=180`,
puis remplacer `patapim` par `cappuccina`. Démarrer le vol et comparer
les lignes `perf:` après le choc. Pour le contrôle tactile, retirer
`moves` et `crash_at`, garder `invincible` pour rester en mémoire. Essayer
les deux orientations, la transition vers la planche et les heurts de Tung
contre le mur.

### Points d’intégration

À partir du socle commun, C56 ajoute vingt variantes et C48 en ajoute
seize distinctes. Sur une copie des deux catalogues régénérés ensemble,
le test de résidence atteint **352 maillages sur 352 et 709 tampons sur 712**.
Refaire ce contrôle lors de l’intégration de C48 et avant toute nouvelle
livrée.

- Fichiers communs avec C48 à surveiller lors de l’intégration —
  `tools/assets/crafts.mjs`, son test JS, `assets/catalog.json`,
  `assets/crafts.json`, `assets/models/silhouettes.glb`, `device.hpp`
  et les tests C++ de boutique et de catalogue.
- Avec C51, vérifier `scene_view.cpp`, `scene_view.hpp`,
  `scene_renderer.cpp`, `scene_renderer.hpp` et `shaders/lit.glsl`,
  en particulier l’ombre de contact au hangar.

## Journal

- 2026-12-26 — L’utilisateur demande de reprendre l’ensemble des Brainrot, en priorité
  les animations, d’ajouter Brr Brr Patapim et de corriger le z-fighting de
  Bombardino Crocodilo. Fiche en attente de validation. Aucun travail lancé.
- 2026-12-27 — Lancement de T1 sur `c56-brainrot`. Examiner les cinq
  personnages et le scintillement de Bombardino avant validation des retouches.
- 2026-12-27 — T1 vérifiée. Cinq vues dans « Skins », dix
  vols synchronisés et gros plans conservés dans `build/c56/`. Les 20 vidéos
  du lecteur local ont été relues. Scintillement reproduit sur le moteur
  droit. `just check` passe, dont `just test`, 45 369 raccords et 100 parcours
  sans blocage. Les 15 avertissements de clang-tidy sont identiques à ceux
  de C53. WebGL2 et WebGPU compilent avec le même avertissement de version
  de Binaryen (134 pour 133 attendu). Aucun changement du jeu ni du serveur.
  Pause avant T2 pour validation du diagnostic et des gestes.
- 2026-12-27 — Diagnostic et gestes validés. Reprise de T2 puis T3.
  Examiner aussi le scintillement signalé sur le dessus de
  Bombardino en partie. Prochaine pause après les comparaisons de Tung et
  Tralalero, avant T4.
- 2026-12-27 — T2, correction du moteur et du dessus vérifiée en mouvement
  sur le web et en natif. Deux générations par `just assets` donnent les
  mêmes 361 fichiers. `just test` passe (78 groupes natifs, 190 tests JS).
  Premier `just check` interrompu par SIGTERM pendant les raccords.
  Case laissée ouverte à ce stade, en attendant le contrôle complet avec T3.
- 2026-12-27 — T2 et T3 vérifiées ensemble. Les deux générations
  de T3 produisent les mêmes 364 fichiers. `just lint-changed` passe
  (11 fichiers, quatre avertissements préexistants dans `app/main.cpp`).
  Après une deuxième interruption, `just check` passe en entier, avec
  78 groupes natifs, 190 tests JS, 45 369 raccords et 100 parcours sans
  blocage. Les 15 avertissements du lint complet sont identiques à ceux de
  T1. WebGL2 et WebGPU compilent avec le même avertissement de Binaryen.
  Les cinq films ont été relus dans Chromium. Pause pour validation des
  gestes et des appuis avant T4. Les essais sur appareil et le contrôle
  graphique de clôture restent à faire.
- 2026-12-27 — Reprise autorisée de T4 à T6. Ballerina
  Cappuccina rejoint Brr Brr Patapim en T6. Présenter les deux maquettes
  à part. Leur intégration et les boîtes restent hors de cette étape.
- 2026-12-27 — T4, trois comparaisons en WebGL2 et contrôle des appuis.
  Deux générations identiques de 365 fichiers, `just test` réussi,
  `just lint-changed` sans avertissement, compilation WebGL2 réussie.
  Conserver la case ouverte jusqu’au contrôle global de la série.
- 2026-12-27 — T5, comparaison des cinq silhouettes en portrait et paysage,
  des dix vols au jetpack et des chocs contre le mur et la tour. Les deux
  pieds de Tung et les trois baskets de Tralalero restent fixes à moins
  de 1 mm sur 122 images du plateau ouvert. `just test` passe (79 groupes
  natifs, 190 tests JS), `just lint-changed` retrouve uniquement les quatre
  avertissements connus de `app/main.cpp`. WebGL2 compile et les deux
  générations de 365 fichiers sont identiques. Contrôle global à suivre.
- 2026-12-27 — T6, deux GLB animés hors catalogue et deux exports identiques
  par modèle. Aucun triangle dégénéré. Après relecture des 240 poses de
  chaque film, l’écart maximal sur les coefficients des matrices reste
  inférieur à 0,000005. Les deux lecteurs locaux, les cinq comparatifs,
  les deux films de T6 et les planches fonctionnent dans Chromium.
- 2026-12-27 — T4, T5 et T6 vérifiées ensemble.
  `just check` passe, dont 79 groupes natifs, 190 tests JS, 45 369 raccords
  et 100 parcours sans blocage. Les 15 avertissements de clang-tidy sur
  262 fichiers sont identiques à ceux de T3. WebGL2 et WebGPU compilent
  avec l’avertissement connu de Binaryen (134 pour 133 attendu). Les films
  à horloge pilotée ne mesurent pas la fluidité. Les essais sur téléphone
  réel et le contrôle graphique de clôture restent à faire. Pause pour
  validation des deux modèles, des gestes et de l’obtention avant T7.
- 2026-12-27 — T6 validée. Reprise pour T7 et T8. Déplacer
  les deux GLB validés dans les modèles sources sans changer leur contenu.
  Conserver les identifiants, les achats et les règles de vol et de contact.
- 2026-12-27 — T7, les deux personnages sont équipables et jouables.
  Les deux générations par `just assets` produisent les mêmes 381 fichiers.
  Les cinq anciens modèles et leurs entrées dans le catalogue des appareils
  sont inchangés. Achat et reprise vérifiés sur le web et par les tests
  natifs. Le contrôle de résidence compte 314 variantes, 336 maillages
  et 677 tampons au pic. Contrôle complet prévu avec T8.
- 2026-12-27 — T7 enregistrée. Les 22 cas ciblés de rendu,
  de boutique et de résidence passent. `just test` réussit et les seules
  alertes de `just lint-changed` sur 16 fichiers sont les quatre alertes
  déjà connues dans `app/main.cpp`.
- 2026-12-27 — T8, premier `just check web` interrompu par SIGTERM pendant
  les raccords. Après relance, `just check web` passe en entier. 79 groupes
  natifs, 192 tests JS, 213 tronçons, 45 369 raccords et 100 parcours
  sans blocage. Les 15 avertissements de clang-tidy sur 262 fichiers sont
  identiques à ceux de T6. WebGL2 et WebGPU compilent avec l’avertissement
  connu de Binaryen (134 pour 133 attendu). Les prises interrompues sous
  charge ont été refaites et les 15 films du lecteur ont été vérifiés.
- 2026-12-27 — T7 et T8 vérifiées sur la branche locale. Le paquet final
  reprend les seize maillages générés et les catalogues testés. Vol des
  sept confirmé sur WebGPU logiciel avec Vulkan et SwiftShader, après
  l’échec du premier essai forcé reproduit sur la 0.41.0. Contrôles sur
  téléphone et GPU physiques à poursuivre. La cible de fluidité n’est
  pas validée. Branche prête à examiner pour l’intégration par le chat
  principal, avec contrôle du budget commun à C48 et C56.
- 2026-12-27 — Intégration de C56 sur `main` pour la 0.43.0. Les deux
  générations des modèles et des catalogues sont identiques. Les tests
  natifs et JavaScript passent, ainsi que les compilations WebGL2 et WebGPU.
  La capture intégrée à `just smoke` est indisponible sur OpenGL sous Linux.
  Le contrôle sur écran virtuel a donc relu directement les images OpenGL
  du jeu en mode débogage pour 21 ambiances et six réglages d’ombres,
  puis les sept personnages à Mons. Les 133 essais ont atteint le vol
  sans erreur de validation graphique. Les mesures sur téléphone physique
  restent à faire dans C59.
