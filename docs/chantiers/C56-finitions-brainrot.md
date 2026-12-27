# C56 — Brainrot, finitions et Brr Brr Patapim

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | À placer | C53 |

## Objectif

Reconnaître chaque personnage de dos à sa manière de bouger. Enchaîner un
virage, une esquive et un saut sans glissement des appuis ni changement
brusque de pose. Ajouter Brr Brr Patapim aux cinq personnages de [C53](C53-brainrot-italien.md).

## Périmètre

Priorité aux animations en partie. Revoir aussi les modèles, les matériaux,
les ombres, les effets des bonus, le cadrage et la présentation dans « Skins ».
Vérifier la lisibilité des contacts à vitesse réelle et sur téléphone.
Conserver les commandes, les trajectoires et les collisions communes aux avions.
[C48](C48-flotte.md) garde la refonte de la flotte. [C49](C49-boites.md)
gère l’obtention exclusive des Brainrot comme récompenses rares dès
l’arrivée des boîtes, y compris Brr Brr Patapim lorsqu’il sera disponible.

**Défaut signalé sur Bombardino Crocodilo** — Des surfaces scintillent
par moments (z-fighting). Localiser les faces concernées dans le modèle
affiché par le jeu. La zone exacte et la cause restent à confirmer.

## Décisions de conception proposées

- Comparer les mouvements à la 0.41.0 dans la même scène, à vitesse réelle
  puis au ralenti. La caméra de jeu permet de juger les gestes utiles au joueur.
- Commencer par Tung et Tralalero. Les jambes de Tung et les trois baskets
  du requin imposent deux façons différentes de prendre appui et de tourner.
- Adapter les gestes à chaque silhouette. Donner du retard aux peaux de
  Chimpanzini et à la trompe de Lirili. Faire sentir le poids de Bombardino
  en virage. Sur le Hoverboard, ancrer les appuis et laisser le corps réagir.
- Valider la silhouette et la démarche de Brr Brr Patapim avant de finaliser
  son modèle. Vérifier de face et de dos que les détails restent lisibles.

## Interfaces

Partir des sources de C53, du catalogue `tools/assets/crafts.mjs` et des
poses de `g2t/view/craft_look.hpp`. Comparer la pose du personnage à celle
du Hoverboard dans `scene_view.cpp`. Conserver les identifiants des cinq
personnages déjà achetés.

## Tâches

- [ ] T1 — Filmer les cinq personnages dans « Skins » et sur le même parcours.
  Relever les défauts de mouvement, d’échelle et de contact. Pour Bombardino,
  garder une séquence reproductible avec l’angle, la distance et la zone qui scintille.

**⏸ Pause : validation par l'utilisateur** du diagnostic et des gestes proposés.

- [ ] T2 — Corriger le z-fighting de Bombardino à sa source. Comparer les mêmes
  angles avant et après dans « Skins », en virage et en vol avec les hélices
  en mouvement. Vérifier les distances proches et lointaines sur le web et en natif.
- [ ] T3 — Montrer Tung et Tralalero en mouvement, de la foulée à la réception,
  avec et sans Hoverboard, puis lors du passage au jetpack et du retour.

**⏸ Pause : validation par l'utilisateur** des séquences avant/après en jeu.

- [ ] T4 — Reprendre Chimpanzini, Lirili et Bombardino séparément. Présenter
  une séquence par personnage avec changement de voie, saut, esquive et réception.
- [ ] T5 — Ajuster les cinq silhouettes, les matières, le cadrage de la boutique,
  les ombres et les effets. Comparer les contacts latéraux de Tung à ceux de l’avion.
- [ ] T6 — Présenter Brr Brr Patapim de face, de profil et de dos, puis une
  courte maquette animée à l’échelle de la piste.

**⏸ Pause : validation par l'utilisateur** du modèle, des mouvements et des
conditions d’obtention si C49 n’est pas encore livré.

- [ ] T7 — Intégrer le sixième personnage dans « Skins » et en partie. Vérifier
  sélection, équipement, sauvegarde, reprise et compatibilité avec les anciens achats.
- [ ] T8 — Comparer les six en portrait et paysage sur téléphone et ordinateur,
  contrôler les ressources graphiques et la fluidité, puis passer `just check web`.

## Critères de fin

- Chaque personnage a une démarche identifiable et réagit aux changements de voie.
- Les appuis ne patinent pas sur le Hoverboard. Les transitions restent fluides
  quand on enchaîne deux gestes ou qu’un bonus prend fin.
- Les surfaces de Bombardino restent stables dans les scènes de reproduction.
- Brr Brr Patapim est jouable et les cinq personnages déjà acquis restent disponibles.

## Risques et questions ouvertes

Le catalogue de C53 occupe 316 maillages sur 320 et 637 tampons sur 648.
Mesurer le coût du sixième modèle et de ses articulations avant de le finaliser.
Le contrôle de la lisibilité des contacts et l’essai sur téléphone restent à faire.

## Journal

- 2026-12-26 — L’utilisateur demande de reprendre l’ensemble des Brainrot, en priorité
  les animations, d’ajouter Brr Brr Patapim et de corriger le z-fighting de
  Bombardino Crocodilo. Fiche en attente de validation. Aucun travail lancé.
- 2026-12-27 — Lancement de T1 sur `c56-brainrot`. Examiner les cinq
  personnages et le scintillement de Bombardino avant validation des retouches.
