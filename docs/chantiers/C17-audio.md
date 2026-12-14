# C17 — Audio

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J3 | C05 (pilotage), C06 (règles), C10 (jets), C11 (pièces), C13 (menus, place du bouton réglages), C25 (bonus) |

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
  musique et les effets, et montre les **crédits** ; ces choix sont gardés d'une
  partie à l'autre ;
- tout marche pareil sur ordinateur et dans le navigateur (téléphone compris) : le son
  démarre au premier toucher et se coupe quand on quitte l'onglet.

## Périmètre

**Dans le périmètre :**
- un outil qui **fabrique les sons et les musiques** (synthèse, style « jouet »), avec
  une page de la galerie pour les écouter ;
- le module `audio` du moteur : sortie du son, mélange, lecture des fichiers ;
- les **événements de jeu** (ce qui vient de se passer à chaque pas) que le son écoute ;
- les effets et la musique branchés dans le jeu et les menus ;
- l'écran des réglages (musique, effets) et des crédits, avec sa maquette ;
- la mémorisation de ces deux réglages sur l'appareil.

**Hors périmètre** (et chantier qui s'en charge) :
- une musique et une ambiance par décor (C24, quand d'autres biomes existeront) ;
- la sauvegarde de la progression : record, pièces (C14 ; il reprendra le petit
  stockage des réglages) ;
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
   curseurs de volume : plus simples au doigt et sur petit écran. Gardés sur l'appareil
   (fichier en natif, stockage local du navigateur sur le web), par un petit stockage
   clé-valeur que C14 réutilisera.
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
   répété ne lasse pas ; les pièces d'une même file montent d'une note à chaque prise.
8. **Navigateur** : le son ne peut démarrer qu'après un premier toucher ou clic (règle
   des navigateurs) : c'est le toucher qui lance la partie ou ouvre un menu. Son coupé
   quand l'onglet est caché ou l'app en arrière-plan, et pendant le chargement.
9. **Les sons sont des assets** comme les modèles : listés dans le catalogue, les
   indispensables (interface) chargés au démarrage, la musique ensuite en arrière-plan.

Choix faits pendant T1 (2026-12-14), **à confirmer par l'utilisateur** à la pause :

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
12. **Une seule pièce, transposée par le jeu** (plutôt qu'une gamme de fichiers) : le
    mélangeur saura changer la hauteur (décision 7) ; les pièces d'une file montent sur
    une gamme majeure (`COIN_STEPS` : 0, 2, 4, 5, 7, 9, 11, 12 demi-tons, puis restent en
    haut). La page « Sons » joue cette file.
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

## Interfaces

### Sons (T1)

- **Fichiers** : `assets/sounds/<id avec « - »>.ogg` (`sfx.coin` → `sfx-coin.ogg`), OGG
  Vorbis 44,1 kHz, effets et moteur en mono, musiques en stéréo ; crête à -1 dBFS ;
  effets avec micro-fondus (2 ms au début, 8 ms à la fin) ; boucles sans couture
  (le dernier échantillon mène au premier ; vérifié aussi après décodage de l'OGG).
  Poids total : **888 Ko** (cible < 1 Mio ; musiques en qualité Vorbis 2 : 299 + 344 +
  104 Ko).
- **Musiques** (décision 15) : sources `assets-src/audio/*.wav` (provenance et droits :
  `assets-src/audio/README.md`), encodées telles quelles (aucun gain : niveaux relatifs
  gardés, écart de niveau vérifié < 0,25 dB après décodage). Longueur **exacte** en
  trames vérifiée après décodage Vorbis par `just sounds` (sox / libvorbisfile) :
  1 323 000, 1 323 000 et 441 000 trames. Les trois musiques ont le même volume prévu
  (celui du bus musique, appliqué une fois).
- **Catalogue du jeu** : `assets/sounds.json`, écrit par `just sounds` (jamais à la
  main) : `version`, `sampleRate`, `coinSteps`, et par son `id`, `file` (relatif à
  `assets/`), `kind` (`effect`, `loop`, `music`), `volume`, `channels`, `frames` (ceux
  de l'OGG), `essential` (effets et moteur ; les musiques après).
- **Liste** (`tools/audio/sounds.mjs`, `SOUNDS` : `id`, `usage`, `kind`, `volume`) :

  | Identifiant | Usage | Durée | Volume prévu |
  |---|---|---|---|
  | `sfx.lane` | changement de couloir (souffle) | 0,28 s | 0,55 |
  | `sfx.jump` | saut | 0,20 s | 0,6 |
  | `sfx.duck` | baissé | 0,23 s | 0,55 |
  | `sfx.coin` | pièce (transposée par le jeu, `COIN_STEPS`, `coinPitch(i)`) | 0,34 s | 0,5 |
  | `sfx.bump` | heurt sans crash | 0,22 s | 0,75 |
  | `sfx.crash` | crash, explosion | 1,37 s | 0,9 |
  | `sfx.powerup` | bonus pris | 0,45 s | 0,6 |
  | `sfx.powerup-end` | fin d'un bonus | 0,40 s | 0,5 |
  | `sfx.shield-break` | bouclier cassé | 0,37 s | 0,7 |
  | `sfx.afterburner` | postcombustion lancée | 0,98 s | 0,75 |
  | `sfx.jets-arrive` | les jets arrivent | 1,12 s | 0,65 |
  | `sfx.jets-leave` | les jets décrochent | 1,13 s | 0,6 |
  | `sfx.button` | bouton de l'interface | 0,07 s | 0,45 |
  | `sfx.count` | compte à rebours : 3, 2, 1 | 0,19 s | 0,5 |
  | `sfx.go` | compte à rebours : « Go ! » | 0,48 s | 0,55 |
  | `loop.engine` | moteur, boucle de 2 s ; hauteur 1 = croisière, le jeu la change avec la vitesse | 2,00 s | 0,35 |
  | `music.menu` | musique des menus (`Menu.wav`, 18 mesures à 144 bpm) | 30,00 s | 0,5 |
  | `music.race` | musique de la partie (`Backbeat.wav`, 18 mesures) | 30,00 s | 0,5 |
  | `music.jet-chase` | couche de poursuite (`Jet-Chase.wav`, 6 mesures) | 10,00 s | 0,5 |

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

## Tâches

Découpage des sous-agents : un pour T1 (fabrication des sons), un pour T2 et T3 (moteur
et événements), un pour T4 à T7 (branchement, musique, réglages), un neuf pour T8.

- [x] T1 — **Outil de sons** (`tools/audio`) : synthèse des effets et des deux musiques,
  rendu en WAV puis OGG (ffmpeg, installé), rangés dans `assets/sounds` ; une page
  « Sons » de la galerie (`just gallery`) pour écouter chacun, avec son nom et son
  usage. *(critère : la galerie joue tous les sons de la liste de l'objectif ; tests de
  l'outil ; poids total affiché, cible < 1 Mo)*
- ⏸ Pause : l'utilisateur écoute les sons et les musiques dans la galerie.
- [ ] T2 — **Module `audio`** : sortie `sokol_audio` poussée depuis la boucle, mélangeur
  (voies, volume, gauche/droite, boucle, fondu), lecture OGG au chargement, sons dans le
  catalogue, déverrouillage web au premier toucher, coupure onglet caché. Commence par
  l'import des trois musiques de l'utilisateur (décision 15) ; le mélangeur porte
  l'horloge musicale commune (décision 16). *(critère :
  tests du mélangeur sans carte son, dont zéro allocation ; `just check web`)*
- [ ] T3 — **Événements de jeu** : liste fixe remplie par la simulation à chaque pas ;
  tests sur des parties scriptées (chaque événement apparaît une fois, au bon pas).
  *(critère : tests ; `just check world`)*
- [ ] T4 — **Effets dans le jeu** : branchement des événements aux sons, moteur continu
  qui suit la vitesse, boutons et compte à rebours ; option de lancement `--mute`.
  *(critère : tests ; native-debug sans warning ; `just check web`)*
- [ ] T5 — **Musique** : menu, course et couche de poursuite selon la spécification
  (décision 16) : fondus menu ↔ course et poursuite, pause, crash, réglages. *(critère : tests des transitions)*
- [ ] T6 — **Maquette de l'écran des réglages** dans la galerie (page « Interface »),
  avec les deux interrupteurs et les crédits (repris de la maquette de C13).
- ⏸ Pause : l'utilisateur joue avec le son (`just dev`, `just web` sur téléphone) et
  regarde la maquette des réglages.
- [ ] T7 — **Écran des réglages dans le jeu** : bouton rond du titre, deux interrupteurs,
  crédits défilants, retour ; réglages gardés sur l'appareil ; le crédit de la police et
  des modèles y figure (le pied de page web reste). *(critère : tests ; réglages
  retrouvés après relance)*
- [ ] T8 — **Relecture qualité** par un sous-agent neuf : AGENT.md, zéro allocation par
  image, coût sur téléphone (mélange, décodage, mémoire), solidité pour d'autres décors.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- On entend la musique et chaque action listée dans l'objectif, sur ordinateur et sur
  téléphone.
- Couper la musique ou les effets dans les réglages marche tout de suite et tient après
  avoir relancé le jeu.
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
