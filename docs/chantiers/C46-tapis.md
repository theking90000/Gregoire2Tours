# C46 — Hoverboard

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J7 | C03, C06, C25, C28, C42, C43, C47 |

## Objectif

« Hoverboard » est le nom affiché en jeu. Le premier modèle, « Piste de
salon », est un tapis volant. Chaque unité du stock donne un déploiement.

« Je vois arriver une série de ponts. Je touche deux fois l'écran. Un tapis
se déroule sous mon avion. Je continue à piloter et, si je percute un pont,
le tapis se déchire et je poursuis mon vol. Je peux en déployer un autre
plus loin, même si je dois l'acheter sur le moment. »

## Périmètre

- Une protection à déclencher soi-même, son geste, sa représentation sous
  chaque appareil, son témoin de disponibilité et son effet sur les collisions.
- Acheter des Hoverboards avec les pièces du profil et conserver les unités
  inutilisées entre les vols. Accepter plusieurs déploiements par vol.
- Conserver le bouclier ramassé en vol. Aucune nouvelle monnaie,
  résurrection après la fin de partie ou modification de trajectoire.

## Direction visuelle demandée

L'avion a beau savoir voler, il voyage sur un tapis. Le gag doit se lire
depuis la caméra du joueur. Conserver la silhouette et la livrée de l'avion
quand on change de support. Prévoir des skins de tapis ou de hoverboards
qui pourront différer par leur forme et leur mouvement.

L’utilisateur demande des supports plus petits et plus proches de l'univers
du jeu. Pour le deuxième essai, centrer chaque support sous le train
principal. Dégager le nez, les ailes et la queue. Placer les détails
distinctifs sur les côtés, entre les ailes et l'empennage. La collection
et son déblocage restent hors périmètre.

### Six propositions pour T1

| Support | Détails de la maquette 3D |
|---|---|
| 1. Piste de salon | Tapis rouge, marquages de piste dorés et bordures bleu nuit. |
| 2. Correspondance | Carte d'embarquement pliée en avion, codes-barres sur les ailes. |
| 3. Bagage cabine | Valise turquoise à sangles claires et étiquette d'avion. |
| 4. Amerrissage | Bouée canard jaune à bandes de sauvetage, tête décalée sur le côté. |
| 5. Plateau-repas | Gaufre et fraise sur un plateau de cabine. |
| 6. Turboskate | Planche bleue à chevrons blancs et orange, deux turbines latérales. |

Ces supports mesurent 30 à 33 unités de long pour un Aerolis de 48 unités.
La roue avant dépasse. Dans la galerie, comparer les vues de dos pour
vérifier la place laissée aux boutons de C47.

### Maquette animée de T1

L’utilisateur valide le principe d'une figure de sélection propre à chaque
support. Le mouvement de l'avion fait partie du gag. La démonstration
dure 2,7 s. En vol, l'activation doit être courte et garder l'avion visible.
La maquette essaie 0,6 s. En jeu, le modèle retenu se déroule en 0,52 s.

| Support | Figure de sélection | Effet au choc |
|---|---|---|
| Piste de salon | Un rouleau se déplie sous le train puis une vague soulève l'avion. | Brins de tissu |
| Correspondance | Le billet se plie et fait un tonneau. | Confettis de papier |
| Bagage cabine | La valise roule, dérape puis rattrape l'avion. | Contenu éparpillé |
| Amerrissage | La bouée se gonfle et fait rebondir l'avion deux fois. | Bulles |
| Plateau-repas | La gaufre fait un salto au-dessus du plateau et la fraise rebondit. | Miettes |
| Turboskate | Les turbines s'allument. L'avion sort du cadre et revient en dérapage. | Étincelles |

Ouvrir la maquette locale `build/c46/v3/index.html` dans un navigateur.
« Démo » enchaîne les six sélections. Toucher une vignette pour isoler
un support. Faire glisser pour tourner autour de l'avion. Comparer
« Rejouer » et « Activer », puis tester les deux esquives et « Choc ».
L'avion poursuit son vol seul après la rupture. La maquette ne décide
ni du geste d'activation ni des règles de collision.

### Vol continu dans les Cimes

L’utilisateur souhaite conserver les apparitions et revoir le mouvement des
supports pendant que l'avion avance. Ouvrir `build/c46/v4/index.html`
pour comparer les deux essais sur le même trajet. « Avant » reprend
les mouvements de la maquette précédente. « Après » ajoute les réactions
au vent et les sillages. Le bouton de vitesse alterne entre 150 et 220 m/s.

Le tissu ondule et les pompons laissent des fils dorés. Les bords du
billet plient dans le vent. La poignée et l'étiquette de la valise
s'agitent. La bouée laisse des bulles, la gaufre sème des miettes et les
turbines du skate produisent deux flammes. Vérifier la lisibilité en
ligne droite, lors d'un changement de voie, au sommet du saut et en descente.

« Démo » enchaîne les supports. Choisir une vignette ou piloter avec les
flèches ou un glissement pour prendre la main. Le décor et les pièces
servent de repères de vitesse. Cette maquette locale ne simule ni les
achats, ni les scores, ni les collisions.

### Mouvement de l'avion

L’utilisateur veut que l'avion se comporte comme un personnage qui maîtrise sa
planche. Le balancement continu de la V5 le faisait paraître hésitant.
La V6 vise une assiette stable en ligne droite, une prise d'angle franche
au changement de voie et une réception amortie sans rebonds successifs.
Les apparitions de la V3 sont conservées.

Dans `build/c46/v6/index.html`, « Avant » reprend la V5 et « Après »
montre les nouveaux appuis. Comparer la position du nez par rapport à
la voie et le contact du train principal avec le support, en particulier
à la sortie d'un virage. La caméra et le trajet sont communs aux deux vues.

## Règles de la version 0.39.0

Le modèle « Piste de salon » est disponible sur les quatre appareils.
Les cinq autres propositions restent des maquettes.

1. **Plusieurs Hoverboards par vol ordinaire**, dès la fin du décollage.
   Double toucher ou double clic, touche **E** au clavier. Le premier
   toucher ne retarde jamais une esquive. Exclure les gestes sur Pause,
   les offres de départ même grisées, les glissements et le défi du
   jour. Réserver au tutoriel un essai gratuit.
2. **15 secondes ou un accident fatal**. Un heurt léger garde ses conséquences.
   L’Hoverboard sauve d'un choc frontal ou du deuxième heurt qui mettrait fin
   au vol. Il disparaît même sans accident à l'expiration. Le joueur doit
   choisir son moment.
3. Le bouclier absorbe toujours le premier choc. Un choc ne consomme jamais
   les deux protections. Après un sauvetage, reprendre le bref répit de C25
   et faire décrocher les chasseurs. Pendant le jetpack, bloquer l'activation
   et suspendre le temps d'un Hoverboard déjà déployé.
4. Conserver les dimensions de collision de l'avion quel que soit le support.
   Une frange qui effleure un obstacle ne doit pas consommer la protection.

### Stock et achat en vol

L’utilisateur demande un stock achetable et l'achat immédiat à zéro le 26/12/2026.
Le tarif est de **50 pièces par Hoverboard** dans les deux cas.

- Depuis « Améliorations », acheter à l'unité. Le stock est commun à
  tous les appareils. Un profil sans achat commence à zéro.
- Au geste de déploiement, utiliser en priorité un Hoverboard du stock,
  même si le solde de pièces est nul. À stock vide, acheter pour
  usage immédiat avec les pièces disponibles du profil. Griser le
  bouton en boutique si les fonds manquent.
- Enregistrer l'opération avant de déployer l’Hoverboard. Ne rien prélever
  sur un geste refusé. Ne jamais acheter sur un choc, à l'expiration
  ou au lancement de la partie.
- Tant que l’Hoverboard protège l'avion, un nouveau geste reste sans effet.
  Après rupture ou expiration, le joueur décide quand déployer le suivant.

### Premier vol et affichage

Après les trois gestes de C42, montrer « Hoverboard » et « Double tap »
ou « Double clic ». Faire essayer un déploiement gratuit. Préserver la
limite de 30 secondes du tutoriel et la reprise dégagée en cas d'attente.
Aucun achat pendant ce premier vol guidé.

En partie, afficher uniquement la protection en cours avec sa jauge et
le temps restant, arrondi à la seconde supérieure. Retirer le tout dès
la rupture ou l'expiration. Le stock, le prix et la commande d'achat
restent visibles en boutique.

### Contacts et commandes de T2

Le joueur peut garder l’Hoverboard en réserve jusqu'à une difficulté.
Une fois déployé, l’Hoverboard se brise sur un choc qui mettrait fin au vol.
L'avion traverse alors l'obstacle et continue sa course. C'est ce que
la fiche appelle un sauvetage. Il n'y a pas de retour après un crash.

Deux relâchements du même type doivent se suivre en 0,30 s au plus et
rester à moins de 6 % du petit côté de l'écran l'un de l'autre. Un
glissement interrompt la paire et part dès le seuil habituel de C03.

| Situation | Avec bouclier | Sans bouclier, Hoverboard actif | Sans protection |
|---|---|---|---|
| Dessus porteur ou répit en cours | Aucun coût | Aucun coût | Aucun coût |
| Premier heurt léger | Bouclier consommé | Pénalité normale, tapis conservé | Pénalité normale |
| Deuxième heurt distinct pendant la poursuite | Bouclier consommé | Hoverboard détruit | Capture |
| Choc frontal | Bouclier consommé | Hoverboard détruit si le choc reste fatal après le délai d'esquive | Crash si l'esquive échoue |

Conserver la fusion des heurts rapprochés de C06 et la poursuite de C10.
Après un sauvetage, laisser franchir l'obstacle encore traversé, accorder
le répit de C25 et faire décrocher les chasseurs.

## Interfaces

- `GameFlow::can_deploy_carpet` réunit les conditions du vol ordinaire
  et celles de `rules::Game::can_deploy_carpet`. La touche E et les
  paires de gestes de C03 aboutissent à `sim::Command::Carpet`.
- `GameState::carpet` porte la durée restante (`left`) et l'instant
  de rupture (`broke`). `RulesSettings::carpet_duration` fixe la durée.
- `GameFlow::carpet_supply` choisit entre le stock du profil, l'essai
  unique de C42 et l'absence de protection pour le défi du jour.
- `progress::carpets` lit les compteurs par appareil `carpets_bought`
  et `carpets_used`. Une fusion peut réunir deux consommations du
  dernier Hoverboard hors ligne. `carpets_overlap` mémorise le plus grand
  déficit déjà compensé pour que l'achat suivant ajoute bien un Hoverboard.
- `GameShop::buy_carpet` achète une unité en boutique. Une commande
  de déploiement acceptée par `Game::step` appelle
  `rules::CarpetSupply::take_carpet` avant les collisions. `GameShop`
  enregistre la consommation et l'éventuel achat dans la même sauvegarde.
  Le tarif commun est `progress::kCarpetPrice`.
- `CarpetStarted`, `CarpetBroken` et `CarpetExpired` distinguent le
  déploiement, le sauvetage et la fin naturelle. Le sauvetage reprend
  le répit du bouclier de C25.
- `view::FrameContext::carpet` transmet la durée restante, la durée
  totale et l'instant de rupture au rendu. `CarpetMotion::update`
  calcule les orientations de l'appareil et du tissu. Le tapis pivote
  avec un léger retard autour de l'appui du train, sans modifier la
  trajectoire de la simulation.
- `ShopFrame` reçoit le stock (`carpets`) et le prix (`carpet_price`).
  `ShopInput::buy_carpet` distingue l'achat d'un Hoverboard des cinq
  améliorations. En vol, `HudFrame::carpet_left` et `carpet_duration`
  alimentent la jauge. La postcombustion la masque jusqu'à la fin de la
  descente.

### Premier modèle dans le jeu

« Piste de salon » mesure 17 m de large. Deux maillages réutilisés
forment ses seize bandes de 2 m. Sur l'aile volante, les tuyères masquaient
la broderie. Le tapis recule de 4,65 m pour laisser 3 m de tissu visibles
derrière les moteurs, tout en gardant la roue avant sur le tapis.
Le tissu se déroule de l'arrière
vers l'avant en 0,52 s et se rétracte dans les 0,48 dernières secondes.
Les franges laissent deux fils dorés pendant 0,13 s. Un choc fatal
consomme la protection et disperse des brins et des étincelles pendant
0,60 s. Une expiration naturelle ne produit pas cet éclatement.

## Tâches

- [x] T1 — Présenter plusieurs supports sous le même avion de ligne.
  Comparer les six figures, le vol, les esquives et les ruptures en vue
  de trois quarts et de derrière.

- [x] T2 — Établir la table des contacts et des protections avec C06,
  C10 et C25. Repérer une touche libre et vérifier que le double toucher
  peut cohabiter avec les glissements.

- [x] T3 — Présenter le support déployé, son témoin et sa rupture en vue de
  jeu sur l'avion de ligne et l'hélicoptère, en portrait et en paysage.

- [x] T4 — Ajouter l'activation et le sauvetage. Rejouer un même choc
  sans protection, avec tapis, avec bouclier et avec les deux. Couvrir
  le deuxième heurt, l'expiration et un obstacle encore traversé après le choc.
- [x] T5 — Intégrer les effets et le témoin. Vérifier les gestes sur téléphone,
  les commandes sur ordinateur, la pause, le jetpack et la fin de la
  protection au vol suivant. Vérifier la lisibilité sur chaque appareil de « Skins ».
- [x] T6 — Acheter des Hoverboards dans « Améliorations », recharger le profil,
  les utiliser dans un même vol puis en acheter un au geste suivant.
  Vérifier la fusion de deux profils, le solde insuffisant et l'absence
  de double débit en cas de gestes répétés.
- [x] T7 — Guider le premier double toucher dans C42. Contrôler le coût nul,
  la limite de temps et la disparition de la jauge après la protection.

## Critères de fin

- Je reconnais mon avion, sa livrée et son support en pleine partie.
  Le support laisse visibles la voie et les obstacles à venir.
- Je peux choisir quand me protéger, voir le temps restant et continuer à
  changer de couloir, sauter et me baisser.
- Un déploiement coûte une unité ou son prix en pièces. Une rupture ne
  coûte rien de plus. Mon stock restant me suit au vol suivant.
- Je peux me protéger une nouvelle fois au cours du même vol. Une fois
  le répit écoulé, un choc fatal termine la partie si je vole sans protection.

## Risques et questions ouvertes

Un double toucher involontaire peut dépenser un Hoverboard ou des pièces.
Comparer avec un bouton dédié si ce problème apparaît sur téléphone.
Vérifier que le tapis ne rend pas le bouclier inutile.

## Journal

- 2026-12-26 — L’utilisateur demande un tapis volant activable en vol. La réserve,
  le déclenchement et les interactions avec les autres aides restent à valider.
- 2026-12-26 — Après C47, l’utilisateur lance C46 en commençant par l'aspect de
  l'avion sur son support. La comparaison visuelle devient T1. Les anciennes
  tâches T1 à T4 deviennent T2 à T5. Le geste et les règles restent ouverts.
- 2026-12-26 — T1. Six silhouettes proposées et étude en 3D du tapis
  brodé sur l'Aerolis de la galerie. Dans `build/c46/`, les illustrations
  de recherche sont distinctes de l'étude 3D autonome `tapis.html`.
  Pause avant T2 pour le choix du premier modèle. Aucun changement en jeu.
- 2026-12-26 — T1, deuxième essai demandé par l’utilisateur. Six supports 3D
  compacts dans `build/c46/v2/index.html`, consultables hors ligne.
  Vues de trois quarts et de dos dans `front.png` et `rear.png`.
  Les aperçus `flight.png` et `wide.png` utilisent la galerie des Cimes
  avec un cadrage proche de celui du jeu. Le tapis et la valise ont été
  avancés pour dégager le ×2. La pause de T1 reste en place.
- 2026-12-26 — L’utilisateur demande de privilégier le mouvement et lance la
  réalisation de la maquette animée des six supports. Essai local avec
  l'Aerolis et vidéo de 33 s dans `build/c46/v3/` (`C46.mp4`).
  Pause avant T2 pour valider le rendu et le premier support.
- 2026-12-26 — T1. L’utilisateur apprécie les apparitions et demande une
  révision du vol continu. Comparaison interactive des six supports dans
  les Cimes, en portrait et paysage dans Chromium. Apparitions conservées
  dans la V3. La V4 reste à valider avant de passer aux règles.
- 2026-12-26 — T1. L’utilisateur demande d'animer aussi l'avion. La V5 isole
  ce mouvement sur les six supports dans les Cimes. Essai local à valider
  avant T2, sans changement des règles ni des collisions.
- 2026-12-26 — T1. L’utilisateur écarte le mouvement de la V5. La V6 privilégie
  les appuis de l'avion lors des manœuvres. Pause avant T2 pour valider
  le mouvement et choisir le premier support.
- 2026-12-26 — L’utilisateur ne juge pas la V6 plus crédible et demande de
  poursuivre C46 en autonomie. T2 identifie E comme touche libre et
  précise les priorités entre bouclier, tapis, heurts et capture. Essai
  des commandes et du sauvetage sans attendre le choix définitif de la posture.
- 2026-12-26 — T4, commandes et règles. Sur la graine 3, le choc frontal
  à 1 032,5 m termine le vol témoin. En WebGL2 dans Chromium, le vol
  continue après ce choc avec E sur l'Aerolis et un double toucher simulé
  sur l'hélicoptère. Les 77 groupes de `just test` passent. Journaux dans
  `build/c46/regles/` et `build/c46/integration/`. Les tâches restent
  décochées en attendant le contrôle complet, bloqué jusqu'ici par C52.
- 2026-12-26 — En WebGL2, deux touchers sur le ×2 ne dépensent que
  50 pièces. Sur une offre grisée, ils ne dépensent rien. Aucun des
  deux essais ne déploie le tapis. Sur 100 graines sans les raccords,
  la relecture retrouve uniquement le heurt connu de [C52](C52-collisions-toits.md)
  au pas 7 313 de la graine 21 (`build/c46/integration/world-100.log`).
- 2026-12-26 — T3 à T5, essai en jeu. Tapis brodé, témoin de réserve,
  jauge et rupture sur les quatre appareils. Le choc à 1 032,5 m sans
  protection, avec tapis, avec bouclier et avec les deux confirme la
  priorité du bouclier. Deux heurts simulés à 2 et 4 s montrent le départ
  des chasseurs à la rupture du tapis. Comparaisons locales dans
  `build/c46/integration/` (`Sauvetage.mp4` et `Bouclier-vs-tapis.mp4`).
  Pause, retour du jetpack et expiration vérifiés dans Chromium en WebGL2.
  Les 77 groupes de `just test` passent. Aucun nouvel avertissement de
  lint. Le tactile a été simulé. Essai sur téléphone physique, posture
  et validation des règles encore attendus.
- 2026-12-26 — T6. L’utilisateur écarte la limite d'un tapis par vol du premier
  essai. Il demande de pouvoir acheter des tapis à l'avance et en déployer
  plusieurs par partie, avec achat immédiat si le stock est vide.
- 2026-12-26 — L’utilisateur demande de retirer la lettre E de l'écran.
  Le raccourci clavier reste disponible.
- 2026-12-26 — L’utilisateur choisit « Hoverboard » comme nom en jeu. Le tapis
  volant désigne le premier modèle. Les clés de sauvegarde restent stables.
- 2026-12-26 — L’utilisateur demande de réserver l'affichage en vol au temps
  de protection restant et d'enseigner le double tap dans le tutoriel.
- 2026-12-26 — T6. Achat de deux Hoverboards, rechargement du jeu et
  deux déploiements en un vol sans débit supplémentaire. Avec un seul
  en stock, le deuxième geste dépense bien 50 pièces après la rupture.
  La boutique précise le coût à stock vide. Avec deux appareils simulés
  sur le serveur local, le second retrouve deux achats, une utilisation
  et un score de 302 sur un vol ordinaire (`stock-accounts/ordinary.log`).
- 2026-12-26 — T7. Dans Chromium en WebGL2, les consignes « Double tap »
  en portrait et « Double clic » en paysage déploient le modèle d'essai
  sans débit. Sur le parcours de la graine 3, la protection se brise
  à 2 628,9 m. L'icône et le temps restant disparaissent. Aucune
  consigne à la relance. Vidéo dans
  `build/c46/integration/Tutoriel-Hoverboard.mp4`. Les 92 tests ciblés
  et les 77 groupes de `just test` passent. Journaux natifs dans
  `build/c46/stock/`. Le test physique et la validation de l’utilisateur restent
  à faire. Le contrôle étendu du monde reste bloqué par C52.
- 2026-12-26 — T6 et T7. Vérification du tarif à stock vide en WebGL2.
  À 49 pièces, le geste reste sans effet. À 50, le déploiement est
  immédiat. Le film `build/c46/integration/Hoverboard-en-vol.mp4`
  montre un achat en boutique puis deux doubles touchers au cours du
  même vol. Compilations WebGL2 et WebGPU réussies.
- 2026-12-26 — L’utilisateur demande la clôture de C46 et la version **0.39.0**.
  Le tutoriel final montre les deux appuis sur le Hoverboard. La jauge
  n’apparaît que pendant la protection. Les essais WebGL2 en portrait et
  en paysage sont dans `build/c46/polish/`. Les deux versions web compilent.
  Les gestes sur téléphone ont été simulés dans Chromium. Il reste à
  les confirmer sur un appareil physique. Le contrôle Metal n’a pas été
  effectué sur ce poste Linux.
- 2026-12-26 — L’utilisateur autorise la publication sur le site et GitHub.
  Les 77 groupes de `just test` passent, avec 177 tronçons et 20 parcours
  sans blocage. T1 à T7 sont cochées sur décision de clôture. Le contrôle
  étendu reste distinct de cette validation. Sur les 100 parcours de C46,
  seule la graine 21 reproduit le heurt connu de [C52](C52-collisions-toits.md).
  Cette dérogation ne concerne que C46.
- 2026-12-26 — Le site affiche `0.39.0-api-f89f5664504e`. La compilation
  Linux du [workflow de publication](https://github.com/theking90000/Gregoire2Tours/actions/runs/52008580591)
  échoue avec Clang 19 et libstdc++ 14 sur `tutorial_.emplace()`. Définir
  le constructeur de `GameFlow::Tutorial` après la définition complète de
  `GameFlow` conserve les valeurs initiales et permet à `std::optional`
  de vérifier le constructeur. Pour reconstruire Linux, utiliser le
  correctif sur `main` après l’étiquette `v0.39.0`.
