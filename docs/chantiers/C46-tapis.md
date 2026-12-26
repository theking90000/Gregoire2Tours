# C46 — Tapis volant de secours

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J7 | C03, C06, C25 |

## Objectif

« Je vois arriver une série de ponts. Je touche deux fois l'écran. Un tapis
se déroule sous mon avion. Je continue à piloter et, si je percute un pont,
le tapis se déchire et je poursuis mon vol. »

## Périmètre

- Une protection à déclencher soi-même, son geste, sa représentation sous
  chaque appareil, son témoin de disponibilité et son effet sur les collisions.
- Conserver le bouclier ramassé en vol. Aucun achat de tapis, nouvelle
  monnaie, résurrection après la fin de partie ou changement de trajectoire.

## Direction visuelle demandée

L'avion a beau savoir voler, il voyage sur un tapis. Le gag doit se lire
depuis la caméra du joueur. Conserver la silhouette et la livrée de l'avion
quand on change de support. Prévoir des skins de tapis ou de hoverboards
qui pourront différer par leur forme et leur mouvement.

Martin demande des supports plus petits et plus proches de l'univers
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
vérifier la place laissée aux boutons de C47. Modèle et mouvements à valider.

## Règles proposées, à valider après le choix visuel

1. **Un tapis offert par vol ordinaire**, disponible dès la fin du décollage.
   Double toucher ou double clic, touche dédiée au clavier. Le premier
   toucher ne retarde jamais une esquive. Exclure les gestes sur Pause,
   les glissements, le tutoriel et le défi du jour pour le premier essai.
2. **15 secondes ou un accident fatal**. Un heurt léger garde ses conséquences.
   Le tapis sauve d'un choc frontal ou du deuxième heurt qui mettrait fin
   au vol. Il disparaît même sans accident à l'expiration. Le joueur doit
   choisir son moment.
3. Le bouclier absorbe toujours le premier choc. Un choc ne consomme jamais
   les deux protections. Après un sauvetage, reprendre le bref répit de C25
   et faire décrocher les chasseurs. Pendant le jetpack, bloquer l'activation
   et suspendre le temps d'un tapis déjà déployé.
4. Conserver les dimensions de collision de l'avion quel que soit le support.
   Une frange qui effleure un obstacle ne doit pas consommer la protection.

## Interfaces

Réutiliser les gestes de C03, les décisions de fin de partie de
`rules::Game`, le répit du bouclier et les événements de vol de C25.
L'état du tapis appartient à la partie. Le témoin à l'écran le reflète,
sans ajout au profil ni aux cinq bonus améliorables.

## Tâches

- [ ] T1 — Présenter plusieurs supports sous le même avion de ligne.
  Comparer la vue de trois quarts et la silhouette vue de derrière.

**⏸ Pause : validation par l'utilisateur** du premier modèle à essayer.

- [ ] T2 — Établir la table des contacts et des protections avec C06,
  C10 et C25. Repérer une touche libre et vérifier que le double toucher
  peut cohabiter avec les glissements.

**⏸ Pause : validation par l'utilisateur** du geste, de la réserve et des règles.

- [ ] T3 — Présenter le support déployé, son témoin et sa rupture en vue de
  jeu sur l'avion de ligne et l'hélicoptère, en portrait et en paysage.

**⏸ Pause : validation par l'utilisateur** de la lisibilité et du mouvement.

- [ ] T4 — Ajouter l'activation et le sauvetage. Rejouer un même choc
  sans protection, avec tapis, avec bouclier et avec les deux. Couvrir
  le deuxième heurt, l'expiration et un obstacle encore traversé après le choc.
- [ ] T5 — Intégrer les effets et le témoin. Vérifier les gestes sur téléphone,
  les commandes sur ordinateur, la pause, le jetpack et la remise à zéro
  au vol suivant. Vérifier la lisibilité sur chaque appareil de « Skins ».

## Critères de fin

- Je reconnais mon avion, sa livrée et son support en pleine partie.
  Le support laisse visibles la voie et les obstacles à venir.
- Je peux choisir quand me protéger, voir le temps restant et continuer à
  changer de couloir, sauter et me baisser.
- Un accident évité use mon tapis une seule fois. Une fois le répit écoulé,
  un autre choc fatal termine bien la partie si je n'ai plus de protection.

## Risques et questions ouvertes

Un double toucher involontaire peut gaspiller le seul tapis du vol.
Comparer avec un bouton dédié si ce problème apparaît sur téléphone.
Vérifier que le tapis ne rend pas le bouclier inutile.

## Journal

- 2026-12-26 — Martin demande un tapis volant activable en vol. La réserve,
  le déclenchement et les interactions avec les autres aides restent à valider.
- 2026-12-26 — Après C47, Martin lance C46 en commençant par l'aspect de
  l'avion sur son support. La comparaison visuelle devient T1. Les anciennes
  tâches T1 à T4 deviennent T2 à T5. Le geste et les règles restent ouverts.
- 2026-12-26 — T1. Six silhouettes proposées et étude en 3D du tapis
  brodé sur l'Aerolis de la galerie. Dans `build/c46/`, les illustrations
  de recherche sont distinctes de l'étude 3D autonome `tapis.html`.
  Pause avant T2 pour le choix du premier modèle. Aucun changement en jeu.
- 2026-12-26 — T1, deuxième essai demandé par Martin. Six supports 3D
  compacts dans `build/c46/v2/index.html`, consultables hors ligne.
  Vues de trois quarts et de dos dans `front.png` et `rear.png`.
  Les aperçus `flight.png` et `wide.png` utilisent la galerie des Cimes
  avec un cadrage proche de celui du jeu. Le tapis et la valise ont été
  avancés pour dégager le ×2. La pause de T1 reste en place.
