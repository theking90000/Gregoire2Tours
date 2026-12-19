# C34 — Publication web et sortie 1.0

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | Sortie 1.0 | C20 |

## Objectif

Le jeu est en ligne et se met à jour tout seul. Quand une version est terminée (son
étiquette `v0.N.0` envoyée sur GitHub), GitHub construit et publie le site, sans
aucune commande à la main. On peut revenir à la version précédente en un clic. Sur
téléphone, le jeu s'installe comme une appli (icône sur l'écran d'accueil, plein
écran), se lance sans réseau, et prend toujours la dernière version au démarrage
quand le réseau est là.

Ce qu'on doit constater à la fin : envoyer une étiquette suffit à mettre le jeu à jour
à son adresse publique ; le jeu installé sur un téléphone affiche la nouvelle version
dès le lancement suivant la publication.

## Périmètre

**Dans le périmètre :**
- publication automatique du site sur **GitHub Pages** à chaque étiquette de version,
  bascule d'un coup, retour arrière ;
- pas de mélange entre l'ancienne et la nouvelle version pendant une mise à jour
  (fichiers mis en cache) ;
- appli web installable sur Android et iPhone, jeu sans réseau, mise à jour au
  démarrage ;
- mode d'emploi de la publication (`docs/PUBLIER.md`) ;
- **plus tard** : envoi sur ton propre serveur par SSH, quand tes clés sont prêtes
  (T7, facultative pour clore le chantier).

**Hors périmètre** (et chantier qui s'en charge) :
- tests sur GitHub à chaque envoi (refusé par l'utilisateur le 2026-12-19 : les
  tests restent locaux) ;
- APK Android natif et sa construction par GitHub Actions (C35) ;
- version ordinateur et ses archives (C36) ;
- page « Release » GitHub avec fichiers à télécharger : utile quand il y aura un APK
  ou une archive à proposer (C35, C36). Le jeu a déjà son écran « Nouveautés » ;
- nom de domaine personnalisé (à décider plus tard, se branche sur Pages sans
  changer le reste) ;
- signatures, stores (plus tard).

## Décisions de conception

1. **Hébergement : GitHub Pages**, publié par GitHub Actions (« source : GitHub
   Actions ») : pas de serveur à gérer, HTTPS fourni (donc WebGPU sur téléphone),
   bascule atomique d'une version à l'autre. Le dépôt **reste privé** (exigence de
   l'utilisateur) : son compte GitHub Pro permet Pages sur un dépôt privé (le site,
   lui, est public). Validé le 2026-12-19.
2. **Adresse** : `https://theking90000.github.io/Gregoire2Tours/`, donc la base
   `/Gregoire2Tours/` (`just build /Gregoire2Tours/`, la base est déjà un paramètre).
3. **On publie à chaque étiquette `v*`**, pas à chaque envoi sur `main` : `main` peut
   contenir un chantier à moitié fait, une étiquette marque une version validée par
   l'utilisateur (règle existante de clôture). Une publication manuelle reste
   possible (bouton « Run workflow » avec une étiquette, ou `main` pour un essai).
   Validé le 2026-12-19.
4. **Retour arrière = republier l'étiquette précédente** avec ce même bouton :
   aucune infrastructure en plus.
5. **Pas de workflow de tests** (choix de l'utilisateur, 2026-12-19) : la
   publication construit les deux versions web sur une machine Linux de GitHub
   (`just build`), sans lancer les tests, qui restent locaux (AGENT.md §10).
6. **Pas de mélange de versions** : chaque version charge ses `assets/` et son
   `CHANGELOG.md` sous une adresse propre à la version (par exemple `?v=0.25.0`), pour
   qu'un téléphone ne garde pas l'ancien catalogue avec le nouveau programme.
7. **Jeu sans réseau et mise à jour au démarrage** (validé, précisé par
   l'utilisateur le 2026-12-19 : « bien DL les updates au démarrage si nouveau
   trouvé », jamais une vieille version servie par le cache). Un *service worker*
   garde la version installée pour jouer sans réseau. **Au démarrage**, la coque
   demande au réseau le numéro de la version publiée (sans cache) ; s'il diffère,
   elle télécharge la nouvelle version entière (avec la barre de chargement) et la
   lance tout de suite. Sans réseau, ou si la réponse tarde (quelques secondes), elle
   lance la version gardée. Jamais de changement en pleine partie.
8. **Envois sur GitHub autorisés pendant tout C34** (accord de l'utilisateur,
   2026-12-19) : `git push` de `main` et `git push --tags`, lancer des workflows,
   activer Pages. **Seule contrainte : le dépôt reste privé** (ne jamais changer sa
   visibilité).
9. **L'ancien site `/greg2/` sur ton serveur** reste tel quel jusqu'à T7.
10. **Pas de pause** (choix de l'utilisateur, 2026-12-19 : il ne peut pas tester) :
    T1 à T6 se font d'une traite ; les vérifications sont automatiques (navigateur
    sans écran) et décrites au journal.

## Interfaces

- `.github/workflows/publish.yml` (« Publier ») : publication sur GitHub Pages à chaque
  étiquette `v*` envoyée, ou à la main (`gh workflow run publish.yml -f ref=v0.24.0`,
  ou bouton « Run workflow » avec le champ « Version à publier » ; vide = la branche
  choisie). Le workflow tourne toujours depuis le fichier de la branche choisie (`main`)
  et construit la version demandée : on peut donc republier une étiquette plus
  ancienne que le workflow (`v0.24.0`). Ubuntu 24.04, Emscripten de `.emsdk-version`
  de la version publiée (emsdk mis en cache), bun 1.4.5, just 1.59.0, Ninja ;
  historique et étiquettes complets (`fetch-depth: 0`) pour le numéro de version ;
  `just build /Gregoire2Tours/` ; un seul déploiement à la fois (`concurrency: pages`).
- Réglages GitHub (T1) : Pages activé, source « GitHub Actions » (`build_type:
  workflow`) ; l'environnement `github-pages` accepte `main` (par défaut) et les
  étiquettes `v*` (règle ajoutée, sinon une étiquette envoyée serait refusée au
  déploiement). Dépôt toujours privé.
- `docs/PUBLIER.md` : publier, revenir en arrière, et (T7) le serveur.

## Tâches

- [x] T1 — Publication sur GitHub Pages : workflow déclenché par une étiquette `v*`
  ou à la main (étiquette ou `main`) ; Linux, outils fixés en version (Emscripten,
  bun ; sokol-shdc l'est déjà) ; étiquettes récupérées pour le numéro de version ;
  `just build /Gregoire2Tours/` ; Pages activé (source : GitHub Actions), dépôt
  toujours privé. *(critère : une exécution verte ; `curl` sur le site rend la page,
  les deux `.wasm`, le catalogue et `CHANGELOG.md` ; durée notée au journal)*
- [ ] T2 — Pas de mélange de versions (décision 6) et types de fichiers servis par
  Pages (`.glb`, `.ogg`, `.wasm`, `.md`). *(critère : deux publications successives ;
  toutes les adresses de la seconde portent son numéro de version)*
- [ ] T3 — Appli installable : manifest complété (identifiant, adresse de départ,
  portée, orientation), réglages iPhone vérifiés. *(critère : Chrome sans écran juge
  la page installable ; manifest valide)*
- [ ] T4 — Sans réseau et mise à jour au démarrage (décision 7). *(critère, en
  navigateur sans écran : 1. hors ligne après une visite, le jeu se lance ; 2. après
  une nouvelle publication, le lancement suivant montre la nouvelle version, pas
  l'ancienne ; 3. réseau très lent : la version gardée se lance quand même)*
- [ ] T5 — Mode d'emploi : `docs/PUBLIER.md` (publier une version, revenir en
  arrière, lire un échec de publication) ; `AGENT.md` §9 ; règle de clôture dans
  `docs/MANAGER.md`, méthode 3 (envoyer l'étiquette). *(critère : la procédure
  décrite est celle qui a servi en T6)*
- [ ] T6 — Essai de bout en bout : publier `main` à la main, puis revenir en arrière
  sur `v0.24.0` et republier `main` ; vérifier à chaque fois les critères de T2 et
  T4 sur le vrai site. *(critère : le journal décrit les trois publications et ce qui
  a été vérifié)*
- [ ] T7 — **Plus tard, facultative** : envoi sur ton serveur par SSH avec un
  utilisateur dédié (pas root), une version par dossier, bascule par lien
  symbolique, retour arrière. Attend que l'utilisateur ait créé l'utilisateur et la
  clé (secret GitHub). *(critère : une étiquette met à jour le serveur et Pages)*

## Critères de fin

- Envoyer une étiquette met à jour le site en quelques minutes ; republier
  l'étiquette précédente le remet comme avant.
- Le jeu s'installe sur ton téléphone, s'ouvre en plein écran, se lance en mode
  avion, et prend la nouvelle version au démarrage quand il y en a une.
- `docs/PUBLIER.md` suffit pour publier sans aide.

## Risques et questions ouvertes

- **Minutes GitHub Actions** (dépôt privé, compte Pro) : 3 000 minutes par mois ;
  Linux seulement, une publication par version ; durée mesurée en T1.
- **Sauvegardes** : elles sont rangées par adresse de site. Un joueur de `/greg2/`
  ne retrouve pas son record sur github.io (pas de transfert prévu).
- **Service worker** : mal fait, il peut bloquer une vieille version ; d'où la
  vérification du numéro au démarrage, sans cache, et les essais de T4 et T6.
- **Pas de pause** : l'utilisateur jouera la version en ligne à la clôture
  seulement ; ce que le navigateur sans écran ne peut pas voir (rendu, toucher,
  installation réelle sur iPhone) est listé dans le rapport final.
- Pages ne permet pas d'en-têtes HTTP personnalisés : sans effet aujourd'hui
  (l'AudioWorklet à l'essai n'en a pas besoin, C20 T6).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet. Choix de
  l'utilisateur : GitHub Pages d'abord, son serveur par SSH plus tard ; pas de page
  de version GitHub (le jeu a déjà ses Nouveautés).
- 2026-12-19 — Fiche validée (statut Planifié). Choix de l'utilisateur : compte
  GitHub Pro, dépôt qui reste privé ; publication à chaque étiquette ; pas de workflow
  de tests ; sans réseau avec mise à jour au démarrage ; envois sur GitHub autorisés
  pendant tout C34 ; T1 à T6 sans pause.
