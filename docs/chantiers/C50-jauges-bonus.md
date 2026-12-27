# C50 — Finitions des jauges de bonus en vol

| Statut | Jalon | Dépend de |
|---|---|---|
| En cours | À placer | C12, C25, C45 |

## Objectif

L’utilisateur voit des bonus commencer avec une jauge déjà vide d'environ un quart.
À la prise, le disque doit paraître plein. À mi-durée, il en reste la moitié.
Le pilote doit reconnaître le bonus et voir ce qu'il lui reste d'un coup d'œil.

## Périmètre

Les cinq jauges en vol, leur apparition, leur remise à plein et leur disparition.
Examiner aussi la lisibilité de plusieurs effets simultanés sur petit écran.
Les niveaux du Hangar, les prix et les durées de [C45](C45-bonus.md)
restent inchangés.

## Décisions de conception proposées

- Comparer le temps restant, la fraction transmise à l'affichage et la
  première image visible. Le constat de 75 % concerne ce que voit le joueur.
  L'origine du décalage reste à établir.
- Conserver le disque de [C25](C25-power-ups.md), qui se vide depuis midi
  dans le sens horaire. Vérifier le cercle entier, le contraste de la partie
  écoulée et la place du symbole au centre.
- Une reprise remet le seul bonus concerné à plein. La pause fige les
  jauges. Un choc peut toujours consommer le bouclier avant la fin de sa durée.

## Interfaces

Comparer `rules::PowerUpRules::duration` au temps restant fourni par
`view::HudFrame::power_ups` et à la durée pleine de `HudFrame::durations`.
Suivre le dessin de `power_up_badge` jusqu'au secteur de `ui::Batch::pie`.

## Tâches

- [ ] T1 — Relever la première fraction affichée à la prise et au
  renouvellement pour les cinq bonus aux niveaux 1 et 6. Comparer les
  valeurs à l'image observée et isoler la première divergence.

**⏸ Pause : validation par l'utilisateur** du diagnostic et du rendu visé.

- [ ] T2 — Corriger le décalage à sa source et revoir le dessin des jauges.
  Présenter le même bonus à 100 %, 75 %, 50 % et 25 % de temps restant,
  puis les cinq ensemble, en portrait et paysage.
- [ ] T3 — Vérifier dans le jeu la prise, le cumul, la pause, la reprise
  et la fin d'effet en natif et sur le web. Vérifier un profil déjà amélioré.

## Critères de fin

- Dès la première image visible, je vois un disque plein sans quart manquant.
- Le temps écoulé et la portion vidée concordent. Les symboles restent
  identifiables pendant le clignotement final.

## Risques et questions ouvertes

Une animation d'entrée peut masquer le début de l'effet. Ne pas rallonger
le bonus ni retarder le compte à rebours pour compenser un défaut visuel.

## Journal

- 2026-12-26 — L’utilisateur signale un départ visuel aux trois quarts et demande
  de revoir l'affichage des bonus. Finition séparée de C45, à planifier.
- 2026-12-27 — Lancement de T1 sur `c50-jauges`. Comparer les temps et
  le premier affichage des cinq bonus pour validation avant T2.
