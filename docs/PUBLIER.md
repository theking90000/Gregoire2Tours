# Publier le jeu

Le jeu est en ligne à l'adresse **https://theking90000.github.io/Gregoire2Tours/**
(GitHub Pages). GitHub construit le jeu et le met en ligne à l’envoi de
l’étiquette. La seconde installation sous `/greg2/` utilise le ZIP de la
même release.

Le dépôt, les releases et le site sont publics.

## Publier une nouvelle version

Une version terminée porte une **étiquette** (`v0.25.0`…), posée par le chef de
projet à la clôture d'un chantier. Pour la mettre en ligne, l'envoyer sur GitHub :

```sh
git push --no-follow-tags origin HEAD:refs/heads/main
git push origin refs/tags/v0.N.P
```

Remplacer `v0.N.P` par l'étiquette à publier, après avoir vérifié qu'elle
pointe sur le commit voulu. GitHub publie le site, prépare l'appli Android
et les versions pour ordinateur, puis ajoute à la release les fichiers
pour [héberger le jeu](#héberger-le-jeu-sous-greg2). Compter **5 à 6 minutes** pour le
site, **7 à 8** pour que la Release soit complète. Le site passe d'un coup de
l'ancienne version à la nouvelle : personne ne voit un mélange des deux.

Pour suivre la publication :

- sur le site de GitHub : onglet **Actions** du dépôt, ligne « Publier » la plus
  récente (rond jaune : en cours ; coche verte : publié ; croix rouge : échec) ;
- ou dans le terminal : `gh run watch` (choisir la publication en cours).

Pour vérifier : ouvrir le site ; le numéro de version est affiché par le jeu (écrans
Nouveautés et Crédits). Le numéro de la version en ligne est aussi lisible à
https://theking90000.github.io/Gregoire2Tours/version.json.

Après chaque nouvelle publication, attendre que `greg2-web.zip` soit joint
à la release publique et vérifier qu’elle est bien la dernière publiée.
Sur le VPS qui héberge la seconde installation, lancer `./update.sh`
depuis le répertoire de connexion. Le script utilise la dernière release.
Vérifier ensuite `/greg2/version.json`, la page d’accueil et le chargement
du catalogue sous `/greg2/v/<build>/assets/`. Cette étape concerne le site
web uniquement. Elle ne s’applique pas au simple envoi de `main` ni au
retour à une version antérieure.

## Revenir à la version précédente

Republier l'étiquette précédente, avec le bouton de GitHub :

1. onglet **Actions** → « Publier » (dans la liste de gauche) ;
2. bouton **Run workflow** à droite ;
3. laisser « Use workflow from » sur **main** ;
4. dans « Version à publier », écrire l'étiquette voulue, par exemple `v0.24.0` ;
5. **Run workflow**. Le site redevient cette version 5 à 6 minutes plus tard.

Ou dans le terminal :

```sh
gh workflow run publish.yml -f ref=v0.24.0
gh run watch
```

Pour remettre ensuite la dernière version : la même chose avec sa propre étiquette.
Les téléphones prennent la version republiée à leur lancement suivant, comme une
mise à jour.

Cas particulier : revenir à **`v0.24.0` ou avant** (versions d'avant cette
publication automatique). Ces versions ne savent ni se mettre à jour toutes seules
ni se lancer sans réseau. Après leur retour, puis la republication d'une version
récente, un appareil qui les a ouvertes peut encore les montrer pendant une dizaine
de minutes (le temps que le navigateur oublie la page) ; il reprend ensuite la
version en ligne. Rien de tel entre deux versions récentes.
On peut aussi publier `main` (le travail en cours, pas encore une version) pour un
essai : `gh workflow run publish.yml -f ref=main`. À éviter hors essai : `main` peut
contenir un chantier à moitié fait.

## Sur le téléphone

- **Installer** : ouvrir le site, puis sur iPhone (Safari) « Partager » → « Sur
  l'écran d'accueil » ; sur Android (Chrome) menu ⋮ → « Installer l'application »
  (ou « Ajouter à l'écran d'accueil »). Le jeu s'ouvre alors en plein écran, comme
  une appli. Sur Android, il y a aussi la vraie appli (APK, section suivante).
- **Sans réseau** : après un premier lancement avec réseau, le jeu se lance aussi en
  mode avion (il garde sa version sur le téléphone).
- **Mises à jour** : à chaque lancement, avant de démarrer, le jeu demande au site
  quelle version est en ligne. Si c'est une autre, il la télécharge entièrement (la
  barre affiche « Mise à jour… ») puis la lance. Sans réseau, ou si le site ne répond
  pas en 3 secondes, il lance la version qu'il a gardée. Jamais de changement pendant
  une partie : une appli restée ouverte en arrière-plan garde sa version jusqu'au
  lancement suivant (la fermer tout à fait pour la relancer).
- **Sauvegardes** : elles sont rangées par adresse de site. Le record et les pièces
  gagnés sur l'ancien site (`/greg2/`) ne sont pas repris sur celui-ci. Un retour
  arrière ne touche pas aux sauvegardes.

## L'appli Android (APK)

En plus du site, chaque étiquette de version produit une **vraie appli Android** : un
fichier `Gregoire2Tours-0.N.P.apk`. Rien à faire de plus : le `git push origin main
--tags` qui publie le site la fabrique aussi. Comme pour le site, **tout se passe chez
GitHub** : rien d'Android n'est installé sur ton ordinateur (et il ne faut rien y
installer).

### Où la trouver

Sur la page du dépôt GitHub, colonne de droite, **Releases** (ou
`https://github.com/theking90000/Gregoire2Tours/releases`). Chaque version a sa
Release, avec les nouveautés de `CHANGELOG.md` et, en bas, dans **Assets**, le
fichier `Gregoire2Tours-0.N.P.apk`. Le dépôt étant privé, toi seul la vois (il faut
être connecté à GitHub). La Release arrive environ **5 minutes** après l'envoi de
l'étiquette, en même temps que le site.

Dans le terminal : `gh release download v0.26.0 -p "*.apk"`.

### L'installer sur un téléphone Android

1. Sur le téléphone, ouvrir la Release dans le navigateur (connecté à GitHub) et
   toucher le fichier `.apk` pour le télécharger. Ou bien le télécharger sur
   l'ordinateur et l'envoyer au téléphone (câble, Drive, mail à soi-même…).
2. Ouvrir le fichier téléchargé (notification, ou appli « Fichiers » →
   Téléchargements).
3. La première fois, Android refuse : « Pour votre sécurité, votre téléphone n'est pas
   autorisé à installer des applis inconnues de cette source ». Toucher
   **Paramètres**, activer **Autoriser cette source** pour l'appli qui ouvre le
   fichier (Chrome, Fichiers…), revenir.
4. **Installer**. Play Protect peut avertir d'une « appli inconnue » (elle ne vient
   pas du Play Store) : **Installer quand même** (parfois sous « Plus de détails »).
5. L'icône **Grégoire2Tours** apparaît avec les autres applis.

Il faut Android 8 ou plus récent, sur un téléphone 64 bits (presque tous depuis 2017).

**Mettre à jour** : installer l'APK de la nouvelle version par-dessus, de la même
façon (« Mettre à jour »). Le record, les pièces et les réglages sont gardés. Ne
**pas** désinstaller avant : la désinstallation efface la sauvegarde.

La sauvegarde de l'appli est séparée de celle du site (ce sont deux jeux distincts
pour le téléphone).

### La clé de signature (à sauvegarder !)

Android n'accepte une mise à jour que si elle est signée par **la même clé** que
l'appli installée. Cette clé a été créée une fois pour toutes ; elle est :

- dans les **secrets du dépôt** GitHub (Settings → Secrets and variables → Actions :
  `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS`,
  `ANDROID_KEY_PASSWORD`), où GitHub s'en sert sans jamais la montrer ;
- sur ton ordinateur, dans le dossier **`~/Documents/Gregoire2Tours-cle-android/`** :
  `gregoire2tours-release.p12` (la clé), `cert.pem` (son certificat, public) et
  `LISEZMOI-cle-android.txt` (alias, mot de passe, date, empreinte).

**Fais-en une copie de secours** hors de l'ordinateur : le fichier `.p12` et le mot de
passe dans ton gestionnaire de mots de passe (pièce jointe + note). Si la clé était
perdue (secrets effacés et dossier perdu), les versions suivantes ne pourraient plus
s'installer par-dessus : il faudrait désinstaller l'appli et perdre la sauvegarde.

Remettre la clé dans les secrets (si on les a effacés), depuis le dossier de la clé :

```sh
base64 -i gregoire2tours-release.p12 | gh secret set ANDROID_KEYSTORE_BASE64
gh secret set ANDROID_KEYSTORE_PASSWORD   # coller le mot de passe du LISEZMOI
gh secret set ANDROID_KEY_PASSWORD        # le même
gh secret set ANDROID_KEY_ALIAS --body gregoire2tours
```

Dans les journaux de GitHub, `gregoire2tours` apparaît masqué en `***` (le nom de la
clé est un secret) : c'est normal, même au milieu du nom de l'appli.

### Construire l'APK sans publier (essai)

Pour essayer `main` sur le téléphone avant une version :

1. onglet **Actions** → « Android » → **Run workflow** (laisser `main`) → **Run
   workflow** ;
2. environ 5 minutes plus tard, ouvrir l'exécution terminée : l'APK est en bas, dans
   **Artifacts** (un `.zip` qui contient le `.apk`).

Ou dans le terminal : `gh workflow run android.yml -f ref=main`, puis `gh run watch`
et `gh run download` (le `.apk` arrive dans un dossier à son nom). Rien n'est publié.
Option `-f release=draft` : crée en plus une Release **brouillon** d'essai (visible de
toi seul, sans étiquette), à supprimer ensuite : `gh release delete
v0.25.0-essai.N --yes`.

Un APK d'essai de `main` porte le numéro de la dernière version (ex. 0.25.0) : il
s'installe par-dessus elle, et la version suivante s'installera par-dessus lui.

### Si l'appli plante sur le téléphone

Le jeu écrit un journal détaillé (version, téléphone, OpenGL, fichiers lus,
sauvegarde, erreurs) dans le journal d'Android, **logcat**, sous l'étiquette `g2t`
(et `sokol` pour la bibliothèque graphique). Pour le récupérer **sans rien installer
sur l'ordinateur** :

1. sur le téléphone, activer les **Options pour les développeurs** : Paramètres →
   À propos du téléphone → toucher 7 fois **Numéro de build** ;
2. reproduire le plantage ;
3. Paramètres → Système → Options pour les développeurs → **Créer un rapport de
   bug** (« Rapport interactif ») ; une notification arrive au bout d'une à deux
   minutes : la toucher pour **partager** le `.zip` (mail à soi-même, Drive) ;
4. donner ce `.zip` au chef de projet : le journal est dans le fichier
   `bugreport-….txt`, lignes contenant ` g2t ` ou ` sokol `, et la cause d'un
   plantage sous `FATAL` / `backtrace` (les noms des fonctions du jeu y figurent).

(Autre voie, `adb logcat -s g2t sokol` avec le téléphone branché, mais `adb` est un
outil Android à installer sur l'ordinateur : seulement si tu le décides.)

Lignes utiles au début : `app: Grégoire2Tours 0.N.P`, `android: <téléphone>, Android
<n>`, `android: OpenGL ES …`, `android: framebuffer …`, `save: in /data/user/0/…`.

## Les versions ordinateur (macOS, Windows, Linux)

Chaque étiquette de version produit aussi le jeu pour ordinateur, un fichier par
système, rangés dans la **même Release** que l'APK (section « Où la trouver »
ci-dessus) :

| Système | Fichier | Il faut |
|---|---|---|
| macOS | `Gregoire2Tours-0.N.P-macos.zip` | macOS 13.3 (Ventura) ou plus récent, Mac Apple ou Intel |
| Windows | `Gregoire2Tours-0.N.P-windows.zip` | Windows 10 ou 11, 64 bits |
| Linux | `Gregoire2Tours-0.N.P-linux.tar.gz` | 64 bits, une distribution de 2024 ou plus récente (voir plus bas) |

Comme pour l'APK, **tout se fait chez GitHub** : rien n'est installé sur ton
ordinateur pour Windows ou Linux. Chaque version est **un seul programme**, données
du jeu comprises : rien d'autre à copier à côté. On joue au clavier (flèches ou WASD,
Espace, Échap) ou à la souris, en fenêtre ou en **plein écran** (touche **F11** ; sur
Mac, **⌃⌘F** ou le bouton vert de la fenêtre).

Dans le terminal : `gh release download v0.27.0 -p "*-macos.zip"` (ou `*-windows.zip`,
`*-linux.tar.gz`).

Le programme n'est **pas signé** (il faudrait un compte développeur Apple, 99 $ par
an, et un certificat payant pour Windows) : au premier lancement, macOS et Windows
préviennent que l'éditeur est inconnu. C'est attendu ; voici comment l'ouvrir quand
même.

### Sur un Mac

1. Télécharger `Gregoire2Tours-0.N.P-macos.zip` ; Safari le décompresse tout seul
   (sinon, double-cliquer dessus dans Téléchargements). On obtient
   **Grégoire2Tours** (l'appli, avec son icône).
2. La glisser dans le dossier **Applications** (conseillé, pas obligatoire).
3. Double-cliquer dessus. La première fois, macOS refuse : « Impossible d'ouvrir
   « Grégoire2Tours » car Apple ne peut pas vérifier… » (ou « … n'a pas été ouvert »).
   Cliquer **Terminé** (ou OK), **pas** « Placer dans la corbeille ».
4. Ouvrir **Réglages Système** → **Confidentialité et sécurité**, descendre jusqu'à
   « Sécurité » : une ligne dit que « Grégoire2Tours » a été bloqué. Cliquer
   **Ouvrir quand même**, donner son mot de passe, puis **Ouvrir quand même** encore.
5. C'est fait une fois pour toutes : ensuite, l'appli s'ouvre comme les autres.

Si macOS dit que l'appli est « endommagée » (cela ne devrait pas arriver : elle est
signée « ad hoc », sans éditeur), retirer la marque de téléchargement dans le
Terminal, puis l'ouvrir normalement :

```sh
xattr -dr com.apple.quarantine /Applications/Gregoire2Tours.app
```

**Mettre à jour** : remplacer l'ancienne appli par la nouvelle (la jeter, puis glisser
la nouvelle dans Applications) ; l'étape 4 est à refaire une fois. La sauvegarde est
gardée.

### Sur Windows

1. Télécharger `Gregoire2Tours-0.N.P-windows.zip`. Si le navigateur dit que le fichier
   « n'est pas téléchargé couramment », choisir **Conserver**.
2. Clic droit sur le `.zip` → **Extraire tout…** → **Extraire**. On obtient
   `Gregoire2Tours.exe` (le ranger où l'on veut, par exemple dans Documents).
3. Double-cliquer dessus. La première fois, Windows affiche « Windows a protégé votre
   ordinateur » (SmartScreen) : cliquer **Informations complémentaires**, puis
   **Exécuter quand même**.
4. Pour le retrouver : clic droit sur `Gregoire2Tours.exe` → **Épingler à
   l'écran de démarrage** (ou créer un raccourci sur le bureau).

**Mettre à jour** : remplacer `Gregoire2Tours.exe` par celui de la nouvelle version ;
l'étape 3 peut revenir une fois. La sauvegarde est gardée.

### Sur Linux

Le programme a besoin de bibliothèques présentes sur presque tous les bureaux (X11
ou Wayland avec XWayland, OpenGL, son PulseAudio ou PipeWire). S'il en manque, les
installer :

- Debian, Ubuntu, Mint : `sudo apt install libgl1 libx11-6 libxi6 libxcursor1 libpulse0`
- Fedora : `sudo dnf install libglvnd-glx libX11 libXi libXcursor pulseaudio-libs`
- Arch : `sudo pacman -S libglvnd libx11 libxi libxcursor libpulse`

Il faut une distribution récente (bibliothèque C « glibc » 2.38 ou plus : Ubuntu 24.04,
Debian 13, Fedora 39, Mint 22 ou plus récentes). Puis, dans un terminal, dans le
dossier du téléchargement :

```sh
tar -xzf Gregoire2Tours-0.N.P-linux.tar.gz
./Gregoire2Tours
```

(Ou double-cliquer sur `Gregoire2Tours` dans le gestionnaire de fichiers, s'il
propose de l'exécuter.)

### Où est la sauvegarde, et le journal

Le record, les pièces et les réglages sont gardés d'une version à l'autre, dans le
dossier de données du système (le même pour toutes les versions ; le supprimer remet
le jeu à zéro) :

| Système | Dossier |
|---|---|
| macOS | `~/Library/Application Support/Gregoire2Tours/` (Finder : menu Aller, touche ⌥, Bibliothèque) |
| Windows | `%APPDATA%\Gregoire2Tours\` (taper ce chemin dans la barre de l'Explorateur) |
| Linux | `~/.local/share/Gregoire2Tours/` (ou `$XDG_DATA_HOME/Gregoire2Tours/`) |

La sauvegarde de l'ordinateur est séparée de celle du site et de celle du téléphone.

**Si le jeu plante ou ne s'ouvre pas** : quand il est ouvert depuis le Finder,
l'Explorateur ou un menu, il écrit son **journal** dans ce même dossier,
`log.txt` (le lancement précédent est gardé dans `log-previous.txt`). Le donner au
chef de projet. Lancé depuis un terminal, le jeu écrit son journal dans le terminal
(Mac : `/Applications/Gregoire2Tours.app/Contents/MacOS/Gregoire2Tours`). Lignes
utiles au début : `app: Grégoire2Tours 0.N.P`, `app: data inside the program, …`,
`graphics: …`, `save: in …`.

Vérifier un programme sans l'ouvrir : `Gregoire2Tours --version` (dans un terminal)
écrit sa version et lit deux fichiers du jeu.

### Construire les versions ordinateur sans publier (essai)

1. onglet **Actions** → « Ordinateur » → **Run workflow** (laisser `main`) → **Run
   workflow** ;
2. environ 5 minutes plus tard, ouvrir l'exécution terminée : les trois archives
   sont en bas, dans **Artifacts** (`desktop-macos`, `desktop-windows`,
   `desktop-linux` : chacune un `.zip` qui contient l'archive du jeu).

Ou dans le terminal : `gh workflow run desktop.yml -f ref=main`, puis `gh run watch`
et `gh run download -n desktop-macos`. Rien n'est publié. Options :

- `-f only=macos` (ou `windows`, `linux`) : un seul système, moins de minutes ;
- `-f release=draft` : fabrique aussi l'APK et crée une Release **brouillon**
  d'essai avec les quatre fichiers (visible de toi seul), exactement comme une
  publication ; à supprimer ensuite : `gh release delete v0.N.P-essai.M --yes`.

Sur ton Mac seulement, `just dist` construit l'appli macOS (universelle) dans
`build/dist/`, sans GitHub.

## Quand une publication échoue

Une croix rouge dans l'onglet **Actions** (et un e-mail de GitHub). Le site, lui, n'a
pas bougé : il reste sur la version d'avant.

1. Cliquer sur la publication en échec, puis sur l'étape marquée d'une croix rouge
   (`build` ou `deploy`) : la fin du texte dit ce qui ne va pas.
   Dans le terminal : `gh run view --log-failed`.
2. Cas connus :
   - **« Build the web game »** en échec : le jeu ne compile pas sur la machine de
     GitHub (Linux). À donner tel quel au chef de projet ; le site n'est pas touché.
   - **« Install Emscripten »** ou **« Install … »** en échec : un téléchargement a
     raté (réseau de GitHub). Relancer : bouton **Re-run jobs** → **Re-run failed
     jobs**.
   - **« deploy »** refusé avec « not allowed to deploy to github-pages due to
     environment protection rules » : l'étiquette ne commence pas par `v`. Seules
     `main` et les étiquettes `v…` ont le droit de publier (Settings → Environments →
     github-pages).
   - **« android / apk »** en échec (l'appli Android) : le site, lui, est publié
     quand même (job à part). Regarder l'étape en échec :
     « Build the game (libg2t.so, arm64) » = le jeu ne compile pas pour Android, à
     donner tel quel au chef de projet ; « Build the APK » avec « secret … missing » ou
     « keystore » = un secret de la clé manque (voir « La clé de signature ») ;
     « Install … » = téléchargement raté, relancer (**Re-run failed jobs** : seul
     l'APK est refait, puis la Release créée).
   - **« desktop / build (macos) »**, **« (windows) »** ou **« (linux) »** en échec
     (une version ordinateur) : le site et l'APK sont publiés quand même, et les
     autres systèmes aussi. « Build the game » = le jeu ne compile pas sur ce
     système, à donner tel quel au chef de projet ; « Install … » = téléchargement
     raté, relancer (**Re-run failed jobs** : seul ce système est refait, puis
     « desktop-release » range les archives dans la Release).
   - **« desktop-release »** en échec : les archives n'ont pas été rangées ; relancer
     ce job (**Re-run failed jobs**).
   - « You have exceeded… » / plus de minutes : voir « Ce que coûte une
     publication » ci-dessous.
3. Une publication qui tombe pendant qu'une autre tourne attend son tour (jamais deux
   à la fois).

## Ce que coûte une publication

Le dépôt étant privé, GitHub compte les minutes de ses machines : 3 000 minutes par
mois avec le compte Pro, et une minute de machine **macOS en compte 10**, une minute
**Windows 2** (Linux : 1). Mesures de C36 (décembre 2026) :

| Travail | Durée | Minutes comptées |
|---|---|---|
| Site (Linux) | ≈ 6 min | ≈ 6 |
| APK (Linux) | ≈ 5 min | ≈ 5 |
| macOS | ≈ 1,5 min | ≈ 20 (2 minutes comptées ×10) |
| Windows | ≈ 3 à 4 min | ≈ 8 |
| Linux (ordinateur) | ≈ 3 à 5 min (dont l'installation de Clang) | ≈ 5 |
| Rangement dans la Release | < 1 min | 1 |
| **Une publication complète** | ≈ 7 min (tout en même temps) | **≈ 45** |

Soit une soixantaine de publications par mois avant d'atteindre la limite (les
versions ordinateur en prennent les trois quarts, surtout macOS). Un essai
d'un seul système (`-f only=…`) coûte sa ligne seulement.

## Comment c'est fait (pour les agents)

- Le workflow : `.github/workflows/publish.yml` (« Publier »). Il se lance sur une
  étiquette `v*` envoyée, ou à la main avec le champ `ref`. Il tourne toujours depuis
  le fichier de `main` mais construit la version demandée : on peut donc republier
  une étiquette plus ancienne que lui (comme `v0.24.0`, d'avant cette publication).
- Construction : `just build /Gregoire2Tours/` sur Ubuntu, Emscripten de
  `.emsdk-version` de la version publiée, bun et just aux versions fixées en tête du
  workflow ; pas de tests (ils restent locaux, `AGENT.md` §10).
- Pour activer le serveur sur le site, renseigner la variable de dépôt GitHub
  Actions `G2T_ONLINE_URL` avec son origine HTTPS sans barre finale. Le workflow
  la transmet à `just build`. Sans cette variable, la compilation web reste
  hors ligne. Autoriser l'origine du site sur le serveur et reconstruire le site
  après tout changement. Voir [le guide du mode en ligne](EN-LIGNE.md).
- Ce que contient le site et comment la mise à jour au démarrage marche :
  `AGENT.md` §8 (« Une adresse par version », « Jeu sans réseau et mise à jour au
  démarrage ») et la fiche `docs/chantiers/C34-publication.md`.
- Réglages GitHub : Pages, source « GitHub Actions » ; environnement `github-pages`
  ouvert à `main` et aux étiquettes `v*`.
- L'APK (C35) : `.github/workflows/android.yml` (« Android »), appelé par « Publier »
  sur étiquette (job `android`, à part du site, `release: publish`) ou lancé à la main
  (`ref`, `release=none|draft`). Ubuntu, Java 17, NDK et Gradle aux versions fixées en
  tête du workflow ; `cmake --preset android-arm64` puis `gradle -p android
  assembleRelease -Pg2tVersion=0.N.P` ; vérifie le contenu de l'APK, sa signature et ses
  exports. Numéro Android : versionName `0.N.P`, versionCode `MAJEUR×10000 + N×100 + P`
  (0.25.0 → 2500 ; 1.0.0 → 10000). Détails : fiche `docs/chantiers/C35-android.md`.
- Les versions ordinateur (C36) : `.github/workflows/desktop.yml` (« Ordinateur »),
  appelé par « Publier » sur étiquette (job `desktop`, à part du site et de l'APK)
  ou lancé à la main (`ref`, `release=none|draft`, `only=all|macos|windows|linux`).
  Préconfigurations `dist-macos` (Clang d'Apple, universel arm64 + x86_64, macOS
  13.3+, `.app` signé ad hoc), `dist-windows` (Clang de Visual Studio, bibliothèque
  C++ de Microsoft, C runtime statique, sans console), `dist-linux` (Clang 19,
  libstdc++ statique) : `G2T_DISTRIBUTION` copie `assets/` et `CHANGELOG.md` dans le
  programme. Archives : `tools/desktop/package.sh`. Vérifications : architectures,
  bibliothèques liées, `--version` (données lues dans le programme, octets du dépôt).
- La Release : le job de l'APK la crée ; puis `desktop-release` (après lui :
  `needs`, même s'il a échoué) y ajoute les trois archives pour ordinateur,
  le ZIP web, les serveurs et le script d'installation. Les deux passent par
  `tools/release/attach.sh` : crée la Release si elle n'existe pas encore, sinon
  ajoute les fichiers (`--clobber`). Jamais deux créations en même temps : c'est
  ce qui évite la course entre les deux jobs. Texte de la Release :
  `tools/release/notes.sh` (section du `CHANGELOG.md` et liste des fichiers).

## Héberger le jeu sous `/greg2/`

Le workflow [Web](../.github/workflows/web.yml) compile deux sites distincts
à chaque étiquette. GitHub Pages garde `/Gregoire2Tours/`. La release
contient aussi **greg2-web.zip**, compilé pour `/greg2/`. Décompresser
l'archive dans le répertoire servi à cette adresse, avec `index.html`
directement à sa racine. Servir le site en HTTPS et les fichiers `.wasm`
avec le type `application/wasm`.

Les deux sites utilisent la variable de dépôt GitHub Actions
`G2T_ONLINE_URL`. Après tout changement d'adresse, il faut les recompiler.
Les compilations locales sans adresse restent hors ligne.

Le workflow [Serveur](../.github/workflows/server.yml) produit
`greg2-server-linux-amd64` et `greg2-server-linux-arm64` avec SQLite
intégré. Le job `desktop-release` joint le ZIP, les deux serveurs et
`greg2-deploy.sh` aux archives habituelles. L'hébergement reste manuel.
Voir [l'installation avec systemd et les origines autorisées](../server/README.md#installation-sur-linux-avec-systemd).

Pour obtenir les fichiers de test depuis `main`, sans modifier le site,
créer de release ou envoyer d'étiquette, utiliser les deux commandes suivantes.

```sh
gh workflow run web.yml --ref main
gh workflow run server.yml --ref main
```

Télécharger les fichiers de chaque exécution avec `gh run download ID`.
Dans une release, télécharger directement `greg2-web.zip` et les exécutables.
