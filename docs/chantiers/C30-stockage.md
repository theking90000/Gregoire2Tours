# C30 — Stockage et sauvegarde

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J4 | C13 (pause), C17 (son) |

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

### Précisions de mise en œuvre (T1 à T3, validées par l'utilisateur le 2026-12-14)

- **Le secours est tenu par `engine/save`**, pareil en natif et sur le web : avant
  chaque écriture d'un document, sa version précédente (la dernière écrite ou lue
  saine) est écrite dans `<doc>.backup.json`. Le stockage, lui, garantit seulement
  qu'une écriture est tout ou rien (natif : fichier temporaire + `fsync` + `rename` ;
  web : `localStorage.setItem` l'est déjà).
- **Un document sans somme de contrôle est accepté** (modifié à la main, décision 12),
  signalé au journal ; une somme fausse le fait traiter comme abîmé. La somme porte
  sur les valeurs (l'objet réécrit compact), pas sur les espaces.
- **Un seul document mis de côté par sorte** : un nouveau document abîmé remplace
  l'ancien `*.damaged.json`.
- **Le writer de yyjson est maintenant compilé** (il était exclu) : il écrit les
  documents et calcule la somme de contrôle. Coût mesuré sur le Wasm WebGL2 (`just
  build`, avant/après C30) : 1 490,7 → 1 582,8 Ko (+92 Ko), gzip 557,6 → 595,7 Ko
  (+38 Ko), sauvegarde et cycle de vie compris ; l'essentiel vient du writer (≈ 66 Ko
  d'objet en plus). Un petit writer maison pourrait en reprendre une
  partie : à voir avec C20 si la taille compte.
- **Contenu générique** : le profil est rangé en quatre familles de champs nommés
  (`best`, `sets`, `counters`, `latest`), selon la règle de fusion ; C14 choisit les
  clés (« best_score », « planes »…) sans toucher au format.
- **Identifiant d'appareil** gardé dans l'en-tête des deux documents ; celui des
  réglages (jamais synchronisés) fait foi, puis celui du profil, sinon un nouveau.
- **Le son est aussi coupé en natif** quand la fenêtre est réduite (avant : seulement
  l'onglet caché sur le web) ; une fenêtre qui perd seulement le focus met en pause
  mais garde le son, comme avant. La sauvegarde est écrite dès la perte du focus
  (pas seulement en arrière-plan) : sans coût s'il n'y a rien à écrire.
- **Coût mesuré** d'une écriture du profil (≈ 3 Ko, 40 champs) en `native-debug`
  (ASan) : 0,34 ms en moyenne, 0,46 ms au pire, fichier temporaire, `fsync` et
  `rename` compris : sur le fil principal (décision 8). Sur macOS, `fsync` ne force
  pas le cache du disque lui-même (`F_FULLFSYNC`, bien plus lent) : jugé suffisant.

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
  défaut : `data_folder(système, environnement)` / `default_data_folder()`. Lecture
  par `read_disk_file` (en-tête privé `src/disk_file.hpp`, partagé avec le chargement
  des assets, T4) : un fichier présent mais illisible donne `ReadFailed`, jamais
  `NotFound`.
- Web : `localStorage`, clé `gregoire2tours/<nom>`, un caractère par octet (le JSON
  se lit tel quel dans les outils du navigateur) ; `navigator.storage.persist()`
  demandé à l'ouverture, réponse au journal de la console ; stockage bloqué →
  mémoire.
- Mémoire : `make_memory_storage()` (tests, secours).

### Sauvegarde (`engine/save`, T2)

Module `g2t::save` (dépend de `core` et `platform` ; yyjson public pour les migrations).

- `save::Saves` (`saves.hpp`) : la sauvegarde du jeu dans un `platform::Storage`.
  `load()` une fois au démarrage ; `settings()` / `profile()` pour lire ;
  `change_settings()` / `change_profile()` pour modifier (le document sera écrit) ;
  `update(now)` à chaque image (écrit ce qui a changé, au plus une fois toutes les
  `SavesSettings::min_interval` = 3 s ; aucune allocation s'il n'y a rien à écrire) ;
  `flush()` écrit tout de suite (arrière-plan, fermeture) ; `device()` (16 chiffres
  hexadécimaux) ; `source_of_settings()` / `source_of_profile()` (`New`, `Primary`,
  `Backup`) ; `*_read_only()` (version plus récente, ou document présent mais
  illisible : jamais réécrit pendant cette partie, T4). `save::log_dump(storage)` :
  `--save-dump`.
- Emplacements : `settings.json`, `profile.json`, leurs secours `*.backup.json`
  (la version précédente, réécrite avant chaque écriture du document), les documents
  abîmés mis de côté `*.damaged.json` et `*.backup.damaged.json`.
- Contenu (`documents.hpp`) : `Settings` (clé → `bool`, entier, réel ou texte ;
  `flag(clé, défaut)`, `set`) ; `Profile` en quatre familles de champs fusionnables
  par nom : `best` (`Highest`), `sets` (`IdSet`), `counters` (`DeviceCounter`),
  `latest` (`Latest`) ; `merge(Profile, Profile)`. Les clés sont à choisir par C14.
- Format (`json_document.hpp`) : en-tête `document`, `version`, `device`, `revision`,
  `saved_at` (UTC), puis le contenu, puis `checksum` (`crc32:` + 8 chiffres
  hexadécimaux : CRC-32 de l'objet sans `checksum`, écrit compact par yyjson).
  Migrations : `Format{nom, version, migrations}`, une `Migration{from, migrate}` par
  version ancienne, appliquées l'une après l'autre sur l'arbre de yyjson ; échantillon
  de chaque version dans `tests/data/save/`.
- Pour changer de format (C14) : monter `version` dans `documents.cpp`, ajouter la
  migration `N → N+1`, copier un document de la version N dans
  `tests/data/save/<doc>.vN.json` et un test qui le lit.

### Cycle de vie (`g2t/platform/lifecycle.hpp`, T3)

- `platform::Lifecycle` : `Active` (vu et joué), `Unfocused` (vu, une autre fenêtre a
  le focus : ordinateur), `Hidden` (arrière-plan : onglet caché, fenêtre réduite, app
  suspendue), `Closing` (page quittée, fenêtre fermée : peut-être le dernier appel).
  `has_focus(état)` (seul `Active`), `in_background(état)` (`Hidden`, `Closing`).
- Sources : natif, événements de fenêtre de sokol (`UNFOCUSED`/`FOCUSED`,
  `ICONIFIED`/`RESTORED`, `SUSPENDED`/`RESUMED`, `QUIT_REQUESTED`) ; web,
  `visibilitychange`, `pagehide` et `pageshow` (retour du cache de navigation), plus
  le focus de la fenêtre vu par sokol. `LifecycleTracker` en fait un état (signaux
  doublés ou dans le désordre sans effet ; « montré à nouveau » vaut « focus », comme
  avant).
- Écouteurs : `Application::lifecycle(LifecycleChange)` (virtuelle, `from`/`to`),
  appelée tout de suite, entre deux images, même quand plus aucune image ne tourne
  (onglet caché) ; quitter ou retrouver `Active` met aussi `FocusLost` /
  `FocusGained` dans les événements de l'image suivante, ce qui garde la pause
  exactement comme avant. L'app : `audio::Output::hold(in_background)` (web :
  contexte audio suspendu par `platform::hold_browser_audio` ; natif : plus rien
  n'est envoyé au périphérique), `save::Saves::flush()` dès que le jeu perd le focus ;
  `shutdown()` écrit aussi.
- Le pont web n'a plus son propre écouteur `visibilitychange` pour le son : tout
  passe par ce signal (`watch_browser_audio` garde seulement la reprise au geste et
  empêche sokol_audio de relancer le son tant qu'il est retenu).

## Tâches

Un sous-agent pour T1 à T3, un neuf pour T4.

- [x] T1 — **Stockage** (`platform::Storage`) : natif (dossier de données, écriture
  sûre), web (`localStorage`, demande de persistance, repli en mémoire), mémoire ;
  options `--save-dir=`, `--save=memory`. *(critère : tests en natif sur un dossier
  temporaire, dont coupure simulée au milieu d'une écriture ; `just check web`)*
- [x] T2 — **Sauvegarde** (`engine/save`) : documents JSON versionnés (`settings`,
  `profile`), somme de contrôle, secours, migrations avec sauvegardes exemples,
  identifiant d'appareil et révision, `--save-dump` ; petits types fusionnables et
  fusion de deux profils. *(critère : tests : document abîmé, secours abîmé, version
  plus récente non réécrite, migration en chaîne, fusion de deux profils divergents
  sans perte, zéro allocation par image)*
- [x] T3 — **Cycle de vie** : signal unique arrière-plan / retour / fermeture ; pause,
  son et sauvegarde branchés dessus ; règle « 100 % local » écrite. *(critère : tests ;
  `just check web`)*
- ⏸ Pause : le chef de projet présente à l'utilisateur le format de sauvegarde (un
  exemple lisible) et où elle se trouve sur chaque appareil.
- [x] T4 — **Relecture qualité** par un sous-agent neuf : AGENT.md, sûreté de la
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
- 2026-12-14 — T1 à T3 faits (sous-agent). **Fait** : `platform::Storage` (fichiers du
  dossier de données avec écriture sûre, `localStorage` avec demande de persistance,
  mémoire ; repli en mémoire au journal ; `--save-dir=`, `--save=memory`) ; module
  `engine/save` (documents `settings` et `profile` en JSON, en-tête, CRC-32, secours,
  mise de côté des documents abîmés, migrations avec échantillons dans
  `tests/data/save/`, version plus récente jamais réécrite, quatre règles de fusion et
  fusion de deux profils, écritures regroupées sans allocation par image,
  `--save-dump`) ; `CRC-32` dans `core` ; cycle de vie unique (`platform::Lifecycle`)
  que suivent la pause, le son et la sauvegarde ; règle « 100 % local » écrite dans la
  roadmap (§3) et AGENT.md (§8). L'app lit la sauvegarde au démarrage et l'écrit si
  elle change, mais rien ne la change encore (C14). **Reste** : ⏸ présentation du
  format à l'utilisateur, puis T4 (relecture par un sous-agent neuf). **Pièges** :
  yyjson garde le pointeur des clés (`yyjson_mut_obj_add_*`) : une clé qui n'est pas
  un littéral doit être copiée (`yyjson_mut_strncpy` + `yyjson_mut_obj_add`) ; le
  formateur de dates de `<chrono>` grossit le Wasm (dates écrites à la main) ; une
  fonction C++ appelée depuis le JS passe par `getWasmTableEntry` (pas d'export) ;
  `-Wmissing-designated-field-initializers` refuse un agrégat partiellement désigné
  (`StorageOptions{.memory = true}`).
- 2026-12-14 — Pause après T3 : format et emplacements présentés à l'utilisateur, qui
  les valide, ainsi que les huit précisions de mise en œuvre (dont +38 Ko gzip pour le
  writer de yyjson, son coupé quand la fenêtre est réduite, document sans somme de
  contrôle accepté). T4 lancée avec un sous-agent neuf.
- 2026-12-14 — T4 faite (sous-agent neuf, relecture de 70fa220..26d4686). **Vérifié** :
  AGENT.md (nommage, en-têtes, graphe `save → core, platform`, zéro allocation par
  image de `Saves::update`, arborescence, §4, §8, tableau des outils) ; sûreté
  (coupure natif : `.tmp` + `fsync` + `rename` + `fsync` du dossier ; web : deux clés,
  `setItem` tout ou rien ; document, secours, les deux abîmés ; version plus récente ;
  migrations en chaîne ; repli mémoire ; fusion) ; cycle de vie (un seul signal, pause
  inchangée, son coupé en arrière-plan, `flush` à la perte du focus, à `pagehide` et à
  `QUIT_REQUESTED`, puis dans `shutdown`) ; aucun appel réseau ajouté (`rg fetch`,
  `XMLHttpRequest`, `WebSocket`, `sendBeacon`… : seul `emscripten_fetch` des assets).
  **Corrigé** : un document présent mais illisible (erreur du disque, droits, navigateur
  qui refuse) était pris pour absent, et la première modification écrivait les valeurs
  par défaut ou le secours par-dessus : il est maintenant laissé tel quel pendant la
  partie, comme une version plus récente (`*_read_only()`), et signalé au journal ; en
  natif, une erreur de `std::filesystem::exists` donnait `NotFound` ; la lecture d'un
  fichier natif était écrite deux fois (assets et stockage) : une seule,
  `read_disk_file`. **Tests ajoutés** : document absent relu depuis son secours,
  document et secours illisibles jamais réécrits, écriture coupée entre le secours et
  le document, secours d'une version plus récente, un seul document mis de côté par
  sorte, fenêtre fermée en vue. **Proposé** (choix de l'utilisateur, voir le rapport) :
  `tools::JsonWriter` (world-check) remplaçable par le writer de yyjson, maintenant
  compilé ; petits doublons (`bytes_of` / `text_of`, `StorageData` = `FileData`). **Pièges** : un `std::filesystem::exists(chemin, erreur)` en
  échec rend `false`, comme un fichier absent ; sous macOS, `fopen` ouvre un dossier en
  lecture, seule la lecture échoue.
- 2026-12-14 — Validation finale par l'utilisateur : chantier **Terminé**, sans
  nouvelle version (chantier de coulisses, §1 de la roadmap). Choix validé : un
  document illisible n'est jamais réécrit, ses changements de la partie restent en
  mémoire. Petites dettes notées en §7 de la roadmap.
