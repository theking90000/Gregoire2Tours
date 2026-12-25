# C42 — Tutoriels et présentation des obstacles

| Statut | Jalon proposé | Dépend de |
|---|---|---|
| Brouillon | J5 | C09, C14, C38 |

## Objectif

Aider un débutant à comprendre la première esquive à temps, dès le départ
si nécessaire. Éviter de répéter des indications déjà comprises au fil des vols.

## Périmètre

- Examiner le moment de la présentation, le geste à expliquer, la répétition
  et la mémorisation des obstacles déjà présentés, y compris au changement de décor.
- Garder hors périmètre les modèles des décors (C38 à C41), les collisions (C06)
  et la courbe générale de difficulté (C09).

## Décisions de conception

Le 2026-12-25, le propriétaire demande de conserver le comportement introduit
pendant C38. Le premier tronçon peut déjà présenter un obstacle. Cette possibilité
sert de point de départ pour comparer les propositions. Aucun changement de jeu
n’est validé dans ce brouillon.

## Interfaces

Dans `game/world/src/world.cpp`, `introduction` applique au premier tronçon
les mêmes conditions qu’aux présentations tirées ensuite. Les présentations
doivent être activées, tous les types du tronçon débloqués et un seul encore
inédit. Le tronçon doit respecter le plafond de difficulté et ne pas être
d’intensité forte (`Intensity::Intense`). `Block::presents` indique le type
retenu. Aucune nouvelle interface à ce stade.

## Tâches à discuter

- [ ] T1 — Décrire les premiers vols dans chaque décor jouable. Pour chaque
  cas (nouveau profil, retour, aides désactivées), relever le premier obstacle,
  l’aide attendue et ce qui sera mémorisé.
- [ ] T2 — Comparer une indication avant l’obstacle et une démonstration
  au moment de l’approche. Soumettre un exemple par geste et une règle de
  répétition après un échec.

**⏸ Pause : validation par l'utilisateur** du moment, du contenu et des répétitions.

- [ ] T3 — Essayer la variante retenue sur une première esquive. Vérifier
  que le joueur peut agir à temps et que le réglage de désactivation reste respecté.
- [ ] T4 — Vérifier les cas de T1 sur deux vols successifs et après rechargement
  du profil. Consigner les résultats et faire valider le ressenti.

## Critères de fin

- Le joueur identifie le geste avant le premier obstacle concerné.
- Au vol suivant, seules les aides prévues par la règle validée reviennent.
- Aucune présentation ne s’affiche lorsque le joueur les désactive.

## Risques et questions ouvertes

Une indication tardive peut cacher l’obstacle. Faut-il considérer un geste
comme acquis dès la présentation ou après une esquive réussie ? Une variante
du même obstacle dans un autre décor mérite-t-elle un rappel ?

## Journal

- 2026-12-25 — Brouillon créé à la demande du propriétaire. Les tutoriels
  ont leur propre chantier. L’implémentation issue de C38 reste inchangée.
