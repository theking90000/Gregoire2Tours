# C40 — Décor : le canyon désertique

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J5 | C24, C22, C08 |

> Fiche écrite d'avance (2026-12-19, à la demande de l'utilisateur). Avant de la
> lancer, relire les tâches avec l'état laissé par C24.

## Objectif

Le décor de la **vitesse** : on file au fond d'un canyon de roche rouge, entre des
parois proches, sous des arches naturelles, avec les plateaux (mesas) en hauteur. Les
parois qui défilent près de l'avion donnent une forte sensation de vitesse, avec
**peu de modèles** à faire (la roche se répète bien).

## Périmètre

**Dans le périmètre :**
- 2 ou 3 **ambiances** (choix 1) ;
- le **sol** (lit de rivière à sec, sable) et l'**étage haut** (rebords et plateaux de
  roche) ; les **parois** du canyon de chaque côté ;
- le **décor lointain** : buttes, mesas, ciel immense ;
- les **obstacles propres** (choix 2), avec leur signe d'esquive (C08) ;
- les **tronçons**, la **palette**, la **piste de départ** (piste de terre battue) ;
- l'entrée du canyon dans la suite des décors (C24).

**Hors périmètre :** sa musique (C24, choix 5) ; les autres décors.

## Décisions de conception

**Choix à valider par l'utilisateur** (recommandations du chef de projet) :

1. **Ambiances** : *plein midi* (lumière écrasante, ombres courtes), *fin de journée
   rouge* (parois en feu, ombres longues), *nuit de lune* (bleu, plus rare).
   *Recommandation : les trois, la nuit rare ; si la nuit gêne la lecture des
   obstacles, on la retire.*
2. **Obstacles propres** :
   - **arche rocheuse** : basse → **se baisser** ; haute, avec un rebord → sauter
     dessus (étage haut) ;
   - **pilier de roche** (cheminée de fée) → changer de couloir ;
   - **éboulis** au sol → **sauter** ;
   - **pont de corde** entre deux rebords → se baisser (ou passer dessus depuis
     l'étage haut) ;
   - **resserrement** : une paroi avance et ferme un couloir → changer de couloir ;
   - **montgolfière** qui dérive (obstacle mobile de C24, modèle partagé avec la
     campagne).

   *Recommandation : ces six ; le resserrement est la signature du canyon.*
3. **Les parois sont proches mais jamais un piège** : elles bordent les trois
   couloirs (le choc contre la paroi au bord existe déjà, C05) ; seul le resserrement
   annoncé ferme un couloir.
4. **Reprendre les formes des tronçons existants** et écrire **8 à 12 tronçons
   propres**, avec des passages plus serrés (sans changer la difficulté, C09).

## Interfaces

- (à remplir)

## Tâches

- [ ] T1 — **Ambiances** : 3 propositions, captures en jeu. *(critère : captures dans
  toutes les ambiances)*
- ⏸ **Pause : l'utilisateur choisit les ambiances**
- [ ] T2 — **Décor** dans l'atelier (parois, lit à sec, mesas, piste). *(critère :
  planches en contexte)*
- [ ] T3 — **Obstacles propres**. *(critère : planches en contexte, toutes
  ambiances)*
- ⏸ **Pause : l'utilisateur valide décor et obstacles**
- [ ] T4 — **Tronçons**. *(critère : `just check world`)*
- [ ] T5 — **Branchement** : palette, lisibilité, suite des décors. *(critère : `just
  check world web`)*
- ⏸ **Pause : l'utilisateur joue** (`just dev --biome=canyon`)
- [ ] T6 — Retouches.

## Critères de fin

- On sent la vitesse plus que dans les autres décors.
- Les arches et les resserrements se lisent tôt, même en fin de journée.
- Fluide sur téléphone.

## Risques et questions ouvertes

- Roche rouge partout : les obstacles risquent de se fondre dans les parois ; jouer
  sur la lumière et le contour (C16).

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon).
