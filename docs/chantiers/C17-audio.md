# C17 — Audio

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J3 | C05 (pilotage), C06 (règles), C10 (jets), C11 (pièces), C13 (menus, place du bouton réglages), C25 (bonus) |

## Objectif

Donner du **son** au jeu. Quand le chantier est fini :

- une musique entraînante joue pendant la partie, une plus calme dans les menus ; elle
  baisse en pause et s'arrête au crash ;
- chaque action s'entend : changer de couloir (un souffle), sauter, se baisser, prendre
  une pièce (un tintement qui monte quand on enchaîne une file), heurter, s'écraser
  (explosion), prendre un bonus, perdre le bouclier, lancer la postcombustion, voir les
  jets arriver ou décrocher, toucher un bouton, le compte à rebours ;
- l'avion a un bruit de moteur continu qui suit sa vitesse ;
- un **écran des réglages**, ouvert par le bouton rond du titre, permet de couper la
  musique et les effets, et montre les **crédits** (ces choix ne sont pas encore gardés
  d'un lancement à l'autre : C14) ;
- tout marche pareil sur ordinateur et dans le navigateur (téléphone compris) : le son
  démarre au premier toucher et se coupe quand on quitte l'onglet.

## Périmètre

**Dans le périmètre :**
- un outil qui **fabrique les sons et les musiques** (synthèse, style « jouet »), avec
  une page de la galerie pour les écouter ;
- le module `audio` du moteur : sortie du son, mélange, lecture des fichiers ;
- les **événements de jeu** (ce qui vient de se passer à chaque pas) que le son écoute ;
- les effets et la musique branchés dans le jeu et les menus ;
- l'écran des réglages (musique, effets) et des crédits, avec sa maquette.

**Hors périmètre** (et chantier qui s'en charge) :
- une musique et une ambiance par décor (C24, quand d'autres biomes existeront) ;
- la sauvegarde de la progression : record, pièces (C14) ;
- la **mémorisation des réglages** sur l'appareil (C14 : reportée par l'utilisateur le
  2026-12-14, « pour revoir le stockage de manière propre et réfléchie ») ;
- les vibrations du téléphone (idée à noter en §7 de la roadmap) ;
- une musique qui change avec la difficulté ou le danger (idée, §7).

## Décisions de conception

Validées par l'utilisateur le 2026-12-14, telles que recommandées.

1. **Sons fabriqués par un outil maison** (recommandé) : un script (`tools/audio`)
   synthétise chaque effet à partir de quelques réglages (forme d'onde, hauteur qui
   glisse, bruit, enveloppe), comme l'atelier fabrique les modèles. Style jouet et
   arcade, assorti aux modèles low-poly ; aucun souci de licence ; un son se retouche
   en changeant un chiffre. Autre choix : des sons libres trouvés en ligne (CC0 ou
   CC-BY, crédités), plus réalistes, mais moins assortis et plus longs à trier.
2. **Musique aussi fabriquée par l'outil** (recommandé pour commencer) : deux boucles
   courtes (≈ 30 à 60 s), une pour la partie, rythmée, une pour les menus, plus
   calme ; même musique pour tous les décors pour l'instant. Une musique n'est qu'un
   fichier : on pourra la remplacer plus tard par un vrai morceau, sans toucher au code.
3. **Réglages : deux interrupteurs, Musique et Effets** (marche / arrêt), plutôt que des
   curseurs de volume : plus simples au doigt et sur petit écran. **Mémorisation des
   réglages reportée à C14 par l'utilisateur le 2026-12-14** : en attendant, les deux
   interrupteurs reviennent à « activé » à chaque lancement ; l'écran et le son prennent
   des valeurs de départ que C14 n'aura qu'à fournir.
4. **Moteur** : `sokol_audio` (déjà dans la famille sokol) en mode « poussé » depuis la
   boucle principale, pour ne pas ouvrir de fil d'exécution à part ; un **mélangeur
   maison** (plusieurs sons à la fois, volume, gauche/droite) ; fichiers **OGG Vorbis**
   lus par **stb_vorbis** (petits à télécharger sur le web). Décodés au chargement,
   jamais pendant une image ; aucune allocation par image.
5. **Gauche / droite selon le couloir** : un son venant d'un couloir latéral (jet qui
   passe, pièce prise par l'aimant) penche un peu de ce côté. Léger, aide à sentir
   l'espace.
6. **Les règles annoncent ce qui se passe** : à chaque pas, la simulation remplit une
   petite liste d'événements (couloir, saut, pièce, heurt, crash, bonus pris ou fini,
   bouclier cassé, jets…), de taille fixe, sans allocation. Le son l'écoute ; plus tard,
   les vibrations ou les missions pourront l'écouter aussi. Les règles n'incluent jamais
   `audio` (règle d'AGENT.md) : c'est l'app qui fait le lien.
7. **Variété** : une légère variation de hauteur à chaque déclenchement, pour qu'un son
   répété ne lasse pas ; les pièces gardent le même motif à chaque prise.
8. **Navigateur** : le son ne peut démarrer qu'après un premier toucher ou clic (règle
   des navigateurs) : c'est le toucher qui lance la partie ou ouvre un menu. Son coupé
   quand l'onglet est caché ou l'app en arrière-plan, et pendant le chargement.
9. **Les sons sont des assets** comme les modèles : listés dans le catalogue, les
   indispensables (interface) chargés au démarrage, la musique ensuite en arrière-plan.

Choix faits pendant T1 (2026-12-14), **validés par l'utilisateur** le 2026-12-14 :

10. **Encodage par sox (libvorbis) plutôt que ffmpeg.** Le ffmpeg installé n'a pas
    libvorbis, seulement son encodeur Vorbis interne (« expérimental ») : 394 Ko pour la
    musique de partie contre 300 Ko avec libvorbis à qualité égale ou meilleure. sox
    (installé, `brew install sox`) passe par libvorbis et donne les mêmes octets à chaque
    lancement avec `-R`. ffmpeg n'est plus nécessaire à l'outil.
11. **44,1 kHz partout** : la fréquence par défaut de `sokol_audio` ; le mélangeur n'aura
    qu'une fréquence (il transposera de toute façon, pour la variation de hauteur). Le
    navigateur rééchantillonne s'il tourne à 48 kHz. Effets et moteur en mono, musiques
    en stéréo. Qualité Vorbis : 4 pour les effets et le moteur (courts : quelques Ko,
    surtout l'en-tête), 2 pour les musiques (l'essentiel du poids).
12. **Deux notes par pièce** : chaque prise joue un sol puis un do dans le même
    fichier. Le catalogue garde la hauteur fixe (`COIN_STEPS = [0]`). La page
    « Sons » permet d'écouter huit prises espacées de 150 ms.
13. **Un son de fin de bonus** (`sfx.powerup-end`), le même pour tous les bonus ; et le
    compte à rebours en deux sons (`sfx.count` pour 3, 2, 1 ; `sfx.go`).
14. **Chaque fichier culmine à -1 dBFS** ; l'équilibre entre les sons est donné par un
    **volume prévu** par son (`volume` dans `tools/audio/sounds.mjs`, de 0,35 pour le
    moteur à 0,9 pour le crash), que T2 reprendra dans le catalogue.
15. **Musiques de l'utilisateur** (2026-12-14, remplace la partie « musique » des
    décisions 1 et 2) : trois WAV fournis par l'utilisateur, mashups d'extraits de
    Bad Piggies et Subway Surfers, retenus comme musiques définitives (susceptibles de
    changer) et **versionnés dans git** par décision de l'utilisateur. Sources dans
    `assets-src/audio/` ; `just sounds` en tire les OGG sans les écraser par les
    anciennes compositions. Provenance notée ; **droits de diffusion à vérifier avant
    toute publication** (le chef de projet l'a signalé, l'utilisateur a choisi).
    `Menu.wav` → `music.menu` (30 s), `Backbeat.wav` → `music.race` (30 s),
    `Jet-Chase.wav` → `music.jet-chase` (10 s, couche de poursuite).
16. **Musique interactive** : spécification de l'utilisateur dans
    [C17-musique-interactive.md](C17-musique-interactive.md), qui fait foi (horloge
    musicale unique à 144 BPM comptée en trames, pistes qui ne redémarrent jamais,
    fondu menu ↔ course sur une mesure, couche de poursuite sur deux temps selon l'état
    réel des jets, formules de gain). À prendre comme consignes utiles, adaptées au
    découpage et aux conventions du projet. T2 (mélangeur, horloge), T3 (état des jets),
    T5 (rampes).
17. **Moteur de l'avion** : jugé bien trop présent à l'écoute ; abandonné ou gardé très
    léger, décision en T4 (à l'écoute en jeu).

Choix faits pendant T2 (2026-12-14), **validés par l'utilisateur** le 2026-12-14, sauf la latence de 18 (à réduire en T4 : viser ≈ 30-40 ms en natif et ≈ 50-70 ms sur le web, sans craquement) :

18. *Remplacé par C20 T6 (2026-12-15) : mode rappel, le mélangeur sur le fil du
    périphérique, ordres par une file sans verrou (fiche C20, « Son (T6) »).*
    **Mode poussé gardé** (décision 4) : tout le mélange se fait sur le fil principal
    (`Output::pump`, une fois par image) ; le fil du périphérique (natif) ou le rappel
    du navigateur ne fait que copier depuis la file de sokol_audio, sans attente côté
    jeu, et joue du silence si elle est vide. La spécification (« aucune attente dans
    le callback ») est tenue ; l'horloge musicale compte les trames mélangées, elle est
    donc exacte (une image très en retard retarde la musique, ne la décale jamais).
    **Latence** (revue en T4, 2026-12-14, demande de l'utilisateur ; ancienne règle :
    un tampon de 1 024 trames en natif, 2 048 sur le web, plus 2,5 images, soit 65 ms
    et 88 ms de file à 60 i/s) : la file est remplie d'**une lecture du périphérique
    plus max(15 ms, 1,5 image)**, en paquets entiers de 128 trames
    (`audio::QueueFill`) ; tampon du périphérique **512 trames en natif** (11,6 ms),
    **1 024 sur le web** (23 ms). File à 60 i/s : **37,7 ms en natif**, **49 ms sur le
    web** ; à 120 i/s : 29 ms et 41 ms. S'y ajoute le tampon du périphérique en
    cours de lecture (un à deux tampons : 12 à 23 ms en natif, 23 à 46 ms sur le web,
    contre 23-46 et 46-93 ms avant). **Image lente** : la durée d'image suivie est la
    plus longue des derniers instants (elle monte d'un coup, redescend en 1 s) ; l'app
    donne l'intervalle **mesuré** depuis l'image précédente, pas la durée lissée de
    sokol_app, qui efface les à-coups. Vérifié par simulation (périphérique qui lit
    un tampon entier à intervalles réguliers, jeu qui pompe à chaque image :
    `tests/audio/output_tests.cpp`) : aucun trou à 30, 60 et 120 i/s avec ±20 % de
    gigue, ni pour une image deux fois plus longue que les autres ; trois fois plus
    longue, un trou d'un tampon (11,6 ms en natif) est possible, comme avant au-delà
    de 3,5 images. Réglages dans `OutputConfig` (`buffer_frames`, `min_lead`,
    `frame_leads`, `lead_release`) ; pour comparer sans recompiler :
    `--audio-buffer=1024` / `?audio_buffer=2048`. **Confirmé par l'utilisateur** à la validation finale (2026-12-14) : latence et
    craquements sur téléphone jugés bons. Note d'origine : le ScriptProcessorNode de sokol tourne sur le fil de la page, un
    tampon de 1 024 peut craquer sur un téléphone lent (alors `?audio_buffer=2048`,
    et le garder par défaut sur le web).
19. **44,1 kHz demandés partout** ; sokol les demande au navigateur
    (`AudioContext({sampleRate: 44100})`, accepté par les navigateurs actuels, qui
    rééchantillonnent eux-mêmes). Si la sortie impose une autre fréquence, le mélangeur
    rééchantillonne (Hermite 4 points, mieux que linéaire, coût mesuré ci-dessous) avec
    **une seule position en virgule fixe** (trame entière 64 bits + fraction 32 bits)
    pour toutes les pistes : aucune dérive entre elles, l'horloge reste comptée en
    trames de 44,1 kHz.
20. **Sons en mémoire en 16 bits** (moitié moins qu'en flottants : 12 Mo pour les trois
    musiques), convertis au mélange.
21. **Catalogue des sons à part** : `assets/sounds.json`, écrit par `just sounds`
    (`catalog.json` des modèles appartient à `tools/assets`) ; lu par `audio`, pas par
    `assets` (le graphe `audio → platform, core` est tenu).
22. **Signal** : tout changement de gain dure au moins 5 ms (`kDeclick` : départ par
    fondu si demandé, arrêt, volume, pause, voix volée) ; pan à puissance constante,
    unité au centre (un côté à fond : +3 dB) ; bus maître avec limiteur à -1 dBFS
    (attaque immédiate, relâche 80 ms) plutôt qu'un écrêtage ; voix volée quand la
    réserve est pleine : la plus basse priorité (jamais une plus haute que la
    nouvelle), puis la plus faible, puis la plus ancienne, avec 5 ms de fondu sur des
    voix de queue.
23. **Le jeu ne charge les sons que si la sortie s'ouvre** (sans carte son ou avec
    `--mute` / `?mute`, rien n'est lu ni décodé, le mélangeur existe, muet). Linux :
    sortie PulseAudio liée (non essayée).

Choix faits pendant T3 (2026-12-14), **validés par l'utilisateur** le 2026-12-14 :

24. **Les événements sont dans les règles** (`rules::Game::events()`), pas dans la
    simulation : seules les règles savent ce qu'est un heurt, un crash, un bonus. La
    simulation ne fournit que les gestes réellement exécutés du pas (`sim::State::moves`),
    jamais un geste refusé (mur, saut en l'air, pause). Un mouvement contre le mur
    n'est pas un changement de couloir mais un heurt (ou le bouclier qui casse).
25. **Une « file » de pièces** : pièces prises à moins de 0,45 s l'une de l'autre
    (`CoinRules::row_gap` ; 0,15 à 0,27 s entre deux pièces d'une file aux vitesses du
    jeu) ; le rang repart de 0 au-delà, ou à la partie suivante. Avec l'aimant, les
    pièces des trois couloirs forment une seule file.
26. **« Jets présents »** (`rules::jets_present`) : arrivée, escorte **et capture**
    (`Arriving`, `Present`, `Capture`) ; ils ne le sont plus dès qu'ils repartent
    (`Leaving`). Les effets d'arrivée et de départ suivent les événements
    `JetsArrive` / `JetsLeave` (départ aussi après un crash pendant qu'ils sont là, et
    quand la postcombustion les fait reculer). Un saut ou un plongeon demandé deux fois
    produit un second `Duck` (plongeon prolongé, ou piqué en l'air) ; un bonus donné au
    départ (`--bonus=`) produit aussi `PowerUp`.

Choix faits pendant T4 (2026-12-14), **validés par l'utilisateur** à la pause après T6
(2026-12-14) :

27. **Moteur de l'avion retiré par l'utilisateur le 2026-12-14** (remplace le choix de
    T4 : gardé très bas, 0,3 × son volume prévu). Par défaut aucune voix n'est prise et
    `loop.engine` n'est même pas chargé (`SoundBankSettings::skip`) ; le fichier
    `loop-engine.ogg` reste. Pour un essai « vraiment très faible » :
    `just dev --engine=0.1` / `?engine=0.1` (de 0 à 2 × son volume prévu, 0,35) ; sa
    hauteur suit alors la vitesse (1 à 150 m/s, 1,3 à 275 m/s), on ne l'entend qu'en
    vol et au décollage. Réglage : `GameSoundSettings::engine` (`app/game_sound.hpp`).
28. **Effets** : chaque événement de chaque pas joue son son (plusieurs pas par image :
    tous), au volume prévu du catalogue ; hauteur au hasard à ±3 % (aléa à graine, sans
    allocation), sauf les pièces (leur note dans la file : `coinSteps`, rang plafonné
    au dernier indice, décision 25) et les sons des menus (clic, compte à rebours :
    toujours pareils). La postcombustion joue le son du bonus pris **et** son
    grondement (même pas). Le crash joue l'explosion pour les deux fins (choc ou
    capture par les jets). Panoramique : 0,6 par couloir d'écart entre l'événement et
    l'avion, borné (en pratique les pièces prises par l'aimant). Priorités pour le
    vol de voix : moteur, puis crash et menus, puis heurts, bonus et jets, puis gestes,
    puis pièces.
29. **Clic des menus** : un bouton de l'interface (des écrans ou le bouton pause du HUD)
    clique toujours ; une touche des écrans (Espace, Entrée, Échap, P) ou un toucher
    qui démarre la partie clique quand l'écran le prend ; une perte de focus (pause
    automatique) ne clique pas. Deux clics au plus par image. Compte à rebours :
    `sfx.count` pour 3, 2, 1 et `sfx.go`, calés sur ce que dessine le menu pause
    (après le départ du menu, un pas de `kMenuStyle.countdown.step`).
30. **Le lien jeu → son est dans l'app** (`app::GameSound`, règle d'AGENT.md : ni les
    règles ni la vue n'incluent `audio`) ; pour le tester sans carte son, tout `app/`
    sauf `main.cpp` devient une bibliothèque (`g2t_app`) que les tests lient
    (`tests/app/`).

Choix faits pendant T5 (2026-12-14), **validés par l'utilisateur** à la pause après T6
(2026-12-14) :

31. **x = course** de l'écran « départ » (dès le toucher qui lance la partie, ou
    « Rejouer ») jusqu'au crash, pause et compte à rebours compris ; **x = menus** au
    titre, dans les nouveautés, pendant le crash et sur l'écran de fin. **j** suit
    `jets_present` pendant la course seulement (gardé en pause : les jets attendent
    aussi), ramené à 0 dès qu'on quitte la course (crash, « Menu »). Rampes de la
    spécification, depuis la valeur de l'instant ; une nouvelle rampe dure toujours
    une mesure (ou deux temps), même partie du milieu. Rien ne relance une piste.
32. **Pause : la musique baisse, l'horloge continue** (plutôt que `set_paused`, qui
    figerait aussi le compte à rebours et ses sons) : le bus Musique descend à 30 %
    (-10,5 dB ; 20 % avant la décision 36) en 0,3 s, toujours la musique de course ; il remonte en 1 s dès le compte
    à rebours, qui la ramène à plein au « Go ! ».
33. **Crash : retour à la musique des menus, sans arrêt** (la fiche disait « arrêt au
    crash », la spécification interdit tout redémarrage au « Rejouer ») : x repart vers
    les menus sur une mesure, j vers 0, et le bus baisse à 35 % le temps du crash pour
    laisser passer l'explosion, puis remonte en 1 s sur l'écran de fin. « Rejouer »
    refait le fondu vers la course, depuis la position de l'horloge.
34. **Arrivée de la musique** (revue par la décision 37) : la piste des menus est posée
    dès qu'elle est décodée, l'horloge remise à 0 juste avant (la musique commence à
    son début) et le bus monté en 20 ms (contre un clic, sans retard) ; la course et la
    poursuite se posent ensuite, dès qu'elles sont là, sur la même horloge (lues à
    n mod leur longueur : en phase). Avant, rien ne joue (le bus Musique est à 0 dès la
    création de `GameSound`). Menus en échec : pas de musique du tout, les effets
    restent ; course ou poursuite en échec : la musique des menus continue, sans couche.
35. **Onglet caché, perte de focus** : sur le web, la sortie suspend tout ensemble
    (pistes, effets, horloge ; `Output::pump` ne mélange plus) ; en natif, la perte de
    focus met le jeu en pause, donc la musique baisse (décision 32). L'interrupteur
    Musique (T7) coupe le bus (poursuite comprise) et le rallume en 30 ms (micro-rampe
    contre le clic, demande de T7 : « effet immédiat »), sans toucher à l'horloge ;
    l'interrupteur Effets coupe aussi la boucle de postcombustion.

Corrections après l'écoute de l'utilisateur (pause après T6, 2026-12-14), **validées
par l'utilisateur** (« go pour T7 », 2026-12-14) :

36. **Musique plus forte : bus Musique à 0,8 au lieu de 0,5**, puis **0,65** (-3,7 dB) : à 0,8 l'utilisateur la trouve un peu trop forte (2026-12-14) (+4,1 dB ; volume prévu
    des musiques, `MUSIC_VOLUME` de `tools/audio/sounds.mjs`, repris dans
    `assets/sounds.json`). Mesures (puissance stéréo moyenne, fenêtre de 400 ms pour
    les crêtes de niveau perçu, fichiers décodés) : à 0,5, la course était à -17,0 dBFS
    et les menus à -19,8, sous les effets principaux (pièce et saut : crêtes de -13,4 à
    -13,7 au gain final, couloir -20,5) ; à 0,8, course -13,0, menus -15,7, poursuite
    -14,8, fondu croisé -13,5 : la musique au niveau des effets les plus forts, les
    effets courts et aigus passent par-dessus. Crêtes de la musique seule à -2,8 dBFS :
    le limiteur (-1 dBFS) ne travaille jamais sur la musique seule (test sur les vrais
    fichiers, menus, course et poursuite : gain du limiteur toujours 1 ; à 1,5 il
    descend à 0,73), seulement sur de rares crêtes musique + effets. Effets et maître
    inchangés. Pause : 30 % au lieu de 20 % (-10,5 dB : la course à -23,5, encore
    entendue) ; crash : 35 %. Pour comparer : `just dev --music=0.5` (l'ancien
    niveau), `--music=1` ; `?music=` sur le web.

37. **La musique des menus tout de suite** (l'utilisateur : « elle ne démarre pas tout
    de suite sur le titre »). Cause mesurée : `start_music` attendait les **trois**
    pistes, chargées **après** les 16 effets, à 2 ms de décodage par image (décodage
    stb_vorbis mesuré : menus 31 ms, course 21 ms, poursuite 6 ms en `native-release` ;
    106, 106 et 35 ms en `native-debug` avec ASan) : en `native-debug`, la musique
    partait à la **122ᵉ image** (≈ 2 s à 60 i/s) ; en release, ≈ 35 images (≈ 0,6 s).
    Maintenant : `SoundBankSettings::first = {music.menu}` la télécharge et la décode
    **avant tout le reste**, à 6 ms par image (`first_budget`) tant qu'elle n'est pas là
    (l'écran titre, calme) ; elle part seule, la course et la poursuite se joignent
    ensuite en phase. Mesuré en `native-debug` : **18ᵉ image** (≈ 0,3 s ; tout est là
    à la 92ᵉ au lieu de la 122ᵉ) ; en release, ≈ 6 images (≈ 0,1 s). Sur le web, le
    mélangeur attend le premier geste (le navigateur l'impose) : la piste des menus est
    décodée pendant ce temps, la musique part donc avec le premier son, sans attente en
    plus (fondu de 20 ms). **Course pas encore là au lancement d'une partie** : x reste
    à 0 (la musique des menus continue, pas de silence, pas de reprise au début) ; dès
    que la course arrive, le fondu croisé habituel d'une mesure part ; de même j reste à
    0 tant que la poursuite manque. Testé.
38. **Super saut : son à part** (l'utilisateur, 2026-12-14). `sfx.super-jump` (0,50 s,
    volume 0,62) : un ressort grave qui vibre (vibrato rapide), puis un rebond qui monte
    sur deux octaves en vibrant, l'envolée d'un souffle et deux notes scintillantes en
    haut. Joué **à la place** de `sfx.jump` quand le saut est boosté :
    `rules::Event::boosted` (le boost avec lequel le saut a décollé,
    `GameState::jump_boosted`) ; `sfx.jump` si le fichier du super saut manque.
39. **Postcombustion : une boucle pendant tout le vol** (l'utilisateur : « un vrai son
    comme un jetpack, pendant TOUT le vol » ; avant, seuls le tintement du bonus et le
    grondement d'allumage d'≈ 1 s s'entendaient). `loop.afterburner` : boucle de 3 s
    sans couture (grondement grave et sous-grave qui respirent, souffle du réacteur en
    bande autour de 850 Hz, sifflement aigu, crépitement de flamme : une bande vers
    4,2 kHz qui papillote à 17 Hz ; modulations à 2,3, 3, 5, 11 et 17 Hz, entières
    sur la boucle), volume 0,45 : ≈ -19 dBFS en puissance, ≈ 4 dB sous la musique
    (0,65), présente sans la couvrir. En jeu, elle suit l'**état réel** de la
    postcombustion, `sim::Flight::soar` (montée, croisière, descente) et
    `soar_share` (0 au sol, 1 en haut), lus par `sound_scene` : elle part sous le
    grondement d'allumage (`sfx.afterburner`, gardé comme attaque) avec un fondu de
    0,15 s ; hauteur de 0,88 au sol à 1,06 en haut et niveau de 60 % à 100 %, donc elle
    monte et s'éclaircit à la montée, s'adoucit et descend à la redescente ; elle
    s'éteint en 0,35 s à l'atterrissage, en pause (et revient avec le jeu, après le
    compte à rebours), au retour aux menus, interrupteur des effets coupé ; en 0,08 s
    au crash. Une voix de priorité 4 (celle du moteur : jamais prise par un autre son),
    lancée une fois par vol. Réglages : `GameSoundSettings::soar_*`.

## Interfaces

### Sons (T1)

- **Fichiers** : `assets/sounds/<id avec « - »>.ogg` (`sfx.coin` → `sfx-coin.ogg`), OGG
  Vorbis 44,1 kHz, effets et moteur en mono, musiques en stéréo ; crête à -1 dBFS ;
  effets avec micro-fondus (2 ms au début, 8 ms à la fin) ; boucles sans couture
  (le dernier échantillon mène au premier ; vérifié aussi après décodage de l'OGG).
  Poids total : **874,6 Ko** (cible < 1 Mio ; musiques en qualité Vorbis 2 : 299 + 344 +
  104 Ko).
- **Musiques** (décision 15) : sources `assets-src/audio/*.wav` (provenance et droits :
  `assets-src/audio/README.md`), encodées telles quelles (aucun gain : niveaux relatifs
  gardés, écart de niveau vérifié < 0,25 dB après décodage). Longueur **exacte** en
  trames vérifiée après décodage Vorbis par `just sounds` (sox / libvorbisfile) et par
  le test C++ `tests/audio/sound_files_tests.cpp` (stb_vorbis, ce que lit le jeu) :
  1 323 000, 1 323 000 et 441 000 trames. Les trois musiques ont le même volume prévu
  (celui du bus musique, appliqué une fois).
- **Catalogue du jeu** : `assets/sounds.json`, écrit par `just sounds` (jamais à la
  main) : `version`, `sampleRate`, `coinSteps`, et par son `id`, `file` (relatif à
  `assets/`), `kind` (`effect`, `loop`, `music`), `volume`, `channels`, `frames` (ceux
  de l'OGG), `essential` (effets et moteur ; les musiques après).
- **Liste** (`tools/audio/sounds.mjs`, `SOUNDS` : `id`, `usage`, `kind`, `volume`) :

  | Identifiant | Usage | Durée | Volume prévu |
  |---|---|---|---|
  | `sfx.lane` | changement de couloir (souffle) | 0,13 s | 0,55 |
  | `sfx.jump` | saut | 0,19 s | 0,6 |
  | `sfx.super-jump` | saut pendant le Super saut : ressort qui rebondit, envolée (décision 38) | 0,50 s | 0,62 |
  | `sfx.duck` | baissé | 0,17 s | 0,55 |
  | `sfx.coin` | pièce (sol puis do, hauteur fixe) | 0,145 s | 0,42 |
  | `sfx.bump` | heurt sans crash | 0,22 s | 0,75 |
  | `sfx.crash` | crash, explosion | 0,95 s | 0,9 |
  | `sfx.powerup` | bonus pris | 0,44 s | 0,6 |
  | `sfx.powerup-end` | fin d'un bonus | 0,32 s | 0,5 |
  | `sfx.shield-break` | bouclier cassé | 0,30 s | 0,7 |
  | `sfx.afterburner` | postcombustion lancée | 0,98 s | 0,75 |
  | `sfx.jets-arrive` | les jets arrivent | 1,12 s | 0,65 |
  | `sfx.jets-leave` | les jets décrochent | 1,13 s | 0,6 |
  | `sfx.button` | bouton de l'interface | 0,08 s | 0,45 |
  | `sfx.count` | compte à rebours : 3, 2, 1 | 0,18 s | 0,5 |
  | `sfx.go` | compte à rebours : « Go ! » | 0,42 s | 0,55 |
  | `loop.engine` | moteur, boucle de 2 s ; hauteur 1 = croisière, le jeu la change avec la vitesse (retiré, décision 27) | 2,00 s | 0,35 |
  | `loop.afterburner` | postcombustion, boucle de 3 s pendant tout le vol (décision 39) | 3,00 s | 0,45 |
  | `music.menu` | musique des menus (`Menu.wav`, 18 mesures à 144 bpm) | 30,00 s | 0,65 |
  | `music.race` | musique de la partie (`Backbeat.wav`, 18 mesures) | 30,00 s | 0,65 |
  | `music.jet-chase` | couche de poursuite (`Jet-Chase.wav`, 6 mesures) | 10,00 s | 0,65 |

- **Régénérer** : `just sounds` (tout) ou `just sounds sfx.coin music.menu` ; écrit les
  WAV 16 bits dans `build/audio/` (les musiques sont lues dans `assets-src/audio/`) puis
  les OGG (sox), vérifie chaque OGG (même longueur que la source, coutures des boucles,
  niveau des musiques), écrit `assets/sounds.json` et affiche durées, poids et total. Mêmes octets à
  chaque lancement (WAV et OGG ; sur une autre machine, les fonctions mathématiques de
  JS peuvent différer au dernier bit). Requiert `sox` (Homebrew, avec libvorbis).
- **Retoucher un son** : sa description dans `tools/audio/sounds.mjs` (voix de
  `synth.mjs` : forme d'onde, hauteur et glissement, sauts de hauteur, vibrato,
  enveloppe, filtres ; documentées en tête de `synth.mjs`) ; une musique : remplacer
  son WAV dans `assets-src/audio/` (même longueur en trames, ou changer `frames` dans
  `sounds.mjs` et la spécification). Les deux compositions de T1 (`songs.mjs`) ne sont
  plus générées : retirées au commit de l'import (historique git) ; le séquenceur
  (`sequencer.mjs`) reste, avec son test. `just gallery` refait les sons à chaque
  modification et recharge la page `/sons.html`.
- **Tests** (`tools/audio/tests/`, dans `just test`) : tous les sons de l'objectif
  présents, mêmes octets d'un rendu à l'autre, durées, mono / stéréo, crête à -1 dBFS
  (sons synthétisés ; musiques sous 0 dBFS), horloge musicale (73 500 trames par
  mesure, longueurs, poursuite = un tiers de la course, un seul volume musique), effets
  qui commencent et finissent en silence, boucles sans saut, fichiers de
  `assets/sounds` et `assets/sounds.json` conformes à la liste, total < 1 Mo.

### Module `audio` (T2)

Moteur générique (`engine/audio`, `g2t::audio`, `audio → platform, core`), trois
parties : **chargement** (catalogue, décodage), **mélange** (temps réel), **sortie**
(plateforme). Tout sur le fil principal.

- **Sortie** — `audio::Output` : `open(OutputConfig)` → `false` sans carte son (journal,
  jeu muet), `sample_rate()`, `is_suspended()` (navigateur avant le premier geste, onglet
  caché), `pump(mixer, frame_time)` une fois par image (mélange ce qui manque à la file,
  ne bloque jamais, n'alloue pas), `starved()` (images qui ont trouvé la file vide :
  trous probables), `close()`. Web : sokol relance le contexte au premier clic, toucher ou
  touche, et quand l'onglet revient ; `platform::suspend_audio_when_hidden()` le suspend
  quand l'onglet se cache (appelé par `open`).
- **Mélangeur** — `audio::Mixer(MixerConfig{output_rate, sound_slots = 64, voices =
  32})`. Invariants du mélange (`mix(span<f32>)`, stéréo entrelacée) : ni allocation,
  ni verrou, ni fichier, ni attente (test). Mémoire prise au constructeur et à
  `set_clip(SoundId, Clip)` (une fois par emplacement).
  - Effets : `play(SoundId, PlayParams{volume, pan, pitch, loop, fade_in, priority, bus})`
    → `VoiceId` (générationnel : un identifiant périmé ne fait rien) ; `stop(id, fondu)`,
    `set_volume(id, v, rampe)`, `set_pan`, `set_pitch` (moteur : hauteur qui suit la
    vitesse), `is_playing`, `stop_all`. `play` rend un identifiant invalide si le son
    n'est pas (encore) chargé ou si aucune voix ne peut être prise (vol : décision 22,
    compteurs `stats().stolen`, `refused`).
  - Bus : `set_bus_gain(Bus::Music | Bus::Effects, gain, rampe)` (les interrupteurs de
    T7), `set_master_gain`.
  - **Horloge musicale** (décision 16) : `music_frame()` = n, en trames de 44,1 kHz,
    avance d'une trame par trame de sortie (fraction gardée si la sortie est à une autre
    fréquence : `music_position()`), même pistes muettes ; jamais remise à zéro sauf
    `reset_music_clock()` (avant toute musique). `kMusicTracks = 4` pistes :
    `set_music_track(t, SoundId)` ; la piste t lit son clip à n mod sa longueur, bornes
    respectées au milieu d'un tampon. Une piste mise en route se cale sur n (pas de
    départ au début du fichier).
  - **Rampes x / j** : `kMusicControls = 4` contrôles continus,
    `set_music_control(c, cible, durée)` (rampe en trames audio, depuis la valeur de
    l'instant, sans relance pour la même cible ; `music_control`, `music_control_target`) ;
    gains des pistes tirés des contrôles par une `MusicLaw` (pointeur de fonction
    `noexcept`, évaluée toutes les `kLawBlock = 64` trames, gains interpolés entre deux ;
    par défaut piste i = contrôle i). **Pour T5** : x = contrôle 0, j = contrôle 1, loi de
    la spécification (menu = cos(πx/2), course = sin(πx/2)(1 - 0,28 j), poursuite =
    sin(πx/2) j ; voir le test « the music law »), durées 1,667 s (73 500 trames) et
    0,833 s ; gain musical commun = bus Musique × volume prévu (0,65, décision 36).
  - Pause : `set_paused(true)` fond tout en 5 ms puis fige pistes, voix et horloge
    (`is_held()`) ; `set_paused(false)` repart de là.
  - `audio::Ramp` : la rampe elle-même (`set(cible, trames)`, `jump`, `next`, `advance`).
- **Chargement** — `audio::SoundBank(files, mixer, SoundBankSettings{catalog_path,
  max_downloads = 4, decode_budget = 2 ms})`, `update()` une fois par image après
  `FileLoader::update()` : lit `sounds.json` (`SoundCatalog` : `entries()`, `find(AssetId)`
  → `SoundId` = rang dans le fichier, `coin_steps()`), télécharge les effets d'abord puis
  les musiques (ordre du catalogue : menu, course, poursuite), décode chaque OGG par
  tranches de 4 096 trames dans le budget (`VorbisDecoder`), vérifie canaux et longueur
  exacte contre le catalogue, puis `mixer.set_clip`. `state(SoundId)` (`Absent`,
  `Loading`, `Ready`, `Failed`, `Skipped` : jamais chargé, `SoundBankSettings::skip`),
  `essentials_settled()`, `settled()` ; `SoundBankSettings::first` (sons chargés avant
  tous les autres, décodés à `first_budget` = 6 ms par image jusqu'à leur arrivée).
  Un son en échec est
  journalisé et reste muet.
- **App** (`app/main.cpp`) : `start_audio()` à l'init (sortie, mélangeur, banque ; option
  `--mute`, `?mute` sur le web, `--engine=`, `--audio-buffer=` ; sans `--engine=`, la banque saute `loop.engine`), `play_sound(interval)`
  à chaque image après la simulation (banque, `GameSound::update`, pompe) ;
  `GameSound::step` après chaque pas (T4).
- **Coût mesuré** (pire cas du jeu : 3 musiques stéréo audibles + 24 effets transposés,
  chemin interpolé) : **≈ 9 ms par seconde de son à 44,1 kHz et 6 ms à 48 kHz** en
  `-O2` sur Mac M (≈ 1 % d'un cœur ; estimé 3 à 5 % sur téléphone) ; 12 à 14 ms dans le
  build de test (sanitizers), affiché par le test « mixer: cost of a block ». Les
  musiques seules : < 1,3 ms par seconde. Décodage : budget de 2 ms par image.
- **Tests** (`tests/audio/`) : rampes ; lecture à n mod longueur avec des tampons de
  tailles quelconques ; deux pistes de longueurs différentes en phase sur dix tours ;
  coutures à 10, 20, 30, 40, 50 s et deuxième tour de la course (longueurs réelles) ;
  horloge qui avance pistes muettes ; contrôles depuis la valeur de l'instant, sans
  relance, changements rapides ; loi de la spécification ; voix (fin, identifiants
  périmés, pan, boucle, hauteur) ; arrêt, volume, pause et vol sans marche ; bus ;
  priorités ; limiteur ; 48 kHz (sinus fidèle à -74 dB, horloge exacte après 10 s) ;
  zéro allocation ; coût ; vrais fichiers décodés par stb_vorbis à la longueur exacte
  (1 323 000, 1 323 000, 441 000) ; catalogue absent (jeu muet) ; erreurs du catalogue.

### Événements de jeu (T3)

- **Liste** (`g2t/rules/events.hpp`) : `rules::Events`, 32 `rules::Event` au plus
  (`view()` → `span`, `empty()`, `dropped()` : compteur, toujours 0 en pratique),
  remplie par `rules::Game` pendant `step()` dans l'ordre où les choses arrivent,
  **vidée au début du pas suivant** ; à lire après chaque `step()` (`Game::events()`).
  Aucune allocation. Les règles n'incluent jamais `audio`.
- **`rules::Event`** : `kind`, `x` (mètres sur la grille, +x à gauche vu de derrière,
  comme `sim::Flight::x` : la pièce pour une pièce, l'avion sinon ; pour le pan,
  décision 5), `lane` (couloir d'arrivée d'un `Lane`, 0 gauche à 2 droite), `rank`
  (rang d'une pièce dans sa file, 0 pour la première), `attracted` (pièce prise par
  l'aimant seulement), `boosted` (`Jump` d'un super saut, décision 38), `power_up`
  (`PowerUp` / `PowerUpEnd`), `ending`
  (`rules::Ending::Crash` ou `Bumps` pour un `Crash`).
- **`rules::EventKind`** : `Lane`, `Jump` (super-saut compris, `boosted`), `Duck`, `Coin` (sol et
  ciel de la postcombustion), `Bump` (jamais un heurt fusionné ni un choc pris par le
  bouclier), `Crash` (front ou second heurt : une seule fois par partie),
  `PowerUp` (pris, ou donné au départ), `PowerUpEnd` (temps écoulé ; pas le bouclier
  cassé), `ShieldBroken`, `Afterburner` (avec son `PowerUp`, même pas), `JetsArrive`
  (premier heurt, même pas que le `Bump`), `JetsLeave` (fin de la fenêtre, crash
  pendant qu'ils sont là, postcombustion). `rules::name(EventKind)` pour les journaux.
- **État continu** : `rules::jets_present(state)` (couche de poursuite, T5).
- **Simulation** : `sim::State::moves` (`sim::Moves`, 4 au plus, vidés à chaque pas) :
  les ordres de direction réellement exécutés pendant le pas.
- **Tests** (`tests/rules/events_tests.cpp`) : chaque événement une fois, au pas de
  l'ordre ou du contact ; gestes refusés et pause muets ; liste vidée au pas suivant ;
  arrivée puis départ des jets à la fin de la fenêtre ; capture sans départ ; crash
  dans un mât avec départ des jets au même pas ; rangs des pièces (0, 1, 2… puis 0
  à la file suivante) ; bonus pris, donné et fini ; bouclier cassé sans heurt ;
  postcombustion ; partie longue sans allocation ni événement perdu.

### Son du jeu (T4)

- **`app::GameSound`** (`app/game_sound.hpp`) : le seul endroit qui sait quel son va
  avec quoi. `GameSound(mixer, GameSoundSettings)`, `attach(catalog)` une fois le
  catalogue lu (sons trouvés par identifiant ; un son absent ou en échec reste muet),
  `step(game)` **après chaque** `game.step()` (événements du pas), `update(SoundScene)`
  une fois par image avant `Output::pump` (clics, compte à rebours, moteur s'il est demandé),
  `set_effects_on(bool)` (interrupteur de T7 : le bus Effets en 30 ms, `switch_fade`). Sans catalogue
  (`--mute`, pas de carte son, fichier absent) tout est sans effet. Aucune allocation
  après `attach` (test).
- **`app::SoundScene`** : écran, écran précédent, temps sur l'écran (`view::Flow`),
  phase, jets présents, vitesse, avancement du décollage, postcombustion (`soar`,
  `soar_share`), actions du joueur de l'image ; `app::sound_scene(flow, game, presses)` la lit.
- **`GameSoundSettings`** : `soar_low_level` (0,6), `soar_low_pitch` (0,88),
  `soar_high_pitch` (1,06), `soar_in` (0,15 s), `soar_out` (0,35 s) : la boucle de
  postcombustion (décision 39, `GameSound::afterburner()` sa voix) ;
  `engine` (0 : retiré, décision 27), `engine_top` (1,3),
  `engine_idle` (0,75), vitesses de départ et maximale (celles de
  `sim::FlightSettings`), `pitch_spread` (0,03), `pan_width` (0,6), `music_on`, `effects_on`, `switch_fade` (T7),
  `seed`.
- Aides pures : `coin_pitch(steps, rank)` (2^(demi-tons/12), rang limité au dernier
  indice), `event_pan(x, plane_x, width)` (+x à gauche, comme le pan -1).
- **`app::GameFlow::take_presses()`** : actions du joueur dans les menus depuis le
  dernier appel (décision 29).
- **Sortie** : `audio::QueueFill` (`output.hpp`) calcule le remplissage de la file
  (décision 18) : `frames_to_add(queued, free, frame_time)`, `target()`,
  `target_at(frame_time)`, `held_frame_time()`. `Output::pump` reçoit l'intervalle
  mesuré entre deux images. `Output::buffer_frames()`.
- **Options** : `--engine=<0 à 2>` / `?engine=` (0 par défaut), `--audio-buffer=<trames, multiple de
  128>` / `?audio_buffer=` ; `--mute` / `?mute` vérifié (ni sortie, ni banque, ni
  `GameSound` : le jeu tourne muet, comme sans carte son).
- **Tests** (`tests/app/game_sound_tests.cpp`, `tests/audio/output_tests.cpp`) :
  hauteur des pièces, panoramique, sans catalogue, clics (deux au plus), compte à
  rebours 3-2-1-Go une fois chacun et seulement après la pause, moteur (une voix,
  jamais relancée ; aucune avec `engine = 0`), effets des pas d'une vraie partie
  (couloir, saut, heurt contre le mur + arrivée des jets), interrupteur des effets,
  super saut (son à part, le saut normal sinon, ou si son fichier manque),
  boucle de postcombustion (une voix tout le vol, coupée en pause puis reprise, au
  crash, aux menus, interrupteur coupé ; une vraie postcombustion de l'allumage à
  l'atterrissage), zéro allocation ; actions comptées par `GameFlow` (pas la perte de focus) ;
  remplissage de la file (cibles à 60 et 120 i/s, aucun trou avec gigue, image lente,
  tenue puis retour).

### Musique (T5)

- **`app::GameSound`** pose les pistes (`kMenuTrack` = `music.menu`, `kRaceTrack` =
  `music.race`, `kChaseTrack` = `music.jet-chase`) une seule fois chacune, dès qu'elle
  est chargée (les menus démarrent l'horloge, les autres s'y joignent ; décision 37), avec la loi **`app::music_law`** (celle de la spécification ; contrôles
  `kRaceControl` = x, `kChaseControl` = j), puis, à chaque `update`, ne fait que
  demander les cibles de x (`kRaceRamp` = 73 500 trames) et de j (`kChaseRamp` =
  36 750 trames) et le niveau du bus Musique (volume prévu des musiques, 0,65 ×
  baisse de la pause ou du crash × interrupteur). `set_music_on(bool)` (T7),
  `music_started()`.
- **`GameSoundSettings`** : `music` (< 0 : volume prévu du catalogue, 0,65 ; `--music=`), `pause_music` (0,3), `crash_music` (0,35), `music_down`
  (0,3 s), `music_up` (1 s).
- **Tests** (`tests/app/game_sound_tests.cpp`) : loi de la spécification (menu seul,
  course seule, poursuite à 72 % / 100 %, fondu à puissance constante) ; une mesure et
  deux temps en trames ; pistes posées une fois, quand les trois sont là, depuis leur
  début, horloge jamais remise à zéro ensuite ; menu → course en 73 500 trames
  exactement, même redemandé à chaque image ; retour au menu à mi-rampe sans saut ;
  allers-retours rapides (jamais plus qu'une rampe ne le permet entre deux images) ;
  poursuite en 36 750 trames, gardée en pause, ramenée à 0 au retour au menu en pleine
  poursuite ; pause et crash qui baissent la musique, horloge qui avance, compte à
  rebours qui la remonte, « Rejouer » sans redémarrage ; musique coupée puis remise
  (l'horloge avance, x suit, le bus revient).

### Maquette des réglages (T6)

- Page « Interface » de la galerie (`just gallery`, `/interface.html`), écran
  « Réglages (C17) » (`?screen=settings`, avec `device=portrait|landscape|small|desktop`
  et `music=0` / `effects=0` pour un interrupteur éteint). Ouvert depuis le titre par
  le bouton rond (roue dentée) de la barre du haut ; « Retour », Échap, Espace ou
  Entrée ramènent au titre.
- **Écran** : titre « Réglages » (charte des titres), un panneau avec deux lignes
  « Musique » et « Effets », chacune avec un interrupteur à droite (piste éclairée
  comme les boutons carrés : verte allumée, bleu nuit éteinte, couleur fondue pendant
  le glissement ; bouton blanc qui glisse en 0,16 s `cubic-out`) ; toute la ligne se
  touche (≥ 48 points de haut). Dessous, les **crédits** dans leur panneau, qui
  défilent s'ils ne tiennent pas (comme l'écran crédits de C13) : version, police,
  modèles, **musiques** (« Menu · Backbeat · Jet-Chase », mashups d'extraits de
  musiques de Bad Piggies (Rovio) et de Subway Surfers (SYBO), comme
  `assets-src/audio/README.md`), **effets sonores** (fabriqués pour le jeu),
  bibliothèques. Puis « Retour » (bouton carré bleu). Portrait : colonne centrée ;
  paysage : colonne à gauche, l'avion à droite, lignes plus serrées et titre à 0,8.
- **Code** : `tools/gallery/menus.js` : `drawSettings(kit, knobs, lignes, défilement,
  présence, tenu)` → `{ buttons, range }` ; dimensions et couleurs de l'interrupteur
  dans la charte depuis T7 (`MENU_STYLE.settings`) ;
  `drawLines` (la liste qui défile, partagée avec `drawCredits`) ; `CREDITS(version)`
  gagne les musiques et les effets. `tools/gallery/interface.js` : écran `settings`,
  état `music` / `effects`, glissement des boutons (`knob`).

### Écran des réglages (T7)

- **Charte** : `MENU_STYLE.settings` (`tools/ui/menu-style.mjs`) et sa copie
  `kMenuStyle.settings` : `row` (hauteur 56, 48 en paysage ; libellé 26), `wide_title`
  (0,8), `gap` (16), `toggle` (76 × 40, retrait 4, couleurs éteintes `off`, bouton
  `knob` blanc avec contour et ombre, glissement 0,16 s `cubic-out`). La maquette lit
  les mêmes valeurs.
- **Écrans** : `view::GameScreen::Settings`, `FlowIntent::Settings` (le bouton rond du
  titre) ; Retour, Échap, Espace, Entrée ramènent au titre. `view::TitleScreen` dessine
  le bouton rond (roue dentée blanche sur bleu) à gauche de la barre du haut
  (`TitleLayout::settings`), venu et parti avec le logo.
- **`view::SettingsScreen(font, version)`** : `feed(event)` → `SettingsInput`
  (`claimed`, `intent` = Retour, `flipped` = l'interrupteur touché, toute la ligne
  compte) ; `update(écran, précédent, dt)`, `build(screen)`, `layout()` (titre, panneau
  des interrupteurs, `rows`, `tracks`, crédits, Retour) ; `switches()` /
  `set_switches(SoundSwitches)` (valeurs de départ, boutons posés sans glisser) ;
  `knob(SoundSwitch)` (0 éteint à 1 allumé, glisse depuis où il est). Crédits : nom,
  version, police, modèles, musiques et leur provenance, effets sonores, bibliothèques
  (les `CREDITS` de la maquette), seules les lignes visibles dessinées, sans contour.
- **`view::ListScroll`** (`list_scroll.hpp`, `ScrollTuning`) : le défilement des
  « Nouveautés », sorti pour être partagé avec les crédits des réglages.
- **App** : `Interface::switches()` / `set_switches()` ; `InterfaceInput::flipped` (un
  clic compté par `GameFlow`) ; chaque image, `main.cpp` passe les interrupteurs à
  `GameSound::set_music_on` / `set_effects_on`. `GameSoundSettings::music_on` /
  `effects_on` : valeurs de départ (éteint : rien ne s'entend, même à la première
  image ; le bus Effets part à 0 sans rampe) ; `switch_fade` (30 ms) : la micro-rampe
  d'un interrupteur. **Pour C14** : lire les deux valeurs gardées avant de créer
  `GameSound`, les donner à `Interface::set_switches()`, et écrire quand
  `InterfaceInput::flipped` arrive.
- **Tests** : `tests/view/settings_screen_tests.cpp` (zone sûre sur quatre écrans,
  ligne entière qui bascule, glissement repris en cours de route, valeurs de départ,
  Retour, départ vers le titre, défilement des crédits, zéro allocation) ;
  `tests/view/flow_tests.cpp` (aller-retour depuis le titre) ;
  `tests/view/title_screen_tests.cpp` (bouton rond) ; `tests/app/game_sound_tests.cpp`
  (interrupteur qui agit en 30 ms, musique éteinte au lancement : aucun échantillon,
  effets éteints : aucune voix, parcours titre → réglages → interrupteur → Échap par
  `GameFlow` et `Interface`).

## Relecture qualité (T8)

Faite le 2026-12-14 par un sous-agent neuf, sur `git diff 36e23b1..HEAD` (moteur
`audio`, `app::GameSound`, événements des règles, pont web, réglages, outil, tests).

**Vérifié, sans défaut trouvé :**
- **Temps réel** : `Mixer::mix` sans allocation, verrou, fichier, exception ni attente
  (aucun appel hors arithmétique, `std::sin`/`cos` du pan une fois par bloc de 64
  trames) ; `GameSound::update`, `step`, `SoundBank::update` une fois tout chargé et
  `Output::pump` n'allouent pas non plus. Tout le code du jeu tourne sur le fil
  principal : aucune donnée partagée entre fils dans notre code, donc aucune course
  possible (TSan sans objet : les tests n'ouvrent pas de périphérique). Le seul
  partage est la file de sokol_audio, protégée par **un mutex** que le fil CoreAudio
  prend aussi, le temps d'une copie de 512 trames (voir « Risques »). Sur le web, un
  seul fil (mutex vide).
- **Signal** : départ (pan calculé dès `play`, micro-fondus des fichiers), arrêt, vol
  (8 voix de queue, 5 ms), volume, bus, pause (5 ms puis tenue), interrupteurs (30 ms),
  arrivée de la musique (20 ms) : aucun saut de gain. Pan à puissance constante
  (`√2·cos`, `√2·sin` : unité au centre, +3 dB d'un côté au bout). Limiteur à attaque
  instantanée (jamais d'écrêtage ; distorsion brève possible sur une crête, jamais sur
  la musique seule). Horloge : `n mod longueur` recalculé à chaque bloc, retour à 0
  au milieu d'un tampon, position commune en 32.32 pour toutes les pistes au
  rééchantillonnage (aucune dérive) ; loi de la spécification et durées (73 500 et
  36 750 trames) conformes, rampes depuis la valeur de l'instant, sans relance.
- **Robustesse** : sans carte son, `--mute`, catalogue absent ou invalide, fichier
  manquant ou cassé, longueur différente du catalogue : jeu muet ou son muet,
  journalisé, rien ne s'arrête. Voix pleines : priorités, refus compté. Image lente :
  file tenue plus profonde (testé par simulation). Onglet caché : contexte suspendu,
  `pump` ne mélange plus, l'horloge attend.
- **Architecture** (AGENT.md §4) : `rules`, `sim`, `world` n'incluent ni `audio` ni
  `platform` ; `engine` n'inclut rien de `game` ; le seul code web nouveau est dans
  `engine/platform/src/web/bridge.cpp` ; `app::GameSound` est le seul lien jeu → son.
- **Outil** : `just sounds` deux fois : mêmes octets (aucun fichier modifié) ; tests
  JS dans `just test`.

**Chiffres mesurés** (Mac M4, `-O3` comme `native-release`, vrais fichiers ; un
téléphone en Wasm est à compter ≈ 5 à 10 fois plus lent) :

| Mesure | 44,1 kHz | 48 kHz |
|---|---|---|
| Mélange, musique des menus seule | 0,26 ms par seconde de son | 0,38 ms |
| Course + poursuite, 4 effets, boucle de postcombustion (cas courant) | 1,26 ms | 1,65 ms |
| Fondu croisé (3 pistes) + 24 effets transposés | 5,2 ms | 6,0 ms |
| Fondu croisé + 32 effets (réserve pleine, pire cas) | 6,9 ms | 7,7 ms |

Soit ≈ 0,1 % d'un cœur dans le cas courant, < 0,8 % au pire ; estimé sur téléphone
≈ 1 % courant, 4 à 8 % au pire. **Décodage** stb_vorbis : 75 ms pour les 21 sons
(menus 32 ms, course 21 ms, poursuite 6 ms, effets 0,5 à 2,4 ms), étalé sous
budget (6 ms par image pour les menus, 2 ms ensuite) : sur téléphone ≈ 0,4 à 0,8 s
d'arrière-plan. **Mémoire des sons décodés** : **12,8 Mio** (musiques 5,05 + 5,05 +
1,68 Mio en 16 bits stéréo ; 20 effets et boucles 0,6 Mio ; `loop.engine`, 0,17 Mio,
n'est pas chargé par défaut), plus les OGG le temps du décodage (≤ 4 fichiers).
**Poids** : 913,7 Ko d'OGG (< 1 Mio). **Wasm** (WebGPU, release) : 1 494 030 octets
(545 Ko gzip) ; code identifiable du son ≈ 43 Ko non compressés (stb_vorbis ≈ 33 Ko,
module `audio` ≈ 9,4 Ko, sokol_audio < 1 Ko ; une partie est en ligne dans
`main` et n'est pas comptée), soit ≈ 3 % du fichier.

**Corrigé** (un commit chacun) :
- `cd034ab` — **mémoire d'un son prise au premier décodage**, après le contrôle de
  longueur du catalogue : un OGG valide d'une autre longueur (ou une dernière page
  trompeuse) faisait allouer jusqu'à 1 Gio dans `VorbisDecoder::open` avant le refus
  (sur le web : arrêt du jeu faute de mémoire). Tests : fichier plus long que le
  catalogue refusé sans décodage ; `SoundBank::update` sans allocation une fois tout
  chargé.
- `c25c916` — **tests « zéro allocation » étendus aux chemins chauds manquants** : le
  mélangeur à 48 kHz (rééchantillonnage), une loi de musique propre, pistes stéréo,
  voix volées ; `GameSound` mélange chaque image comme `Output::pump`, avec la vraie
  loi de la musique (avant, le test du son du jeu ne mélangeait pas).
- `165db3a` — **le son du navigateur repart à tout geste** s'il est resté suspendu :
  sokol_audio n'écoute le premier toucher qu'une fois ; si cette reprise échouait, ou
  une reprise sans geste plus tard (Safari après une interruption : appel, écran
  verrouillé), le jeu restait muet jusqu'au rechargement.
- `005582f` — **test « file loader » à réseau simulé rendu robuste** (l'échec
  intermittent noté en T3) : il lit l'heure réelle ; une mise à jour en retard de
  130 ms sous `ctest -j` suffisait à le faire échouer. Fenêtres élargies (100 ms de
  latence, 500 ms de transfert : 100 et 400 ms de marge) ; 24 lancements parallèles
  sans échec. Non lié au code de C17 (seulement à la charge des tests ajoutés).
- `f347ca0` — niveau par défaut de la musique (0,65) corrigé dans AGENT.md, la coque
  web et « Interfaces » (0,8 ou 0,5) ; commentaires de `kDeclick` (valeur par défaut,
  pas un plancher : 0 saute) et du pan (loi décrite à l'envers).

**Proposé, non fait** (par importance ; coût estimé) :
1. **Musique par décor (C24) : chargement et déchargement des pistes.** Un 30 s
   stéréo pèse 5 Mio décodé ; un décor de plus = +5 à 7 Mio si tout est chargé au
   démarrage, et `Mixer::set_clip` n'écrit un emplacement qu'une fois (aucun
   déchargement). À prévoir : `Mixer::clear_clip` (seulement quand aucune piste ni
   voix ne le lit), `SoundBank::request(id)` à la demande, et `GameSound` qui choisit
   la piste de course du décor quand x = 0 (au menu ou au crash : la spécification
   permet de changer de piste muette sans relance d'horloge) ; identifiants
   `music.race.<décor>`. `kMusicTracks = 4` suffit (menus, course, poursuite, une
   libre). ≈ une tâche de C24. **Recommandé** à la planification de C24.
2. **Le fil CoreAudio prend un mutex** (file de sokol_audio) : copie courte, risque
   d'inversion de priorité très faible, jamais entendu. Le remède est celui de l'idée
   « Son sous 30 ms » (§7 de la roadmap, file sans verrou), à ne pas refaire ici.
3. **Limiteur avec anticipation** (≈ 1 ms de retard, gain lissé) au lieu de l'attaque
   instantanée : supprimerait la brève distorsion des rares crêtes musique + effets.
   Change le son ; ≈ 2 h avec tests. Seulement si l'écoute en révèle.
4. **`u64 %` par échantillon** dans le chemin rééchantillonné de la musique
   (`whole % clip.frames`) : une division 64 bits par trame et par piste ; un
   compteur qui se replie suffirait (gain ≈ 20 % sur ce chemin, déjà < 0,2 % d'un
   cœur). ≈ 1 h. Faible priorité.
5. **Plus de 8 voix volées en 5 ms** coupent net la plus faible des voix de queue :
   seulement avec une réserve de 32 voix pleine et une rafale de 9 sons dans une même
   image ; jamais vu dans une partie. Sans suite sauf symptôme.

**Risques restants** : latence et **craquements sur téléphone** toujours à confirmer
par l'utilisateur (décision 18 : ScriptProcessorNode sur le fil de la page, tampon de
1 024 ; `?audio_buffer=2048` en secours) ; **interrupteur silencieux de l'iPhone** :
WebAudio s'y tait (comportement standard des jeux, à confirmer) ; reprise après une
interruption iOS améliorée (`165db3a`) mais non essayée sur un vrai iPhone ;
Linux (PulseAudio) jamais essayé.

## Tâches

Découpage des sous-agents : un pour T1 (fabrication des sons), un pour T2 et T3 (moteur
et événements), un pour T4 à T7 (branchement, musique, réglages), un neuf pour T8.

- [x] T1 — **Outil de sons** (`tools/audio`) : synthèse des effets et des deux musiques,
  rendu en WAV puis OGG (ffmpeg, installé), rangés dans `assets/sounds` ; une page
  « Sons » de la galerie (`just gallery`) pour écouter chacun, avec son nom et son
  usage. *(critère : la galerie joue tous les sons de la liste de l'objectif ; tests de
  l'outil ; poids total affiché, cible < 1 Mo)*
- ⏸ Pause : l'utilisateur écoute les sons et les musiques dans la galerie.
- [x] T2 — **Module `audio`** : sortie `sokol_audio` poussée depuis la boucle, mélangeur
  (voies, volume, gauche/droite, boucle, fondu), lecture OGG au chargement, sons dans le
  catalogue, déverrouillage web au premier toucher, coupure onglet caché. Commence par
  l'import des trois musiques de l'utilisateur (décision 15) ; le mélangeur porte
  l'horloge musicale commune (décision 16). *(critère :
  tests du mélangeur sans carte son, dont zéro allocation ; `just check web`)*
- [x] T3 — **Événements de jeu** : liste fixe remplie par la simulation à chaque pas ;
  tests sur des parties scriptées (chaque événement apparaît une fois, au bon pas).
  *(critère : tests ; `just check world`)*
- [x] T4 — **Effets dans le jeu** : branchement des événements aux sons, moteur continu
  qui suit la vitesse, boutons et compte à rebours ; option de lancement `--mute`.
  *(critère : tests ; native-debug sans warning ; `just check web`)*
- [x] T5 — **Musique** : menu, course et couche de poursuite selon la spécification
  (décision 16) : fondus menu ↔ course et poursuite, pause, crash, réglages. *(critère : tests des transitions)*
- [x] T6 — **Maquette de l'écran des réglages** dans la galerie (page « Interface »),
  avec les deux interrupteurs et les crédits (repris de la maquette de C13).
- ⏸ Pause : l'utilisateur joue avec le son (`just dev`, `just web` sur téléphone) et
  regarde la maquette des réglages.
- [x] T7 — **Écran des réglages dans le jeu** : bouton rond du titre, deux interrupteurs
  qui agissent tout de suite, crédits défilants, retour ; le crédit de la police et des
  modèles y figure (le pied de page web a ensuite été retiré à la demande de l'utilisateur, 2026-12-14 : les crédits sont dans le jeu). *(critère : tests)*
- [x] T8 — **Relecture qualité** par un sous-agent neuf : AGENT.md, zéro allocation par
  image, coût sur téléphone (mélange, décodage, mémoire), solidité pour d'autres décors.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- On entend la musique et chaque action listée dans l'objectif, sur ordinateur et sur
  téléphone.
- Couper la musique ou les effets dans les réglages marche tout de suite.
- Les crédits sont lisibles dans l'écran des réglages.
- Pas de craquement, pas de son qui se coupe en pleine partie, pas de saccade ajoutée.

## Risques et questions ouvertes

- **Qualité des sons synthétisés** : le style jouet peut sonner « trop électronique ».
  La pause après T1 sert à le juger avant d'écrire le moteur ; au pire, on remplace des
  fichiers par des sons libres sans toucher au code.
- **Latence sur le web** : le mode poussé ajoute un petit retard (≈ 50 ms visés) ; si
  c'est sensible sur un saut, réduire le tampon.
- **Safari / iPhone** : déverrouillage du son et mode silencieux du téléphone à vérifier
  à la pause.
- **Poids** : deux musiques en OGG ≈ 0,5 à 1 Mo ; chargées après le démarrage pour ne pas
  ralentir l'écran de chargement.

## Journal

- 2026-12-14 — Fiche écrite par le chef de projet (Brouillon), décisions 1 à 9 à valider.
- 2026-12-14 — Décisions 1 à 9 validées par l'utilisateur telles quelles ; statut Planifié.
- 2026-12-14 — Statut En cours : T1 (outil de sons) commencée par un sous-agent.
- 2026-12-14 — **T1 faite** (sous-agent). `tools/audio` : synthèse façon sfxr
  (`synth.mjs` : voix en données, filtres à variables d'état, aléa à graine), petit
  séquenceur (`sequencer.mjs`, `songs.mjs` : deux musiques inventées, la partie en la
  mineur à 128 bpm, les menus en do majeur à 90 bpm), liste `sounds.mjs`, `just sounds`
  (`build-sounds.mjs`) ; 18 fichiers dans `assets/sounds`, 712 Ko ; page « Sons » de la
  galerie (`/sons.html`, liens depuis les autres pages) : usage, durée, poids, lecture,
  boucle et « Couture », file de pièces, curseur de vitesse du moteur, volume prévu.
  `just sounds` deux fois : mêmes octets ; `just check` passe. Décisions 10 à 14
  ajoutées, à confirmer. **Pièges** : le ffmpeg installé n'a pas libvorbis (décision 10) ;
  sox met un numéro de flux au hasard et un commentaire « Processed by SoX » sans `-R` et
  `--comment ""` ; une boucle n'est sans couture que si chaque hauteur fait un nombre
  entier de cycles et que le bruit se répète avec elle (`renderSteadyLoop`) ; pour la
  musique, la queue (déclins, échos) est repliée sur le début, l'écho calculé en cercle.
  Les niveaux des pistes ont été réglés à la mesure (RMS), pas à l'oreille : à juger.
  **Reste** : ⏸ l'utilisateur écoute (`just gallery`, page « Sons ») ; puis T2. Pour T2 :
  ajouter `".ogg"` aux types de `web/vite.config.ts` (servi pour l'instant en
  `application/octet-stream`, sans gêne pour `fetch`) ; reprendre `volume` et
  `COIN_STEPS` de `sounds.mjs`.
- 2026-12-14 — Écoute de l'utilisateur (pause après T1). **Effets validés.** **Musiques
  non retenues** (« pas adaptées au jeu ») : l'utilisateur prépare les siennes et les
  enverra ; elles remplaceront `music.race` et `music.menu` (simple fichier, cf.
  décision 2). **Moteur** : trop présent ; soit abandonné, soit gardé très léger
  (décision à prendre en T4). Fichiers générés laissés en place en attendant (pas de
  suppression sans accord). T2 attend la réception des musiques.
- 2026-12-14 — L'utilisateur fournit ses musiques (3 WAV, mashups Bad Piggies / Subway
  Surfers) et une spécification de musique interactive : décisions 15 à 17. Le chef de
  projet a signalé les droits ; l'utilisateur les garde comme définitives, dans git.
- 2026-12-14 — **Import des musiques** (début de T2, sous-agent). WAV copiés dans
  `assets-src/audio/` (provenance : `README.md`) ; `just sounds` les encode sans gain
  (qualité 2) et vérifie après décodage longueur exacte, couture et niveau (écarts
  mesurés : -0,02 à -0,06 dB) ; `songs.mjs` retiré (historique git), séquenceur gardé ;
  catalogue du jeu `assets/sounds.json` écrit par l'outil ; page « Sons » : trois
  musiques et « course + poursuite, en phase » (bascule de la couche sur deux temps).
  Poids : **888 Ko** (< 1 Mio, aucun dépassement, qualité inchangée).
- 2026-12-14 — **T2 faite** (sous-agent). Module `engine/audio` : `Output` (sokol_audio
  poussé, file remplie selon la durée de l'image), `Mixer` (voies à vol par priorité,
  bus Musique / Effets, horloge musicale en trames de 44,1 kHz, contrôles et loi des
  gains, pause qui fige tout, limiteur, rééchantillonnage Hermite à virgule fixe),
  `Ramp`, `VorbisDecoder` (par tranches, longueur exacte vérifiée), `SoundCatalog`
  (`assets/sounds.json`), `SoundBank` (effets d'abord, décodage sous 2 ms par image) ;
  stb_vorbis et sokol_audio ajoutés aux dépendances ; l'app ouvre la sortie, crée
  mélangeur et banque, pompe à chaque image ; `--mute` / `?mute` ; `.ogg` servi en
  `audio/ogg` par la coque. Décisions 18 à 23 à confirmer. Vérifié : `just test`,
  `just lint-changed` (0 avertissement), `just build`, `just check web`. **Non vérifié** :
  l'écoute réelle (aucun son n'est encore joué ; ni lancement du jeu ni navigateur, règle
  du projet) ; à écouter à la pause après T6. **Pièges** : sokol_audio lit la file par
  blocs du tampon du périphérique et joue du silence s'il manque une seule trame : la
  file doit toujours garder un tampon entier plus la marge (`Output::pump`) ;
  sokol_audio relance le contexte web sur tout changement d'état, y compris la
  suspension voulue quand l'onglet se cache (contourné dans `bridge.cpp`) ;
  `stb_vorbis_stream_length_in_samples` donne la longueur exacte (granulepos de la
  dernière page) et stb_vorbis rend exactement 1 323 000 / 441 000 trames. **Pour T4 /
  T5** : jouer par `SoundBank::find(asset_id("sfx.coin"))` puis `Mixer::play` (le volume
  prévu est dans `SoundCatalog::entry(id).volume`, la montée des pièces dans
  `coin_steps()`) ; donner au moteur une priorité haute ; les musiques arrivent après les
  effets (`state(id) == Ready` avant `set_music_track`) ; poser les trois pistes une fois
  pour toutes, la loi de la spécification et ne plus jouer que sur x et j ; mettre en
  pause le mélangeur (`set_paused`) pendant le chargement et la pause du jeu si on veut
  figer la musique, ou baisser le bus (décision « elle baisse en pause »).
- 2026-12-14 — **T3 faite** (sous-agent). `rules::Events` remplie par `rules::Game` à
  chaque pas (gestes exécutés lus dans `sim::State::moves`), `rules::jets_present`,
  rang des pièces dans leur file (`CoinRules::row_gap`, `GameState::coin_rank`).
  Décisions 24 à 26 à confirmer. Vérifié : `just test`, native-debug sans warning,
  `just lint-changed`, `just world-check --pairs 0`, `just check world`. **Pour T4** :
  après chaque `game.step()` de la boucle fixe, parcourir `game.events().view()`
  (plusieurs pas par image possibles : jouer chaque pas, pas seulement le dernier) ;
  pan = `(event.x - plane.x)` ramené à [-1, 1] par l'écart des couloirs (attention : +x
  est à gauche) ; hauteur des pièces = `coin_steps()[min(rank, size - 1)]`. Ne rien
  jouer pendant `TimeControl` en arrêt (aucun pas, aucun événement). **Pour T5** : `j`
  cible = `jets_present(game.state())` (1 ou 0), rampe de deux temps dans le mélangeur.
  **Piège** : un test de `file loader` (réseau simulé) a échoué une fois dans
  `just test` puis passé à chaque relance (non lié à T3, à surveiller).
- 2026-12-14 — T2 et T3 vérifiées par le chef de projet (commits, `just test`, 888 Ko de
  sons). Décisions 10 à 14 et 18 à 26 validées par l'utilisateur ; la latence (60 ms
  natif, 110 ms web) est jugée haute pour les effets : à réduire en T4 (cibles
  ci-dessus). Suite : un sous-agent neuf pour T4 à T6, arrêt à la pause.
- 2026-12-14 — **T4, T5 et T6 faites** (sous-agent). **T4** : `app::GameSound`, la
  couche « app → audio » (événements de chaque pas, clics des menus, compte à rebours,
  moteur) ; tout `app/` sauf `main.cpp` devient la bibliothèque `g2t_app` pour la
  tester sans carte son (`tests/app/`) ; latence revue (décision 18 : 37,7 ms de file
  en natif, 49 ms sur le web à 60 i/s, contre 65 et 88 ms ; `audio::QueueFill`, testé
  par simulation du périphérique) ; options `--engine=` / `?engine=` et
  `--audio-buffer=` / `?audio_buffer=` ; `--mute` vérifié. **T5** : la musique
  interactive (loi de la spécification, x sur une mesure, j sur deux temps, pistes
  posées une fois, pause et crash qui baissent le bus sans arrêter l'horloge, retour
  aux menus au crash). **T6** : maquette des réglages (deux interrupteurs, crédits avec
  les musiques et leur provenance, « Retour »), regardée en portrait, paysage et petit
  téléphone par des captures de l'agent. Décisions 27 à 35 à confirmer. Vérifié :
  `just test`, `just lint-changed` (0 avertissement), `just check web` (T4, T5),
  `just check` (T6). **Non vérifié** : l'écoute (règle du projet : ni `just dev` ni
  `just web`) ; à faire à la pause. **Reste** : ⏸ l'utilisateur joue avec le son et
  regarde la maquette ; puis T7 (écran des réglages dans le jeu, mémorisation ; porter
  `SETTINGS_LOOK` dans la charte), T8. **Pièges** : `sapp_frame_duration()` est une
  moyenne lissée, elle efface les images lentes : la file audio suit l'intervalle
  mesuré par l'app ; une rampe de `audio::Ramp` dure toujours sa durée entière, même
  partie du milieu (un retour au menu à mi-fondu reprend une mesure entière) ; le
  ScriptProcessorNode du web tourne sur le fil de la page, le tampon de 1 024 est à
  écouter sur téléphone (`?audio_buffer=2048` sinon) ; pendant le premier geste
  attendu par le navigateur, le mélangeur ne tourne pas : les ordres (rampes) restent
  en attente et partent avec le son.
- 2026-12-14 — **Retours d'écoute de l'utilisateur** (sous-agent, avant T7). **Moteur
  retiré** (décision 27 : 0 par défaut, `loop.engine` plus chargé, fichier gardé,
  `--engine=0.1` pour un essai). **Musique plus forte** (décision 36) : bus Musique de
  0,5 à 0,8, soit de -6,0 à -1,9 dB (+4,1 dB) ; course à -13 dBFS, au niveau des
  effets les plus forts, crêtes à -2,8 dBFS sans travail du limiteur sur la musique
  seule (testé sur les vrais fichiers) ; pause à 30 % ; `--music=` / `?music=` pour
  comparer. **Musique des menus tout de suite** (décision 37) : chargée et décodée
  avant tout le reste, elle part seule ; 18ᵉ image au lieu de la 122ᵉ en
  `native-debug`. Vérifié : `just test`, `just lint-changed`, `just check web`.
  **Non vérifié** : l'écoute. **Piège** : un `SoundBank` télécharge en parallèle ;
  les fichiers sont décodés dans l'ordre de chargement voulu, pas dans leur ordre
  d'arrivée.
- 2026-12-14 — **Refonte des 15 bruitages**. La pièce passe de 342 à 120 ms
  pour mieux distinguer les prises successives. La gamme de huit notes, les volumes,
  les musiques et la boucle du moteur restent inchangés. Deux générations ciblées
  donnent les mêmes OGG et le même catalogue. L'écoute en jeu reste à faire.
- 2026-12-14 — Réécoute de l'utilisateur : musique « un peu moins forte ». Bus Musique
  0,8 → 0,65 (-1,8 dB), par le chef de projet (décision 36).
- 2026-12-14 — **Pièces**. Après écoute de la référence, la montée se fait dans
  chaque prise. Volume ramené de 0,5 à 0,42 pour adoucir les aigus. Deux générations
  ciblées identiques. Reste à juger le niveau à l'écoute en jeu.
- 2026-12-14 — **Postcombustion et super saut** (sous-agent, avant T7 ; demande de
  l'utilisateur). Deux sons faits dans `tools/audio` : `loop.afterburner` (boucle de
  3 s, réacteur dorsal, décision 39) et `sfx.super-jump` (ressort qui rebondit,
  décision 38), dans le catalogue et la page « Sons » de la galerie (curseur de hauteur
  pour les boucles synthétisées) ; 21 sons, 913,7 Ko. En jeu : la boucle suit
  `sim::Flight::soar` de l'allumage à l'atterrissage (coupée en pause, au crash, aux
  menus) ; `rules::Event::boosted` choisit le son du saut. Vérifié : `just test`,
  `just lint-changed`, `just sounds` deux fois (mêmes octets), `just check web`.
  **Non vérifié** : l'écoute. Pour l'essayer vite : `just dev --bonus=afterburner` ou
  `--bonus=super-jump` (`?bonus=` sur le web), chaque partie part avec le bonus.
- 2026-12-14 — **Pause après T6 validée par l'utilisateur** (« go pour T7 ») : il a
  joué avec le son et regardé la maquette des réglages. Décisions 27 à 39 validées.
  **Restent à confirmer** à la validation finale : la latence sur téléphone et les
  craquements possibles sur le web avec le tampon de 1 024 trames (décision 18).
- 2026-12-14 — **Mémorisation des réglages reportée à C14** par l'utilisateur (« pour
  revoir le stockage de manière propre et réfléchie ») : décision 3 revue, T7 et les
  critères de fin sans elle. Un stockage clé-valeur commencé pour T7 a été abandonné
  sans être committé.
- 2026-12-14 — **T7 faite** (sous-agent), sans la mémorisation (C14). Écran
  « Réglages » ouvert par le bouton rond du titre : deux interrupteurs qui agissent tout
  de suite (micro-rampe de 30 ms sur le bus ; la poursuite suit la musique, la boucle
  de postcombustion les effets), crédits qui défilent (dont les musiques et leur
  provenance), Retour (bouton, Échap, Espace, Entrée), clic des boutons comme ailleurs.
  Charte : `MENU_STYLE.settings` / `kMenuStyle.settings`, lue aussi par la maquette.
  Le défilement des « Nouveautés » devient `view::ListScroll`, partagé. Valeurs de
  départ prêtes pour C14 (`Interface::set_switches`, `GameSoundSettings::music_on` /
  `effects_on`). Vérifié : `just test`, native-debug sans warning, `just lint-changed`,
  `just check web`. **Non vérifié** : l'écran en jeu (règle : ni `just dev` ni
  `just web`) ; à regarder par l'utilisateur.
- 2026-12-14 — **T8 faite** (sous-agent neuf, relecture qualité) : voir « Relecture
  qualité (T8) ». Cinq commits (mémoire d'un son prise après le contrôle du catalogue,
  tests « zéro allocation » étendus au rééchantillonnage et au mélange de chaque
  image, reprise du son du navigateur à tout geste, test « file loader » robuste,
  niveau 0,65 et commentaires corrigés). Mesures : mélange 1,3 ms par seconde de son
  dans le cas courant, 7 ms au pire (Mac M4, `-O3`) ; décodage 75 ms ; 12,8 Mio de
  sons décodés ; ≈ 43 Ko de code son dans le Wasm. Propositions classées (la
  principale : charger et décharger les musiques par décor pour C24). Vérifié :
  `just test`, `just lint-changed`, `just build`, `just check web` (lint complet :
  0 avertissement), `just sounds` deux fois (mêmes octets). **Reste** : ⏸ validation
  finale par l'utilisateur (latence et craquements sur téléphone).
- 2026-12-14 — **Validation finale par l'utilisateur : C17 terminé (version 0.20.0).**
  Latence et téléphone jugés bons (décision 18 confirmée). Smoke non lancé, à la demande
  de l'utilisateur. Proposition 1 de T8 (charger/décharger les musiques par décor)
  reportée dans la description de C24 ; propositions 2 à 5 non retenues tant qu'on
  n'entend pas de problème. Mémorisation des réglages : C14.
