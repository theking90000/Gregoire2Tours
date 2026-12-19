# C35 — Application Android native

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | Sortie 1.0 | C20, C21, C34 |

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

## Tâches

- [ ] T1 — Squelette : projet `android/`, preset CMake Android, workflow qui construit
  un APK signé (lancement manuel sur `main`, APK en pièce jointe du workflow), clé
  créée et mise dans les secrets. *(critère : une exécution verte ; l'APK contient la
  bibliothèque arm64 et est signé)*
- [ ] T2 — Plateforme Android dans le moteur : assets lus dans l'APK (FileLoader),
  sauvegarde dans le dossier privé de l'appli, son (AAudio), toucher. *(critère :
  construction verte ; assets présents dans l'APK ; tests C++ des parties communes)*
- [ ] T3 — Vie de l'appli : pause quand on quitte, reprise sans perte (contexte
  OpenGL recréé), bouton retour (pause, puis retour des menus), plein écran, zones
  sûres (encoche) par un petit pont Java/JNI. *(critère : construction verte ; le
  chemin de chaque événement relu et décrit au journal)*
- [ ] T4 — Release sur étiquette : dans « Publier », l'APK construit et attaché à une
  Release GitHub avec la section du CHANGELOG ; numéro de version Android. *(critère :
  essai par lancement manuel qui crée une Release **brouillon**, vérifiée puis
  supprimée)*
- [ ] T5 — Mode d'emploi : `docs/PUBLIER.md` (l'APK, la Release, la clé et sa copie de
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
