# C49 — Objets à collecter et boîtes de livrées

| Statut | Jalon | Dépend de |
|---|---|---|
| Brouillon | J7 | C11, C28, C44, C48 |

## Objectif

« J'ai quatre écussons sur cinq pour mon biplan. J'en ramasse un dernier
en vol. À l'arrivée, j'ouvre une boîte et je découvre une livrée inédite.
Je peux l'équiper tout de suite ou la retrouver plus tard au Hangar. »

## Périmètre

- Objets à ramasser en vol, progression entre les parties, attribution
  et ouverture des boîtes, équipement et synchronisation des récompenses.
- Les modèles et les motifs des livrées viennent de [C48](C48-flotte.md).
  Les boîtes sont gagnées en jouant. Aucun achat de boîte, avantage de
  pilotage ou changement du prix des livrées existantes.

## Décisions de conception proposées

1. **Un écusson aux couleurs de l'appareil piloté** à ramasser sur un
   trajet sûr, environ toutes les 30 secondes en vol ordinaire. Ne déplacer
   ni pièce, ni bonus, ni obstacle. Sauter l'occasion si aucun emplacement
   ne convient. Éviter la séquence du tutoriel et les phases en altitude.
   L'aimant reste réservé aux pièces.
2. **Cinq écussons donnent une boîte**, jusqu'à deux boîtes par appareil.
   Les écussons survivent aux accidents et au changement d'appareil.
   Avec sept écussons, une boîte est disponible et le compteur suivant
   indique 2/5. À dix, la collection de cet appareil est complète.
3. Chaque boîte révèle **une livrée exclusive de l'appareil piloté**.
   La première et la seconde ont chacune leur récompense fixée par C48.
   Avec huit appareils, cela donne seize livrées utilisables dès l'ouverture,
   sans doublon. Une collection terminée ne propose plus d'écussons.
4. En fin de partie, proposer **Ouvrir** ou **Plus tard** sans bloquer
   « Rejouer ». Retrouver les boîtes dans la fiche de l'appareil au Hangar.
   Enregistrer la livrée avant l'animation, puis proposer **Équiper**.
5. Pour chaque avion, additionner les prises enregistrées sur chaque
   téléphone ou ordinateur selon C28. Déduire les boîtes gagnées des seuils franchis,
   et les ouvertures des identifiants de livrées possédées. Ainsi, deux
   ouvertures hors ligne de la première boîte donnent la même livrée et
   ne consomment jamais la seconde. Aucun tirage à synchroniser.

## Interfaces

Réutiliser les placements vérifiés de C11 et C44, les compteurs cumulés et
les ensembles de la sauvegarde C30, la fusion de C28, les livrées possédées
de `g2t/progress/shop.hpp` et les célébrations de C37. Une livrée exclusive
doit rester distincte d'une livrée offerte ou achetable dans le catalogue.

## Tâches

- [ ] T1 — Vérifier les emplacements possibles sur les cinq décors et
  estimer les vols nécessaires pour une boîte. Décrire les états attendus
  à 4, 5, 7 et 10 prises, avec ou sans ouverture.

**⏸ Pause : validation par l'utilisateur** de l'objet, de la fréquence,
des seuils et du contenu des boîtes.

- [ ] T2 — Maquetter l'écusson sur le parcours, le compteur, l'ouverture
  et l'équipement au Hangar. Comparer à une pièce et à un bonus en portrait.

**⏸ Pause : validation par l'utilisateur** de la lisibilité et de la révélation.

- [ ] T3 — Ajouter le placement et la collecte. Vérifier sur les cinq
  décors que l'objet est accessible et que les parcours et bonus habituels
  restent identiques à séquence de départ égale.
- [ ] T4 — Enregistrer les prises et débloquer les récompenses. Vérifier
  un ancien profil, un redémarrage, deux appareils liés franchissant
  ensemble un seuil et deux ouvertures de la même boîte hors ligne.
- [ ] T5 — Intégrer le bilan, les boîtes en attente et les livrées de C48.
  Vérifier ouverture immédiate ou différée, interruption de l'animation,
  équipement sur un autre téléphone et fin de collection.

## Critères de fin

- Je peux gagner une boîte sur plusieurs vols, même si je termine par un
  accident. Changer d'avion préserve le compteur de chacun.
- Je peux ouvrir mes deux boîtes dans la même visite. Chaque livrée est
  différente, reste acquise et peut être équipée sans dépense.
- Après synchronisation, les appareils liés s'accordent sur les écussons,
  les boîtes disponibles et les livrées débloquées.

## Risques et questions ouvertes

Un jetpack long peut faire manquer des écussons. Mesurer la fréquence
réelle avec et sans départ aidé. Confirmer si deux boîtes par appareil
suffisent avant de produire toutes les livrées de C48.

## Journal

- 2026-12-26 — Martin demande des objets à récupérer pour gagner des
  boîtes débloquant des skins bonus. L'écusson, les seuils et les deux
  collections sont des propositions.
