# C59 — Optimiser les performances en jeu et le chargement

| Statut | Jalon | Dépend de |
|---|---|---|
| Brouillon | À placer | C20, C32, C56 |

## Objectif

Garder un pilotage fluide sur téléphone quand la piste se charge, pendant
une esquive ou au passage d’un monde à l’autre. Réduire les attentes au
démarrage et les à-coups lors de la sélection d’un appareil dans « Skins ».

## Périmètre

Reprendre les outils de [C20](C20-plateforme.md) et les réglages de
[C32](C32-reglages.md). Mesurer les sept décors et les sept personnages de
[C56](C56-finitions-brainrot.md). Rejouer les cas les plus coûteux après
les transitions de [C51](C51-transitions-mondes.md) et l’extension de la
flotte de [C48](C48-flotte.md). La première mesure sert de référence.

Conserver les règles de vol, les collisions, les scores et les achats.
Toute baisse de qualité visible ou modification des réglages proposés
au joueur demande une validation.

## Mesures proposées

| Situation | Mesurer | Comparer |
|---|---|---|
| Premier démarrage et réouverture | Délai jusqu’au titre utilisable, volume téléchargé | Cache vide et cache rempli, connexion identique |
| « Skins » | Attente avant affichage, images lentes, pic de mémoire | Premier passage puis second tour du catalogue |
| Trois minutes de vol | Images par seconde, 95ᵉ et 99ᵉ centiles du temps par image, part au-delà de 20 ms | Même parcours, appareil, résolution et qualité, avec et sans geste tactile |
| Changement de monde | Pires images et pic de ressources pendant le raccord | Vitesse normale et jetpack, notamment à Mons et Bruxelles |
| Vols successifs | Ressources conservées en revenant au menu | Après le premier vol puis après plusieurs reprises |

Reprendre les objectifs de C20 sur écran 60 Hz. Viser au moins 59 images/s
en moyenne sur trois minutes, au plus 1 % des images au-delà de 20 ms et
un accès au titre en moins de trois secondes sur la connexion de référence.
Indiquer l’appareil, la version, le navigateur, le moteur graphique et le
profil de qualité effectif. Distinguer appareil réel, émulation et rendu
logiciel. Les captures à cadence imposée servent aux comparaisons visuelles.

## Interfaces

Réutiliser `?perf=1`, `view::PerfRecording`, `PerfReport` et `check_budget`
dans `g2t/view/perf_recording.hpp`. Comparer les mesures avec le test de
résidence du catalogue dans `tests/view/model_cache_tests.cpp`. Distinguer
la capacité réservée des ressources effectivement utilisées pendant un vol.

## Tâches proposées

- [ ] T1 — Établir la référence sur une version optimisée, sans compilation
  concurrente. Répéter les parcours sur le même appareil. Localiser les
  ralentissements reproductibles et distinguer calcul, dessin et chargement.
  Comparer la 0.43.0 et la 0.44.0 sur téléphone physique, cache froid puis
  chaud. Vérifier la lisibilité de la première esquive, le confort de la
  caméra et les pics de particules au jetpack pendant les traversées de C51.
  Refaire le même parcours en 0.45.0 avec la flotte de C48, d’abord avec Aerolis
  puis avec l’hélicoptère Azur. Mesurer le carrousel de « Skins » à froid
  et après avoir parcouru les 33 livrées.

**⏸ Pause : validation par l'utilisateur** des priorités mesurées et des
éventuels compromis visuels.

- [ ] T2 — Traiter la cause principale observée. Comparer avant et après sur
  la même scène, puis vérifier que le coût ne se reporte pas sur une autre étape.
- [ ] T3 — Selon les relevés, réduire les pics restants au chargement, en
  boutique ou en transition. Contrôler le retour au menu et les vols successifs.
- [ ] T4 — Refaire les mesures avec la flotte complète. Vérifier WebGL2,
  WebGPU et la version native sur les appareils disponibles. Comparer les
  profils forcés puis le mode automatique. Consigner les limites et les
  écarts au budget pour la décision de publication. Chiffrer la place
  nécessaire aux seize livrées de [C49](C49-boites.md), pièces partagées
  comprises, et vérifier la marge au changement de décor.

## Critères de fin

Les mesures avant et après sont reproductibles. Chaque optimisation conservée
apporte un gain mesurable, sans perte de lisibilité, changement de trajectoire
ou dégradation du temps de réponse. Les objectifs mobiles sont vérifiés sur
téléphone réel. Les écarts éventuels sont chiffrés et soumis à validation.

## Risques et questions ouvertes

Un changement automatique de qualité ou un téléphone qui chauffe peut fausser
la comparaison. Relever les changements de profil et alterner les essais
avant et après correction. Éviter de conclure à partir d’une moyenne seule.

## Journal

- 2026-12-27 — Demande d’un chantier dédié aux performances. Fiche en
  brouillon, à lancer après C56. Cible proposée avec C48 en 0.45.0.
- 2026-12-27 — Essai sur copie avec les catalogues de C48 et C56 régénérés
  ensemble. Le test natif de C56 charge les 330 variantes et parcourt les
  paires de décors. Avec un remplacement et les 21 effets, le budget atteint
  **352 maillages sur 352** et **709 tampons sur 712**. Les seize livrées
  réservées à la galerie sont exclues de ce calcul. Refaire le contrôle
  après intégration et mesurer séparément la mémoire sur téléphone.
- 2026-12-27 — Le test de résidence après intégration de C48 confirme le
  maximum de 352 maillages et 709 tampons. Le coût sur téléphone physique
  reste à mesurer. La 0.44.0 sert de référence pour la flotte antérieure.
- 2026-12-27 — La 0.45.0 livre C48 seul. Elle sert de référence pour
  mesurer la flotte étendue avant les optimisations de C59.
