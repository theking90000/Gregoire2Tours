# C36 — Version ordinateur

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | Sortie 1.0 | C20, C34, C35 |

## Objectif

Le jeu se télécharge et se joue sur ordinateur, sans navigateur : une appli macOS
(`.app`), un programme Windows et un programme Linux. À chaque version (étiquette
`v0.N.0`), GitHub les construit et les attache à la Release GitHub de la version, à
côté de l'APK Android (C35). Chaque version est **un seul programme**, données
comprises. On décompresse, on lance, on joue au clavier et à la
souris, en fenêtre ou en plein écran ; la sauvegarde est gardée d'une version à
l'autre.

## Périmètre

**Dans le périmètre :**
- les données du jeu (`assets/`, `CHANGELOG.md`) **copiées dans le programme
  distribué** à la compilation, et lues de là ; `just dev` lit toujours le disque ;
- une préconfiguration CMake de distribution par système ;
- **macOS** : `.app` avec icône et nom, universel (Mac Apple et Intel), en `.zip` ;
- **Windows** : `Gregoire2Tours.exe` seul, en `.zip`, icône du programme ;
- **Linux** : le programme seul, en `.tar.gz` ;
- construction **par GitHub Actions** sur étiquette, archives attachées à la Release
  (job séparé, comme l'APK : un échec n'empêche ni le site ni l'APK) ;
- les petites corrections pour que le jeu compile et se lance sous Windows et Linux
  (dettes connues du §7 : `fopen` d'un chemin sous Windows, lecture d'un dossier sous
  Linux).

**Hors périmètre** (et chantier qui s'en charge) :
- signature et notarisation macOS, signature Windows (plus tard : voir « Risques ») ;
- installateurs (`.dmg`, `.msi`, AppImage, Flatpak), stores (Steam, Mac App Store) :
  plus tard, à la demande ;
- mise à jour automatique dans le programme (on retélécharge la nouvelle version) ;
- manette (idée du §7).

## Décisions de conception

1. **Construction seulement sur GitHub** (même principe que C35) : les trois
   versions sont construites par les machines GitHub (macOS, Windows, Linux).
   L'ordinateur de l'utilisateur continue de construire pour ses essais habituels
   (`just dev`), mais rien n'y est installé pour Windows ou Linux.
2. **Données dans le programme distribué** (choix de l'utilisateur, 2026-12-19) :
   à la compilation de distribution, `assets/` et `CHANGELOG.md` (≈ 2,3 Mo) sont
   copiés dans l'exécutable, sur les trois systèmes (une seule façon de faire) ; le
   jeu les lit en mémoire par le même chargeur de fichiers. Un seul fichier à
   donner, pas de données perdues ou déplacées. Les préconfigurations de
   développement (`just dev`, tests) lisent toujours `assets/` sur le disque. À
   revoir si les données atteignent des centaines de Mo.
3. **Rendu natif de chaque système**, déjà prévu par sokol et nos shaders : Metal sur
   macOS, Direct3D 11 sur Windows, OpenGL sur Linux. Rien à réécrire.
4. **macOS universel** (Apple et Intel) dans un seul `.app` : coût faible, un seul
   fichier à donner.
5. **Windows avec Clang** (`clang-cl`), le compilateur du projet, pour éviter les
   surprises de C++23 avec un autre compilateur.
6. **Sauvegarde** : déjà au bon endroit sur chaque système (C30 : `Application
   Support` sur macOS, `%APPDATA%` sur Windows, dossier XDG sur Linux) ; rien à
   changer, à vérifier.
7. **Pas de signature pour l'instant** : au premier lancement, macOS et Windows
   préviennent que l'éditeur est inconnu ; `docs/PUBLIER.md` explique comment ouvrir
   quand même (macOS : Réglages système → Confidentialité et sécurité → « Ouvrir
   quand même » ; Windows : « Informations complémentaires » → « Exécuter quand
   même »).
8. **Envois sur GitHub autorisés pendant tout C36** (accord de l'utilisateur,
   2026-12-19) : `git push`, `git push
   --tags`, lancement de workflows, Releases brouillons d'essai supprimées ensuite.
   Pas d'étiquette de version posée par le sous-agent ; dépôt **privé**.
9. **Vérification sans lancement sur Windows et Linux** (comme C35) : construction
   verte, contenu des archives, et un essai `--help` ou équivalent qui ne demande pas
   d'écran. Le `.app` macOS est lancé par l'utilisateur sur son Mac à la pause.
10. Décisions 1, 4, 7 et la pause validées par l'utilisateur le 2026-12-19.

## Interfaces

Tenue à jour au fil des tâches.

- **Données dans le programme (T1)** : option CMake `G2T_DISTRIBUTION` (allumée par les
  préconfigurations `dist-*` seulement). `cmake/EmbedFiles.cmake` :
  `g2t_embed_files(<cible> FUNCTION <nom qualifié> BASE <dossier> FILES <fichiers>…)`
  génère à la compilation (`cmake -P`, aucun outil propre à un système) une source
  C++ dans `<build>/gen/embedded/` : chaque fichier est une chaîne littérale
  d'échappements `\xNN` (Clang la lit en un instant : ≈ 1,2 s pour régénérer et
  compiler les 2,1 Mo), triés par chemin, fichiers cachés (`.DS_Store`) exclus. Les
  octets restent dans les données en lecture seule du programme : rien n'est copié
  au lancement ; une seule copie quand le `FileLoader` rend le fichier. Liste des
  fichiers : `file(GLOB_RECURSE … CONFIGURE_DEPENDS)` de `assets/`, plus
  `CHANGELOG.md` (`engine/platform/CMakeLists.txt`) : un nouvel asset est pris à la
  compilation suivante.
- `g2t/platform/embedded_files.hpp` : `EmbeddedFile { path, bytes }`,
  `embedded_files()` (vide hors distribution), `find_embedded_file(files, chemin)`
  (`.` et `..` résolus : `assets/../CHANGELOG.md` → `CHANGELOG.md`),
  `embedded_size(files)` (nombre, octets).
- Le `FileLoader` d'une construction de distribution : racine `assets/` (comme
  Android) ; tout chemin sous cette racine est lu dans le programme, jamais sur le
  disque ; les autres chemins restent lus sur le disque. Même API, mêmes chemins.
- Option `--version` (tous les natifs) : version, données (« inside the program, 97
  files, 2.1 MB » ou « read from disk »), puis lecture de `catalog.json` et de
  `../CHANGELOG.md` par un `FileLoader`, sans fenêtre ; code de sortie 1 si l'un
  manque. Au lancement normal, le journal dit aussi `app: data …`.
- Lecture sur disque (`disk_file.hpp`) : `open_file(chemin, FileMode)` (chemin large
  `_wfopen` sous Windows) ; `read_disk_file` refuse un dossier avant de l'ouvrir
  (dette « Lecture d'un dossier sous Linux »).

## Tâches

- [x] T1 — Données dans le programme : `assets/` et `CHANGELOG.md` copiés dans
  l'exécutable par la préconfiguration de distribution, lus par le chargeur de
  fichiers ; `just dev` inchangé. *(critère : `just test` ; le programme de
  distribution, copié seul dans un dossier vide hors du dépôt, charge ses données)*
- [ ] T2 — macOS : `.app` universel (icône, nom, numéro de version), workflow
  « Ordinateur » lancé à la main, `.zip` en pièce jointe. *(critère : exécution
  verte ; le `.app` contient les deux architectures)*
- [ ] T3 — Windows et Linux : le jeu compile et s'assemble sur les deux machines
  GitHub (dettes du §7 corrigées), `.zip` et `.tar.gz` en pièces jointes. *(critère :
  exécutions vertes ; contenu des archives vérifié)*
- [ ] T4 — Release sur étiquette : job dans « Publier », les trois archives attachées
  à la Release avec l'APK. *(critère : Release brouillon d'essai avec les quatre
  fichiers, vérifiée puis supprimée)*
- [ ] T5 — Mode d'emploi : `docs/PUBLIER.md` (télécharger, lancer malgré
  l'avertissement, où est la sauvegarde), `AGENT.md`. *(critère : la procédure décrite
  est celle de T4)*
- ⏸ Pause : validation par l'utilisateur (il télécharge le `.zip` macOS de l'essai,
  lance le `.app` sur son Mac et joue)

## Critères de fin

- Envoyer une étiquette ajoute à la Release les versions macOS, Windows et Linux.
- Sur ton Mac, le `.app` téléchargé se lance (après l'avertissement) et se joue, avec
  sa sauvegarde.
- Chaque version est un seul programme, sans dossier de données à côté.
- `just dev` marche comme avant.

## Risques et questions ouvertes

- **Avertissements de sécurité** sans signature : gênant pour un joueur, pas
  bloquant. Signer pour macOS demande un compte développeur Apple (99 $/an) ; pour
  Windows, un certificat payant. Plus tard.
- **Windows et Linux jamais lancés** avant qu'un joueur essaie (pas de machine pour
  ça) ; un défaut se corrigera en 0.N.x.
- **Linux** : dépendances du système (X11, OpenGL, son ALSA) à indiquer dans le mode
  d'emploi ; selon la distribution, il peut manquer quelque chose.
- **Minutes Actions** : les machines macOS et Windows de GitHub comptent plus de
  minutes que Linux (×10 et ×2 pour un dépôt privé) ; une publication coûtera plus
  cher (estimée en T4).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet.
- 2026-12-19 — Fiche validée (statut Planifié). Choix de l'utilisateur : données
  dans l'exécutable sur les trois systèmes ; décisions 1, 4, 7, envois sur GitHub et
  pause finale validés.
