# C23 — Vérifications rapides (outillage de développement)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | transverse (avant J3) | C07, C09 (`world-check`), C16 (`just smoke`) |

## Objectif

Rendre les vérifications **rapides sans les rendre moins exigeantes** *(demandé par
l'utilisateur, 2026-12-11 : « il faut que ça reste du code propre mais exécuté sans la
lourdeur inutile » ; une tâche d'une heure devrait en prendre dix minutes)*. Quand le
chantier est fini :

- `just test` donne sa réponse en **moins de 15 s** après un petit changement
  (aujourd'hui ≈ 80 s) ;
- chaque vérification lourde a **sa propre commande**, lancée quand le travail touche
  ce qu'elle vérifie, et **toujours** avant de clore une tâche ;
- les règles « quoi lancer, quand » sont écrites dans `AGENT.md` et dans le modèle de
  brief de `docs/MANAGER.md`, pour que les sous-agents ne relancent plus tout à
  chaque commit ;
- rien n'est retiré : aucun test supprimé, aucune règle de lint assouplie, aucune
  vérification de faisabilité affaiblie.

## Mesures de départ (2026-12-11, Mac 10 cœurs, rien à recompiler)

| Étape | Temps | Remarque |
|---|---|---|
| `ctest` (native-debug, ASan + UBSan) | 30 s | un seul exécutable de tests, lancé seul : rien en parallèle |
| `world-check --seeds 100` (dans `just test`) | 47 s | dont ≈ 42 s pour les 10 816 paires de tronçons ; demande aussi un build native-release |
| `world-check --seeds 100 --pairs 0` | 5 s | tronçons seuls et parties |
| `just lint` (clang-tidy) | 54 s | tous les fichiers, un seul processus |
| `just fmt-check`, `just test-assets` | ≈ 1 s | — |
| `just smoke` (C16) | 2 à 3 min | AGENT.md le demande avant chaque commit de rendu |

## Périmètre

**Dans le périmètre :**
- découper `just test` : tests + vérification rapide des tronçons par défaut ; la
  vérification complète (paires, centaines de seeds) dans une commande à part
  (`just world-check` existe : en faire la vérification « monde » officielle) ;
- **paralléliser** ce qui tourne en série : tests (découpage du binaire doctest en
  morceaux lancés en parallèle par `ctest`, ou options de doctest), clang-tidy
  (plusieurs processus) ;
- `just lint` sur les **fichiers modifiés** (par rapport au dernier commit ou à
  `main`) en plus de la version complète ;
- une commande de **fin de tâche** (`just check`, par exemple) qui lance tout ce qui
  est requis, avec des options selon la nature du travail (monde, rendu, web) ;
- les règles écrites (AGENT.md §10, §11 ; MANAGER.md, modèle de brief) ;
- un tableau des temps avant/après.

**Hors périmètre :**
- la performance du jeu lui-même (C20) ;
- l'intégration continue (CI) en ligne : rien n'est poussé sans accord ;
- changer le contenu des tests ou des règles de lint (seulement leur façon de
  tourner).

## Décisions de conception

Validées par l'utilisateur le 2026-12-11.

1. **Trois niveaux de vérification.**
   - **Rapide** (`just test`, à chaque commit, < 15 s visé) : tous les tests C++ et
     JS, la vérification de chaque tronçon seul et quelques seeds, `fmt-check`.
   - **Ciblée** (selon ce que la tâche touche) : `just world-check` complet si
     tronçons, difficulté ou génération du monde ; `just smoke` si rendu, shaders ou
     ambiances ; compilations web si shaders ou coque web ; `just lint` sur les
     fichiers modifiés.
   - **Fin de tâche** (`just check`, avant de cocher une tâche) : tout, lint complet
     compris. Une tâche n'est jamais cochée sans.
2. **Les tests restent en native-debug** (ASan + UBSan) : c'est ce qui attrape les
   erreurs de mémoire. On gagne en les lançant en parallèle, pas en retirant les
   sanitizers.
3. **Rien n'est supprimé ni affaibli** : même nombre de tests, mêmes règles, même
   vérification des paires ; un test compte le nombre de cas avant/après.
4. **Les règles sont écrites là où les agents les lisent** (AGENT.md et le brief) :
   c'est la vraie cause des tâches d'une heure (tout relancé à chaque commit).

## Interfaces

*(À remplir pendant le chantier.)*

## Tâches

- [ ] T1 — **Mesurer** : temps de chaque étape, et le détail du binaire de tests
  (suites les plus lentes). *(critère : tableau dans la fiche)*
- [ ] T2 — **Tests en parallèle** : découper l'exécution des tests pour que `ctest`
  les lance sur plusieurs cœurs, sans en perdre un. *(critère : même nombre de cas,
  temps divisé)*
- [ ] T3 — **Trois niveaux** : `just test` rapide, `just world-check` complet à part,
  `just lint` complet et sur fichiers modifiés (en parallèle), `just check` de fin de
  tâche avec ses options. *(critère : `just test` < 15 s après un petit changement ;
  `just check` lance tout)*
- [ ] T4 — **Règles écrites** : AGENT.md §9, §10, §11 et modèle de brief de MANAGER.md ;
  tableau avant/après. *(critère : un agent sait quoi lancer et quand sans
  demander)*
- ⏸ Pause : validation par l'utilisateur (il lance `just test` et `just check` et
  regarde les temps).

## Critères de fin

- `just test` répond en moins de 15 s après un petit changement.
- Les vérifications complètes tournent toujours avant de clore une tâche.
- Aucun test, aucune règle ni aucune vérification n'a disparu.

## Risques et questions ouvertes

- **Les tests qui partagent un état** (fichiers, globales) peuvent casser une fois
  lancés en parallèle : à repérer en T2, à corriger plutôt qu'à remettre en série.
- **Un agent qui ne lance que le rapide** et oublie la fin de tâche : d'où la règle
  écrite et `just check` comme seule porte pour cocher une tâche.

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`) à la demande
  de l'utilisateur, après C16 ; mesures de départ ci-dessus.
- 2026-12-11 — Fiche **validée par l'utilisateur** (statut `Planifié`).
- 2026-12-11 — Chantier démarré (statut `En cours`) par un sous-agent : T1 à T4, pause avant validation.
