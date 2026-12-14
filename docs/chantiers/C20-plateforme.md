# C20 — Plateforme et performance

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | J4 | C13 (pause), C17 (son), C19 (compteur `?perf`), C21 (bord à bord) |

## Objectif

Donner au jeu des **fondations solides** sur chaque appareil, avant la progression (C14).
Quand le chantier est fini :

- le jeu sait **garder des données sur l'appareil**, de façon sûre. Une coupure, un
  plantage ou un fichier abîmé ne font jamais perdre la sauvegarde ni planter le jeu.
  Le format est versionné, pour que le contenu puisse évoluer sans rien casser, et il
  est **prêt pour une future synchronisation en ligne**, sans en contenir une ligne :
  le jeu reste **100 % local** ;
- quitter l'onglet ou l'app met le jeu en pause, coupe le son et met la sauvegarde à
  l'abri, sur ordinateur comme sur téléphone ;
- on **connaît le coût du jeu** sur téléphone, avec un budget chiffré et un moyen de le
  mesurer, et la baisse vers 54 images/s est expliquée ;
- le jeu **s'adapte à l'appareil** : un profil de qualité (bas, moyen, haut) est choisi
  au démarrage et baissé tout seul si l'appareil peine ;
- le **jeu installé sur l'écran d'accueil de l'iPhone** s'affiche proprement ;
- la version web se télécharge plus vite, et la barre de chargement compte tout ;
- le son réagit plus vite (fil dédié au son, idée notée pendant C17).

## Périmètre

**Dans le périmètre :**
- **stockage sur l'appareil** (`platform`) : fichier dans le dossier de données de
  l'utilisateur en natif, stockage du navigateur sur le web, stockage en mémoire pour les
  tests et en secours ;
- **sauvegarde** (nouveau module `engine/save`) : document versionné, contrôle
  d'intégrité, copie de secours, migrations d'un format à l'autre, métadonnées prêtes
  pour la synchronisation ;
- **cycle de vie de l'app** : arrière-plan, premier plan, fermeture ; pause, son et
  sauvegarde branchés dessus ;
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
- **ce qu'on sauvegarde** (record, pièces, missions, réglages Musique et Effets) : C14,
  qui sera le premier client de la sauvegarde ;
- **compte, serveur, synchronisation en ligne, classement** : chantiers **C26 à C29**,
  plus tard (jalon J6). C20 prépare seulement le format ;
- **choix du profil de qualité dans l'écran des réglages** : à décider après la mesure
  (question 12) ; par défaut, réglage automatique seul ;
- les vibrations du téléphone : idée en §7 (l'iPhone ne les permet pas depuis le web) ;
- les paquets natifs (signature, archive par système) : idée en §7 ;
- les niveaux de détail des modèles : idée en §7, à reprendre si la mesure le demande.

## Décisions de conception

À valider par l'utilisateur (recommandation du chef de projet entre parenthèses).
Les décisions 18 et 19 ont été ajoutées après discussion avec l'utilisateur.

### Stockage et sauvegarde

1. **Deux étages** (recommandé) : `platform::Storage` range des **blocs d'octets
   nommés**, sans rien savoir de leur contenu ; le module **`engine/save`** en fait des
   **documents versionnés** (lecture, écriture, intégrité, secours, migrations). C14
   décrit le contenu (record, pièces…) et ne touche jamais aux fichiers. Chaque étage
   se teste seul ; un autre jeu ou un autre contenu réutiliserait les deux tels quels.
2. **Où, en natif** : le dossier de données prévu par le système (macOS :
   `~/Library/Application Support/Gregoire2Tours/`, Linux : `$XDG_DATA_HOME`,
   Windows : `%APPDATA%`), jamais dans le dépôt. Options de lancement : `--save-dir=`
   (un autre dossier) et `--save=memory` (rien n'est écrit), pour essayer sans toucher
   à sa vraie sauvegarde.
3. **Où, sur le web : `localStorage`** (recommandé) plutôt qu'IndexedDB. Il est simple,
   immédiat (pas d'attente) et largement assez grand pour quelques kilo-octets. Le jeu
   demande au navigateur de **garder** ses données (`navigator.storage.persist()`). Si
   le stockage est refusé (navigation privée, quota), le jeu tourne avec un stockage en
   mémoire et le signale dans le journal, sans planter.
4. **Écriture sûre** : en natif, on écrit un fichier temporaire, on le force sur le
   disque, puis on le renomme à la place de l'ancien (une coupure laisse l'ancien
   intact). Sur le web, l'équivalent avec deux emplacements. Dans les deux cas, la
   **dernière version saine est gardée en secours**.
5. **Intégrité** : chaque document porte son **numéro de format** et une **somme de
   contrôle**. Un document abîmé → on prend le secours ; le secours aussi → valeurs par
   défaut. Le document abîmé est mis de côté (pour comprendre), jamais écrasé en
   silence. Jamais de plantage.
6. **Format lisible : JSON** (yyjson, déjà utilisé par le projet), petit et facile à
   inspecter ou à réparer à la main. Une option `--save-dump` affiche la sauvegarde
   dans le journal.
7. **Migrations** : chaque changement de format a sa petite fonction « version N →
   version N+1 », testée sur une **sauvegarde exemple de chaque version** gardée dans
   `tests/data`. Une sauvegarde d'une version **plus récente** que le jeu (retour à
   une ancienne version) est lue si possible mais **jamais réécrite**, pour ne rien
   perdre.
8. **Quand écrire** : seulement à des moments calmes et utiles (fin de partie,
   changement de réglage, achat), regroupés (au plus une écriture toutes les quelques
   secondes), et **immédiatement quand l'app passe en arrière-plan**. Jamais à chaque
   image. Écriture sur le fil principal, car le document est petit ; coût mesuré, et
   on passe à un fil à part seulement s'il dépasse 2 ms.
9. **Prêt pour la synchronisation, sans réseau, et sans en faire trop** : le jeu reste
   un jeu, pas un système distribué. Sur l'appareil, on écrit toujours **le document
   entier d'un coup**. Chaque champ du profil est simplement rangé de façon
   **fusionnable**, avec l'une de quatre règles : le **plus grand** (records), la
   **réunion** (objets débloqués, missions accomplies), un **compteur par appareil**
   dont on fait la somme (statistiques, pièces gagnées et dépensées), le **plus
   récent** (avion choisi). Une petite fonction « fusionner deux profils » et quelques
   tests suffisent ; pas de bibliothèque de CRDT. Chaque sauvegarde porte un
   **identifiant d'appareil** tiré au hasard (que C26 remplacera par la clé de
   l'appareil), un compteur de révisions et une date. Les cas difficiles (pièces
   dépensées deux fois sur deux appareils hors ligne) sont laissés à C28. Aucun code
   réseau, aucun compte, aucune donnée envoyée.
10. **Règle « 100 % local »** : écrite dans les décisions validées de la roadmap (§3)
    et dans AGENT.md : aucun appel réseau autre que le téléchargement du jeu et de ses
    assets, jusqu'à C26.

18. **Ce qu'on sauvegarde : deux documents.** Le contenu exact est décidé par C14 et
    C15 ; ce plan sert à concevoir le contenant.
    - **`settings`** : les réglages de cet appareil (Musique, Effets, plus tard la
      qualité). Propre à l'appareil, **jamais synchronisé**.
    - **`profile`** : la progression, **le seul synchronisé plus tard** : records,
      pièces, avions et livrées débloqués et choisis, améliorations, missions et
      multiplicateur, défi du jour, statistiques, présentations d'obstacles déjà vues,
      plus les infos techniques (version du format, identifiant d'appareil,
      révision, date).
    Un réglage changé ne réécrit pas la progression, et inversement.
19. **Pas de chiffrement ni d'anti-triche local** : le joueur peut modifier son fichier
    de sauvegarde. C'est le serveur qui fera foi plus tard (C27 à C29) ; le contrôle
    d'intégrité (décision 5) ne sert qu'à détecter un fichier abîmé.

### Cycle de vie, performance, qualité

11. **Un seul signal de cycle de vie** fourni par `platform` : passage en
    arrière-plan, retour, fermeture prochaine (web : `visibilitychange` et
    `pagehide` ; natif : événements de fenêtre de sokol). La pause (C13), la coupure du
    son (C17) et la mise à l'abri de la sauvegarde l'écoutent tous, au lieu d'avoir
    chacun leur branchement.
12. **Budget de performance** : 60 images/s stables sur ton iPhone (et un Android
    moyen si tu en as un), pas plus de 1 % d'images au-delà de 20 ms sur une partie de
    3 minutes, chargement jusqu'au titre en moins de 3 s sur une connexion correcte. La
    mesure passe par `?perf` (C19), qui gagne un **enregistrement** d'une partie et un
    rapport. Le choix du profil dans les réglages se décidera après cette mesure.
13. **Profils de qualité** : bas, moyen, haut. Ils jouent sur la résolution (limite du
    `devicePixelRatio`), les ombres, le nombre de particules et la distance de vue.
    Choisi au démarrage selon l'appareil, baissé d'un cran si les images ralentissent
    longtemps (jamais remonté pendant une partie, pour éviter le va-et-vient). Option
    `--quality=` / `?quality=` pour forcer.
14. **Outils web** : `just web` construit et surveille aussi WebGL2 (fin de l'erreur
    « Failed to resolve import » sur téléphone) ; une option HTTPS locale permet
    d'essayer WebGPU sur téléphone.

### Son

15. **Fil dédié au son en natif** : sokol_audio en mode rappel, ordres du jeu passés
    par une file sans verrou ; viser 10 à 20 ms de délai (idée de §7).
16. **AudioWorklet sur le web : un essai mesuré d'abord** (recommandé) : un prototype
    compare le délai réel sur ton téléphone ; on l'adopte seulement s'il gagne nettement
    sans demander d'en-têtes spéciaux au serveur. Sinon, on garde l'actuel.
17. **Interrupteur silencieux de l'iPhone** : on garde le comportement actuel (le jeu
    se tait en mode silencieux, comme la plupart des jeux), sauf si tu préfères
    l'inverse.

## Interfaces

À remplir au fil des tâches.

## Tâches

Découpage des sous-agents : un pour T1 à T3 (stockage, sauvegarde, cycle de vie), un
pour T4 à T8 (outils web, performance, qualité, poids, iPhone), un pour T9 (son), un
neuf pour T10.

- [ ] T1 — **Stockage** (`platform::Storage`) : natif (dossier de données, écriture
  sûre), web (`localStorage`, demande de persistance, repli en mémoire), mémoire ;
  options `--save-dir=`, `--save=memory`. *(critère : tests en natif sur un dossier
  temporaire, dont coupure simulée au milieu d'une écriture ; `just check web`)*
- [ ] T2 — **Sauvegarde** (`engine/save`) : documents JSON versionnés (`settings`,
  `profile`), somme de contrôle, secours, migrations avec sauvegardes exemples,
  identifiant d'appareil et révision, `--save-dump` ; petits types fusionnables
  (plus grand, réunion, compteur par appareil, plus récent) et fusion de deux profils. *(critère : tests : document
  abîmé, secours abîmé, version plus récente non réécrite, migration en chaîne, fusion
  de deux profils divergents sans perte, zéro allocation par image)*
- [ ] T3 — **Cycle de vie** : signal unique arrière-plan / retour / fermeture ; pause,
  son et sauvegarde branchés dessus ; règle « 100 % local » écrite. *(critère : tests ;
  `just check web`)*
- ⏸ Pause : le chef de projet présente à l'utilisateur le format de sauvegarde (un
  exemple lisible) et où elle se trouve sur chaque appareil, avant que C14 s'en serve.
- [ ] T4 — **Outils web** : `just web` avec WebGL2, HTTPS local. *(critère : `just
  build` ; l'utilisateur ouvre le jeu sur téléphone sans manipulation)*
- [ ] T5 — **Mesure de performance** : enregistrement d'une partie par `?perf`, rapport
  (images/s, pires images, mémoire, chargement), budget écrit ; enquête sur les
  54 images/s. *(critère : rapport sur ordinateur ; le reste à la pause)*
- ⏸ Pause : l'utilisateur mesure sur son téléphone, avec la commande donnée.
- [ ] T6 — **Profils de qualité** automatiques, baisse d'un cran si l'appareil peine,
  option pour forcer. *(critère : tests du choix et de la baisse ; `just check web`)*
- [ ] T7 — **Poids et chargement web** : poids du `.wasm` mesuré et allégé si utile,
  téléchargement compté dans la barre. *(critère : chiffres avant / après)*
- [ ] T8 — **Mode installé sur iPhone** : barre d'état, fond de page, enquête sur le gel
  au glissement. *(critère : à la pause)*
- ⏸ Pause : l'utilisateur essaie le jeu installé sur l'iPhone et les profils de qualité.
- [ ] T9 — **Son** : fil dédié en natif ; prototype AudioWorklet mesuré ; choix de
  l'interrupteur silencieux. *(critère : tests du passage d'ordres entre fils, sans
  allocation ; délai mesuré)*
- ⏸ Pause : l'utilisateur écoute la réactivité, sur ordinateur et sur téléphone.
- [ ] T10 — **Relecture qualité** par un sous-agent neuf : AGENT.md, sûreté de la
  sauvegarde (coupures, corruption, versions), aucun appel réseau, coût sur téléphone.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Le jeu peut sauvegarder et relire des données sur ordinateur et dans le navigateur ;
  une sauvegarde abîmée ne fait ni planter ni perdre plus que la dernière écriture.
- Aucun appel réseau autre que le téléchargement du jeu.
- Quitter l'onglet ou l'app met en pause, coupe le son et met la sauvegarde à l'abri.
- Un rapport chiffré dit ce que coûte le jeu sur ton téléphone, et le budget est tenu
  (ou l'écart est expliqué et accepté).
- Le jeu installé sur l'iPhone s'affiche sans bande ni dégradé.
- Le son réagit plus vite qu'à la fin de C17, sans craquement.

## Risques et questions ouvertes

- **Safari efface les données d'un site non visité depuis 7 jours** (règle anti-pistage
  d'Apple), sauf pour le jeu **installé sur l'écran d'accueil**. Une vraie protection
  demande la synchronisation en ligne (C28) ; d'ici là, conseiller l'installation et
  le dire dans le journal du jeu si la persistance est refusée.
- **Navigation privée** : stockage refusé ou effacé à la fermeture ; le jeu doit
  rester jouable.
- **Chantier large** : si la mesure de T5 révèle un gros problème de performance, il
  peut mériter son propre chantier ; le chef de projet le proposera alors.
- **AudioWorklet** : gain incertain sur téléphone ; c'est pour ça qu'on mesure avant
  d'adopter.

## Journal

- 2026-12-14 — Fiche écrite par le chef de projet (Brouillon), décisions 1 à 17 à
  valider. L'utilisateur demande un stockage plateforme bien conçu, prêt pour une
  synchronisation « cloud » future (compte, sauvegarde, classement : chantier C26,
  plus tard), le jeu restant 100 % local.
- 2026-12-14 — Après discussion : plan de la sauvegarde (décision 18, deux documents),
  fusion simple sans bibliothèque de CRDT (« un jeu, pas un système distribué »,
  décision 9), pas de chiffrement local (décision 19). Le jeu en ligne est découpé en
  C26 à C29 (jalon J6).
