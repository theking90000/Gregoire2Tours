# C20 — Plateforme et performance

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J4 | C17 (son), C19 (compteur `?perf`), C21 (bord à bord), C30 (cycle de vie) |

Le stockage et la sauvegarde ont été séparés dans **C30** à la demande de l'utilisateur
(2026-12-14) : C20 garde la plateforme et l'optimisation.

## Objectif

Rendre le jeu **rapide et propre sur chaque appareil**. Quand le chantier est fini :

- on **connaît le coût du jeu** sur téléphone, avec un budget chiffré et un moyen de le
  mesurer, et la baisse vers 54 images/s est expliquée ;
- le jeu **s'adapte à l'appareil** : un profil de qualité (bas, moyen, haut) est choisi
  au démarrage et baissé tout seul si l'appareil peine ;
- le **jeu installé sur l'écran d'accueil de l'iPhone** s'affiche proprement ;
- la version web se télécharge plus vite, et la barre de chargement compte tout ;
- `just web` marche directement sur téléphone ;
- le son réagit plus vite (fil dédié au son, idée notée pendant C17).

## Périmètre

**Dans le périmètre :**
- **performance** : budget chiffré, mesure enregistrée (`?perf`), enquête sur les
  54 images/s ;
- **profils de qualité** automatiques, avec une option de lancement pour forcer ;
- **outils web** : `just web` construit aussi WebGL2, HTTPS local pour essayer WebGPU
  sur téléphone ;
- **poids du `.wasm`** et barre de chargement qui compte son téléchargement ;
- **mode installé sur iPhone** (barre d'état, fond de page, gel au glissement) ;
- **son** : fil dédié en natif ; essai mesuré de l'AudioWorklet sur le web ; choix pour
  l'interrupteur silencieux de l'iPhone.

**Hors périmètre** (et chantier qui s'en charge) :
- stockage, sauvegarde, cycle de vie de l'app : **C30** ;
- **choix du profil de qualité dans l'écran des réglages** : à décider après la mesure
  (décision 1) ; par défaut, réglage automatique seul ;
- les vibrations du téléphone : idée en §7 (l'iPhone ne les permet pas depuis le web) ;
- les paquets natifs (signature, archive par système) : idée en §7 ;
- les niveaux de détail des modèles : idée en §7, à reprendre si la mesure le demande.

## Décisions de conception

Validées par l'utilisateur le 2026-12-15, telles que recommandées.

### Performance et qualité

1. **Budget de performance** : 60 images/s stables sur ton iPhone (et un Android
   moyen si tu en as un), pas plus de 1 % d'images au-delà de 20 ms sur une partie de
   3 minutes, chargement jusqu'au titre en moins de 3 s sur une connexion correcte. La
   mesure passe par `?perf` (C19), qui gagne un **enregistrement** d'une partie et un
   rapport. Le choix du profil dans les réglages se décidera après cette mesure.
2. **Profils de qualité** : bas, moyen, haut. Ils jouent sur la résolution (limite du
   `devicePixelRatio`), les ombres, le nombre de particules et la distance de vue.
   Choisi au démarrage selon l'appareil, baissé d'un cran si les images ralentissent
   longtemps (jamais remonté pendant une partie, pour éviter le va-et-vient). Option
   `--quality=` / `?quality=` pour forcer.
3. **Outils web** : `just web` construit et surveille aussi WebGL2 (fin de l'erreur
   « Failed to resolve import » sur téléphone) ; une option HTTPS locale permet
   d'essayer WebGPU sur téléphone.

### Son

4. **Fil dédié au son en natif** : sokol_audio en mode rappel, ordres du jeu passés
   par une file sans verrou ; viser 10 à 20 ms de délai (idée de §7).
5. **AudioWorklet sur le web : un essai mesuré d'abord** (recommandé) : un prototype
   compare le délai réel sur ton téléphone ; on l'adopte seulement s'il gagne nettement
   sans demander d'en-têtes spéciaux au serveur. Sinon, on garde l'actuel.
6. **Interrupteur silencieux de l'iPhone** : on garde le comportement actuel (le jeu
   se tait en mode silencieux, comme la plupart des jeux), sauf si tu préfères
   l'inverse. *Fait en T6 : rien à coder* (WebAudio se tait de lui-même en mode
   silencieux) ; l'inverse resterait une ligne de la coque web
   (`navigator.audioSession.type = "playback"`, Safari 16.4+), si l'utilisateur change
   d'avis.

### Choix faits pendant T1 et T2 (validés par l'utilisateur le 2026-12-15)

7. **Seuil des 60 images/s** : une moyenne d'au moins 59 images/s sur la partie (la
   gigue de l'horloge d'un écran à 60 Hz).
8. **Le rapport de partie s'affiche en bas à gauche** de la zone sûre, à l'écart du
   panneau de l'écran de fin.
9. **`just web` compile les deux versions** (WebGPU puis WebGL2) à chaque changement,
   sans option pour n'en garder qu'une.

### Choix faits pendant T3 et T4 (validés par l'utilisateur le 2026-12-15)

10. **Pas de distance de vue dans les profils** (décision 2 l'y mettait) : elle est la
    fin du brouillard de l'ambiance, donc une partie du décor ; la raccourcir
    changerait le look. Les profils jouent sur le rapport de pixels, les ombres et les
    particules. À reprendre si une mesure le demande.
11. **La baisse s'applique tout de suite**, en pleine partie (le joueur peine déjà),
    et n'est pas retenue d'un lancement à l'autre : chaque lancement repart du choix
    pour l'appareil.
12. **`-Os` plutôt que `-Oz`** pour le build web (T4) : `-Oz` gagnerait 23 Ko gzip
    de plus au prix de la vitesse ; `-Os -flto` reste le compromis.

### Choix faits pendant T6 (validés par l'utilisateur le 2026-12-15, à la clôture)

13. **Le mode rappel aussi sur le web** : la décision 4 visait le natif ; sur le web,
    le rappel du ScriptProcessorNode mélange désormais lui-même chaque bloc au lieu de
    copier une file remplie par les images (C17). Même fil (la page), même coût, mais
    plus de file de 49 ms devant : environ 25 à 50 ms de moins, sans risque de plus
    (un rappel en retard faisait déjà craquer avant). C'est le réglage par défaut ;
    l'AudioWorklet reste à l'essai (décision 15).
14. **Blocs du périphérique** : 1 024 trames partout (23 ms). En natif, d'abord 256
    (5,8 ms) : **le son grésillait** sur le Mac de l'utilisateur (voir le journal,
    2026-12-15) ; la file CoreAudio de sokol ne tient que deux tampons, et chacun doit
    durer plus d'un cycle du périphérique (512 trames à 48 kHz, 10,7 ms, sur les
    AirPods comme sur la plupart des sorties d'un Mac). Sur le web, le
    ScriptProcessorNode tourne sur le fil de la page, que le toucher iOS ralentit.
    `--audio-buffer=` / `?audio_buffer=` pour essayer autre chose (512, par exemple ;
    jamais 256 en natif).
15. **AudioWorklet : prototype fonctionnel, à l'essai derrière `?audio=worklet`**,
    sans en-têtes COOP/COEP (une seconde instance du mélangeur dans le worklet, pilotée
    par messages). Adopté par défaut seulement si l'écoute et la mesure de
    l'utilisateur sur l'iPhone le disent nettement meilleur (décision 5) ; sinon,
    retiré. Voir « Son (T6) ».
16. **La rampe du bus Musique part de la dernière cible demandée** (vers le bas
    rapide, vers le haut lent), et non plus de la valeur lue dans le mélangeur : le
    jeu ne lit plus l'état du mélangeur, qui vit sur un autre fil. Seule différence :
    un changement de sens au milieu d'une rampe (inaudible). L'arrivée de la musique
    est la première cible donnée après son départ, comme avant.

## Budget de performance

Décision 1, chiffrée (T2) ; `view::PerfBudget` le porte, le rapport le vérifie :

| Mesure | Budget | Ligne du rapport |
|---|---|---|
| Images par seconde, moyenne d'une partie | **60** (au moins 59 : la gigue de l'horloge d'un écran à 60 Hz) | `fps` |
| Images de plus de 20 ms | **au plus 1 %** sur une partie de **3 minutes** | `fps … >20ms x% (n)` |
| Chargement jusqu'à l'écran titre | **moins de 3 s** sur une connexion correcte (depuis le début du chargement de la page, `.wasm` compris) | `title` |

Sur ton iPhone, et sur un Android moyen si tu en as un. La dernière ligne du rapport
dit `budget ok` ou ce qui dépasse (`over: fps slow title`), et `(short)` si la partie
a duré moins de 3 minutes (le chiffre ne vaut alors pas mesure du budget).

## Interfaces

### Outils web (T1)

- `just web [base]` : compile `web-webgpu` et `web-webgl2`, puis les recompile l'un
  après l'autre (WebGPU d'abord) à chaque changement de `engine/`, `game/`, `app/`,
  `shaders/`, `cmake/` (watchexec), et lance `vite dev --host`. Plus de « Failed to
  resolve import ./generated/g2t-webgl2.mjs » sur téléphone. Coût : un changement de
  C++ compile deux fois (environ le double d'avant avant que le téléphone recharge).
- `just web-https [base]` : la même chose servie en HTTPS (`G2T_WEB_HTTPS=1` →
  `@vitejs/plugin-basic-ssl` dans `web/vite.config.ts`, certificat auto-signé gardé
  dans `web/node_modules/.vite/basic-ssl/`). Contexte sécurisé : WebGPU sur un
  téléphone qui l'a. Avertissement de certificat à accepter une fois sur le téléphone.
- La console de la page dit quelle version tourne (`g2t: WebGPU build` /
  `g2t: WebGL2 build (not a secure context: no WebGPU)`).
- Mode d'emploi sur téléphone : AGENT.md §8, « Ouvrir le jeu sur téléphone ».

### Mesure de performance (T2)

- **Option** : `--perf` / `?perf=1` (C19) enregistre désormais chaque partie, du
  décollage à la fin du crash (ou à l'abandon), et affiche son **rapport en bas à
  gauche** de la zone sûre (écran de fin, titre) jusqu'à la partie suivante ; pendant
  la partie, une ligne `rec 42 s` sous le compteur. Le tap à trois doigts cache le tout.
  Le rapport s'écrit aussi au journal (natif : terminal ; web : console), lignes
  `perf:`, avec les 5 pires images (instant, durée, travail du jeu, en manœuvre ou non).
  Le temps jusqu'au titre s'écrit toujours au journal (`app: title screen after 2.41 s`).
- **Lecture du rapport** (11 lignes, ~30 caractères, lisibles sur un téléphone) :

  ```
  game 182s  WebGL2 / GLES3     durée enregistrée, API graphique
  fps 59.8  >20ms 0.4% (43)     moyenne ; part et nombre d'images > 20 ms
  p50 16.7 p95 17.2 p99 33.3    centiles de la durée des images (ms)
  worst 52.1 ms at 95.2 s       pire image, et quand (depuis le décollage)
  cpu p50 3.1 p95 5.0 max 14.2  travail du jeu par image (CPU, sans le GPU)
  moves 58.1 fps >20ms 1.2%     images avec l'avion en manœuvre
  still 60.0 fps >20ms 0.1%     images sans manœuvre
  touch 57.2 fps >20ms 2.0%     images avec un doigt sur l'écran
  mem 52/96 MB  js 31 MB        tas du wasm utilisé / réservé ; tas JS (Chrome seul)
  title 2.4 s                   du début du chargement de la page au titre
  budget ok                     ou « over: fps slow title », « (short) »
  ```

  En natif, `mem peak 117 MB` est le pic de mémoire résidente du processus. Une image
  de plus d'une seconde (onglet caché) et les images en pause ne comptent pas
  (`left out` au journal). Le tampon tient 32 768 images (9 min à 60 Hz) ; au-delà,
  le rapport couvre le début (`recording full`).
- **`cpu` contre `fps`** : si les images lentes ont un `cpu` bas, le temps passe
  ailleurs que dans le code du jeu (GPU, navigateur, compositeur, son sur le fil
  principal) ; si `cpu` monte avec elles, c'est le jeu.
- `--moves=updown` / `?moves=updown` (ou `updown@0.5`) : haut, bas, haut… toutes les
  0,8 s (0,5 s) de vol, sans fin et sans doigt sur l'écran ; avec `--invincible`
  / `?invincible`. Sépare le coût des manœuvres de celui des touchers.
- `view::PerfRecording` (`g2t/view/perf_recording.hpp`) : tampons réservés à la
  construction (`kCapacity` = 32 768), `start()`, `add(FrameSample, skip)` à chaque
  image sans allocation, `finish()` → `PerfReport` (`all`, `moving`, `steady`,
  `touching` : `FrameTimes` ; `work_*_ms` ; `worst`). `format_report(report,
  PerfContext, PerfBudget)` → `PerfLines` ; `check_budget` → `BudgetCheck` ;
  `log_report`. `FrameSample` : `interval_ms` (d'un début d'image au suivant, ce que
  voit le joueur), `work_ms` (durée de `frame()` de l'app), `moving`, `touching`.
- `platform::read_memory()` → `MemoryReading` (`used`, `reserved`, `script`, `peak`) :
  `mallinfo` et `emscripten_get_heap_size` sur le web, `performance.memory` si Chrome,
  `getrusage` en natif. `platform::page_age()` : `performance.now()` en secondes, rien
  en natif. `gfx::Device::backend()` : `"Metal"`, `"WebGPU"`, `"WebGL2 / GLES3"`…
- Dans l'app (`app/main.cpp`) : `record_perf` à la fin de chaque `frame()`,
  `report_perf` à la fin de la partie, `note_title` au premier titre dessiné,
  `count_fingers` pour `touching`.

### Profils de qualité (T3)

| Profil | Rapport de pixels (web) | Ombres | Particules par image |
|---|---|---|---|
| `high` (le jeu d'avant C20) | 2 | carte 2048 | 384 |
| `medium` | 1,5 | carte 1024 | 192 |
| `low` | 1,25 | tache sous l'avion (`blob`) | 96 |

- **Choix au démarrage** (`view::choose_quality`, `platform::read_device`) : `high`,
  sauf si l'appareil se dit petit (2 cœurs au plus, ou 2 Go au plus quand le navigateur
  le dit : Chrome seul) → `medium`. `low` ne vient que d'une baisse ou de l'option.
  Le journal dit `graphics: quality high (chosen for the device)` et les cœurs lus.
- **Baisse** (`view::QualityWatch`) : sur des fenêtres de 10 s d'images de jeu
  (phase de vol, hors pause, hors trou de plus d'1 s, **sans aucune image où un doigt
  touche l'écran**), si plus de la moitié dépassent 20 ms (moins de 50 images/s en
  médiane), un cran de moins, tout de suite : rapport de pixels
  (`platform::change_max_pixel_ratio`, le canvas se redimensionne), carte d'ombre
  refaite (`SceneView::set_quality` → `gfx::SceneRenderer::resize_shadows`), budget
  de particules (`Particles::set_budget`). Jamais remontée pendant la session.
  Journal : `graphics: frames slow for 10 s, quality lowered to medium`.
- **Forcer** : `--quality=low|medium|high`, `?quality=` : le profil reste celui-là.
  `--shadows=` / `?shadows=` l'emporte sur les ombres du profil.
- Le rapport de `?perf` dit le profil en fin de partie (`game 182s  WebGPU high`).

### Poids et chargement web (T4)

Mesuré sur `web-webgl2` (`.wasm`, octets ; gzip -9 ; brotli -q 11), même code :

| Build | `.wasm` | gzip | brotli | recompilation après un fichier changé |
|---|---|---|---|---|
| avant : `-O3` (Release par défaut) | 1 619 406 | 599 800 | 459 091 | 13,5 s |
| `-Os` | 1 350 323 | 537 866 | 422 171 | 5,7 s |
| `-Oz` | 1 292 470 | 509 210 | 406 160 | — |
| **`-Os -flto` (retenu)** | **1 296 224** | **500 528** | **401 881** | **8,6 s** |
| `-Oz -flto` | 1 220 270 | 477 890 | 386 341 | — |

- **Retenu : `-Os -flto`** pour les builds web Release (`CMakeLists.txt`, après le
  `-O3` de CMake, donc prioritaire) : −99 Ko gzip (−17 %) sur le `.wasm`, le `.mjs`
  de 34 à 22 Ko gzip ; WebGPU : 606 → 507 Ko gzip. `-Oz` gagnerait 23 Ko de plus au
  prix de la vitesse ; le travail du jeu (2 ms par image sur l'iPhone) laisse de la
  marge, mais `-Os` reste le compromis prudent (choix validé par l'utilisateur le
  2026-12-15, décision 12). Bonus : la recompilation pendant
  `just web` est plus rapide (wasm-opt `-Os` plus court que `-O3`).
- **Writer de yyjson** (précision 4 de C30, ≈ 38 Ko gzip à l'époque) : **gardé**.
  L'en retirer demanderait de réécrire l'écriture de la sauvegarde (arbres mutables
  de yyjson, migrations) pour quelques pourcents du `.wasm` ; le gain de `-Os -flto`
  est plus grand et sans risque. À reprendre si le poids redevient un sujet.
- **Barre de chargement** : `web/src/main.ts` télécharge le `.wasm` lui-même
  (`instantiateWasm` d'Emscripten, URL par `import "…wasm?url"` de Vite), compte ses
  octets (`Content-Length` ; plafonné à 1 si le serveur compresse) et le compile
  pendant le téléchargement (`WebAssembly.instantiateStreaming`). La barre :
  0 → 60 % pour le `.wasm` (`WASM_SHARE` ; ≈ 500 Ko compressés contre ≈ 300 Ko
  d'assets indispensables), puis 60 → 100 % pour les assets (`g2t:loading`).
  Essayé dans Chrome sans écran (`vite preview`) : le jeu se charge et démarre.
- Temps jusqu'au titre mesuré par l'utilisateur sur iPhone (pause 1) : 1,4 à 2,1 s,
  dans le budget (< 3 s).

### Mode installé sur iPhone (T5)

État avant T5 : en web app installée (`display: standalone`), la zone de la barre
d'état montrait un dégradé du fond de page vers le canvas sombre du labo (C21,
2026-12-06). Depuis, le fond de page et `theme-color` suivent le ciel de l'ambiance
(C16 T6, `platform::set_page_color`) : la première piste de la roadmap (§7, « Couleur
de fond de la page pilotée par le jeu ») est donc déjà en place.

- **Barre d'état** : ajout de
  `<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">`
  (`web/index.html`) : le contenu passe sous la barre d'état, iOS n'y peint plus de
  fond ; `env(safe-area-inset-top)` compte alors la barre d'état, et l'interface du
  jeu reste dessous (zone sûre, C21). Meta dépréciée par WebKit (bug 317153), avec
  des régressions selon les versions (bug 301994 : 26.1 cassée, 26.2 corrigée) : si
  l'iPhone de l'utilisateur la casse, la retirer (le fond de page couleur ciel reste).
- **Fond de page** : déjà le ciel (C16 T6) ; `background_color` et `theme_color` du
  manifeste restent le ciel par défaut (écran de lancement).
- **Gel au glissement** (C19 T3 : non expliqué par le jeu, « cause probable côté
  iOS ») : la cause trouvée en T2b (écouteurs tactiles non passifs, toucher envoyé de
  façon synchrone) en est un bon candidat : un swipe dans l'app installée passe par le
  même chemin. *Mise à jour après T2b* : les écouteurs passifs n'y changent rien ; le
  ralenti au toucher est un bug de WebKit (voir « Toucher sur iPhone »), et le gel au
  glissement en est sans doute une autre forme. À regarder à la pause dans l'app
  installée (`?perf=1`), sans autre piste côté page.

### Toucher sur iPhone (T2b)

**Constat** : sur l'iPhone, un doigt posé, même immobile, fait passer chaque image à
45–47 ms (T2, pause 1).

**Hypothèse essayée** : les écouteurs tactiles de sokol_app (posés par Emscripten sur
`#canvas`) sont **non passifs** et annulent chaque toucher ; Safari aurait alors envoyé
les touchers à la page de façon synchrone. Deux variantes temporaires
(`?touchfix=passive` : nos écouteurs tactiles passifs à la place de ceux de sokol ;
`?touchfix=pointer` : la même chose en événements `pointer*`) ont été mesurées par
l'utilisateur (iPhone, WebGPU, parties de 10 à 13 s, qualité `high`) :

| Variante | `touch` fps | `touch` >20 ms | `cpu p95` | titre |
|---|---|---|---|---|
| référence `?perf=1` | 59,2 | 15,4 % | 2 ms | 2,6–2,7 s |
| `touchfix=passive` | 58,0 | 16,4 % | 2 ms | 2,6–2,7 s |
| `touchfix=pointer` | 58,7 | 17,1 % | 2 ms | 2,6–2,7 s |

Aucune différence (bruit). Le titre à 2,6–2,7 s vient d'un autre réseau Wi-Fi que la
première mesure (1,4–2,1 s), toujours sous les 3 s. Les variantes et leur code ont été
retirés ; le chemin normal de sokol_app reste.

**Cause : un bug connu de WebKit, non corrigé** (recherche faite le 2026-12-15) :
- [WebKit 149578](https://bugs.webkit.org/show_bug.cgi?id=149578) (2015, NEW) :
  `touchstart` retarde les rappels de `requestAnimationFrame`, même sans écouteur
  tactile ;
- [WebKit 273336](https://bugs.webkit.org/show_bug.cgi?id=273336) (NEW, doublon du
  précédent) : à-coups de `requestAnimationFrame` au début et à la fin d'un toucher,
  confirmés sur iOS 26.x ; écouteurs passifs, `preventDefault`,
  `touch-action: none`, rapport de pixels, `OffscreenCanvas` dans un worker essayés
  sans effet ; Canvas2D et WebGL touchés de même ;
- [forum des développeurs Apple 695097](https://developer.apple.com/forums/thread/695097)
  et [Unity](https://issuetracker.unity3d.com/issues/ios-framerate-drops-when-screen-is-touched-on-promotion-devices) :
  les jeux natifs iOS perdent aussi la moitié de leurs images pendant un toucher
  (écrans ProMotion) ; Unity conclut que cela vient du système.

Aucun correctif connu côté page. La simulation à pas fixe avec interpolation garde le
jeu juste (même partie, mêmes collisions) ; seule la fluidité souffre pendant un
toucher. **Conclusion** : le budget est tenu hors toucher ; l'écart au toucher vient
d'iOS, il est expliqué et **accepté par l'utilisateur le 2026-12-15** (la décision 1
le permet : « ou l'écart est expliqué et accepté »). Pas de rendu bloqué à 30 images/s
pendant un toucher.

**Gardé** : sur le canvas lui-même (en plus de `html` et `body`, qui l'avaient déjà),
`user-select: none`, `-webkit-user-select: none`, `-webkit-touch-callout: none`,
`-webkit-tap-highlight-color: transparent`. Rien ne montre que cela aide les images :
cela retire seulement la loupe, la sélection et le menu d'appui long d'iOS.

### Son (T6)

**Avant** (C17, décision 18) : mode « poussé ». Le jeu mélangeait à chaque image et
remplissait une file devant le périphérique, assez pour couvrir une image lente :
file de 37,7 ms en natif, 49 ms sur le web à 60 images/s, plus le tampon du
périphérique en cours de lecture (12 à 23 ms en natif, 23 à 46 ms sur le web).
Soit **≈ 50-60 ms en natif et ≈ 70-95 ms sur le web**, plus ce qu'ajoutent le
navigateur et le système.

**Maintenant** : sokol_audio en **mode rappel**. Le fil du périphérique (natif) ou le
rappel audio de la page (web) demande un bloc ; le mélangeur applique les ordres
arrivés et mélange ce bloc, sur place. Le jeu poste ses ordres par une file sans
verrou ; une image lente ne retarde plus que ses propres ordres, jamais le son.

- **`audio::LiveMixer`** (`g2t/audio/live_mixer.hpp`) : le mélangeur sur son fil.
  - Côté jeu (le fil principal) : les appels de `Mixer` qui changent ce qui joue
    (`set_clip`, `play`, `stop`, `set_volume`, `set_pan`, `set_pitch`, bus, maître,
    pistes et contrôles de la musique, loi, horloge, pause), puis **`send()` une fois
    par image** (dans `play_sound` de l'app, à la place de `Output::pump`) : les ordres
    de l'image partent ensemble. `play` rend tout de suite un **identifiant du jeu**
    (128 poignées, `kVoiceHandles`) ; `is_playing` est vrai jusqu'à ce que le côté
    audio dise la voix finie (jouée jusqu'au bout, volée ou refusée). `has_clip`,
    `clip_frames` répondent côté jeu.
  - Côté audio : `render(span)` applique les ordres arrivés puis mélange ;
    `receive()` les applique sans mélanger (sortie tenue en arrière-plan).
  - **Rien de partagé hors de la file et des atomiques** : le jeu ne lit jamais le
    mélangeur. Retour par atomiques : la génération finie de chaque poignée, l'attente
    des ordres. Les sons décodés sont écrits par le jeu avant leur ordre `SetClip`,
    déplacés (sans allocation) par le côté audio après ; plus jamais touchés ensuite.
  - **Ordres répétés non renvoyés** (même gain de bus, même cible de contrôle, même
    volume d'une voix…) : les rampes du mélangeur les ignorent de toute façon, et une
    file que personne ne lit (le navigateur avant le premier toucher) ne se remplit
    pas.
  - **Débordement** (le côté audio ne lit plus : périphérique suspendu) : la file entre
    les fils tient 512 ordres ; au-delà, les ordres de l'image attendent côté jeu,
    **entiers et dans l'ordre**, et partent dès qu'il y a de la place. Lot de 384
    ordres (`kBatch`), dont les 131 derniers (`kReserve`) gardés aux ordres dont la
    perte laisserait un son jouer sans fin (`Stop` de chaque poignée, `StopAll`,
    `ResetClock`, `MusicLaw`) : **un arrêt n'est jamais perdu** (T7). Au-delà, un
    nouvel ordre remplace celui qui attend pour la même chose dont seul le dernier
    compte (volume, pan, hauteur d'une voix, gain d'un bus, contrôle, piste, pause,
    arrêt) : l'ancien est retiré, le nouveau mis au bout ; sans rien à remplacer, il
    est perdu et compté (`dropped()`, une lecture ou une valeur : le jeu redemande
    la même valeur à l'image suivante) ; les sons décodés ne le sont jamais. Testé.
  - `take_wait()` → `OrderWait` (`last`, `worst`, `count`) : l'attente d'un ordre, de
    la première de son image au bloc qui l'applique.
  - Ni allocation, ni verrou, ni attente, des deux côtés (testé).
- **`audio::Order`, `audio::MixerBack`** (`g2t/audio/orders.hpp`) : les ordres
  (données simples, copiées dans la file) et le côté audio (le `Mixer`, les poignées
  du jeu reliées à ses voix, la liste des voix finies). Partagés avec l'AudioWorklet.
- **`SpscQueue<T, N>`** (`g2t/core/spsc_queue.hpp`) : la file sans verrou, un
  producteur, un consommateur, capacité fixe (puissance de deux), `push` refusé si
  pleine, `push_all` tout ou rien, `pop`, `room`.
- **`audio::Output`** : `open(OutputConfig{buffer_frames, worklet})`, puis
  **`connect(LiveMixer&)`** (une fois) ; le mélangeur doit survivre au périphérique
  ouvert (`close()` d'abord : dans l'app, `mixer_` est déclaré avant
  `audio_output_`). `hold` (cycle de vie, C30) : en natif, le rappel applique les
  ordres sans mélanger et joue du silence (l'horloge de la musique attend) ; sur le
  web, le contexte audio est suspendu, comme avant. `block_time()`, `mode()`
  (`thread`, `page`, `worklet`), `blocks()`, `take_timing()` (rappels en retard,
  pire écart entre deux rappels, pire durée du mélange). `QueueFill` et `pump`
  n'existent plus.
- **Ligne `snd` de `?perf`** (sous les mesures des touchers) :
  `snd thread 11/32 +23 +0 cb32/0.1 L0 D0` = où tourne le mélangeur, attente des ordres
  (dernière / pire des dernières secondes, ms), durée d'un bloc (un ordre mélangé est
  entendu au plus un bloc plus tard), ce que le navigateur dit ajouter (`baseLatency`
  + `outputLatency` de l'AudioContext ; 0 en natif, où le système ne le dit pas),
  puis le rappel du périphérique : `cb` pire écart entre deux rappels / pire durée
  du mélange d'un bloc (ms, dernières secondes), `L` rappels en retard depuis
  le branchement du mélangeur, juste après l'ouverture (plus de 1,5 bloc après le précédent : le périphérique a pris plus d'un
  tampon d'un coup, il n'en reste aucun d'avance ; **doit rester à 0**), `D` ordres
  perdus depuis le lancement (`LiveMixer::dropped()`, T7 : file pleine sans rien à
  remplacer, ou plus de poignée pour une lecture ; 0 d'habitude). Le
  délai estimé d'un ordre jusqu'au haut-parleur est la somme des trois (plus le
  système). La même chose s'écrit au journal à la fin de chaque partie
  (`perf: sound on the …`).
- **Sanitizer des fils** : preset `native-tsan` et **`just test-threads`**
  (ThreadSanitizer sur les tests de la file et de `LiveMixer` nourri depuis un autre
  fil) : propre.

**Mesuré en natif** (Mac, CoreAudio, 44,1 kHz, sortie AirPods à 48 kHz et cycles de
512 trames, 570 images de 16,7 ms, un ordre par image) : avec les **blocs de 1 024**
(défaut depuis le grésillement), attente des ordres **médiane 11,3 ms, 95 % sous
21,0 ms, pire 31,8 ms** ; rappels jamais en retard (`L0`), écarts de 21 ou 32 ms
(deux ou trois cycles du périphérique), mélange ≤ 0,3 ms par bloc même en build
debug (ASan). Avec les deux tampons en vol, **≈ 35-80 ms** jusqu'au haut-parleur
(plus ce qu'ajoute la sortie elle-même : beaucoup en Bluetooth), comme avant T6
(≈ 50-60 ms) : la cible de 10-20 ms de la décision 4 n'est **pas** tenue en natif,
la justesse d'abord. Avec 256 (premier réglage) : médiane 4,6 ms, pire 10,7 ms, mais
grésillement.

**Web, estimé** (à mesurer par l'utilisateur, ligne `snd`) :
- **par défaut, rappel de la page** (ScriptProcessorNode, 1 024 trames) : attente
  jusqu'au prochain rappel (0 à 23 ms), plus le tampon du nœud (23 à 46 ms), plus le
  navigateur : **≈ 35-70 ms**, contre ≈ 70-95 ms avant ;
- **`?audio=worklet`** : attente jusqu'au message suivant (l'image qui l'envoie, puis
  quelques ms), quantum de 128 trames (2,9 ms), plus le navigateur (`baseLatency` :
  5 ms dans Chrome) : **≈ 10-25 ms**. Et le son ne dépend plus du fil de la page :
  le ralenti au toucher d'iOS (T2b) ne peut plus le faire craquer.

**L'AudioWorklet (décision 5) : un prototype complet, à l'essai.**
- `g2t-audio.wasm` (25 Ko, 15 Ko gzip) : un second module Wasm, sans JavaScript
  d'Emscripten ni threads (`-sSTANDALONE_WASM`), construit par les deux builds web
  (cible `g2t_audio_worklet` de `app/CMakeLists.txt`) : `mixer.cpp`, `orders.cpp`,
  `app/audio_worklet.cpp` (fonctions `g2t_worklet_*`) et la loi de la musique
  (`app/music_law.cpp`, sortie de `game_sound.cpp` pour cela : un pointeur de
  fonction ne passe pas d'un module à l'autre, le worklet garde sa propre copie de la
  loi du jeu).
- `web/src/audio-worklet.js` : le processeur `g2t-mixer` ; il instancie le module à
  partir des octets reçus (`processorOptions.wasm`), applique les messages entre deux
  quanta, mélange chaque quantum, renvoie les voix finies et l'attente mesurée
  (`Date.now()`, des deux côtés).
- Côté jeu : `Output` avec `worklet = true` appelle `platform::start_audio_worklet()`
  (`g2t/platform/audio_worklet.hpp`, code JS dans `bridge.cpp`) puis passe le
  `LiveMixer` en mode distant (`use_remote(RemoteMixer)`) : `send()` poste les ordres
  (les mêmes structures `Order`, octet pour octet) et les sons décodés (copiés puis
  libérés côté page : pas de double mémoire). Le contexte audio reste celui de
  sokol_audio : suspension, reprise au toucher et cycle de vie inchangés. Une fois le
  worklet prêt, le ScriptProcessorNode est débranché ; les messages postés avant
  attendent dans la page. Si le worklet échoue, le jeu est muet (console : « g2t: the
  sound's AudioWorklet failed »).
- La coque web (`main.ts`) donne au jeu les adresses du processeur et du module
  (`g2tAudioWorklet`), seulement avec `?audio=worklet`.
- **Vérifié** : dans Chrome sans écran, le processeur et le module tournent (un son de
  4 410 trames joué exactement, sa fin renvoyée) ; le jeu complet avec
  `?audio=worklet&webgl2` charge le worklet sans erreur (« g2t: sound mixed in an
  AudioWorklet (base latency 5 ms) »). **Pas vérifié** : Safari sur iPhone, l'écoute.
- **Limites du prototype** : le module reçoit les sons et alloue leur mémoire sur le
  fil audio (au chargement seulement, un bref à-coup possible) ; `Date.now()` mesure
  à la milliseconde ; le pointeur de la loi musicale n'est pas transmis, le worklet
  utilise la loi du jeu.

**À comparer à la pause** : `just web`, puis sur l'iPhone
`http://<adresse Network>:5173/greg/?perf=1` (par défaut) et
`…/greg/?perf=1&audio=worklet` (essai) : réactivité d'un saut, d'une pièce, d'un
crash ; craquements, surtout en gardant un doigt sur l'écran ; ligne `snd`. En natif,
`just dev --perf`.

### Enquête sur les 54 images/s (T2)

Constat (§7 de la roadmap, fin de C18) : en enchaînant haut/bas sur iPhone, WebGL2 en
`http://`, le compteur descend vers 54 images/s ; la page ne bouge pas (`scr0 vv0
foc0`). 54 images/s de moyenne sur un écran à 60 Hz, c'est environ une image sur dix
qui manque un rafraîchissement (33 ms au lieu de 16,7).

Mesuré sur ordinateur (Metal, `native-release`, portrait 390×844, `--moves=updown@0.6
--invincible`, 33 s) : 60,0 images/s, `cpu p50 0.6 p95 0.8 max 3.7` ms, manœuvres et
immobile identiques. Pendant les manœuvres, 35 à 43 appels de dessin au lieu de 30
(un par aspect de particule, traînées) et quelques objets de plus ; triangles
inchangés (~200 k). Le travail du jeu est minuscule sur ordinateur : même dix fois plus
lent sur le téléphone, il resterait loin des 16 ms.

Hypothèses, de la plus probable à la moins probable, et ce qui les tranche :

1. **Le GPU du téléphone est près de sa limite en WebGL2** (MSAA 4×, rapport de
   pixels 2, carte d'ombre 2048, ~200 k triangles, passe d'ombre qui redessine tout) ;
   les manœuvres ajoutent quelques appels de dessin et la caméra qui suit le saut
   montre plus de ville : certaines images dépassent 16,7 ms et tombent à 33 ms.
   *Signe* : `cpu` bas alors que `moves` est plus bas que `still`. *À mesurer* : une
   partie `?moves=updown&invincible&perf=1` avec `&shadows=off` puis sans ;
   WebGPU (`just web-https`) contre WebGL2.
2. **Le toucher sur iOS retarde les images** (Safari traite les événements tactiles sur
   le fil principal, sokol les annule ; C19 T3 mesurait déjà leur retard). *Signe* :
   `touch` nettement plus bas que `moves` d'une partie `?moves=updown` sans doigt.
   *À mesurer* : une partie jouée aux swipes, puis une partie `?moves=updown` sans
   toucher l'écran.
3. **Le son sur le fil principal** : sur le web, sokol_audio passe par un
   `ScriptProcessorNode`, dont le rappel tourne sur le fil principal, comme les
   images ; chaque manœuvre lance un effet (plus de voix à mixer dans `pump`). *Signe* :
   l'écart disparaît avec `?mute`. *À mesurer* : la même partie avec et sans `?mute`.
   Lien avec T6 (AudioWorklet).
4. **Le travail du jeu sur le téléphone** (wasm plus lent, effets de C18) : *signe* :
   `cpu p95` au-delà de ~10 ms dans le rapport du téléphone. Peu probable vu la mesure
   sur ordinateur.

Avec `?invincible`, chaque contact s'écrit au journal (la console) : comparer des
parties toutes deux `?invincible` (ou toutes deux sans).

Observé aussi : la **pire image d'une partie est souvent au décollage** (0,1 à 0,3 s
après le départ : 22 à 267 ms sur ordinateur, `worst #1` du journal). Le travail du
jeu y reste de 2 à 3 ms (contre 0,6 d'habitude) : l'essentiel du temps passe hors du
code du jeu, sans doute dans le pilote graphique (premier usage d'un pipeline ou d'un
maillage au décollage : particules, traînées, flamme). À confirmer sur téléphone
(`worst … at 0.x s`) avant de corriger (T3 ou une tâche à part).

Rien n'a été corrigé côté jeu : aucun défaut clair trouvé à la lecture (pas
d'allocation par image repérée dans les effets, travail mesuré faible).

#### Mesures de l'utilisateur sur iPhone (pause 1, 2026-12-15)

Toutes en **WebGPU** : Safari a lancé WebGPU sur la page en `http://` du réseau
local (« Non sécurisé — 192.168.0.243 ») ; sur cet iPhone, le HTTPS n'est donc pas
nécessaire pour WebGPU (`just web-https` reste pour les autres appareils).

| Partie | fps | >20 ms | p50 / p95 / p99 | pire | cpu p50 / p95 / max | moves | still | **touch** | mem | titre |
|---|---|---|---|---|---|---|---|---|---|---|
| 1. Normale, aux swipes, 96 s | 59,8 | 0,9 % | 17 / 17 / 20 | 61 ms à 31,2 s | 1 / 2 / 5 | 60,1 (0,9 %) | 59,7 (0,9 %) | **55,4 (18,7 %)** | 23/27 Mo | 2,1 s |
| 2. `moves=updown`, son, 183 s (quelques touchers contre la mise en veille) | 60,0 | 0,1 % | — / — / 17 | 64 ms à 76 s | — / 2 / 4 | 60,0 (0,1 %) | 60,0 (0,2 %) | **52,9 (25 %)** | 23/28 Mo | 1,5 s |
| 3. `moves=updown&shadows=off`, 33 s, sans toucher | 60,1 | 0,0 % | — | 18 ms | — | — | — | — | — | 1,4 s |

Au compteur en direct (partie 2) : pire image 18 ms sans toucher ; **dès que le doigt
touche l'écran, même immobile, les images passent à 45–47 ms**. Avec `shadows=off`,
16 appels de dessin au lieu de ~31, sans autre différence.

**Conclusion** : la baisse vers 54 images/s vient du **toucher sur iOS**
(hypothèse 2) ; ni le GPU (les ombres n'y changent rien), ni le son, ni le travail du
jeu (`cpu p95` 2 ms). Le budget est tenu hors toucher. Reste un pic isolé d'environ
60 ms par partie (mineur, noté seulement). Suite : **T2b**.

## Relecture qualité (T7)

Faite le 2026-12-15 par un sous-agent neuf, sur `git diff cd24872..HEAD` (lu par zone :
fil du son, profils de qualité, mesure `?perf`, pont web et AudioWorklet, coque web et
`justfile`, docs).

**Vérifié, sans défaut trouvé :**
- **File entre les fils** (`SpscQueue`) : un producteur, un consommateur, ordres
  mémoire justes (`push_all` lit la tête en *acquire* avant d'écraser des cases, publie
  la queue en *release* ; `pop` l'inverse) ; groupe tout ou rien ; compteurs qui font
  le tour (32 bits en Wasm) sans erreur ; têtes sur des lignes de cache séparées.
- **`LiveMixer` et `MixerBack`** : rien de partagé hors de la file et des atomiques ;
  les sons décodés sont écrits par le jeu avant leur ordre `SetClip` (publié en
  *release*) et déplacés par le côté audio après (*acquire*), chaque case une fois,
  jamais relue par le jeu ; fin des voix par génération (*release* / *acquire*), une
  poignée n'est reprise qu'après sa fin vue, le retour de la génération à 0 après
  65 536 lectures d'une poignée reste juste (la fin notée est toujours l'ancienne).
  Côté audio : ni allocation (déplacement d'un `std::vector` dans une case vide), ni
  verrou, ni journal, ni attente ; `steady_clock` seulement. Débordement : lots gardés
  entiers et dans l'ordre, sons jamais perdus (testé).
- **Fin de vie** : `mixer_` est déclaré avant `audio_output_` dans l'app (le
  périphérique s'arrête avant que le mélangeur parte) ; `close()` arrête CoreAudio de
  façon synchrone avant d'oublier le mélangeur. Arrière-plan (C30) : en natif, le
  rappel applique les ordres sans mélanger (la file ne se remplit pas) ; sur le web, le
  contexte est suspendu et les images s'arrêtent aussi. La coupure au passage en
  arrière-plan est la même qu'avant T6 (le son de C17 cessait aussi d'un coup).
- **Format** : stéréo seule (sinon silence), blocs de la taille demandée par le
  périphérique, `render` sur `frames × 2` ; rien vu qui ferait un saut aux bords des
  blocs (et le test de continuité bloc par bloc de T6 le prouve). Le grésillement
  natif n'est pas rouvert.
- **Coût par image** : sans `?perf`, quelques comparaisons et deux lectures de
  l'horloge (`record_perf`, `watch_quality`, `count_fingers`, `note_title`) ; avec
  `?perf`, une ligne formatée sans allocation et deux lectures d'atomiques. Le rapport
  (tri de 32 768 valeurs ×5) se calcule une fois, à la fin de la partie, hors de
  l'enregistrement. Tampons de `?perf` (≈ 512 Ko) réservés seulement avec l'option.
  Rien n'alloue pendant une partie (tests de `LiveMixer`, `GameSound`, `PerfRecording`).
- **Poids web** : `g2t-audio.wasm` (25 Ko) et `audio-worklet.js` ne sont que dans
  `dist/` ; la page ne les importe (import dynamique) qu'avec `?audio=worklet`. Le
  module du worklet n'importe que `env.emscripten_notify_memory_growth` (vérifié). Les
  `.wasm` du jeu : 513 Ko gzip (WebGL2), 519 Ko (WebGPU).
- **Profils de qualité** : choix au démarrage (cœurs, mémoire), `--quality=` /
  `?quality=` forcé sans surveillance, mot inconnu ignoré avec un avertissement ;
  baisse d'un cran sur une fenêtre de 10 s d'images en vol, hors pause, hors trou de
  plus d'une seconde, hors image avec un doigt (ou un événement tactile) ; jamais
  remontée ; `--shadows=` garde ses ombres. La carte d'ombre refaite à la fin de
  l'image (après `end_frame`), vues détruites avant l'image qu'elles regardent, rien
  qui garde les anciens identifiants (le rendu relit les vues à chaque image) : ni
  fuite ni erreur sokol à la lecture ; la tache sous l'avion de `low` prend le relais
  (`shadow_size() == 0`).
- **Coque web et `justfile`** : simples et commentés ; plus aucune trace de
  `?touchfix` dans le code ; `just web` / `web-https` partagent une recette privée.
- **AGENT.md** (§4, §5, §8, §9, §10) et la fiche : à jour avec le code (profils,
  options, `test-threads`, AudioWorklet, mode rappel).

**Corrigé** (un commit chacun) :
- `e8f2901` — **course de données au démarrage du son** : `saudio_setup()` lance le
  périphérique, dont le fil appelait déjà le rappel, qui lisait `rate_` pendant
  qu'`open()` l'écrivait sur le fil du jeu. Le rappel lit maintenant d'abord le
  mélangeur (*acquire*, apparié au *release* de `connect()`, qui suit `open()`) et joue
  un silence non mesuré tant qu'il n'y en a pas. Pas de test possible sans carte son
  (les tests n'ouvrent pas de périphérique ; ThreadSanitizer ne voit donc pas ce
  chemin). Au passage, les trois copies de la lecture de l'horloge du module `audio`
  (horodatage des ordres, âge envoyé au worklet, mesure du rappel) n'en font plus
  qu'une (`engine/audio/src/steady_seconds.hpp`) : les deux bouts de l'attente d'un
  ordre lisent sûrement la même horloge.
- `09e157b` — doublon du pont web : `change_max_pixel_ratio` réécrivait
  `Module.g2tMaxPixelRatio` dans un second `EM_JS`, il appelle maintenant celui de
  `set_max_pixel_ratio` ; include inutile (`live_mixer.hpp`) retiré du module du
  worklet.
- Docs : roadmap §7 (« ≈ 10-20 ms mesurés » en natif, faux depuis les blocs de 1 024)
  et la description de `L` dans la ligne `snd`.

**Propositions** (réponses de l'utilisateur le 2026-12-15 : 1 et 2 validées et
faites, 3 notée pour plus tard, 4 rien tant que le worklet est à l'essai) :
1. *Validée et faite* (voir « Débordement » dans « Son (T6) », test « a stop is never
   lost ») : lot de 384 ordres, 131 places gardées aux arrêts, ordres de valeur
   remplacés. **Un ordre `Stop` ne devrait jamais être perdu.** Au-delà de 256 ordres en attente
   (le côté audio ne lit plus : sur le web, contexte suspendu pendant que la page
   tourne, par exemple une interruption iOS), les nouveaux ordres sont perdus ; si
   c'est l'arrêt d'une boucle (postcombustion), `GameSound` oublie la voix et la boucle
   rejoue sans fin à la reprise. *Recommandé* : quand le lot est plein, remplacer en
   place les ordres de valeur déjà en attente pour la même cible (volume, pan, hauteur,
   contrôles : seul le dernier compte) et garder toujours la place des `Stop` /
   `StopAll`, avec un test. Risque faible, rare en pratique.
2. *Validée et faite* (`D` de la ligne `snd`, journal `perf: sound on the …`).
   **Montrer `dropped()` dans la ligne `snd` et au journal** (`D3`) : aujourd'hui une
   perte d'ordres ne se voit nulle part. *Recommandé* (une ligne, outil de debug).
3. *Notée* : à corriger seulement si on l'observe ; idée en §7 de la roadmap.
   **Mode économie d'énergie de l'iPhone** : iOS y bride `requestAnimationFrame` à
   30 images/s ; toutes les images font alors 33 ms et la surveillance baisserait la
   qualité à `medium` après 10 s, puis `low` après 20 s, sans rien gagner (le GPU n'est
   pas en cause). *Recommandé* : l'essayer à la pause (`?perf=1`, économie d'énergie
   activée, regarder le journal `graphics: … quality lowered`) ; si cela se produit, ne
   compter comme lentes que les images nettement au-delà de la cadence stable de
   l'écran (ou ignorer une cadence fixe à 30 Hz).
4. *Notée* : rien tant que le worklet est à l'essai. **AudioWorklet, s'il est
   adopté** : le processeur crée une vue `Float32Array` par
   quantum (128 trames) et la page copie chaque lot d'ordres dans un nouveau tampon JS
   à chaque image : un peu de travail pour le ramasse-miettes, sur le fil audio et sur
   la page. À reprendre seulement s'il est gardé (vue gardée tant que la mémoire du
   module ne grandit pas). *Recommandé* : rien tant qu'il est à l'essai.

**Risques restants :**
- Le critère de fin « le son réagit plus vite qu'à la fin de C17 » n'est **pas** tenu
  en natif (≈ 35-80 ms contre ≈ 50-60 avant, la justesse d'abord, décision 14) ; il
  peut l'être sur le web (≈ 35-70 contre 70-95 estimés, à mesurer à la pause), et
  nettement avec l'AudioWorklet.
- Le rappel de la page (web par défaut) et le worklet n'ont été vérifiés que dans
  Chrome sans écran ; ni Safari ni l'iPhone.
- La carte d'ombre refaite en cours de partie n'a été vérifiée qu'une fois en
  `native-debug` (T3) ; le smoke de fin de chantier (chef de projet) la couvre mieux
  avec une baisse forcée.
- `app/audio_worklet.cpp` est du code propre au navigateur hors de
  `engine/platform/src/web/` (règle 4 de AGENT.md §4), documenté comme exception tant
  que le worklet est à l'essai (il a besoin de la loi de la musique de l'app).
- Hors C20, noté seulement : AGENT.md §1 dit encore « Reste à créer : `audio` » (il
  existe depuis C17).

## Tâches

Découpage des sous-agents : un pour T1 à T5 (outils web, performance, qualité, poids,
iPhone), un pour T6 (son), un neuf pour T7.

- [x] T1 — **Outils web** : `just web` avec WebGL2, HTTPS local. *(critère : `just
  build` ; l'utilisateur ouvre le jeu sur téléphone sans manipulation)*
- [x] T2 — **Mesure de performance** : enregistrement d'une partie par `?perf`, rapport
  (images/s, pires images, mémoire, chargement), budget écrit ; enquête sur les
  54 images/s. *(critère : rapport sur ordinateur ; le reste à la pause)*
- ⏸ Pause : l'utilisateur mesure sur son téléphone, avec la commande donnée. *(faite
  le 2026-12-15 : la baisse vient du toucher sur iOS, voir l'enquête)*
- [x] T2b — **Toucher sur iPhone** (ajoutée le 2026-12-15 après la mesure) : trouver
  pourquoi un doigt posé, même immobile, fait passer les images à 45 ms sur Safari iOS
  (WebGPU), et le corriger ou le contourner. *(critère : mesure de l'utilisateur à la
  pause, `touch` proche de 60 images/s)*
- [x] T3 — **Profils de qualité** automatiques, baisse d'un cran si l'appareil peine,
  option pour forcer. Périmètre réduit le 2026-12-15 : l'iPhone de l'utilisateur a de
  la marge ; des profils simples, pour les appareils plus faibles, et une baisse que
  quelques secondes de toucher ne déclenchent pas. *(critère : tests du choix et de la baisse ; `just check web`)*
- [x] T4 — **Poids et chargement web** : poids du `.wasm` mesuré et allégé si utile
  (dont les ~38 Ko gzip du writer de yyjson ajouté par C30, précision 4 de sa fiche),
  téléchargement compté dans la barre. *(critère : chiffres avant / après)*
- [x] T5 — **Mode installé sur iPhone** : barre d'état, fond de page, enquête sur le gel
  au glissement. *(critère : à la pause)*
- ⏸ Pause : l'utilisateur essaie le jeu installé sur l'iPhone et les profils de qualité.
- *Vérification sur l'appareil en attente* (pause 2) : T4 (la barre de chargement
  avance dès le début) et T5 (l'app installée : barre d'état, gel au glissement).
- [x] T6 — **Son** : fil dédié en natif ; prototype AudioWorklet mesuré ; choix de
  l'interrupteur silencieux. *(critère : tests du passage d'ordres entre fils, sans
  allocation ; délai mesuré)* *(fait le 2026-12-15 : mode rappel partout,
  `LiveMixer`, AudioWorklet à l'essai derrière `?audio=worklet` ; mesure du web à la
  pause)*
- ⏸ Pause : l'utilisateur écoute la réactivité, sur ordinateur et sur téléphone.
- [x] T7 — **Relecture qualité** par un sous-agent neuf : AGENT.md, coût sur
  téléphone, fil du son (courses de données), solidité des profils de qualité.
  *(faite le 2026-12-15 : voir « Relecture qualité (T7) »)*
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Un rapport chiffré dit ce que coûte le jeu sur ton téléphone, et le budget est tenu
  (ou l'écart est expliqué et accepté).
- Le jeu choisit sa qualité tout seul et ne saccade pas sur ton téléphone.
- Le jeu installé sur l'iPhone s'affiche sans bande ni dégradé.
- `just web` s'ouvre sur téléphone sans manipulation.
- Le son réagit plus vite qu'à la fin de C17, sans craquement.

## Risques et questions ouvertes

- **Chantier large** : si la mesure de T2 révèle un gros problème de performance, il
  peut mériter son propre chantier ; le chef de projet le proposera alors.
- **AudioWorklet** : gain incertain sur téléphone ; c'est pour ça qu'on mesure avant
  d'adopter.
- **Gel au glissement en mode installé** : cause probablement côté iOS (C19 T3) ; on
  peut ne trouver qu'un contournement.

## Journal

- 2026-12-14 — Fiche écrite par le chef de projet (Brouillon). Après discussion, la
  partie stockage et sauvegarde est séparée dans **C30**, à la demande de
  l'utilisateur ; C20 garde la plateforme, l'optimisation et le son. Décisions 1 à 6
  à valider.
- 2026-12-15 — C30 et C14 terminés : la dépendance au cycle de vie (C30) est livrée.
  Ajouté à T4 : le coût du writer de yyjson (C30). Décisions 1 à 6 toujours à valider.
- 2026-12-15 — Décisions 1 à 6 validées par l'utilisateur telles quelles ; statut
  Planifié. Mise en œuvre plus tard, à la demande de l'utilisateur (ne pas lancer de
  sous-agent sans qu'il le demande).
- 2026-12-15 — Statut En cours : un sous-agent réalise T1 (outils web) et T2 (mesure de
  performance), jusqu'à la première pause.
- 2026-12-15 — **T1 et T2 faites** (sous-agent), arrêt à la première pause.
  T1 : `just web` construit et surveille WebGPU puis WebGL2 ; `just web-https` sert en
  HTTPS auto-signé (`@vitejs/plugin-basic-ssl`) pour WebGPU sur téléphone ; la console
  dit quelle version tourne. T2 : `?perf=1` enregistre chaque partie et affiche son
  rapport en bas à gauche (écran de fin) et au journal ; budget écrit (section
  « Budget de performance ») ; `?moves=updown` pour des manœuvres sans doigt ;
  enquête sur les 54 images/s : quatre hypothèses et les mesures qui les tranchent
  (« Enquête sur les 54 images/s »). Rien corrigé côté jeu.
  **Reste** : la mesure de l'utilisateur sur téléphone (pause), puis T3 à T7.
  **Pièges** : un nouveau fichier de test n'apparaît pas sous son nom dans `ctest -N`
  (groupes de 24 cas) : lancer `build/native-debug/tests/g2t_tests -tc='…'` pour le
  voir. Le certificat auto-signé n'est valable que 30 jours (le greffon le refait :
  l'accepter de nouveau sur le téléphone). WebGPU en HTTPS auto-signé sur iPhone :
  à vérifier par l'utilisateur (la console dit `g2t: WebGPU build` ou non).
- 2026-12-15 — Pause 1 : l'utilisateur a mesuré sur son iPhone (WebGPU, servi en
  `http://`) et validé les choix 7 à 9. Résultat : 60 images/s hors toucher ; avec un
  doigt sur l'écran, même immobile, 45–47 ms par image ; ni GPU, ni son, ni CPU
  (tableau dans l'enquête). Nouvelle tâche T2b (le toucher sur iPhone) ; T3 réduite à
  des profils simples. Le chef de projet relance le sous-agent pour T2b à T5.
- 2026-12-15 — **T2b (essai), T3, T4, T5 faites** (sous-agent), arrêt à la deuxième
  pause. T2b : cause probable du ralenti au toucher, les écouteurs tactiles non
  passifs de sokol_app/Emscripten (toucher envoyé de façon synchrone par Safari) ;
  essai `?touchfix=passive` / `pointer` (écouteurs passifs du jeu), à mesurer ;
  T2b reste non cochée jusqu'à la mesure. T3 : profils `high`/`medium`/`low`, choix
  au démarrage, baisse d'un cran après 10 s d'images lentes, images touchées
  exclues, `?quality=` pour forcer (choix 10 et 11, validés depuis). T4 : `-Os -flto`,
  `.wasm` 600 → 501 Ko gzip, barre de chargement qui compte le `.wasm`. T5 : meta
  `black-translucent` (canvas sous la barre d'état en app installée) ; le gel au
  glissement est à tester avec `touchfix` dans l'app installée.
  **Reste** : la mesure de l'utilisateur (pause 2), garder la meilleure piste de
  `touchfix` par défaut et retirer l'option, puis T6 et T7. Le smoke (chef de
  projet) : la carte d'ombre refaite en cours de route (`resize_shadows`) n'a été
  vérifiée qu'une fois en `native-debug` (baisse forcée, aucune erreur sokol).
  **Pièges** : les drapeaux `-Os -flto` passent par `add_compile_options` /
  `add_link_options` (après le `-O3` de CMake, donc prioritaires) ; un preset ne
  suffit pas, les dossiers de build existants ne relisent pas ses variables.
- 2026-12-15 — **T2b close** : les variantes `?touchfix=passive` et `pointer`, mesurées
  par l'utilisateur, n'y changent rien (bruit) ; cause : bug connu de WebKit (149578,
  273336), que les jeux natifs iOS subissent aussi. Limite d'iOS **acceptée par
  l'utilisateur** ; variantes et leur code retirés ; CSS anti-loupe ajouté au canvas
  (sans effet prouvé sur les images). L'utilisateur trouve `quality=medium` et
  `quality=low` corrects. Les choix 10, 11 et `-Os` plutôt que `-Oz` attendent
  toujours sa réponse ; T4 et T5 attendent leur vérification sur l'appareil.
- 2026-12-15 — L'utilisateur valide les choix 10 et 11 (T3 : pas de distance de vue
  dans les profils ; baisse immédiate, non retenue) et `-Os` plutôt que `-Oz` pour le
  build web (T4), noté comme décision 12. Un sous-agent réalise T6 (son), jusqu'à la
  pause qui suit.
- 2026-12-15 — **T6 faite** (sous-agent), arrêt à la pause qui suit. Son en **mode
  rappel** partout : le fil du périphérique (natif, blocs de 256 trames) ou le rappel
  de la page (web, 1 024) mélange chaque bloc ; le jeu poste ses ordres par une file
  sans verrou (`SpscQueue`, `audio::LiveMixer`, `send()` une fois par image ; ordres
  répétés non renvoyés, débordement gardé entier côté jeu puis compté). Délai natif
  mesuré : attente des ordres 4,6 ms en médiane, 10,7 au pire, ≈ 10-20 ms en tout
  (≈ 50-60 avant). Ligne `snd` dans `?perf`. **AudioWorklet** : prototype complet
  (second module `g2t-audio.wasm`, `web/src/audio-worklet.js`, messages, sans
  COOP/COEP) derrière `?audio=worklet`, vérifié dans Chrome sans écran. Interrupteur
  silencieux : comportement gardé (décision 6), rien à coder. ThreadSanitizer :
  preset `native-tsan`, `just test-threads`, propre. Choix 13 à 16 à confirmer.
  **Reste** : la pause (l'utilisateur écoute en natif et sur l'iPhone, compare
  `?audio=worklet`, lit la ligne `snd`) ; selon lui, adopter l'AudioWorklet par
  défaut ou le retirer ; puis T7.
  **Pièges** : le mélangeur doit survivre au périphérique ouvert (`mixer_` déclaré
  avant `audio_output_` dans l'app) ; le jeu ne lit plus l'état du mélangeur (il est
  sur un autre fil) : les tests du son du jeu passent par un `TestMixer` qui envoie les
  ordres avant chaque lecture ; Vite inline un petit `.js` importé en `?url` en
  `data:` (refusé par certains `addModule`) : `?url&no-inline` ; le module du worklet
  ne lie pas la bibliothèque `audio` (elle amènerait les options de lien de sokol),
  seulement les sources du mélangeur.
- 2026-12-15 — **Bug T6 : la musique grésille en natif** (l'utilisateur, `just dev`,
  Mac). Cause : les **blocs de 256 trames**. La file CoreAudio de sokol ne tient que
  deux tampons (512 trames, 11,6 ms en tout) ; la sortie du Mac (ici des AirPods,
  48 kHz) tourne par cycles de 512 trames (10,7 ms, soit 470 trames à 44,1 kHz) :
  mesuré, le périphérique demandait **les deux tampons d'affilée à chaque cycle**
  (93 rappels « en retard » sur 172 par seconde, écarts de 10,8 ms), sans rien
  d'avance : le moindre retard du fil de la file audio (build debug, rendu, ASan)
  laisse un trou, d'où le grésillement. Écartés par la mesure : le mélange lui-même
  (≤ 0,15 ms par bloc en ASan, même avec toutes les pistes et des effets), le fil du
  jeu (la file d'ordres ne perd rien) et la continuité (nouveau test : la musique
  mélangée bloc par bloc, en 128, 256, 512 et 1 024, avec des ordres entre les blocs,
  est **identique** à celle du mélangeur d'un seul coup, aucun saut ; la sortie du
  vrai rappel enregistrée ne montre aucun saut aux bords des blocs). Correction :
  **blocs de 1 024 en natif** (décision 14) : aucun rappel en retard. Le délai revient
  à celui d'avant T6 (attente médiane 11,3 ms, pire 31,8). La ligne `snd` et le
  journal (`perf: sound on the …`) montrent désormais les rappels du périphérique
  (`cb` pire écart / pire mélange, `L` en retard). **Reste** : l'utilisateur réécoute
  en natif (`just dev --perf`).
- 2026-12-15 — **T7 faite** (sous-agent neuf), arrêt à la pause finale. Relecture de
  tout C20 (« Relecture qualité (T7) ») : une course de données corrigée au démarrage du
  son (`rate_` lu par le fil du périphérique pendant qu'`open()` l'écrivait), lecture
  de l'horloge du son mise en commun, doublon du pont web retiré, roadmap §7 corrigée.
  Quatre propositions à valider (aucun `Stop` perdu au débordement, `dropped()` dans la
  ligne `snd`, mode économie d'énergie de l'iPhone et baisse de qualité, allocations du
  worklet s'il est adopté). `just check web` passe.
  **Reste** : la pause finale (validation de l'utilisateur), dont l'écoute de T6 encore
  en attente.
  **Pièges** : ThreadSanitizer ne couvre pas `audio::Output` (les tests n'ouvrent pas
  de périphérique) : tout état que lit le rappel doit être publié par `connect()`.
- 2026-12-15 — L'utilisateur valide les propositions 1 et 2 de T7 ; 3 notée (§7 de la
  roadmap, à corriger seulement si on l'observe), 4 rien tant que le worklet est à
  l'essai. **Faites** : un arrêt n'est jamais perdu quand les ordres s'accumulent
  (`LiveMixer` : lot de 384, 131 places gardées aux `Stop`, `StopAll`, `ResetClock`,
  `MusicLaw`, ordres de valeur remplacés en place ; test qui reproduit la boucle de
  postcombustion restée sans fin, il échoue sans la correction) ; `D` (ordres perdus)
  dans la ligne `snd` et au journal. `just check web` passe.
- 2026-12-15 — **Chantier terminé**, validé par l'utilisateur (version 0.22.0). Choix 13
  à 16 validés à la clôture, et l'écart accepté : en natif, le son ne réagit pas plus
  vite qu'à la fin de C17 (blocs de 1 024 trames choisis pour la justesse ; un délai
  plus court demanderait plus de tampons dans sokol_audio, idée en §7 de la roadmap).
  Restent non essayés sur l'iPhone, sans bloquer : `?audio=worklet` (reste derrière son
  option), la barre de chargement (T4) et le mode installé (T5). Le grésillement natif
  signalé pendant T6 a finalement été attribué à une erreur d'écoute par l'utilisateur.
