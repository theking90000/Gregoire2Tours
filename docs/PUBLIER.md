# Publier le jeu

Le jeu est en ligne à l'adresse **https://theking90000.github.io/Gregoire2Tours/**
(GitHub Pages). C'est GitHub qui construit le jeu et le met en ligne : il n'y a aucune
commande à lancer sur ton ordinateur, à part envoyer l'étiquette de la version.

Le dépôt reste **privé** ; seul le site est public.

## Publier une nouvelle version

Une version terminée porte une **étiquette** (`v0.25.0`…), posée par le chef de
projet à la clôture d'un chantier. Pour la mettre en ligne, l'envoyer sur GitHub :

```sh
git push origin main --tags
```

C'est tout. GitHub voit l'étiquette, construit le jeu (les deux versions web, WebGPU
et WebGL2) et le publie ; il fabrique aussi l'appli Android et la range dans la
Release de la version (voir « L'appli Android »). Compter **5 à 6 minutes**. Le site passe d'un coup de
l'ancienne version à la nouvelle : personne ne voit un mélange des deux.

Pour suivre la publication :

- sur le site de GitHub : onglet **Actions** du dépôt, ligne « Publier » la plus
  récente (rond jaune : en cours ; coche verte : publié ; croix rouge : échec) ;
- ou dans le terminal : `gh run watch` (choisir la publication en cours).

Pour vérifier : ouvrir le site ; le numéro de version est affiché par le jeu (écrans
Nouveautés et Crédits). Le numéro de la version en ligne est aussi lisible à
https://theking90000.github.io/Gregoire2Tours/version.json.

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
   - « You have exceeded… » / plus de minutes : le compte a droit à 3 000 minutes par
     mois de machines GitHub ; une publication en prend environ 11 (6 pour le site,
     5 pour l'APK, en même temps), un APK d'essai environ 5.
3. Une publication qui tombe pendant qu'une autre tourne attend son tour (jamais deux
   à la fois).

## Comment c'est fait (pour les agents)

- Le workflow : `.github/workflows/publish.yml` (« Publier »). Il se lance sur une
  étiquette `v*` envoyée, ou à la main avec le champ `ref`. Il tourne toujours depuis
  le fichier de `main` mais construit la version demandée : on peut donc republier
  une étiquette plus ancienne que lui (comme `v0.24.0`, d'avant cette publication).
- Construction : `just build /Gregoire2Tours/` sur Ubuntu, Emscripten de
  `.emsdk-version` de la version publiée, bun et just aux versions fixées en tête du
  workflow ; pas de tests (ils restent locaux, `AGENT.md` §10).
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

## Plus tard : ton serveur

L'envoi sur ton propre serveur par SSH (C34 T7) attend la création d'un utilisateur
dédié et de sa clé. L'ancien site `/greg2/` reste tel quel en attendant.
