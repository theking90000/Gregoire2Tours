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

## Interfaces

À remplir au fil des tâches.

## Tâches

Découpage des sous-agents : un pour T1 (fabrication des sons), un pour T2 et T3 (moteur
et événements), un pour T4 à T7 (branchement, musique, réglages), un neuf pour T8.

- [ ] T1 — **Outil de sons** (`tools/audio`) : synthèse des effets et des deux musiques,
  rendu en WAV puis OGG (ffmpeg, installé), rangés dans `assets/sounds` ; une page
  « Sons » de la galerie (`just gallery`) pour écouter chacun, avec son nom et son
  usage. *(critère : la galerie joue tous les sons de la liste de l'objectif ; tests de
  l'outil ; poids total affiché, cible < 1 Mo)*
- ⏸ Pause : l'utilisateur écoute les sons et les musiques dans la galerie.
- [ ] T2 — **Module `audio`** : sortie `sokol_audio` poussée depuis la boucle, mélangeur
  (voies, volume, gauche/droite, boucle, fondu), lecture OGG au chargement, sons dans le
  catalogue, déverrouillage web au premier toucher, coupure onglet caché. *(critère :
  tests du mélangeur sans carte son, dont zéro allocation ; `just check web`)*
- [ ] T3 — **Événements de jeu** : liste fixe remplie par la simulation à chaque pas ;
  tests sur des parties scriptées (chaque événement apparaît une fois, au bon pas).
  *(critère : tests ; `just check world`)*
- [ ] T4 — **Effets dans le jeu** : branchement des événements aux sons, moteur continu
  qui suit la vitesse, boutons et compte à rebours ; option de lancement `--mute`.
  *(critère : tests ; native-debug sans warning ; `just check web`)*
- [ ] T5 — **Musique** : boucle des menus et de la partie, fondus aux passages, baisse
  en pause, arrêt au crash. *(critère : tests des transitions)*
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
