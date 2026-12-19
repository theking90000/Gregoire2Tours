# C39 — Décor : la campagne et ses éoliennes

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J5 | C24, C22, C08 |

> Fiche écrite d'avance (2026-12-19, à la demande de l'utilisateur). Avant de la
> lancer, relire les tâches avec l'état laissé par C24 (et C38 s'il est fait).

## Objectif

Un décor **calme et lumineux** : on vole bas au-dessus de champs, de fermes et de
villages, entre les éoliennes et les lignes électriques, avec des montgolfières dans
le ciel. Le plus **facile à lire** des décors : il repose les yeux entre deux décors
plus chargés.

## Périmètre

**Dans le périmètre :**
- 2 ou 3 **ambiances** (choix 1) ;
- le **sol et l'étage haut** : champs, chemins, toits de granges, silos, meules ;
- le **décor lointain** : collines, villages, clochers, haies ;
- les **obstacles propres** (choix 2), avec leur signe d'esquive (C08) ;
- les **tronçons**, la **palette**, la **piste de départ** (une piste en herbe) ;
- l'entrée de la campagne dans la suite des décors (C24).

**Hors périmètre :** sa musique (C24, choix 5) ; les autres décors.

## Décisions de conception

**Choix à valider par l'utilisateur** (recommandations du chef de projet) :

1. **Ambiances** : *matin de printemps* (vert tendre, rosée), *midi d'été* (blé doré,
   ciel bleu franc), *soir doré* (ombres longues). *Recommandation : les trois.*
2. **Obstacles propres** :
   - **éolienne** : son mât → changer de couloir ; ses pales **tournent** mais restent
     hors des couloirs (décor vivant, pas un piège) ;
   - **ligne haute tension** entre deux pylônes : basse → **sauter**, haute → **se
     baisser** (flèche sur les boules de balisage) ;
   - **pylône** → changer de couloir ;
   - **silo** et **grange** : un mur → changer de couloir, ou monter sur le toit par
     une rampe (meules de foin) ;
   - **montgolfière** qui **dérive** lentement d'un couloir à l'autre (obstacle mobile
     de C24).

   *Recommandation : ces cinq ; une éolienne dont les pales passent dans un couloir
   serait plus difficile à lire, on la garde pour plus tard.*
3. **Reprendre les formes des tronçons existants** (cimes, port) quand elles vont à la
   campagne, et écrire **8 à 12 tronçons propres**. Plus d'espace entre les
   obstacles que dans les autres décors (décor « respiration »), sans toucher à la
   difficulté (C09).
4. **Les obstacles d'abord** : le vert et le jaune des champs ne doivent pas couvrir
   le code des esquives.

## Interfaces

- (à remplir)

## Tâches

- [ ] T1 — **Ambiances** : 3 propositions, captures en jeu. *(critère : captures dans
  toutes les ambiances)*
- ⏸ **Pause : l'utilisateur choisit les ambiances**
- [ ] T2 — **Décor** dans l'atelier (champs, fermes, silos, collines, villages, piste
  en herbe). *(critère : planches en contexte)*
- [ ] T3 — **Obstacles propres** (dont éoliennes animées et montgolfière mobile).
  *(critère : planches en contexte, toutes ambiances)*
- ⏸ **Pause : l'utilisateur valide décor et obstacles**
- [ ] T4 — **Tronçons**. *(critère : `just check world`)*
- [ ] T5 — **Branchement** : palette, lisibilité, suite des décors. *(critère : `just
  check world web`)*
- ⏸ **Pause : l'utilisateur joue** (`just dev --biome=campagne`)
- [ ] T6 — Retouches.

## Critères de fin

- Un décor reposant, reconnaissable, dans toutes ses ambiances.
- Les lignes électriques se lisent (sauter ou se baisser) sans hésiter.
- Fluide sur téléphone, malgré les éoliennes qui tournent.

## Risques et questions ouvertes

- Les câbles fins se voient mal de loin, surtout sur petit écran : balisage et
  épaisseur à régler en jeu.

## Journal

- 2026-12-19 — Fiche écrite par le chef de projet (Brouillon).
