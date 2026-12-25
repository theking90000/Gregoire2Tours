# C42 — Tutoriel du premier vol

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | J5 | C03, C09, C14, C38 |

## Objectif

Apprendre à piloter en jouant dès la première partie. L’avion approche lentement
de quelques obstacles simples. Le jeu montre le geste, ralentit puis attend
le joueur si nécessaire. Au bout de 30 secondes au plus, le vol continue
normalement. Le tutoriel ne revient jamais sur ce profil.

## Décisions du propriétaire — 25/12/2026

- Une seule séquence, au début de la toute première partie.
- Montrer le geste à faire à l’approche de chaque obstacle. Ralentir le vol,
  puis l’arrêter avant le choc tant que le geste attendu manque.
- Limiter le tutoriel à 30 secondes. Aucun rappel après un échec, un abandon,
  un changement de décor ou une relance du jeu.
- Conserver les réglages actuels de vitesse et de difficulté hors tutoriel.

## Déroulé validé

| Obstacle | Geste montré | Résultat |
|---|---|---|
| Pilier devant l’avion | Glisser vers la voie libre | L’avion change de voie. |
| Bloc bas | Glisser vers le haut | L’avion saute par-dessus le bloc. |
| Traverse basse | Glisser vers le bas | L’avion passe dessous. |

Montrer un doigt animé sur écran tactile ou la flèche correspondante au clavier.
Laisser l’obstacle visible. Dès le bon geste, l’appliquer une seule fois et
reprendre le vol, même si le joueur agit pendant le ralenti. Un autre geste ne
valide pas l’étape. Après la dernière esquive, retirer l’aide aussitôt.

**Durée maximale.** Compter 30 secondes réelles à partir du début
du vol guidé, attente et ralenti compris. À l’échéance, même si le joueur
n’a pas bougé, retirer l’aide et reprendre sur une portion dégagée. Le joueur
ne doit pas s’écraser à cause de la fin du tutoriel.

## Interfaces et périmètre

- C03 fournit les gestes et les touches. Pendant l’arrêt, continuer à lire
  les commandes et à animer l’indication pendant que l’avion et le monde restent figés.
- C14 enregistre les parties à leur fin. Pour couvrir une fermeture en plein
  tutoriel, mémoriser le début de la première partie dès le décollage. Un profil
  ayant déjà joué avant la mise à jour passe directement au vol normal.
- C09 et C38 peuvent déjà placer un obstacle inédit dès le premier tronçon.
  Garder cette génération ordinaire sans déclencher d’aide sur les vols suivants.
  Conserver le parcours commun du défi du jour (C31).
- Réutiliser les obstacles et les collisions existants. Aucune modification
  des modèles, de la vitesse générale ou de la courbe de difficulté.

## Tâches

- [ ] T1 — Préparer les trois exemples et le passage au vol libre. Préciser
  le cas où le tout premier départ est un défi du jour.

- [ ] T2 — Réserver la séquence au premier départ. Vérifier les profils existants,
  l’abandon et le redémarrage en cours de séquence.
- [ ] T3 — Montrer les gestes, ralentir, attendre puis exécuter la commande.
  Vérifier la réponse anticipée, le mauvais geste et l’absence de réponse.
- [ ] T4 — Vérifier les cinq décors, le tactile et le clavier, puis une deuxième
  partie et une relance. Faire valider le ressenti.

## Critères de fin

- Le joueur franchit les obstacles avec ses propres gestes. Il peut agir
  dès l’apparition de la consigne et ne percute rien pendant l’attente.
- La séquence se termine au dernier geste ou à 30 secondes au plus tard.
- Aucun vol ultérieur ne déclenche de consigne, de ralenti ou d’arrêt guidé.

## Journal

- 2026-12-25 — Création du brouillon à la demande du propriétaire.
- 2026-12-25 — Le propriétaire limite le tutoriel à la première partie et
  à 30 secondes. Cette décision remplace les pistes de rappels entre les vols.
  Le décompte pendant l’arrêt et la sortie dégagée restent proposés.
- 2026-12-25 — Le propriétaire valide les trois gestes, le délai de 30 secondes
  attente comprise et la reprise dégagée. Lancement en une passe avec tests ciblés.
