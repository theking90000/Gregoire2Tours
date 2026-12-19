# C34 — Publication web et sortie 1.0

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | Sortie 1.0 | C20 |

## Objectif

Le jeu est en ligne et se met à jour tout seul. Quand une version est terminée (son
étiquette `v0.N.0` envoyée sur GitHub), GitHub vérifie le jeu et publie le site, sans
aucune commande à la main. On peut revenir à la version précédente en un clic. Sur
téléphone, le jeu s'installe comme une appli (icône sur l'écran d'accueil, plein
écran) et, si on le décide, se lance sans réseau.

Ce qu'on doit constater à la fin : envoyer une étiquette suffit à mettre le jeu à jour
à son adresse publique ; chaque envoi sur `main` lance les tests sur GitHub ; le jeu
installé sur un téléphone affiche la nouvelle version au lancement suivant.

## Périmètre

**Dans le périmètre :**
- tests automatiques sur GitHub Actions à chaque envoi sur `main` ;
- publication automatique du site sur **GitHub Pages** à chaque étiquette de version,
  bascule d'un coup, retour arrière ;
- pas de mélange entre l'ancienne et la nouvelle version pendant une mise à jour
  (fichiers mis en cache) ;
- appli web installable sur Android et iPhone, et jeu sans réseau (si décision 7
  validée) ;
- mode d'emploi de la publication (`docs/PUBLIER.md`) ;
- **plus tard** : envoi sur ton propre serveur par SSH, quand tes clés sont prêtes
  (T7, facultative pour clore le chantier).

**Hors périmètre** (et chantier qui s'en charge) :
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
   bascule atomique d'une version à l'autre. **À valider : le dépôt est privé**, et
   Pages n'est possible sur un dépôt privé qu'avec un compte GitHub payant (Pro) ;
   sinon rendre le dépôt public (voir « Risques »).
2. **Adresse** : `https://theking90000.github.io/Gregoire2Tours/`, donc la base
   `/Gregoire2Tours/` (`just build /Gregoire2Tours/`, la base est déjà un paramètre).
3. **On publie à chaque étiquette `v*`**, pas à chaque envoi sur `main` : `main` peut
   contenir un chantier à moitié fait, une étiquette marque une version validée par
   l'utilisateur (règle existante de clôture). Une publication manuelle reste
   possible (bouton « Run workflow » avec le nom d'une étiquette).
4. **Retour arrière = republier l'étiquette précédente** avec ce même bouton :
   aucune infrastructure en plus.
5. **Tests sur une machine Linux de GitHub** (la moins chère en minutes, surtout pour
   un dépôt privé) : `just test` et `just build` (les deux versions web). Le lint
   complet et le `world-check` complet restent locaux (trop longs). Les deux défauts
   Linux connus (§7 de la roadmap : lecture d'un dossier, ASan `nothrow`) sont
   corrigés en T1.
6. **Pas de mélange de versions** : chaque version charge ses `assets/` et son
   `CHANGELOG.md` sous une adresse propre à la version (par exemple `?v=0.25.0`), pour
   qu'un téléphone ne garde pas l'ancien catalogue avec le nouveau programme.
7. **Jeu sans réseau : oui** (à valider) par un *service worker* minimal : il garde la
   version installée ; la nouvelle est téléchargée en arrière-plan et prise au
   lancement suivant, jamais en pleine partie.
8. **Le sous-agent peut envoyer `main` et les étiquettes sur GitHub pendant C34** (à
   valider) : c'est le seul moyen de voir GitHub Actions tourner. Sans ton accord,
   il s'arrête avant chaque envoi et tu le fais toi-même.
9. **L'ancien site `/greg2/` sur ton serveur** reste tel quel jusqu'à T7.

## Interfaces

- `.github/workflows/` : tests (envoi sur `main`) et publication (étiquette `v*`,
  lancement manuel).
- `docs/PUBLIER.md` : publier, revenir en arrière, et (T7) le serveur.

## Tâches

- [ ] T1 — Tests automatiques : un workflow lance `just test` et `just build` sur
  Linux à chaque envoi sur `main` ; outils fixés en version (compilateur, Emscripten,
  bun, sokol-shdc déjà fixé) ; les deux défauts Linux du §7 corrigés ; les étiquettes
  récupérées pour que le numéro de version s'affiche. *(critère : une exécution verte
  sur GitHub, durée notée dans le journal)*
- [ ] T2 — Publication sur GitHub Pages : workflow déclenché par une étiquette `v*`
  ou à la main avec une étiquette ; construit avec la base `/Gregoire2Tours/` et
  publie. *(critère : le site s'ouvre à son adresse, en WebGPU sur ordinateur, et
  l'écran Nouveautés montre la bonne version)*
- [ ] T3 — Pas de mélange de versions (décision 6) et vérification des types de
  fichiers servis par Pages (`.glb`, `.ogg`, `.wasm`, `.md`). *(critère : deux
  publications successives, la seconde se charge entière sans vider le cache)*
- ⏸ Pause : validation par l'utilisateur (il joue le jeu en ligne, sur ordinateur et
  sur téléphone)
- [ ] T4 — Appli installable : manifest complété (identifiant, adresse de départ,
  portée, orientation), réglages iPhone vérifiés ; installation sur Android (Chrome)
  et iPhone (Safari). *(critère : Chrome propose l'installation ; l'appli s'ouvre en
  plein écran sur les deux)*
- [ ] T5 — Jeu sans réseau (si décision 7 validée) : service worker, mise à jour au
  lancement suivant. *(critère : en mode avion, l'appli installée se lance et se
  joue ; après une publication, la nouvelle version arrive au deuxième lancement)*
- ⏸ Pause : validation par l'utilisateur (installation et mode avion sur son
  téléphone)
- [ ] T6 — Mode d'emploi : `docs/PUBLIER.md` (publier une version, revenir en
  arrière, lire un échec des tests) ; `AGENT.md` §9 et la règle de clôture
  (`docs/MANAGER.md`, méthode 3 : envoyer l'étiquette avec l'accord de
  l'utilisateur). *(critère : une publication faite en suivant seulement ce
  document)*
- [ ] T7 — **Plus tard, facultative** : envoi sur ton serveur par SSH avec un
  utilisateur dédié (pas root), une version par dossier, bascule par lien
  symbolique, retour arrière. Attend que l'utilisateur ait créé l'utilisateur et la
  clé (secret GitHub). *(critère : une étiquette met à jour le serveur et Pages)*

## Critères de fin

- Chaque envoi sur `main` lance les tests sur GitHub, et tu vois s'ils passent.
- Envoyer une étiquette met à jour le site en quelques minutes ; republier
  l'étiquette précédente le remet comme avant.
- Le jeu s'installe sur ton téléphone, s'ouvre en plein écran (et se lance en mode
  avion si décision 7).
- `docs/PUBLIER.md` suffit pour publier sans aide.

## Risques et questions ouvertes

- **Dépôt privé** : Pages exige GitHub Pro (≈ 4 $/mois) ou un dépôt public. Autre
  voie : un second dépôt public ne contenant que le site, mais il faut alors une clé
  de publication (ce que tu veux éviter pour l'instant).
- **Minutes GitHub Actions** : 2 000 minutes par mois gratuites en privé (illimitées
  en public). Linux seulement pour tenir dedans ; durée mesurée en T1.
- **Sauvegardes** : elles sont rangées par adresse de site. Un joueur de `/greg2/`
  ne retrouve pas son record sur github.io (pas de transfert prévu).
- **Service worker** : mal fait, il peut bloquer une vieille version ; d'où la règle
  « nouvelle version au lancement suivant » et la pause de validation.
- Pages ne permet pas d'en-têtes HTTP personnalisés : sans effet aujourd'hui
  (l'AudioWorklet à l'essai n'en a pas besoin, C20 T6).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet. Choix de
  l'utilisateur : GitHub Pages d'abord, son serveur par SSH plus tard ; pas de page
  de version GitHub (le jeu a déjà ses Nouveautés).
