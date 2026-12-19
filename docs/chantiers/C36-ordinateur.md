# C36 — Version ordinateur

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | Sortie 1.0 | C20, C34, C35 |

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
- **Construction de distribution (T2, T3)** : option `G2T_DISTRIBUTION`, préconfigurations
  `dist-macos`, `dist-windows`, `dist-linux` (cible `g2t` seule ; ni tests ni outils).
  Le programme s'appelle `Gregoire2Tours` (définition `G2T_DISTRIBUTION` sur `main.cpp`).
  - macOS : Clang d'Apple (`/usr/bin/clang`, pas celui de Homebrew : ses en-têtes de
    libc++ ne disent pas ce qui manque aux anciens macOS ; avec ceux d'Apple, la
    compilation a refusé `std::from_chars` sur un `double`, présent seulement depuis
    macOS 26, remplacé par `strtod`), `CMAKE_OSX_ARCHITECTURES=arm64;x86_64`,
    `CMAKE_OSX_DEPLOYMENT_TARGET=13.3` (le plus bas que permet `std::format` sur des
    décimaux). `.app` par `MACOSX_BUNDLE` : `app/desktop/Info.plist.in` (nom,
    `be.theking90000.greg2`, version `G2T_VERSION`, Retina), icône
    `app/desktop/Gregoire2Tours.icns`, signature ad hoc (`codesign --sign -`) après
    l'édition de liens : sur Apple Silicon, un programme sans signature ne se lance
    pas, et une appli mal signée est dite « endommagée » (sans « Ouvrir quand
    même ») ; signée ad hoc, macOS dit seulement « développeur non identifié ».
  - Windows : Clang en mode GNU (`clang++`, cible MSVC) plutôt que `clang-cl`, *à
    confirmer par l'utilisateur* : même compilateur, mais `clang-cl` lit `-Wall`
    comme `/Wall` (= `-Weverything`) et refuserait nos options ; le Clang livré avec
    Visual Studio (22 en décembre 2026 : la bibliothèque C++ de Visual Studio 2026
    refuse le LLVM 20 de la machine GitHub). `_HAS_EXCEPTIONS=0`,
    `_HAS_STATIC_RTTI=0`, `_CRT_SECURE_NO_WARNINGS` (`CMakeLists.txt`). C runtime
    statique (`CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`) : rien à installer, le
    programme ne dépend que de DLL de Windows (vérifié par le workflow). Sous-système
    Windows (pas de console), `main()` gardé (`/entry:mainCRTStartup`). Icône et
    version : `app/desktop/Gregoire2Tours.rc`, `.ico` (16 à 256 px).
  - Linux : Clang 19 (le 18 d'Ubuntu 24.04 ne donne pas `std::expected` avec
    libstdc++), libstdc++ et libgcc statiques ; bibliothèques du système : OpenGL
    (GLX), X11, Xi, Xcursor, PulseAudio (sokol_audio, plus ALSA). Glibc 2.38 au
    moins (construit sur Ubuntu 24.04) : *à confirmer par l'utilisateur* (une
    distribution de 2024 ou plus récente ; construire sur une machine plus ancienne
    élargirait le public au prix d'un Clang installé à la main).
  - Journal : `platform::send_log_to_file_without_terminal(dossier)`
    (`g2t/platform/log_file.hpp`) : sortie qui n'est pas un terminal (Finder,
    Explorateur, lanceur) → `log.txt` du dossier de sauvegarde, `log-previous.txt`
    pour le lancement d'avant. Seulement dans le programme distribué.
  - Plein écran : F11, ou ⌃⌘F sur Mac (`engine/platform/src/app.cpp`, ni web ni
    Android) ; le jeu ne voit pas ces touches.
  - Archives : `tools/desktop/package.sh <système> <version> <dossier>` ;
    `just dist` (macOS en local), `just desktop-icons` (icônes committées).
- **Workflow « Ordinateur »** (`.github/workflows/desktop.yml`) : matrice macOS
  (`macos-26`), Windows (`windows-2025`), Linux (`ubuntu-24.04`), `fail-fast: false` ;
  entrées `ref`, `release=none|draft`, `only=all|macos|windows|linux` ; vérifie
  architectures, bibliothèques, signature, `--version` (octets du catalogue = ceux
  du dépôt : `core.autocrlf` coupé sous Windows), contenu de l'archive ; archives en
  pièces jointes `desktop-<système>`.
- **Release (T4)** : « Publier » (`publish.yml`) sur étiquette : jobs `android`
  (crée la Release avec l'APK), `desktop` (appelle `desktop.yml`, en parallèle du site
  et de l'APK), `desktop-release` (`needs: [android, desktop]`, `if: always()` et
  `desktop` réussi) qui ajoute les trois archives. Les deux passent par
  `tools/release/attach.sh <publish|draft> <étiquette> <version> <fichiers…>` : crée
  la Release si personne ne l'a faite (texte : `tools/release/notes.sh`, section du
  `CHANGELOG.md` et liste des quatre fichiers), sinon `gh release upload --clobber`.
  Méthode sûre contre la course : les deux jobs ne tournent **jamais en même temps**
  (`needs`), donc jamais deux `create` ; si l'APK échoue, `desktop-release` crée la
  Release ; si l'APK est relancé ensuite, il ajoute seulement son fichier. Les
  scripts sont pris du commit du workflow (`.ci/`, `github.workflow_sha`) : une
  version plus ancienne se reconstruit quand même. Essai à la main :
  `gh workflow run desktop.yml -f release=draft` (APK compris, même chemin, Release
  brouillon `v0.N.P-essai.<n° d'exécution>`, sans étiquette créée).

## Tâches

- [x] T1 — Données dans le programme : `assets/` et `CHANGELOG.md` copiés dans
  l'exécutable par la préconfiguration de distribution, lus par le chargeur de
  fichiers ; `just dev` inchangé. *(critère : `just test` ; le programme de
  distribution, copié seul dans un dossier vide hors du dépôt, charge ses données)*
- [x] T2 — macOS : `.app` universel (icône, nom, numéro de version), workflow
  « Ordinateur » lancé à la main, `.zip` en pièce jointe. *(critère : exécution
  verte ; le `.app` contient les deux architectures)*
- [x] T3 — Windows et Linux : le jeu compile et s'assemble sur les deux machines
  GitHub (dettes du §7 corrigées), `.zip` et `.tar.gz` en pièces jointes. *(critère :
  exécutions vertes ; contenu des archives vérifié)*
- [x] T4 — Release sur étiquette : job dans « Publier », les trois archives attachées
  à la Release avec l'APK. *(critère : Release brouillon d'essai avec les quatre
  fichiers, vérifiée puis supprimée)*
- [x] T5 — Mode d'emploi : `docs/PUBLIER.md` (télécharger, lancer malgré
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
- 2026-12-19 — T1 à T5 faits par un sous-agent (statut En cours), pause ⏸ atteinte.
  **Fait** : données dans le programme (`G2T_DISTRIBUTION`, `cmake/EmbedFiles.cmake` :
  97 fichiers, 2,1 Mo, ≈ 1,2 s pour régénérer et compiler), `--version`, journal dans
  `log.txt` sans terminal, F11 / ⌃⌘F plein écran ; `.app` universel signé ad hoc
  (macOS 13.3+), `.exe` sans console ni runtime à installer, programme Linux ;
  workflow « Ordinateur », job `desktop` + `desktop-release` dans « Publier »,
  `tools/release/attach.sh` partagé avec l'APK ; `docs/PUBLIER.md`, `AGENT.md`.
  **Vérifié** : `just check` vert (lint 232 fichiers, 0 avertissement) ; le programme
  de distribution macOS copié seul dans un dossier vide hors du dépôt lit ses données
  (`--version` : « inside the program, 97 files, 2.1 MB », catalogue et `CHANGELOG.md`
  lus par le `FileLoader`, `..` compris) ; une capture `--screenshot` n'a pas pu se
  faire dans la session de l'agent (aucune image rendue, le programme de
  développement non plus : pas d'écran accessible), la fenêtre est donc à juger par
  l'utilisateur. Workflow vert sur les trois systèmes (exécution 50435382202), puis
  essai T4 (exécution 50436175019, `release=draft`) : Release brouillon
  `v0.26.0-essai.6` avec les quatre fichiers (APK 5,2 Mo, macOS 4,5 Mo, Windows
  2,4 Mo, Linux 2,9 Mo), créée par le job de l'APK puis complétée par
  `draft-release`, sans étiquette créée ; `.zip` macOS retéléchargé : signature
  valide, x86_64 + arm64, `--version` correct ; brouillon supprimé. Windows :
  importe seulement des DLL de Windows (GDI32, KERNEL32, SHELL32, USER32, d3d11,
  ole32), sous-système GUI ; Linux : ni libstdc++ ni libgcc_s, glibc 2.38 au moins.
  **Durées et minutes** (dépôt privé) : macOS ≈ 1,3 min (20 minutes comptées),
  Windows ≈ 3 à 4 min (8), Linux ≈ 3 à 5 min (5) ; une publication complète ≈ 45
  minutes comptées (site 6, APK 5 compris), ≈ 7 min d'attente. C36 a consommé ≈ 140
  minutes comptées (6 exécutions, dont 4 de mise au point).
  **Pas vérifié** : aucune fenêtre ouverte sur Windows ni Linux (pas de machine),
  moitié Intel du `.app` jamais lancée, son (CoreAudio, WASAPI, PulseAudio) et
  sauvegarde sur ces systèmes ; publication réelle sur étiquette (même chemin que
  l'essai, avec `publish`).
  **Pièges** : le Clang de Homebrew compile pour d'anciens macOS sans dire ce qui
  manque à leur libc++ (`from_chars` sur un `double` : macOS 26) → Clang d'Apple ;
  le LLVM 20 de `windows-2025` est refusé par la bibliothèque C++ de Visual Studio
  2026 (Clang 22 exigé) → Clang de Visual Studio ; le git de Windows change les fins
  de ligne des fichiers texte copiés dans le programme → `core.autocrlf false` ;
  libstdc++ 14 sans `std::from_range` ; `format_to_n` prend un compte signé ; les
  chaînes de plus de 64 Ko demandent `-Wno-overlength-strings` ; pas de `unzip`
  sur la machine Windows.
  **Décisions à confirmer par l'utilisateur** : `clang++` (mode GNU) plutôt que
  `clang-cl` sous Windows ; Linux limité aux distributions de 2024 et après (glibc
  2.38) ; macOS 13.3 minimum ; F11 / ⌃⌘F ajoutés pour le plein écran.
  **Reste** : la pause ⏸ (l'utilisateur lance le `.app` de l'essai sur son Mac).
- 2026-12-19 — **Terminé** (validé par l'utilisateur, version 0.27.0). L'utilisateur
  a joué le `.app` macOS de l'essai : « le jeu tourne nickel ». Confirmés : Linux
  glibc 2.38+ (distributions 2024+), macOS 13.3 minimum, `clang++` en mode GNU sous
  Windows, plein écran F11 / ⌃⌘F. Windows, Linux et la moitié Intel du `.app` n'ont
  pas encore été lancés. L'étiquette `v0.27.0` est la première Release avec les quatre
  fichiers.
