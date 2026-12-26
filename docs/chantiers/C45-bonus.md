# C45 — Accès aux améliorations et durée du jetpack

| Statut | Jalon | Dépend de |
|---|---|---|
| Brouillon | J7 | C43 |

## Objectif

Depuis l'accueil, atteindre les cinq améliorations en un geste. Même au
niveau maximal, le jetpack (« Postcombustion » dans le jeu) doit rendre
la main au pilote assez vite pour qu'il continue à esquiver les obstacles.

## Périmètre

- Faciliter la découverte des améliorations permanentes et réduire le temps
  ajouté par les achats de postcombustion.
- Garder le Hangar, les niveaux acquis et les quatre autres bonus. L'achat
  pour un seul départ relève de [C47](C47-depart.md).

## Décisions de conception proposées

1. Ajouter un raccourci **Améliorer** avec une flèche de progression près
   du Hangar. Il ouvre directement l'onglet Bonus existant. Retour ramène à
   l'accueil. Le trophée et le départ en un geste gardent leur place.
   Cela révise la décision 1 de [C43](C43-ameliorations.md).
2. Conserver les 12 secondes offertes et ajouter **2 secondes par niveau**.
   Le premier achat garde sa valeur et les gains suivants deviennent prévisibles.

| Niveau | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---:|---:|---:|---:|---:|---:|
| Durée actuelle (s) | 12 | 14 | 18 | 24 | 32 | 42 |
| Durée proposée (s) | 12 | 14 | 16 | 18 | 20 | 22 |

3. Appliquer cette durée en partie ordinaire et en défi du jour. Garder les
   prix, la fréquence, la vitesse, les pièces en altitude et la protection
   à l'atterrissage. On pourra ainsi juger l'effet de la durée seule.

## Interfaces

Réutiliser la navigation de l'accueil (`view::Flow`) et l'onglet de
`ShopScreen`. Les prix et niveaux viennent de `g2t/progress/shop.hpp`.
La boutique, les jauges et C47 doivent lire la même durée dans
`rules::PowerUpRules`. Aucun nouveau champ de sauvegarde prévu.

## Tâches

- [ ] T1 — Relever sur un même parcours, aux niveaux 1, 3 et 6, le temps
  sans pilotage vertical et les pièces accessibles. Conserver ces trois
  mesures pour comparer les réglages.

**⏸ Pause : validation par l'utilisateur** du raccourci et des six durées.

- [ ] T2 — Maquetter l'accueil en portrait et paysage, petit téléphone
  compris. Montrer le trajet jusqu'au prix de la prochaine amélioration.

**⏸ Pause : validation par l'utilisateur** de la maquette.

- [ ] T3 — Relier le raccourci au Hangar. Vérifier au toucher et au clavier
  qu'une ouverture ne déclenche ni dépense ni départ.
- [ ] T4 — Appliquer la courbe et reprendre les trois mesures de T1.
  Vérifier la concordance entre prix affiché, durée annoncée et durée en vol
  sur un profil existant, puis le retour au pilotage sur les cinq décors.

## Critères de fin

- Je peux consulter les cinq bonus en un geste et acheter comme avant.
- Mon jetpack niveau 6 reste au niveau 6 et dure 22 secondes si la courbe
  proposée est retenue. Mon aimant niveau 6 dure toujours 50 secondes.

## Risques et questions ouvertes

Les derniers achats perdent de la valeur. Confirmer le maintien de leurs
prix avant T3. Face au risque d'encombrer l'accueil, examiner aussi la
maquette avec le bouton « Préparer le vol » de C47.

## Journal

- 2026-12-26 — Demande de Martin. Accès simplifié et réduction des gains
  de durée à planifier. Emplacement, prix et courbe à valider.
