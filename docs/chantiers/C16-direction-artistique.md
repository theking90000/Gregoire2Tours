# C16 — Direction artistique et biomes (premier biome : les cimes)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J2 (les cimes) ; J5 (autres biomes, plus tard) | C01 (rendu, `Lighting`, `Sky`, `Fog`), C02 (catalogue), C07 (monde, brouillard en hauteur), C08 (obstacles), C19 (captures, `--perf`), C22 (atelier) |

## Objectif

Donner au monde des cimes **une vraie ambiance** : aujourd'hui, le jeu est
jouable mais « gris de prototype » (ciel en dégradé simple, lumière de base, pas
d'ombre). Quand ce chantier est fini, dans `just dev` et `just web` :

- on vole **au-dessus d'une ville de gratte-ciel qui a une heure, une lumière et une
  couleur** : un ciel avec un soleil et des nuages, une brume en contrebas qui cache
  la rue, un horizon qui donne de la profondeur ;
- **les objets ont du relief** : ombres simples (l'avion et les obstacles sur les
  toits), un contour lumineux qui détache l'avion et les obstacles du fond ;
- **les obstacles restent ce qu'on lit en premier** : l'habillage ne doit jamais les
  rendre moins visibles (leçon de C08) ;
- toute l'ambiance tient dans **un fichier de données par biome**, pour que le
  deuxième biome (J5) se fasse en écrivant un fichier et des modèles, sans retoucher
  le moteur ;
- le jeu reste **fluide sur téléphone**.

## Périmètre

**Dans le périmètre :**
- **un fichier d'ambiance par biome** (`assets/world/biomes/cimes.json`) : lumière,
  ciel, brouillards, palette, réglages des ombres ; lu par le jeu, vérifié à la
  lecture ;
- le **ciel** : dégradé réglé, soleil, nuages ; une **mer de brume** en contrebas
  (le monde des cimes n'a pas de rue) ;
- la **lumière complète** prévue par C01 : ombres du soleil, contour (rim),
  exposition et courbe de tons ;
- la **palette des cimes** : retouche des couleurs des tours, du décor et, si
  besoin, des obstacles, avec l'atelier (C22) et ses variantes ;
- le **décor lointain** (horizon) : silhouettes de gratte-ciel au loin, et la
  **courbure du monde** si l'utilisateur la retient (§7 de la roadmap, choix 4) ;
- la **couleur de fond de la page web** prise sur le ciel du biome (§7) ;
- le **biome dans le catalogue** : chaque modèle dit à quel(s) biome(s) il appartient
  (préparation du chargement par biome).

**Hors périmètre** (et chantier qui s'en charge) :
- les autres biomes et les tronçons de transition entre biomes (C16, plus tard, J5) ;
- le **chargement sélectif par biome** (ne télécharger que les modèles du biome) :
  sans deuxième biome, il ne gagne rien ; on pose l'étiquette, le tri viendra avec le
  deuxième biome (choix 5) ;
- les **textures** affichées sur les modèles (choix 6) ;
- les effets de vitesse, particules, secousses (C18), l'interface (C12/C13), le son
  (C17) ;
- les obstacles propres à d'autres biomes (avions en sens inverse, oiseaux… : J5).

## Décisions de conception

Validées par l'utilisateur le 2026-12-11, avec les recommandations. Les choix numérotés sont présentés avec une
recommandation.

1. **On commence par choisir une ambiance, en images.** Avant d'écrire le moindre
   effet, l'agent propose **trois ambiances** des cimes (par exemple : matin clair et
   frais ; fin d'après-midi dorée ; ciel couvert et brume bleutée), en ne changeant
   que les données (lumière, ciel, brouillards) avec le rendu actuel, et en
   **captures prises en jeu** (l'avion sur ses couloirs, avec obstacles et décor),
   pas des modèles isolés. L'utilisateur choisit (ou mélange) à la pause 1.
   *Recommandation : fin d'après-midi dorée (contraste chaud/froid qui détache
   naturellement les obstacles du ciel).*
2. **Toute l'ambiance est en données** (`assets/world/biomes/cimes.json`), comme
   `segments.json` et `difficulty.json` : un seul fichier par biome, vérifié à la
   lecture (erreur lisible), et des valeurs par défaut qui reproduisent d'abord
   l'image actuelle (même principe que C09 décision 8). C01 l'a préparé : `Lighting`,
   `Sky` et `Fog` sont déjà de simples données.
3. **Ombres : une vraie ombre du soleil, avec une issue de secours.** Une passe de
   profondeur vue du soleil (prévue dans la conception de C01), limitée à une zone
   autour de l'avion (là où le joueur regarde), avec une qualité réglable. Si le
   téléphone n'est plus fluide, on garde une **ombre simple sous l'avion et les
   obstacles** (une tache sombre), beaucoup moins chère. *Recommandation : essayer la
   vraie ombre, mesurer sur téléphone (`?perf=1`) avant de la garder.*
4. **Courbure du monde** (idée notée pendant C07) : le monde lointain s'incurve vers le
   bas, façon Subway Surfers, ce qui donne du relief à l'horizon et cache la fin du
   monde dessiné. Elle ne touche que l'affichage (pas la simulation, pas les
   collisions). *Recommandation : l'essayer comme réglage du fichier d'ambiance (0 =
   éteinte), et la juger à la pause 2.*
5. **Chargement par biome : l'étiquette maintenant, le tri plus tard.** Le catalogue
   dit à quel biome appartient chaque modèle (`"biomes": ["cimes"]` ou `"*"`), mais
   on continue de tout charger tant qu'il n'y a qu'un biome. *Recommandation :
   d'accord (rien à gagner aujourd'hui, et rien à refaire demain).*
6. **Pas de textures pour ce chantier.** La direction artistique reste « low-poly à
   faces plates, couleurs de sommets » (décision validée du 2026-12-06) ; les
   textures (façades, ImageGen) ne viennent que si un vrai besoin apparaît à la
   pause 2. *Recommandation : d'accord ; on les ajoute dans un chantier à part si
   l'image le demande.*
7. **Nuages : en modèles low-poly, pas en images.** Faits avec l'atelier (C22), dans
   le même style que le reste, sans texture ni transparence (moins cher sur
   téléphone). *Recommandation : d'accord.*
8. **Les obstacles d'abord.** Toute retouche de couleur ou de lumière est jugée sur la
   lisibilité des obstacles en jeu (code visuel des esquives de C08 compris) ; si
   l'ambiance les noie, c'est l'ambiance qui change.

## Interfaces

*(À remplir pendant le chantier.)*

## Tâches

- [ ] T1 — **Le fichier d'ambiance** : `assets/world/biomes/cimes.json` (lumière,
  ciel, brouillards), lecture vérifiée, branché dans le jeu ; valeurs qui reproduisent
  l'image actuelle ; étiquette de biome dans le catalogue (décision 5).
  *(critère : même image qu'avant, capture à l'appui ; une erreur dans le fichier
  donne un message clair)*
- [ ] T2 — **Trois ambiances proposées** (décision 1), en données seulement, avec
  pour chacune trois captures en jeu (début, milieu, fin de partie, avec obstacles et
  décor) et une sur téléphone si possible. *(critère : trois fichiers d'ambiance
  et leurs captures, lançables par une option)*
- ⏸ Pause 1 : validation par l'utilisateur. Il choisit l'ambiance (ou un mélange), et
  dit ce qui lui manque le plus (ciel, relief, couleurs).
- [ ] T3 — **Le ciel** : soleil, nuages low-poly (atelier), mer de brume en contrebas,
  silhouettes d'horizon réglées. *(critère : captures en jeu ; fluidité inchangée au
  journal `--perf`)*
- [ ] T4 — **Ombres** (décision 3) : ombre du soleil autour de l'avion, qualité
  réglable ; mesure sur téléphone ; ombre simple de secours si besoin.
  *(critère : ombres visibles en jeu ; images par seconde notées avant/après)*
- [ ] T5 — **Contour, exposition et courbe de tons** (C01, conception §7) ; courbure du
  monde en réglage (décision 4). *(critère : captures avec et sans ; une seule
  conversion sRGB, comme le veut C01)*
- [ ] T6 — **Palette des cimes** : couleurs des tours et du décor (atelier, variantes),
  obstacles retouchés seulement s'ils se lisent mal (décision 8) ; couleur de fond de
  la page web prise sur le ciel. *(critère : galerie et captures en jeu)*
- ⏸ Pause 2 : validation par l'utilisateur, en jouant (`just dev`, `just web` sur
  téléphone avec `?perf=1`) : ambiance, lisibilité des obstacles, fluidité, courbure
  gardée ou non, textures nécessaires ou non.
- [ ] T7 — **Réglages après les retours** de la pause 2 (données surtout).
  *(critère : points soulevés traités, ou notés avec la raison)*
- ⏸ Pause 3 : validation finale par l'utilisateur.
- [ ] T8 — **Documentation** : « Interfaces », un court guide « faire un biome »
  (`docs/GUIDE-BIOMES.md` : fichier d'ambiance, modèles, étiquettes, que changer pour
  quel effet), `AGENT.md`, roadmap. *(critère : un agent peut préparer un deuxième
  biome en suivant le guide seul)*

## Critères de fin

- Le monde des cimes a une ambiance que l'utilisateur a choisie : ciel, lumière,
  brume, relief.
- Les obstacles se lisent au moins aussi bien qu'avant, de jour comme au loin.
- Le jeu reste fluide sur téléphone (mesuré).
- Toute l'ambiance tient dans un fichier ; le guide permet de préparer un autre biome.

## Risques et questions ouvertes

- **Les ombres sur téléphone** : la passe en plus peut coûter cher ; d'où la mesure et
  l'ombre simple de secours (décision 3).
- **Le web en WebGL2** : chaque effet doit marcher dans les deux rendus web
  (WebGPU et WebGL2) ; à vérifier à chaque tâche.
- **L'ambiance qui noie les obstacles** : décision 8, jugé aux pauses.
- **Les couleurs 8 bits linéaires** (C01, conception, risque 6) : peu de nuances dans
  les sombres ; si l'ambiance choisie est sombre, passer les couleurs en sRGB décodé.
- **Changer les couleurs des modèles** les régénère : les modèles ne sont **jamais
  supprimés** sans l'accord de l'utilisateur.

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`), après la
  clôture de C09 et l'ajout des versions (`CHANGELOG.md`). Point de départ : ciel en
  dégradé, lumière de base de C01 (`Lighting`, `Sky`, `Fog`, brouillard en hauteur de
  C07), silhouettes au loin, aucune ombre ni texture.
- 2026-12-11 — Fiche **validée par l'utilisateur** (statut `Planifié`), avec toutes
  les recommandations (ambiance choisie en images à la pause 1, vraies ombres si le
  téléphone suit, courbure en réglage, étiquette de biome sans tri, pas de textures,
  nuages low-poly, obstacles d'abord).
- 2026-12-11 — Chantier **commencé** (statut `En cours`) : T1 (fichier d'ambiance) et
  T2 (trois ambiances en captures), jusqu'à la pause 1.
