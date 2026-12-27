# C58 — Revoir le tutoriel du premier vol

| Statut | Jalon | Dépend de |
|---|---|---|
| Brouillon | À placer | C42, C46, C47 |

## Objectif

Au premier départ, comprendre où aller, quand sauter, quand se baisser et
comment déployer le Hoverboard. Garder l’obstacle en vue pendant chaque
consigne et comprendre quand le vol libre reprend.

## Périmètre

Revoir la séquence de [C42](C42-tutoriels.md) et l’essai gratuit du
[Hoverboard](C46-tapis.md) sur écran tactile, au clavier et à la souris.
Examiner le texte, les gestes animés, leur placement, les ralentissements
et la transition vers la partie normale. Aucun défaut précis n’est présumé.

Conserver le départ immédiat, la limite de 30 secondes réelles, la sortie
sur une portion dégagée et l’absence d’achats pendant le vol guidé.
Le tutoriel reste réservé au premier départ. Le défi du jour garde son
parcours et ses règles. Toute évolution de ces choix attend une validation.

## Pistes à valider

- Montrer un geste à la fois, au moment où le joueur peut l’exécuter.
  Vérifier que le symbole et le texte laissent voir la voie à prendre.
- Distinguer visuellement un glissement d’un double appui. Vérifier si
  le joueur comprend que le Hoverboard est activé grâce à sa jauge.
- Observer les transitions quand le joueur agit tôt, hésite ou ne répond
  pas. Choisir les changements en fonction du diagnostic.

## Interfaces existantes

Suivre le premier départ dans `GameProgress::first_departure`, les obstacles
dans `World::start_tutorial` et `clear_tutorial`, le rythme dans
`GameFlow::flight_frame` et les indications dans `view::FlightHint`.

## Tâches proposées

- [ ] T1 — Observer le premier vol actuel en portrait et paysage. Pour les
  quatre gestes, noter ce que voit le joueur, le temps dont il dispose
  et ce qui se produit en cas d’erreur. Présenter les points à améliorer.

**⏸ Pause : validation par l'utilisateur** du diagnostic et des priorités.

- [ ] T2 — Comparer la séquence actuelle à une maquette des changements
  retenus, à vitesse de jeu et sur petit écran.

**⏸ Pause : validation par l'utilisateur** de la présentation et du rythme.

- [ ] T3 — Intégrer les changements validés. Vérifier les gestes anticipés,
  les erreurs, l’attente jusqu’à 30 secondes et la reprise du vol.
- [ ] T4 — Vérifier l’essai gratuit sans débit, le premier défi du jour,
  l’abandon, la relance et un profil existant. Tester un téléphone et un ordinateur.

## Critères de fin

Le joueur peut réussir chaque geste dès sa première indication sans perdre
de vue l’obstacle. Une action réussie est appliquée une seule fois.
La sortie reste sûre, y compris à l’expiration du délai. Les parties
suivantes commencent sans aide imposée.

## Risques et questions ouvertes

Un texte lisible à l’arrêt peut masquer un obstacle pendant le mouvement.
Évaluer les changements à vitesse réelle. La priorité entre présentation,
rythme et apprentissage des gestes reste à définir après T1.

## Journal

- 2026-12-27 — Fiche demandée pour une révision ultérieure du tutoriel.
  Aucune tâche lancée.
