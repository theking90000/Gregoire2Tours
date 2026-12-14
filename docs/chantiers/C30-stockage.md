# C30 — Stockage et sauvegarde

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J4 | C13 (pause), C17 (son) |

Chantier séparé de C20 à la demande de l'utilisateur (2026-12-14) : un chantier pour le
stockage, un autre (C20) pour la plateforme et l'optimisation.

## Objectif

Donner au jeu une **sauvegarde sûre sur l'appareil**, avant la progression (C14), qui
en sera le premier client. Quand le chantier est fini :

- le jeu sait **garder des données sur l'appareil** : dans un fichier sur ordinateur,
  dans le stockage du navigateur sur le web. Une coupure, un plantage ou un fichier
  abîmé ne font jamais perdre la sauvegarde ni planter le jeu ;
- le format est **versionné** : le contenu pourra évoluer sans casser les anciennes
  sauvegardes ;
- il est **prêt pour une future synchronisation en ligne** (C26 à C29), sans en
  contenir une ligne : le jeu reste **100 % local** ;
- quitter l'onglet ou l'app met le jeu en pause, coupe le son et **met la sauvegarde à
  l'abri**, sur ordinateur comme sur téléphone.

## Périmètre

**Dans le périmètre :**
- **stockage sur l'appareil** (`platform`) : fichier dans le dossier de données de
  l'utilisateur en natif, stockage du navigateur sur le web, stockage en mémoire pour les
  tests et en secours ;
- **sauvegarde** (nouveau module `engine/save`) : documents versionnés, contrôle
  d'intégrité, copie de secours, migrations d'un format à l'autre, métadonnées prêtes
  pour la synchronisation, fusion simple de deux profils ;
- **cycle de vie de l'app** : arrière-plan, premier plan, fermeture ; pause, son et
  sauvegarde branchés dessus ;
- la règle « 100 % local » écrite dans la roadmap et AGENT.md.

**Hors périmètre** (et chantier qui s'en charge) :
- **ce qu'on sauvegarde** dans le détail (record, pièces, missions, réglages Musique et
  Effets) : C14, puis C15 ; C30 n'en fixe que le plan (décision 11) ;
- **compte, serveur, synchronisation en ligne, classement** : C26 à C29 (jalon J6) ;
- performance, qualité, web, iPhone installé, son : C20.

## Décisions de conception

Validées par l'utilisateur le 2026-12-14, telles que recommandées.

1. **Deux étages** (recommandé) : `platform::Storage` range des **blocs d'octets
   nommés**, sans rien savoir de leur contenu ; le module **`engine/save`** en fait des
   **documents versionnés** (lecture, écriture, intégrité, secours, migrations). C14
   décrit le contenu et ne touche jamais aux fichiers. Chaque étage se teste seul.
2. **Où, en natif** : le dossier de données prévu par le système (macOS :
   `~/Library/Application Support/Gregoire2Tours/`, Linux : `$XDG_DATA_HOME`,
   Windows : `%APPDATA%`), jamais dans le dépôt. Options de lancement : `--save-dir=`
   (un autre dossier) et `--save=memory` (rien n'est écrit), pour essayer sans toucher
   à sa vraie sauvegarde.
3. **Où, sur le web : `localStorage`** (recommandé) plutôt qu'IndexedDB : simple,
   immédiat et largement assez grand pour quelques kilo-octets. Le jeu demande au
   navigateur de **garder** ses données (`navigator.storage.persist()`). Si le stockage
   est refusé (navigation privée, quota), le jeu tourne avec un stockage en mémoire et
   le signale dans le journal, sans planter.
4. **Écriture sûre** : en natif, fichier temporaire forcé sur le disque puis renommé à
   la place de l'ancien (une coupure laisse l'ancien intact) ; sur le web, l'équivalent
   avec deux emplacements. Dans les deux cas, la **dernière version saine est gardée en
   secours**.
5. **Intégrité** : chaque document porte son **numéro de format** et une **somme de
   contrôle**. Un document abîmé → le secours ; le secours aussi → valeurs par défaut.
   Le document abîmé est mis de côté, jamais écrasé en silence. Jamais de plantage.
6. **Format lisible : JSON** (yyjson, déjà utilisé par le projet), facile à inspecter.
   Une option `--save-dump` affiche la sauvegarde dans le journal.
7. **Migrations** : une petite fonction « version N → version N+1 » par changement de
   format, testée sur une **sauvegarde exemple de chaque version** (`tests/data`). Une
   sauvegarde d'une version **plus récente** que le jeu est lue si possible mais
   **jamais réécrite**.
8. **Quand écrire** : seulement à des moments utiles (fin de partie, réglage changé,
   achat), regroupés (au plus une écriture toutes les quelques secondes), et
   **immédiatement au passage en arrière-plan**. Jamais à chaque image. Sur le fil
   principal (document petit) ; coût mesuré, fil à part seulement au-delà de 2 ms.
9. **Prêt pour la synchronisation, sans en faire trop** : un jeu, pas un système
   distribué. Sur l'appareil, **le document entier est écrit d'un coup**. Chaque champ
   du profil est rangé de façon **fusionnable** selon l'une de quatre règles : le
   **plus grand** (records), la **réunion** (objets débloqués, missions accomplies), un
   **compteur par appareil** dont on fait la somme (statistiques, pièces gagnées et
   dépensées), le **plus récent** (avion choisi). Une petite fonction « fusionner deux
   profils » et quelques tests ; pas de bibliothèque de CRDT. Chaque sauvegarde porte un
   **identifiant d'appareil** tiré au hasard (que C26 remplacera par la clé de
   l'appareil), un compteur de révisions et une date. Les cas difficiles (pièces
   dépensées deux fois hors ligne) sont laissés à C28.
10. **Règle « 100 % local »** : écrite dans les décisions validées de la roadmap (§3)
    et dans AGENT.md : aucun appel réseau autre que le téléchargement du jeu et de ses
    assets, jusqu'au jalon J6.
11. **Ce qu'on sauvegarde : deux documents.** Le contenu exact est décidé par C14 et
    C15 ; ce plan sert à concevoir le contenant.
    - **`settings`** : les réglages de cet appareil (Musique, Effets, plus tard la
      qualité). Propre à l'appareil, **jamais synchronisé**.
    - **`profile`** : la progression, **le seul synchronisé plus tard** : records,
      pièces, avions et livrées débloqués et choisis, améliorations, missions et
      multiplicateur, défi du jour, statistiques, présentations d'obstacles déjà vues,
      plus les infos techniques (version, identifiant d'appareil, révision, date).
    Un réglage changé ne réécrit pas la progression, et inversement.
12. **Pas de chiffrement ni d'anti-triche local** : le joueur peut modifier son fichier.
    Le serveur fera foi plus tard (C27 à C29) ; le contrôle d'intégrité ne sert qu'à
    détecter un fichier abîmé.
13. **Un seul signal de cycle de vie** fourni par `platform` : arrière-plan, retour,
    fermeture prochaine (web : `visibilitychange` et `pagehide` ; natif : événements
    de fenêtre de sokol). La pause (C13), la coupure du son (C17) et la mise à l'abri de
    la sauvegarde l'écoutent tous, au lieu d'avoir chacun leur branchement.

## Interfaces

### Stockage (`g2t/platform/storage.hpp`, T1)

- `platform::Storage` : blocs d'octets nommés (`read(nom)` → octets ou `StorageError`,
  `NotFound` s'il n'y a rien ; `write(nom, octets)`, tout ou rien ; `remove(nom)` ;
  `kind()` ; `location(nom)` pour le journal). Noms : lettres, chiffres, `.`, `-`, `_`,
  64 caractères au plus, jamais de `.` au début (`is_valid_storage_name`).
- `open_storage(StorageOptions)` : le stockage de l'appareil, avec repli en mémoire (et
  un avertissement au journal) si l'appareil refuse. `StorageOptions::memory`
  (`--save=memory`, `?save=memory`), `folder` (`--save-dir=`, natif seulement),
  `browser_prefix` (`gregoire2tours/`).
- Natif (`make_disk_storage(dossier)`) : un fichier par nom ; écriture dans
  `.<nom>.tmp`, `fsync`, puis `rename` sur `<nom>` et `fsync` du dossier. Dossier par
  défaut : `data_folder(système, environnement)` / `default_data_folder()`.
- Web : `localStorage`, clé `gregoire2tours/<nom>`, un caractère par octet (le JSON
  se lit tel quel dans les outils du navigateur) ; `navigator.storage.persist()`
  demandé à l'ouverture, réponse au journal de la console ; stockage bloqué →
  mémoire.
- Mémoire : `make_memory_storage()` (tests, secours).

## Tâches

Un sous-agent pour T1 à T3, un neuf pour T4.

- [x] T1 — **Stockage** (`platform::Storage`) : natif (dossier de données, écriture
  sûre), web (`localStorage`, demande de persistance, repli en mémoire), mémoire ;
  options `--save-dir=`, `--save=memory`. *(critère : tests en natif sur un dossier
  temporaire, dont coupure simulée au milieu d'une écriture ; `just check web`)*
- [ ] T2 — **Sauvegarde** (`engine/save`) : documents JSON versionnés (`settings`,
  `profile`), somme de contrôle, secours, migrations avec sauvegardes exemples,
  identifiant d'appareil et révision, `--save-dump` ; petits types fusionnables et
  fusion de deux profils. *(critère : tests : document abîmé, secours abîmé, version
  plus récente non réécrite, migration en chaîne, fusion de deux profils divergents
  sans perte, zéro allocation par image)*
- [ ] T3 — **Cycle de vie** : signal unique arrière-plan / retour / fermeture ; pause,
  son et sauvegarde branchés dessus ; règle « 100 % local » écrite. *(critère : tests ;
  `just check web`)*
- ⏸ Pause : le chef de projet présente à l'utilisateur le format de sauvegarde (un
  exemple lisible) et où elle se trouve sur chaque appareil.
- [ ] T4 — **Relecture qualité** par un sous-agent neuf : AGENT.md, sûreté de la
  sauvegarde (coupures, corruption, versions), aucun appel réseau.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Le jeu peut sauvegarder et relire des données sur ordinateur et dans le navigateur ;
  une sauvegarde abîmée ne fait ni planter ni perdre plus que la dernière écriture.
- Aucun appel réseau autre que le téléchargement du jeu.
- Quitter l'onglet ou l'app met en pause, coupe le son et met la sauvegarde à l'abri.
- Rien ne change pour le joueur tant que C14 ne s'en sert pas : chantier de
  coulisses, clos **sans nouvelle version** (règle du §1 de la roadmap).

## Risques et questions ouvertes

- **Safari efface les données d'un site non visité depuis 7 jours** (règle anti-pistage
  d'Apple), sauf pour le jeu **installé sur l'écran d'accueil**. Une vraie protection
  demande la synchronisation en ligne (C28) ; d'ici là, conseiller l'installation et
  le signaler dans le journal du jeu si la persistance est refusée.
- **Navigation privée** : stockage refusé ou effacé à la fermeture ; le jeu doit
  rester jouable.

## Journal

- 2026-12-14 — Fiche écrite par le chef de projet (Brouillon), à partir de la partie
  « stockage » de la fiche C20, séparée à la demande de l'utilisateur. Décisions 1 à 13
  à valider. Discussions reprises : plan de la sauvegarde (11), fusion simple sans
  bibliothèque de CRDT (9), pas de chiffrement local (12) ; jeu en ligne en C26 à C29.
- 2026-12-14 — Décisions 1 à 13 validées par l'utilisateur telles quelles ; statut Planifié.
  Mise en œuvre à lancer depuis une nouvelle conversation (demande de l'utilisateur).
