# C35 — Application Android native

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | Sortie 1.0 | C20, C21, C34 |

## Objectif

Le jeu existe en **vraie appli Android** : le moteur C++ compilé pour le téléphone,
sans navigateur, donc aussi fluide que possible. À chaque version (étiquette
`v0.N.0`), GitHub construit l'APK tout seul et le met à disposition. On l'installe sur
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
- vérification automatique dans un émulateur Android sur GitHub (le jeu démarre,
  reçoit des swipes, ne plante pas, capture d'écran) ;
- à chaque étiquette : une **Release GitHub** avec l'APK attaché, et l'APK sur le site
  public (lien de téléchargement fixe) ;
- une clé de signature stable, pour que les mises à jour s'installent par-dessus.

**Hors périmètre** (et chantier qui s'en charge) :
- Play Store, signature « officielle » et fiche du store (plus tard) ;
- version ordinateur (C36) ;
- iPhone natif (non prévu : l'iPhone garde la version web installée, C34) ;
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
   réécrire. Son par sokol_audio (AAudio).
4. **Android 8 minimum (API 26)** : AAudio et OpenGL ES 3 garantis, plus de 95 % des
   téléphones en service. Programme pour **arm64** (les téléphones) et **x86_64**
   (l'émulateur de vérification).
5. **Construction par Gradle et le NDK, versions figées** dans le workflow, sur une
   machine Linux de GitHub. Une construction à la main (`workflow_dispatch` sur
   `main`) donne l'APK en pièce jointe du workflow, sans rien publier.
6. **Publication sur étiquette `v*`**, dans le workflow « Publier » de C34 : l'APK est
   construit à côté du site. Il est ensuite :
   - attaché à une **Release GitHub** de la version (notes tirées de la section du
     CHANGELOG). Le dépôt étant **privé**, cette Release n'est visible que par toi ;
   - copié sur le **site public** à une adresse fixe
     (`…/Gregoire2Tours/android/Gregoire2Tours.apk`), pour l'envoyer à un ami
     (à valider : sinon l'APK n'est téléchargeable que par toi).
7. **Clé de signature stable** : Android refuse d'installer une mise à jour signée
   par une autre clé (il faudrait désinstaller, donc perdre la sauvegarde). Le
   sous-agent crée une fois une clé avec `openssl` (déjà sur l'ordinateur : ce n'est
   pas un outil Android) et la range dans les **secrets du dépôt GitHub**, jamais dans
   le dépôt. Une copie de secours te revient (gestionnaire de mots de passe) : si elle
   est perdue, les joueurs devront réinstaller.
8. **Numéro de version Android** tiré de l'étiquette (`0.25.0` → nom `0.25.0`, code
   `2500`), pour que chaque version remplace la précédente.
9. **Envois sur GitHub autorisés pendant C35** (à valider) : `git push` de `main`,
   étiquettes d'essai **non** (seul le chef de projet pose `v0.N.0` à la clôture),
   lancement de workflows, secrets du dépôt pour la clé. Le dépôt reste **privé**.

## Interfaces

Tenue à jour au fil des tâches.

## Tâches

- [ ] T1 — Squelette : projet `android/`, preset CMake Android, workflow qui construit
  un APK signé (lancement manuel sur `main`), clé créée et rangée dans les secrets.
  *(critère : une exécution verte, l'APK en pièce jointe du workflow)*
- [ ] T2 — Le jeu démarre : assets lus dans l'APK (FileLoader Android), écran titre ;
  vérifié dans un émulateur sur GitHub (capture d'écran en pièce jointe, journal sans
  plantage). *(critère : capture de l'écran titre avec le monde)*
- [ ] T3 — On joue : toucher (swipes envoyés à l'émulateur), son, sauvegarde et
  réglages gardés d'un lancement à l'autre. *(critère : capture en vol ; après
  relance, le record et les pièces sont là)*
- [ ] T4 — Vie de l'appli : pause quand on quitte, reprise sans perte, bouton retour
  (pause, puis retour des menus), plein écran, zones sûres. *(critère : dans
  l'émulateur, mise en arrière-plan puis reprise sans plantage ni écran noir)*
- [ ] T5 — Publication : sur étiquette, Release GitHub avec l'APK et ses notes, APK
  sur le site à l'adresse fixe, numéro de version Android. *(critère : workflow
  « Publier » lancé à la main sur `main`, sans Release, vert avec l'APK sur le site)*
- [ ] T6 — Mode d'emploi : `docs/PUBLIER.md` (l'APK, la Release, la clé et sa copie de
  secours), `AGENT.md` (plateforme Android, règle « rien d'Android en local »).
  *(critère : la procédure décrite est celle de T5)*
- ⏸ Pause : validation par l'utilisateur (il installe l'APK sur un téléphone Android
  et joue), si l'utilisateur a un téléphone Android sous la main ; sinon clôture sur
  les vérifications de l'émulateur.

## Critères de fin

- Envoyer une étiquette produit, en plus du site, un APK téléchargeable.
- L'APK s'installe sur un téléphone Android, le jeu se lance et se joue (son,
  sauvegarde, réglages, boutique).
- La version suivante s'installe par-dessus sans perdre la sauvegarde.
- Rien d'Android n'a été installé sur l'ordinateur.

## Risques et questions ouvertes

- **Allers-retours lents** : chaque essai passe par GitHub (≈ 10 min avec
  l'émulateur). Plus de minutes Actions consommées que C34 (≈ 3 000 min/mois avec Pro).
- **Émulateur ≠ téléphone** : rendu par logiciel, pas de mesure de fluidité ; seul un
  vrai téléphone dira si le jeu est fluide.
- **Reprise de l'appli** : Android peut détruire le contexte OpenGL en arrière-plan ;
  sokol le gère en partie, à vérifier (T4).
- **Zones sûres** : sokol ne donne pas l'encoche sur Android ; il faudra la demander
  à Android par un petit pont Java/JNI.
- **Clé perdue** = joueurs obligés de réinstaller (décision 7).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet. Exigences de
  l'utilisateur : construction seulement par GitHub Actions, sur étiquette, Release
  GitHub avec l'APK ; rien d'Android sur son ordinateur.
