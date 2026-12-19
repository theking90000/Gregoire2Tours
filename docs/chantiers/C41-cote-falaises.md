# C41 — Décor : la côte et ses falaises

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J5 | C24, C22, C08 |

> Fiche écrite d'avance (2026-12-19, à la demande de l'utilisateur). Avant de la
> lancer, relire les tâches avec l'état laissé par C24.

## Objectif

Un décor aux **couleurs vives** : on vole au ras de la mer, le long de falaises
blanches, entre les phares, les voiliers et les ponts suspendus, avec des mouettes.
L'étage haut, c'est le **haut des falaises** ; le sol, c'est la **mer** (ou la plage).

## Périmètre

**Dans le périmètre :**
- 2 ou 3 **ambiances** (choix 1) ;
- le **sol** (mer, plage, rochers) et l'**étage haut** (haut des falaises, prairie) ;
- le **décor lointain** : îles, horizon marin, village de pêcheurs ;
- les **obstacles propres** (choix 2), avec leur signe d'esquive (C08) ;
- les **tronçons**, la **palette**, la **piste de départ** (piste au bord de la
  falaise) ;
- l'entrée de la côte dans la suite des décors (C24).

**Hors périmètre :** sa musique (C24, choix 5) ; les autres décors.

## Décisions de conception

**Choix à valider par l'utilisateur** (recommandations du chef de projet) :

1. **Ambiances** : *matin clair* (bleu et blanc), *plein été* (turquoise, sable
   chaud), *grain* (ciel gris, mer sombre, plus rare). *Recommandation : les trois.*
2. **Obstacles propres** :
   - **phare** → changer de couloir ;
   - **pont suspendu** : passer **dessous** (se baisser) ou rouler **sur son tablier**
     (étage haut) ;
   - **voilier** : son mât → changer de couloir ;
   - **falaise en surplomb** → se baisser ;
   - **arche marine** (rocher percé) → passer dans le trou, au bon couloir ;
   - **vol de mouettes** qui traverse les couloirs (obstacle mobile de C24).

   *Recommandation : ces six ; les mouettes en dernier, si les mobiles de C24 le
   permettent.*
3. **La mer sert de sol** : l'avion « roule » au ras de l'eau comme sur la rue, avec
   un sillage léger (effet de C18). *Pourquoi :* même règle de jeu (sol porteur, C05),
   image nouvelle.
4. **Reprendre les formes des tronçons existants** et écrire **8 à 12 tronçons
   propres** (falaises : montées et descentes entre la mer et l'étage haut).

## Interfaces

- (à remplir)

## Tâches

- [ ] T1 — **Ambiances** : 3 propositions, captures en jeu. *(critère : captures dans
  toutes les ambiances)*
- ⏸ **Pause : l'utilisateur choisit les ambiances**
- [ ] T2 — **Décor** dans l'atelier (mer, falaises, plage, îles, village, piste).
  *(critère : planches en contexte)*
- [ ] T3 — **Obstacles propres**. *(critère : planches en contexte, toutes
  ambiances)*
- ⏸ **Pause : l'utilisateur valide décor et obstacles**
- [ ] T4 — **Tronçons**. *(critère : `just check world`)*
- [ ] T5 — **Branchement** : palette, lisibilité, sillage, suite des décors.
  *(critère : `just check world web`)*
- ⏸ **Pause : l'utilisateur joue** (`just dev --biome=cote`)
- [ ] T6 — Retouches.

## Critères de fin

- Un décor vif, reconnaissable, dans toutes ses ambiances.
- La mer se lit comme un sol : on sait où l'on peut voler.
- Fluide sur téléphone (la mer ne doit pas coûter cher).

## Risques et questions ouvertes

- Une grande surface d'eau peut coûter cher en rendu sur téléphone : rester en faces
  plates, sans reflets.
- Le blanc des falaises peut éblouir : régler l'exposition (C16).

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon).
