# C47 — Achat du score ×2 et du jetpack au départ

| Statut | Jalon | Dépend de |
|---|---|---|
| Brouillon | J7 | C28, C29, C42, C45 |

## Objectif

« J'ai 250 pièces. Je sélectionne le score ×2 et le jetpack pour 200 pièces.
Je décolle avec les deux effets actifs et il me reste 50 pièces. Si je
rejoue, je repars gratuitement. »

## Périmètre

- Achat facultatif en pièces du jeu pour **un vol ordinaire**, depuis
  l'accueil ou l'écran de fin. Les deux bonus se choisissent séparément.
- Les améliorations permanentes restent dans [C45](C45-bonus.md).
  Aucun abonnement, achat en argent réel ou renouvellement automatique.

## Décisions de conception proposées

1. Un bouton secondaire **Préparer le vol** ouvre les deux offres, avec
   leur durée, le total et le solde après achat. « Décoller · 200 pièces »
   confirme les deux ensemble. Annuler efface le choix. Toucher pour jouer
   ou « Rejouer » hors du panneau lance toujours une partie gratuite.
2. Essayer **50 pièces pour le score ×2** et **150 pour le jetpack**.
   Le premier double les points uniquement. Le second permet aussi de
   récupérer des pièces en altitude. Comparer son coût aux gains en T1.
3. Débiter une seule fois après contrôle du solde au lancement effectif.
   Les durées acquises commencent au premier instant de vol contrôlable,
   après la séquence de décollage. Un même bonus repris en vol repart
   à pleine durée. Deux ×2 successifs ne donnent jamais ×4.
4. Garder le tutoriel et le défi du jour sans achat de départ. Proposer
   de conserver les scores ordinaires au classement, les mêmes effets étant
   accessibles sur le parcours. Faire valider cet avantage au départ.

## Interfaces

Réutiliser `progress::standing`, les dépenses par appareil et la fusion de
[C28](C28-synchronisation.md). Transmettre le choix au départ dans
`rules::Game` et appliquer les bonus de C25 aux durées de C45. Le choix
en attente reste local à l'écran. Garder les contrôles de score de C29.

## Tâches

- [ ] T1 — Comparer les pièces accessibles en altitude aux niveaux 1 et 6
  avec le prix proposé. Vérifier les limites de score de C29 pour un
  départ combiné avec le multiplicateur de missions maximal.

**⏸ Pause : validation par l'utilisateur** des prix, des modes et du classement.

- [ ] T2 — Maquetter les deux entrées et le panneau, avec un solde suffisant
  puis insuffisant. Montrer aussi le départ gratuit sur petit écran.

**⏸ Pause : validation par l'utilisateur** du parcours d'achat.

- [ ] T3 — Relier confirmation et dépense. Vérifier annulation, solde modifié
  depuis l'ouverture, double appui, sauvegarde impossible et reprise hors
  ligne. Un achat refusé ne retire aucune pièce et n'active aucun effet.
- [ ] T4 — Intégrer les quatre départs possibles. Vérifier la première
  seconde de vol, la pause, la reprise du même bonus et la relance gratuite.
  Confirmer la dépense sur un second appareil et le traitement du score.

## Critères de fin

- Je peux partir gratuitement sans étape supplémentaire, ou choisir un ou
  deux bonus dont le coût et la durée sont visibles avant de payer.
- Les jauges sont pleines au départ et le solde ne baisse qu'une fois.
  Le vol suivant n'a gardé aucune sélection.

## Risques et questions ouvertes

Le cumul vitesse et score ×2 peut trop favoriser les départs payants.
Comparer les scores à durée égale avant validation finale. Si le départ
échoue après confirmation, éviter tout débit sans contrepartie.

## Journal

- 2026-12-26 — Martin demande le ×2 et le jetpack dès le début du vol.
  Prix, accès et conditions de compétition proposés, à valider.
