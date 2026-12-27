# C35 — Application Android native

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | Sortie 1.0 | C20, C21, C34 |

## Objectif

Le jeu existe en **vraie appli Android** : le moteur C++ compilé pour le téléphone,
sans navigateur, donc aussi fluide que possible. À chaque version (étiquette
`v0.N.0`), GitHub construit l'APK tout seul et l'attache à la Release GitHub de la
version. On l'installe sur
un téléphone Android et on joue : sons, sauvegarde, réglages, boutique, comme sur le
web. Une nouvelle version s'installe par-dessus l'ancienne sans perdre la partie
sauvegardée.

## Périmètre

**Dans le périmètre :**
- la plateforme Android dans le moteur : lecture des assets dans l'APK, sauvegarde,
  son, toucher, pause et reprise de l'appli, bouton retour, plein écran, zones sûres
  (encoche, barre de navigation) ;
- un petit projet Android (`android/`) autour du programme C++ ;
- **construction uniquement par GitHub Actions**, jamais sur l'ordinateur de
  l'utilisateur ;
- à chaque étiquette : une **Release GitHub** avec l'APK attaché ;
- une clé de signature stable, pour que les mises à jour s'installent par-dessus.

**Hors périmètre** (et chantier qui s'en charge) :
- Play Store, signature « officielle » et fiche du store (plus tard) ;
- version ordinateur (C36) ;
- iPhone natif (non prévu : l'iPhone garde la version web installée, C34) ;
- émulateur Android dans les workflows (refusé par l'utilisateur le 2026-12-19 :
  trop lourd pour le gain) ;
- APK sur le site public (refusé pour l'instant, 2026-12-19) ;
- vibrations et autres raffinements propres à Android : notés au §7 si utiles.

## Décisions de conception

1. **Rien d'Android sur l'ordinateur de l'utilisateur** (exigence de l'utilisateur,
   2026-12-19) : ni SDK, ni NDK, ni Gradle, ni émulateur, ni compilation Android en
   local. Le sous-agent écrit le code et le projet, pousse, et lit le résultat du
   workflow GitHub. Le reste du travail (tests C++, `just test`) reste local comme
   d'habitude.
2. **Point de départ** : l'APK natif fait dans une session cloud n'est pas dans le
   dépôt (aucune branche ne le contient). Si l'utilisateur retrouve le lien de cette
   session, le sous-agent s'en inspire ; sinon on part de zéro, sokol sait déjà
   tourner sur Android.
3. **Base : sokol_app en `NativeActivity`, rendu OpenGL ES 3** : sokol le gère tel
   quel, et nos shaders sont déjà compilés en `glsl300es` pour WebGL2 : rien à
   réécrire. Son par sokol_audio (AAudio). Validé le 2026-12-19.
4. **Android 8 minimum (API 26)** : AAudio et OpenGL ES 3 garantis, plus de 95 % des
   téléphones en service. Programme pour **arm64** seulement (les téléphones).
   Validé le 2026-12-19.
5. **Construction par Gradle et le NDK, versions figées** dans le workflow, sur une
   machine Linux de GitHub. Une construction à la main (`workflow_dispatch` sur
   `main`) donne l'APK en pièce jointe du workflow, sans rien publier.
6. **Publication sur étiquette `v*`**, dans le workflow « Publier » de C34 : l'APK est
   construit à côté du site et attaché à une **Release GitHub** de la version (notes
   tirées de la section du CHANGELOG). Le dépôt étant privé, la Release n'est visible
   que par l'utilisateur. **Pas d'APK sur le site** pour l'instant (refusé le
   2026-12-19). **Pas d'émulateur** (refusé le 2026-12-19) : la vérification est la
   construction verte, le contenu de l'APK (bibliothèque, assets, signature) et la
   relecture du code ; l'essai réel se fait sur un téléphone.
7. **Clé de signature stable** : Android refuse d'installer une mise à jour signée
   par une autre clé (il faudrait désinstaller, donc perdre la sauvegarde). Le
   sous-agent crée une fois une clé avec `openssl` (déjà sur l'ordinateur : ce n'est
   pas un outil Android) et la met dans les **secrets du dépôt GitHub** avec `gh secret
   set`, jamais dans le dépôt. Le fichier et son mot de passe restent dans un dossier
   hors du dépôt, indiqué à l'utilisateur à la fin pour qu'il les sauve (gestionnaire
   de mots de passe) : si la clé est perdue, les joueurs devront réinstaller. Validé
   le 2026-12-19.
8. **Numéro de version Android** tiré de l'étiquette (`0.25.0` → nom `0.25.0`, code
   `2500`), pour que chaque version remplace la précédente.
9. **Envois sur GitHub autorisés pendant tout C35** (accord de l'utilisateur,
   2026-12-19) : `git push`, `git push --tags`, lancement de workflows, `gh secret set`
   pour la clé. Pas d'étiquette de version `v0.N.0` posée par le sous-agent (le chef
   de projet la pose à la clôture). Le dépôt reste **privé**.

## Interfaces

Tenue à jour au fil des tâches.

- **Construction** (T1) : preset CMake `android-arm64` (NDK, `arm64-v8a`, API 26,
  `G2T_GFX_BACKEND=GLES3`, sans tests ni `world-check`) → `build/android-arm64/app/libg2t.so` ;
  projet Gradle `android/` (AGP 8.7.3, Gradle 8.11.1, JDK 17, compileSdk/targetSdk 35,
  minSdk 26) qui met la bibliothèque dans `lib/arm64-v8a/`, `assets/` dans
  `assets/assets/` et `CHANGELOG.md` à la racine des assets de l'APK. Propriétés Gradle :
  `-Pg2tVersion=0.N.P` (versionName ; versionCode = MAJEUR×10000 + N×100 + P, 0.25.0 →
  2500), `-Pg2tLibDir=` ; signature par les variables `G2T_KEYSTORE_FILE`,
  `G2T_KEYSTORE_PASSWORD`, `G2T_KEY_ALIAS`, `G2T_KEY_PASSWORD` (sans elles : APK non signé).
- **Workflow** `.github/workflows/android.yml` (« Android ») : `gh workflow run android.yml
  -f ref=main` → APK `Gregoire2Tours-<version>.apk` en pièce jointe du run ; NDK
  `30.0.16248370` installé par `sdkmanager` sur la machine de GitHub. Secrets du dépôt :
  `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS`,
  `ANDROID_KEY_PASSWORD`. Vérifie le contenu de l'APK (`unzip -l`), sa signature
  (`apksigner verify`) et son en-tête (`aapt2 dump badging`).
- **Entrée** (T1) : `int g2t_main(int argc, char* argv[])` (déclarée dans
  `g2t/platform/app.hpp`, définie par `app/main.cpp`) : `main()` l'appelle en natif et
  sur le web ; sur Android, `sokol_main()` (dans `engine/platform/src/app.cpp`) l'appelle
  au lancement de l'activité, et `platform::run()` ne fait que garder la description de
  la fenêtre, comme sur le web il rend la main tout de suite. Pas de `SOKOL_NO_ENTRY` sur
  Android (`cmake/Dependencies.cmake`).
- **Journal** (T1) : `g2t::log` écrit dans logcat sur Android, étiquette `g2t` (sokol :
  `sokol`) ; au démarrage, `app: Grégoire2Tours <version>`, puis `android: <fabricant>
  <modèle>, Android <n> (API <n>)` et `android: <GL_VERSION> / <GL_RENDERER> / <GL_VENDOR>`.
- **Données et sauvegarde** (T2) : sur Android, `FileLoader` lit les assets de l'APK par
  l'`AAssetManager` (`engine/platform/src/android/file_asset.cpp`), racine
  `default_asset_root()` = `assets/` ; les `..` sont résolus (`assets/../CHANGELOG.md` →
  `CHANGELOG.md`), un fichier absent donne `FileErrorKind::NotFound`.
  `default_data_folder()` = dossier privé de l'appli (`internalDataPath`,
  `/data/user/0/<appli>/files`), gardé par les mises à jour, effacé avec l'appli : la
  sauvegarde y est écrite comme sur disque (`make_disk_storage`). `read_device()` donne
  la mémoire du téléphone (choix de la qualité au départ, comme `deviceMemory` sur le
  web). Son par sokol_audio (AAudio), toucher par sokol_app, sans code propre.
  En-tête privé `engine/platform/src/android/android.hpp` (`asset_manager()`,
  `internal_data_path()`).
- **Vie de l'appli et écran** (T3) : `GameActivity` (`android/app/src/main/java/…`,
  sous-classe de `NativeActivity`) met le jeu en plein écran immersif (barres cachées,
  rappelées un instant d'un glissement du bord), garde l'écran allumé, dessine sous
  l'encoche, et appelle deux méthodes natives depuis le fil de l'interface d'Android
  (`android.cpp`) : `nativeSetInsets(left, top, right, bottom)` (encoche et barres
  visibles, en pixels de la fenêtre ; lues à l'image suivante par `refresh_safe_area()`,
  ramenées aux pixels du framebuffer) et `nativeFocusLost()` (une fenêtre du système a
  pris le focus : sokol n'envoie rien et ne dessine plus ; la pause arrive à l'image
  suivante, par `FocusLost`).
  `Application::takes_back() const` (nouveau, `g2t/platform/app.hpp`, faux par défaut) :
  le bouton ou geste retour d'Android devient la touche Échap quand le jeu le prend
  (`App` : partout sauf à l'écran titre, où Android met l'appli en arrière-plan).
  `WindowConfig::max_pixel_ratio` et `change_max_pixel_ratio()` valent aussi sur Android :
  le framebuffer est réduit (`ANativeWindow_setBuffersGeometry`) à ce rapport de pixels
  par point au plus, l'écran l'agrandit ; `pixel_scale()` en tient compte.
- **Release** (T4) : « Publier » (`publish.yml`), sur une étiquette `v*` envoyée, lance le
  job `android` (`uses: ./.github/workflows/android.yml`, `release: publish`,
  `secrets: inherit`, `contents: write`), **indépendant** des jobs du site : un APK en
  échec ne retarde ni ne casse le site, et se relance seul (« Re-run failed jobs »). Il
  crée la Release de l'étiquette (titre « Grégoire2Tours <titre de la section> », notes
  = section `## 0.N.P — …` de `CHANGELOG.md`, APK `Gregoire2Tours-0.N.P.apk`) ; relancé,
  il remplace l'APK de la Release existante. Pas de job Android quand « Publier » est
  lancé à la main (republier un ancien site). À la main : `gh workflow run android.yml
  -f ref=main -f release=draft` crée une Release **brouillon** `v<version>-essai.<n>`
  (sans étiquette réelle), à supprimer ensuite (`gh release delete … --yes`).

## Tâches

- [x] T1 — Squelette : projet `android/`, preset CMake Android, workflow qui construit
  un APK signé (lancement manuel sur `main`, APK en pièce jointe du workflow), clé
  créée et mise dans les secrets. *(critère : une exécution verte ; l'APK contient la
  bibliothèque arm64 et est signé)*
- [x] T2 — Plateforme Android dans le moteur : assets lus dans l'APK (FileLoader),
  sauvegarde dans le dossier privé de l'appli, son (AAudio), toucher. *(critère :
  construction verte ; assets présents dans l'APK ; tests C++ des parties communes)*
- [x] T3 — Vie de l'appli : pause quand on quitte, reprise sans perte (contexte
  OpenGL recréé), bouton retour (pause, puis retour des menus), plein écran, zones
  sûres (encoche) par un petit pont Java/JNI. *(critère : construction verte ; le
  chemin de chaque événement relu et décrit au journal)*
- [x] T4 — Release sur étiquette : dans « Publier », l'APK construit et attaché à une
  Release GitHub avec la section du CHANGELOG ; numéro de version Android. *(critère :
  essai par lancement manuel qui crée une Release **brouillon**, vérifiée puis
  supprimée)*
- [x] T5 — Mode d'emploi : `docs/PUBLIER.md` (l'APK, la Release, la clé et sa copie de
  secours), `AGENT.md` (plateforme Android, règle « rien d'Android en local »).
  *(critère : la procédure décrite est celle de T4)*
- ⏸ Pause : clôture par le chef de projet avec l'étiquette de version (première vraie
  Release) ; l'utilisateur installe l'APK sur un téléphone Android quand il peut.

## Critères de fin

- Envoyer une étiquette produit, en plus du site, une Release GitHub avec l'APK.
- L'APK s'installe sur un téléphone Android, le jeu se lance et se joue (son,
  sauvegarde, réglages, boutique).
- La version suivante s'installe par-dessus sans perdre la sauvegarde.
- Rien d'Android n'a été installé sur l'ordinateur.

## Risques et questions ouvertes

- **Allers-retours lents** : chaque essai passe par GitHub (plusieurs minutes).
- **Aucun essai d'exécution avant un vrai téléphone** (pas d'émulateur) : un plantage
  au lancement ne se verra qu'à l'installation ; d'où une relecture soignée et des
  journaux (logcat) clairs pour diagnostiquer vite.
- **Reprise de l'appli** : Android peut détruire le contexte OpenGL en arrière-plan ;
  sokol le gère en partie, à vérifier (T4).
- **Zones sûres** : sokol ne donne pas l'encoche sur Android ; il faudra la demander
  à Android par un petit pont Java/JNI.
- **Clé perdue** = joueurs obligés de réinstaller (décision 7).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet. Exigences de
  l'utilisateur : construction seulement par GitHub Actions, sur étiquette, Release
  GitHub avec l'APK ; rien d'Android sur son ordinateur.
- 2026-12-19 — Fiche validée (statut Planifié). Choix de l'utilisateur : décisions
  1, 2 (clé), 4 validées ; pas d'APK sur le site ; pas d'émulateur ; seulement l'APK
  dans la Release GitHub sur étiquette ; envois sur GitHub autorisés pendant C35.
- 2026-12-19 — T3, chemin de chaque événement, relu dans `sokol_app.h` (commit sokol
  épinglé) et notre code, faute d'émulateur :
  - **On quitte l'appli** (accueil, autre appli, écran éteint) : `onPause` → sokol
    `SAPP_EVENTTYPE_SUSPENDED` → `android::forget_window()` puis
    `LifecycleTracker::visibility(false)` → `Hidden` → `App::lifecycle` (son retenu,
    sauvegarde écrite) et `FocusLost` en file → pause. sokol ne dessine plus
    (`has_resumed` faux). Android détruit ensuite la surface : sokol détruit la surface
    EGL mais **garde le contexte OpenGL** (créé une fois à la création de l'activité).
  - **On revient** : `onResume` → `RESUMED` → `Active` (`FocusGained`) ; nouvelle
    fenêtre → sokol recrée la surface EGL sur le même contexte, rien à recharger ;
    `fit_framebuffer()` redimensionne la nouvelle fenêtre ; le jeu reste en pause,
    « Reprendre » relance le compte à rebours. Le contexte n'est donc jamais perdu par
    sokol ; un `EGL_CONTEXT_LOST` (vieux pilotes, rare depuis Android 8) n'est pas géré
    par sokol : écran noir, relancer l'appli (noté au §7 si cela arrive).
  - **Volet des notifications, boîte de dialogue du système** : seul le focus part ;
    sokol cesse de dessiner sans envoyer d'événement. `GameActivity.onWindowFocusChanged`
    → `nativeFocusLost()` → à la première image au retour, `focus(false)` puis
    `focus(true)` : `FocusLost` → pause.
  - **Bouton ou geste retour** : sokol n'envoie `SAPP_EVENTTYPE_ANDROID_BACK` qu'au
    relâchement ; `takes_back()` vrai (tout écran sauf le titre) → Échap enfoncée puis
    relâchée, événement consommé : en vol → pause ; en pause → reprise (compte à
    rebours, comme Échap) ; Nouveautés, Réglages, Hangar → titre ; Crédits →
    Réglages ; fin de partie → titre. Au titre, non consommé : Android met l'appli en
    arrière-plan (Android 12 et plus) ou ferme l'activité (avant 12 ; la sauvegarde est
    déjà écrite par `Hidden`). targetSdk 35 : l'ancien `KEYCODE_BACK` arrive encore
    (le « retour prédictif » n'est obligatoire qu'à partir de targetSdk 36).
  - **Fermeture** (glisser l'appli hors des récentes) : `onDestroy` → sokol
    `cleanup` → `App::shutdown()` → `exit(0)` ; le lancement suivant repart de zéro
    (`sokol_main()` → `g2t_main()`). Un processus tué en arrière-plan ne reçoit rien :
    la sauvegarde a été écrite à `Hidden`.
  - **Rotation, taille** : `configChanges` du manifeste → pas de recréation de
    l'activité ; sokol envoie `RESIZED` (zone sûre remesurée) ; l'écouteur d'insets
    rappelle `nativeSetInsets` (zone sûre remesurée à l'image suivante).
  - **Plein écran et encoche** : immersif (`WindowInsetsController` dès Android 11,
    drapeaux `SYSTEM_UI_FLAG_*` avant), barres remises à chaque retour du focus ;
    dessin sous l'encoche (`LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS` / `SHORT_EDGES`) ;
    zone sûre = encoche + barres visibles (cachées : zéro).
  - **Rapport de pixels** : densité souvent ≥ 3 ; le framebuffer est réduit au rapport
    du profil de qualité (2 en haute, 1,5 en moyenne, 1,25 en basse), comme sur le web.
    Hypothèse relue dans AOSP (à confirmer sur téléphone) : `ANativeWindow_getWidth`
    rend la taille de la fenêtre, pas celle des tampons réduits ; c'est aussi celle de
    sokol pour placer les touchers. Au journal : `android: framebuffer WxH for a WxH
    window`.
  Workflow Android vert (run 50427419957) ; la bibliothèque exporte
  `ANativeActivity_onCreate` et les deux méthodes natives (vérifié par `llvm-nm` sur la
  machine de GitHub) ; `just check` passe.
- 2026-12-19 — T1 à T5 faits par un sous-agent, d'une traite. **Fait** : preset
  `android-arm64`, projet `android/` (Gradle, `GameActivity`), workflow « Android »,
  clé de signature créée par OpenSSL 3 (PKCS12, RSA 4096, valable jusqu'en 2056) et
  mise dans les secrets ; plateforme Android (assets de l'APK, sauvegarde dans le
  dossier privé, journal dans logcat, mémoire du téléphone) ; vie de l'appli (pause,
  reprise, retour, plein écran, zone sûre, rapport de pixels plafonné) ; Release sur
  étiquette dans « Publier » ; `docs/PUBLIER.md` et `AGENT.md`. **Vérifié** : cinq
  exécutions vertes du workflow Android (dont la première, la construction est passée
  du premier coup avec le NDK 30) ; APK de 5,2 Mo : `lib/arm64-v8a/libg2t.so`
  (3,6 Mo), 96 fichiers de `assets/` sous `assets/assets/`, `CHANGELOG.md` ; signé v2
  et v3, empreinte du certificat `36b7ca84…e3e6da` = celle de la clé ; `aapt2` :
  versionCode 2500, versionName 0.25.0, minSdk 26, targetSdk 35 ; `llvm-nm` : la
  bibliothèque exporte `ANativeActivity_onCreate` et les méthodes de `GameActivity` ;
  Release brouillon d'essai `v0.25.0-essai.5` (run 50428196556) vérifiée (APK, titre,
  notes de la section 0.25.0) puis supprimée ; `just check` à chaque tâche. **Durée**
  d'une construction : 3 à 4 min 30 (NDK déjà sur la machine de GitHub, sans cache
  CMake) ; ≈ 20 min d'Actions pour tout le chantier. **Pas vérifiable sans
  téléphone** : le lancement réel, l'affichage OpenGL ES, le son AAudio, les touchers,
  la zone sûre (encoche), le retour, la reprise, la taille réduite du framebuffer
  (hypothèse sur `ANativeWindow_getWidth`, T3), la mise à jour par-dessus sans perte
  de la sauvegarde ; le chemin « publish » de la Release (sur une vraie étiquette) n'a
  été essayé que dans sa forme brouillon. **Pièges** : le NDK compile avec `-g`
  (bibliothèque de 49 Mo : informations de débogage retirées à l'édition de liens,
  table des symboles gardée pour les plantages) ; `SOKOL_NO_ENTRY` est refusé sur
  Android (entrée `sokol_main()`) ; `__linux__` est défini sur Android (dossier de
  données, `this_system()`) ; les fonctions JNI doivent vivre dans un fichier objet
  déjà tiré par l'édition de liens (`android.cpp`) ; les secrets masquent
  `gregoire2tours` en `***` dans les journaux de GitHub (l'alias de la clé).
  **À confirmer par l'utilisateur** : l'identifiant de l'appli
  `io.github.theking90000.gregoire2tours` (remplacé le 2026-12-19, voir l'entrée
  suivante) ; le retour en pause reprend la partie
  (comme Échap) ; l'orientation suit le téléphone (portrait et paysage) ; l'écran
  reste allumé pendant que l'appli est au premier plan.
- 2026-12-19 — Identifiant de l'appli choisi par l'utilisateur : **`be.theking90000.greg2`**
  (définitif ; personne n'avait installé l'ancien). Changé par le chef de projet :
  `namespace` et `applicationId` (Gradle), paquet Java de `GameActivity`, noms JNI
  (`Java_be_theking90000_greg2_…`) dans `android.cpp` et le contrôle du workflow.
- 2026-12-19 — **Terminé** (validé par l'utilisateur, version 0.26.0). Le chef de
  projet a vérifié les commits, `just test`, les constructions vertes, les secrets et
  le dépôt toujours privé. Confirmés par l'utilisateur : identifiant
  `be.theking90000.greg2`, orientation libre, écran gardé allumé, retour en pause =
  reprendre. L'étiquette `v0.26.0` crée la première vraie Release avec l'APK.
  **Pas encore essayé sur un téléphone** : l'utilisateur l'installera quand il
  pourra ; un défaut se corrigera en 0.26.x.
- 2026-12-26 — L’utilisateur confirme avoir effectué les essais sur téléphone.
