# C44 — Stabilisation de la 0.35.1

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Après J5 | C09, C11, C25 |

## Objectif

Dans les longues parties, les pièces doivent montrer une trajectoire sûre
et les bonus doivent trouver leur place. Le vol garde son rythme actuel.

## Périmètre et décisions

- Reproduire les neuf échecs de tests relevés pendant C43 et distinguer
  les attentes périmées des erreurs de placement.
- Conserver la vitesse, la difficulté, les obstacles et leur espacement
  approuvés par le propriétaire. Garder les contrôles du monde actifs.
- Aucun changement de durée ou de prix des bonus. J6 reste à planifier.
- Interrompre la file de pièces avant une manœuvre dont l'arc ne peut
  pas être placé. Si un bonus manque de place, chercher une position
  plus tôt dans le même couloir, en gardant la marge avant l'esquive.
- Distinguer une montée continue d'une vraie marche, même quand l'avion
  monte de plus de deux mètres pendant un pas de simulation.

## Interfaces

Aucune modification des interfaces publiques.

## Tâches

- [x] T1 — Corriger les placements et les tests, ajouter les vérifications
  de régression et lancer `just check world`.

## Critères de fin

- Les tests passent et les 20 départs de référence de trois minutes aux
  cimes ne signalent plus de placement dangereux ou impossible.
- Le contrôle complet des parcours passe. Comparer la progression à celle
  de la 0.35.0 pour vérifier que les corrections préservent la difficulté.

## Journal

- 2026-12-25 — Lancement demandé par le propriétaire en 0.35.1, sans
  changement de vitesse ni de difficulté. Référence de départ `a5869aa`.
- 2026-12-25 — État initial reproduit sur les cimes. Sur les 20 premières
  parties de trois minutes, 12 signalent un bonus sans place et 5 une file
  de pièces menant à la charge d'un hélicoptère. Neuf tests natifs échouent.
  Le suivi des rampes confond aussi les fortes montées par pas de simulation
  avec une marche à partir d'environ 490 m/s.
- 2026-12-25 — Première vérification après correction. Les 20 départs de
  trois minutes passent dans chaque décor. La comparaison de la progression
  sur 2 000 parcours de huit minutes donne les mêmes vitesses, difficultés,
  obstacles et pauses par minute que la 0.35.0. Empreinte des mondes
  `0xdf2e14218fa8c278` avant et après. Les rapports locaux de comparaison
  sont dans `build/c44/revue/`.
- 2026-12-25 — Essai complémentaire à très grande vitesse, avec un départ
  directement à trois minutes (`--start-time 180 --seconds 60 --seeds 20 --pairs 0`).
  Sur les cimes, la recherche standard ne trouve pas de chemin
  pour les départs 9 et 19. Les deux passent en rejouant dans la simulation
  les gestes trouvés par une recherche plus fine dans un outil temporaire.
  Le 9 passe en cherchant à chaque pas et le 19 avec un temps de réaction simulé
  de 0,35 s. La marge de sécurité reste d'un mètre. Ces essais ne modifient
  ni les règles du jeu ni les critères du contrôle standard.
- 2026-12-25 — Sur quatre minutes, les départs 307 et 315 révèlent deux
  bonus trop proches d'une esquive après une tour. Les avancer dans la zone
  libre du même couloir résout les deux cas. Le diagnostic des placements
  seuls passe sur 2 000 départs de quatre minutes. Les deux exemples sont
  couverts par les tests.
- 2026-12-25 — 950 tests natifs et 180 tests JavaScript réussis, avec
  les contrôles mémoire actifs en natif. Aucun avertissement de l'analyse
  statique sur les neuf fichiers touchés. WebGL2 et WebGPU compilés
  (avertissement de version de Binaryen, 134 au lieu de 133). Pas d'essai
  sur téléphone physique.
- 2026-12-25 — Correctifs dans `d672607`. Le contrôle du monde passe sur
  177 tronçons, 31 329 raccords et 2 000 parties de trois minutes, avec
  2 298 720 pièces et 46 662 emplacements de bonus vérifiés.
- 2026-12-25 — `just check world` réussi en entier sur le correctif final
  avec un cache Emscripten local en écriture. Les huit avertissements de
  l'analyse complète concernent des fichiers inchangés. Empreinte et
  progression identiques à la 0.35.0 sur le rapport final. Journal local
  dans `build/c44/revue/validation.log`. Fin du travail local. L’utilisateur demande
  de conserver ces commits et de passer à J6 sans publier de version.
