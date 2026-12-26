# C46 — Tapis volant de secours

| Statut | Jalon | Dépend de |
|---|---|---|
| Brouillon | J7 | C03, C06, C25 |

## Objectif

« Je vois arriver une série de ponts. Je touche deux fois l'écran. Un tapis
se déroule sous mon avion. Je continue à piloter et, si je percute un pont,
le tapis se déchire et je poursuis mon vol. »

## Périmètre

- Une protection à déclencher soi-même, son geste, sa représentation sous
  chaque appareil, son témoin de disponibilité et son effet sur les collisions.
- Conserver le bouclier ramassé en vol. Aucun achat de tapis, nouvelle
  monnaie, résurrection après la fin de partie ou changement de trajectoire.

## Décisions de conception proposées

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
4. Dessiner un tapis original, avec des bandes de tissu qui ondulent et des
   franges qui se détachent à l'impact. Laisser visibles le nez de l'appareil,
   le sol et les obstacles. Les dimensions de collision restent celles de l'avion.

## Interfaces

Réutiliser les gestes de C03, les décisions de fin de partie de
`rules::Game`, le répit du bouclier et les événements de vol de C25.
L'état du tapis appartient à la partie. Le témoin à l'écran le reflète,
sans ajout au profil ni aux cinq bonus améliorables.

## Tâches

- [ ] T1 — Établir la table des contacts et des protections avec C06,
  C10 et C25. Repérer une touche libre et vérifier que le double toucher
  peut cohabiter avec les glissements.

**⏸ Pause : validation par l'utilisateur** du geste, de la réserve et des règles.

- [ ] T2 — Présenter le tapis déployé, son témoin et sa rupture en vue de
  jeu sur l'avion de ligne et l'hélicoptère, en portrait et en paysage.

**⏸ Pause : validation par l'utilisateur** de la lisibilité et du mouvement.

- [ ] T3 — Ajouter l'activation et le sauvetage. Rejouer un même choc
  sans protection, avec tapis, avec bouclier et avec les deux. Couvrir
  le deuxième heurt, l'expiration et un obstacle encore traversé après le choc.
- [ ] T4 — Intégrer les effets et le témoin. Vérifier les gestes sur téléphone,
  les commandes sur ordinateur, la pause, le jetpack et la remise à zéro
  au vol suivant. Vérifier la lisibilité sur chaque appareil du Hangar.

## Critères de fin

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
