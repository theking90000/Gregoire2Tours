# Intégrer la musique interactive dans Grégoire2Tours

Travaille dans /Users/floppa/Code/personnal/Gregoire2Tours. Lis AGENT.md, docs/ROADMAP.md, docs/chantiers/C17-audio.md et le code actuel avant de modifier le dépôt. Implémente l’intégration en respectant les conventions du projet et l’avancement réel de C17. Limite les modifications à la musique et aux branchements nécessaires. Ne fais ni commit, ni publication.

## Sources

Copie ces trois WAV PCM 16 bits stéréo à 44 100 Hz depuis /Users/floppa/Documents/Codex/2026-12-14/new-chat/outputs/G2T-Audio/ vers un emplacement de sources du dépôt, par exemple assets-src/audio/. Le jeu et les outils doivent fonctionner sans chemin personnel. Si besoin, les mêmes fichiers sont dans /Users/floppa/Documents/Codex/2026-12-14/new-chat/outputs/G2T-Audio.zip.

- Menu.wav → music.menu → assets/sounds/music-menu.ogg, 30 s.
- Backbeat.wav → music.race → assets/sounds/music-race.ogg, 30 s.
- Jet-Chase.wav → music.jet-chase → assets/sounds/music-jet-chase.ogg, 10 s. C’est une couche musicale supplémentaire pendant la poursuite. Conserve les effets ponctuels d’arrivée et de départ des jets.

Ces fichiers remplacent les anciennes compositions menu et course de C17 et ajoutent la couche de poursuite. Ils ont priorité sur les anciens tempos et durées. Adapte le catalogue et la génération dans tools/audio pour que « just sounds » régénère les OGG depuis ces sources sans les écraser avec les anciennes compositions. Garde la génération des effets. Conserve les niveaux relatifs des WAV, y compris le niveau plus faible de Jet-Chase. Si la chaîne normalise chaque piste, compense exactement ce gain dans le mixage. Vérifie le poids du lot face au budget C17 de 1 Mio et signale tout dépassement. Préserve la provenance des extraits de Bad Piggies et Subway Surfers dans les notes du projet. Les droits de diffusion restent à vérifier.

## Horloge musicale et boucles

Les trois pistes ont le même départ musical, à 144 BPM en 4/4. Utilise une seule horloge audio pour toutes les pistes. À 44 100 Hz, une mesure vaut exactement 73 500 trames stéréo. Un temps vaut 18 375 trames. Compte en trames, pas en valeurs individuelles gauche et droite.

- Menu et Backbeat font 18 mesures, soit 1 323 000 trames chacun.
- Jet-Chase fait 6 mesures, soit 441 000 trames. Elle tourne trois fois par tour de Backbeat.
- Pour chaque trame de sortie à la position musicale n, lis Menu et Backbeat à n modulo 1 323 000 et Jet-Chase à n modulo 441 000. Avance n une seule fois par trame, même si certaines pistes sont muettes. Si la sortie a une autre fréquence, conserve une phase commune à précision suffisante.
- Décode avant lecture. Aucune allocation, opération disque ou attente dans le callback audio. Respecte les bornes [0, longueur[ même si une boucle se termine au milieu d’un tampon. Les raccords sont déjà composés. Aucun silence, fondu de fin de fichier ou chevauchement à ajouter. Aucun redémarrage lors d’un changement d’écran, d’un retry ou du début d’une poursuite.
- Gère le premier geste utilisateur sur le Web, la perte de focus, la pause, le crash et les réglages selon C17. En cas de suspension audio, suspends ou reprends toutes les pistes ensemble. Le réglage musique inclut la poursuite.

## Transitions

Au titre, seul Menu est audible. Au lancement d’une partie, commence immédiatement un fondu croisé sur une mesure (1,667 s). Inverse-le au retour au menu. Fais varier le niveau de poursuite sur deux temps (36 750 trames, soit 0,833 s) selon l’état réel des jets. Ne retarde pas les contrôles du jeu. Calcule les rampes dans le domaine audio, indépendamment du framerate.

Utilise deux paramètres continus entre 0 et 1. Le paramètre x va de menu à course et j va de course normale à poursuite. Pour chaque changement, repars de la valeur instantanée, sans sauter à une extrémité. Un événement répété avec la même cible ne doit pas relancer la rampe. Ramène j à zéro en quittant la course.

    course = sin(pi * x / 2)
    gainMenu = cos(pi * x / 2)
    gainBackbeat = course * (1 - 0.28 * j)
    gainJet = course * j

Applique ensuite le gain musical commun une seule fois, en gardant de la marge pour les effets. Ces coefficients sont des gains linéaires. À pleine poursuite, Backbeat reste à 72 % et Jet-Chase passe à 100 % de son niveau source.

## Vérification

Vérifie les longueurs et les raccords après décodage Vorbis. Contrôle les passages à 10, 20 et 30 secondes, plusieurs tours sans dérive, les changements rapides, le retour au menu en pleine poursuite, le mute et la reprise. Vérifie que le jeu démarre même si l’audio est indisponible. Mets à jour les références obsolètes et les tests ciblés pertinents. Indique les fichiers modifiés, le poids des assets et les vérifications réellement effectuées sur natif et Web, avec les éventuels points bloqués.
