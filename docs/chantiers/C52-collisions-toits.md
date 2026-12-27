# C52 — Heurts latéraux contre les toits

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Hors jalon | C06, C07, C44 |

## Objectif

Garantir qu'une trajectoire annoncée comme sûre passe effectivement sans
heurter un toit. Conserver les collisions légitimes sur les flancs des
obstacles et les montées de face par rampe ou escalier.

## Périmètre

Avant correction, six raccords sur 31 329 et un parcours sur 100 échouaient à la relecture
des commandes par la simulation. Les 177 tronçons isolés passent. Le constat
précède [C45](C45-bonus.md) et ne suffit pas à prouver qu'un passage est
impossible à jouer. Les bonus, la vitesse et la difficulté sont hors périmètre.

### Cas relevés en 0.36.0

| Monde | Premier tronçon | Second tronçon | Contact à 275 m/s |
|---|---|---|---:|
| Campagne | `hay-steps` | `stairs-roofs` | 3 006,8 m |
| Canyon | `split-mesa` | `stairs-roofs` | 2 388,1 m |
| Cimes | `roofs-slalom` | `stairs-roofs` | 2 209,3 m |
| Cimes | `roofs-slalom.mirror` | `twin-stairs` | 2 291,8 m |
| Cimes | `stairs-over-the-site.mirror` | `warehouse-steps` | 2 333,1 m |
| Port | `stairs-over-the-site.mirror` | `warehouse-steps` | 2 333,1 m |

Le parcours de graine 21 touche le flanc d'un toit à 33 888,7 m, au pas
7 313. Les mesures de C45 retrouvent ce même contact après intégration.
Le journal de référence local est dans `build/c45/controle.log`.

## Décisions de conception

- Comparer le trajet retenu par le validateur et sa relecture pas à pas,
  depuis le dernier changement de couloir avant le contact.
- Déterminer pour chaque cas si le problème vient du trajet choisi, de la
  collision ou du raccord. Ne modifier que le mécanisme mis en cause.
- Conserver les marges de sécurité et tous les cas contrôlés. Le passage
  d'une autre trajectoire n'explique pas à lui seul l'échec de la première.

## Interfaces

Partir du contrôle des tronçons et de la relecture de [C07](C07-monde.md),
puis des contacts de [C06](C06-collisions.md). Reprendre les cas de
montée documentés dans C07 après `1e596e0`.

## Tâches

- [x] T1 — Reproduire la graine 21 avec `just world-check --seeds 22 --pairs 0`.
  Comparer les six raccords au rapport initial et localiser la première
  divergence. Présenter le diagnostic et la correction envisagée.

- [x] T2 — Corriger la cause et couvrir un cas représentatif par cause.
  Vérifier une montée de face et un heurt latéral légitime.
- [x] T3 — Rejouer les sept cas et vérifier le monde complet. Comparer les
  résultats aux mesures de référence, y compris les autres tronçons.

## Critères de fin

Les six raccords et la graine 21 passent. Le contrôle complet réussit,
la difficulté reste inchangée et les flancs des toits restent solides.

## Risques et questions ouvertes

Plusieurs causes peuvent produire le même message. Documenter séparément
les divergences observées avant de choisir une correction commune.

## Journal

- 2026-12-26 — L’utilisateur clôture C45 et demande une fiche distincte pour
  les collisions. Reprise des constats existants. Aucun diagnostic lancé.
- 2026-12-26 — Sur `mons-bruxelles`, le départ de Bruxelles à la graine 19
  avec les transitions de contrôle toutes les 10 s reproduit un heurt
  à 20 237,8 m (pas 4 769). Au pas précédent, le nez dépassait le bord de
  la voie de 5,6 cm. Le validateur considérait déjà la montée comme frontale
  alors que la simulation applique encore sa marge de coin de 50 cm.
  Dans cette branche, la recherche conserve le contrôle du flanc dans cette
  marge. La boîte balayée, les collisions en vol et la difficulté sont
  inchangées. Le [test de relecture](../../tests/world/feasibility_tests.cpp)
  reproduit le cas `roofs-slalom` → `stairs-roofs` à 2 209,3 m avant correction.
  Cette vérification sur sept mondes ne clôt pas le chantier sur `main`.
- 2026-12-26 — Correctif intégré sur `main` avec `dcba0b2`. Sur les cinq
  décors d'origine, les six raccords et la graine 21 passent avec le
  validateur corrigé.
- 2026-12-26 — L’utilisateur valide la clôture de C52 en **0.40.0**. Le contrôle
  ciblé sur les cinq décors d’origine reproduit les six heurts avant le
  correctif et aucun après. La graine 21 passe sur les deux configurations
  de cinq et sept décors (`build/revue-mons/`). Le contrôle complet des sept
  décors sur `mons-bruxelles` a validé 213 tronçons, 45 369 raccords et
  2 000 parcours sans blocage (`build/validation/full.log` sur cette branche).
  Pour T3, les contrôles ont été réalisés séparément. La clôture reprend
  ce rapport et les essais ciblés. Le binaire de `world-check` recompilé
  sur `main` est identique à celui de la branche. La commande globale
  `just check world` n’a pas été relancée à la clôture.
  `just test` réussit sur `main` avec 78 groupes, 213 tronçons et 20 parcours.
  Les collisions du jeu et la difficulté restent inchangées.
