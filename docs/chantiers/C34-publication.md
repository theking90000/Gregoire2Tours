# C34 — Publication web et sortie 1.0

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | Sortie 1.0 | C20 |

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

Précisions prises pendant la réalisation (2026-12-19, par l'agent du chantier) :

11. **Adresse par version = un dossier par build** (décision 6) : les données du jeu
    (`assets/`, `CHANGELOG.md`) sont publiées sous `v/<build>/`, `<build>` étant
    `git describe` (`0.24.0` pour l'étiquette, `0.24.0-11-ga24eaab` pour `main` après
    elle). Pas `?v=0.25.0` : `main` et l'étiquette qui la précède portent le même
    numéro (essais de T6), et un paramètre aurait demandé de toucher au code de
    chargement du jeu. Le dossier ne demande que de donner `<base>v/<build>/` comme
    base aux deux builds Wasm (le chemin des assets y est déjà compilé) : aucun
    changement de C++. Le reste du site (JS, `.wasm`) porte déjà l'empreinte de son
    contenu (Vite).
12. **Retour arrière par le champ « Version à publier »** (décision 4) : le bouton
    « Run workflow » lancé *sur* une étiquette exige que le workflow existe dans
    cette étiquette, ce qui n'est pas le cas de `v0.24.0` et des précédentes. Le
    workflow tourne donc depuis `main` et construit la version écrite dans le champ
    `ref`.
13. **Une version différente, pas seulement plus récente** (décision 7) : au
    démarrage, la page prend la version publiée dès qu'elle diffère de la sienne ;
    un retour arrière arrive donc aussi sur les téléphones. Une version d'avant C34
    republiée (pas de `version.json`) : le service worker est retiré et la page
    rechargée depuis le site.
14. **Délai de 3 s** pour la réponse du site au démarrage (décision 7, « quelques
    secondes ») ; la version gardée se lance au-delà. Toute la version est gardée
    (les deux builds WebGPU et WebGL2, ~5 Mo, ~2 Mo compressés) ; les fichiers
    inchangés d'une version à l'autre (même empreinte) ne sont pas retéléchargés. À
    la première visite, le service worker s'installe une fois le jeu chargé, pour ne
    pas ralentir son chargement.
15. **Manifest** : `orientation: any` (le jeu se joue en portrait et en paysage) ;
    `id` = `/Gregoire2Tours/` (celui que Chrome recommande) ; description « Grégoire2Tours
    C++ Édition » et nom sous l'icône iPhone « Greg2Tours » (le `short_name`
    existant) — choisis par l'utilisateur le 2026-12-19.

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
- `docs/PUBLIER.md` : publier, revenir en arrière, lire un échec, le téléphone (T5) ;
  et (T7) le serveur.
- `just build [base]` : la version se nomme par `git describe` (`G2T_WEB_BUILD` pour
  Vite) ; données du jeu dans `dist/v/<build>/` (builds Wasm configurés avec
  `<base>v/<build>/`) ; `dist/version.json` (`{"build": "…"}`) ; `dist/sw.js` ;
  `<meta name="g2t-build">` dans la page. Rien de tout cela en dev (`just web`).
- `web/src/service-worker.js` (devient `dist/sw.js`, précédé de `BUILD` et `FILES`
  par le greffon `g2t-publication` de `web/vite.config.ts`) : cache `g2t-<build>`
  rempli en entier à l'installation (progression envoyée aux pages, message
  `{type: "g2t:update", build, progress}`), puis `skipWaiting` et `clients.claim` ;
  garde le cache précédent, efface les plus anciens ; `version.json` jamais servi
  par lui.
- `web/src/main.ts`, `updateAtStartUp()` : la règle du démarrage (décision 7,
  `AGENT.md` §8) ; `VERSION_TIMEOUT_MS` = 3000.
- Manifest `web/public/site.webmanifest` : `id` `/Gregoire2Tours/`, `start_url` et
  `scope` relatifs (`./`, donc la base du site), `orientation: any`, `lang: fr` ;
  `index.html` : `apple-mobile-web-app-title`.

## Tâches

- [x] T1 — Publication sur GitHub Pages : workflow déclenché par une étiquette `v*`
  ou à la main (étiquette ou `main`) ; Linux, outils fixés en version (Emscripten,
  bun ; sokol-shdc l'est déjà) ; étiquettes récupérées pour le numéro de version ;
  `just build /Gregoire2Tours/` ; Pages activé (source : GitHub Actions), dépôt
  toujours privé. *(critère : une exécution verte ; `curl` sur le site rend la page,
  les deux `.wasm`, le catalogue et `CHANGELOG.md` ; durée notée au journal)*
- [x] T2 — Pas de mélange de versions (décision 6) et types de fichiers servis par
  Pages (`.glb`, `.ogg`, `.wasm`, `.md`). *(critère : deux publications successives ;
  toutes les adresses de la seconde portent son numéro de version)*
- [x] T3 — Appli installable : manifest complété (identifiant, adresse de départ,
  portée, orientation), réglages iPhone vérifiés. *(critère : Chrome sans écran juge
  la page installable ; manifest valide)*
- [x] T4 — Sans réseau et mise à jour au démarrage (décision 7). *(critère, en
  navigateur sans écran : 1. hors ligne après une visite, le jeu se lance ; 2. après
  une nouvelle publication, le lancement suivant montre la nouvelle version, pas
  l'ancienne ; 3. réseau très lent : la version gardée se lance quand même)*
- [x] T5 — Mode d'emploi : `docs/PUBLIER.md` (publier une version, revenir en
  arrière, lire un échec de publication) ; `AGENT.md` §9 ; règle de clôture dans
  `docs/MANAGER.md`, méthode 3 (envoyer l'étiquette). *(critère : la procédure
  décrite est celle qui a servi en T6)*
- [x] T6 — Essai de bout en bout : publier `main` à la main, puis revenir en arrière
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
- 2026-12-19 — **T1 à T6 faites** (agent du chantier, d'une traite). Site :
  https://theking90000.github.io/Gregoire2Tours/. Pages activé (source GitHub
  Actions), règle `v*` ajoutée à l'environnement `github-pages` ; dépôt toujours
  privé (`gh repo view --json visibility` : `PRIVATE`). Choix pris en route :
  décisions 11 à 15 (dossier par version, retour arrière par le champ « Version à
  publier », version différente et pas seulement plus récente, délai de 3 s,
  manifest dont le texte est à confirmer).
  - **Publications** (toutes vertes, lancées à la main) : 1. `main` avant la mise à
    jour au démarrage (T1 : `curl` rend la page, les deux `.wasm`, le catalogue et
    `CHANGELOG.md`) ; 2. `main` `0.24.0-10-g9715b40` ; 3. `main` `0.24.0-11-ga24eaab`
    (mise à jour) ; 4. retour arrière `v0.24.0` ; 5. `main` `0.24.0-12-g37ba4db`.
    **Durée d'une publication : 4 à 5 min 30** (construction 3 min 30 à 5 min, dont
    ~30 s pour installer Emscripten la première fois, ensuite en cache ; mise en
    ligne ~10 s). Environ 30 minutes de machines GitHub consommées pour ces cinq
    essais.
  - **Vérifié par `curl`** (T2) : `version.json`, la meta `g2t-build` et `sw.js`
    portent le même numéro ; catalogue, `CHANGELOG.md`, modèles, sons sous
    `v/<build>/` seulement (`assets/catalog.json` à la racine : 404) ; types servis
    par Pages : `.glb` `model/gltf-binary`, `.ogg` `audio/ogg`, `.wasm`
    `application/wasm`, `.md` `text/markdown`, `.json` `application/json`, manifest
    `application/manifest+json`. Les 122 fichiers de la liste du service worker :
    aucune donnée du jeu hors du dossier de la version.
  - **Vérifié dans Chrome sans écran** (Playwright, profil gardé d'une étape à
    l'autre, comme un joueur qui revient ; d'abord sur un serveur local imitant
    Pages, puis sur le vrai site) : le jeu se charge en entier (WebGPU marche sans
    écran ; jeu prêt en ~1,6 s), pas d'erreur console ; service worker actif ; **hors
    ligne** (`setOffline`) le jeu se lance ; **réseau très lent** (`version.json`
    retardé de 15 s) la version gardée se lance en ~3,5 s ; **après une nouvelle
    publication** (2 → 3) la page gardée voit la nouvelle version, la télécharge,
    se recharge et lance la nouvelle (~9 s en tout), aucune adresse de l'ancienne
    version demandée, deux caches gardés (l'actuel et le précédent) ; **retour
    arrière** (3 → 4) la page gardée voit l'absence de `version.json`, retire le
    service worker et ses caches, et le jeu de `v0.24.0` se lance depuis le site ;
    **republication** (4 → 5) le jeu de la nouvelle version se lance, service worker
    actif, hors ligne de nouveau possible. Chrome juge la page **installable**
    (`Page.getInstallabilityErrors` vide, manifest sans erreur, identifiant
    `/Gregoire2Tours/`).
  - **Non vérifié** (pour l'utilisateur, sur son téléphone) : installation réelle
    sur iPhone et Android, plein écran, barre d'état iPhone ; rendu et toucher ; mode
    avion sur le téléphone ; mise à jour de l'appli installée. Le déclenchement par
    **envoi d'étiquette** n'a pas pu être essayé (pas de nouvelle étiquette pendant
    ce chantier) : il sera essayé par la première, `v0.25.0` ; la règle `v*` de
    l'environnement est en place.
  - **Pièges** : le bouton « Run workflow » sur une étiquette exige que le workflow
    existe dans l'étiquette (d'où le champ `ref`, décision 12). L'environnement
    `github-pages` n'accepte au départ que `main` : sans la règle `v*`, une étiquette
    serait refusée au déploiement. Retour à une version d'avant C34 : ces versions
    n'ont pas la mise à jour au démarrage ; après la republication d'une version
    récente, un navigateur qui les a ouvertes peut garder leur page jusqu'à 10 min
    (cache HTTP de Pages, `max-age=600`) et lancer ce vieux jeu, dont des modèles
    manquent alors (vu à l'essai 4 → 5, puis tout est rentré dans l'ordre) ; écrit
    dans `docs/PUBLIER.md`. Les essais en « réseau lent » par `page.route` de
    Playwright désactivent le cache HTTP du navigateur : à savoir pour les lire.
    Un `build` local change à chaque commit (`git describe`) : `just build`
    reconfigure les deux builds Wasm à chaque fois (quelques secondes).
- 2026-12-19 — **Terminé** (validé par l'utilisateur, version 0.25.0). Le chef de
  projet a vérifié les commits, `just test`, les cinq publications vertes et le dépôt
  toujours privé. La description de l'appli devient « Grégoire2Tours C++ Édition ».
  L'étiquette `v0.25.0` est la première publication déclenchée par une étiquette.
  Restent à voir sur téléphone, quand l'utilisateur pourra : installation iPhone et
  Android, plein écran, mode avion, mise à jour de l'appli installée. T7 (serveur SSH)
  reste à faire plus tard.
- 2026-12-26 — L’utilisateur garde la main sur l'hébergement. Le workflow Web
  prépare séparément le site Pages (`/Gregoire2Tours/`) et le ZIP à extraire
  sous `/greg2/`. Chacun utilise sa propre adresse pour l'installation
  et la variable de dépôt `G2T_ONLINE_URL` pour l'API. Les déclenchements
  manuels de Web et Serveur ne publient rien. La release sur étiquette
  comprend aussi les exécutables Linux et le script d'installation.
  [ZIP de test](https://github.com/theking90000/Gregoire2Tours/actions/runs/51948446879)
  vérifié dans Chromium en WebGL2 sous `/greg2/`, rechargement hors ligne
  compris. Le manifeste Pages reste identique. Aucune publication.
