# C32 — Réglages : qualité et volumes

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 (avant C15) | C17 (son, écran Réglages), C14 (réglages sauvegardés), C20 (profils de qualité) |

Demandé par l'utilisateur le 2026-12-16, après le résumé de C20.

## Objectif

Le joueur règle lui-même son jeu dans l'écran Réglages :

- la **qualité graphique** : Auto (le comportement de C20), Haut, Moyen ou Bas ;
- le **volume de la musique** et celui des **effets**, chacun avec un curseur à
  6 niveaux (0 = coupé, 5 = le volume actuel), au lieu des interrupteurs actuels.

Tout est gardé d'un lancement à l'autre, et un joueur qui avait coupé la musique la
retrouve coupée.

## Périmètre

**Dans le périmètre :**
- maquette du nouvel écran Réglages dans la galerie (`tools/gallery/menus.js`,
  `drawSettings`), avant le code ;
- sélecteur de qualité à 4 choix, branché sur les profils de C20 ;
- deux curseurs à 6 niveaux, branchés sur le gain des bus du mélangeur ;
- sauvegarde des trois réglages (document `settings` de C30/C14), migration des
  anciens interrupteurs ;
- un court son d'essai quand on change le niveau des effets ;
- clavier et manette des menus : flèches gauche/droite sur la ligne choisie.

**Hors périmètre** (et chantier qui s'en charge) :
- d'autres réglages (contrôles, langue, vibrations) : idées en §7 de la roadmap ;
- un volume général séparé : non demandé ;
- refaire les profils de qualité eux-mêmes (ce qu'ils changent) : C20, terminé ;
- la boutique et les cosmétiques : C15.

## Décisions de conception

Validées par l'utilisateur le 2026-12-16, telles que recommandées.

### Qualité

1. **Quatre choix : Auto, Haut, Moyen, Bas**, Auto par défaut. Auto garde tout C20 :
   choix au démarrage selon l'appareil, baisse d'un cran si les images ralentissent
   10 s. *Le comportement qui marche aujourd'hui reste celui de tout nouveau joueur.*
2. **Un choix à la main est respecté** : pas de baisse automatique (comme
   `?quality=` de C20). *Le joueur qui choisit Haut veut Haut, même si ça rame un peu.*
3. **Changement immédiat**, même depuis le titre : rapport de pixels, ombres et
   particules suivent tout de suite (les leviers de la baisse de C20 existent déjà).
   *On voit l'effet du choix sans relancer.*
4. **L'option de lancement `?quality=` / `--quality=` l'emporte** sur le réglage
   sauvegardé, sans l'écraser. *Elle reste un outil de test.*
5. **Forme : un sélecteur « ‹ Auto › »** (flèches de part et d'autre, toucher la ligne
   ou une flèche fait défiler), plutôt que quatre boutons. *Tient sur une ligne, comme
   les autres réglages ; à confirmer sur la maquette.*

### Volumes

6. **Curseur à 6 niveaux, 0 à 5**, pour la Musique et pour les Effets ; 5 = le volume
   actuel (gain 1), 0 = coupé. Dessiné comme une piste à 6 crans avec un bouton qui
   glisse (dans l'esprit de l'interrupteur actuel) ; toucher ou glisser le doigt sur
   la piste choisit le cran le plus proche.
7. **Niveaux suivant l'oreille** (en décibels) : gains environ 0 · 0,10 · 0,20 ·
   0,35 · 0,60 · 1 (≈ −20, −14, −9, −4,5, 0 dB). *Un réglage linéaire (0,2, 0,4…)
   ferait des crans du haut presque inaudibles.* Valeurs dans un réglage, ajustables
   à l'écoute.
8. **Appliqué par le gain de bus** (`set_bus_gain`, rampe douce). Au niveau 0, le
   jeu se comporte comme l'interrupteur coupé d'aujourd'hui (la musique ne joue pas).
   *Pas de nouveau chemin dans le mélangeur.*
9. **Son d'essai** : en lâchant le curseur des Effets (ou à chaque cran au clavier),
   un effet court déjà existant (la pièce, par exemple) au nouveau niveau. La musique
   ne joue pas au titre : pour elle, rien. *On entend le niveau choisi.*
10. **Migration** : l'ancien interrupteur « activé » devient 5, « coupé » devient 0 ;
    les nouvelles clés remplacent les anciennes dans `settings`. Une sauvegarde plus
    ancienne ou abîmée donne Auto et 5 / 5. *Personne ne perd son réglage.*

### Écran

11. **Ordre des lignes** : Musique, Effets, puis Graphismes, dans le même panneau ;
    les crédits gardent leur panneau dessous, plus court (ils défilent déjà).
    Vérifier qu'au plus petit écran en portrait et en paysage tout tient sans
    chevauchement.

### Choix de la maquette (T1, 2026-12-16) — validés par l'utilisateur le 2026-12-16

12. **Curseur : vert jusqu'au bouton** plutôt qu'une piste entière qui passe du bleu
    nuit au vert selon le niveau. La piste reste celle de l'interrupteur (bleu nuit),
    éclairée en vert de son bout gauche jusqu'au bouton ; un point clair à chaque cran.
    *Au niveau 5 c'est l'interrupteur allumé, au niveau 0 l'interrupteur éteint (aucun
    vert) : « coupé » se lit comme avant, et la longueur du vert dit le niveau, ce
    qu'une couleur intermédiaire dit mal (un bleu-vert à 1 ou 2).* Sous le doigt, le
    bouton grossit (×1,15) au lieu de s'enfoncer : il suit le doigt.
13. **Sélecteur : la même piste**, à la même largeur que les curseurs, un bouton blanc à
    chaque bout avec une flèche sombre (l'icône « play » du shader, retournée pour la
    gauche : pas de nouvelle icône, et « ‹ › » ne sont pas dans l'atlas de la police) ;
    la valeur au milieu glisse de 16 points à chaque changement. Toucher une flèche
    l'enfonce ; toucher ailleurs sur la ligne avance (la flèche de droite s'enfonce).
14. **Libellés en colonne, réglages alignés** à droite ; panneaux élargis (× 1,2 de la
    largeur de panneau de la charte debout, × 1,15 en paysage ; C17 : 1,1 et 1,05) pour
    laisser aux réglages la place de « Moyen ». Le curseur ne se touche que sur sa piste
    (pas sur le libellé, qui mettrait le niveau à 0).
15. **Paysage : lignes de 44 points** (48 pour deux lignes avant). Tout tient sans
    chevauchement, au grand comme au petit téléphone (568 × 320, ajouté à la galerie),
    mais les crédits n'y montrent que 2 à 3 lignes à la fois (ils défilent toujours).
    Pistes à 4 points l'une de l'autre : serré. Propositions si c'est trop peu :
    (a) garder ainsi ; (b) en paysage, les crédits derrière un bouton « Crédits » qui
    ouvre l'ancien écran des crédits (`drawCredits` existe encore) ; (c) en paysage,
    les crédits à droite des réglages, devant l'avion. **Retenu : (b), étendu à toutes
    les tailles d'écran** (choix de l'utilisateur, 2026-12-16) : en portrait comme en
    paysage, un bouton « Crédits » remplace le panneau des crédits et ouvre leur propre
    écran (`drawCredits` dans la maquette) ; l'écran Réglages ne garde que les trois
    lignes et « Retour ». La maquette est mise à jour au début de T3.

### Choix faits pendant T3 et T4 (validés par l'utilisateur le 2026-12-16)

16. **Bouton « Crédits »** : violet, icône « liste » (celle de « Nouveautés », pas de
    nouvelle icône), à gauche de « Retour », en rangée sous le panneau sur tous les
    écrans.
17. **Pas de clic sur les curseurs** : le niveau s'entend de lui-même (la musique, le
    son d'essai des effets) ; le sélecteur de qualité, « Crédits » et « Retour »
    cliquent comme les autres boutons.
18. **Son d'essai** : la pièce (`sfx.coin`), à sa hauteur de base.
19. **Clavier** : haut/bas choisit la ligne (la première touche montre seulement la ligne
    choisie, Musique), son libellé passe au jaune des intertitres ; gauche/droite change
    d'un cran (curseurs : bornés à 0 et 5 ; qualité : en boucle). Espace, Entrée et
    Échap restent « Retour ». Le repère disparaît à chaque visite depuis le titre.
20. **Revenir à Auto** après un choix manuel repart du choix de l'appareil au démarrage
    (une baisse passée est oubliée).

## Interfaces

### Maquette (T1, galerie)

- `tools/gallery/menus.js` : `drawSettings(kit, values, lines, scroll, look, held)`
  — `values` : `{ music, effects }` (position du bouton, 0 à 5, entre deux pendant
  qu'il glisse), `{ quality: { value, previous, change, dir } }` (indice dans
  `SETTINGS_C32.selector.values`, valeur précédente, avancée 0 → 1 du dernier
  changement, sens ±1) ; `held` : `"music"`, `"effects"`, `"quality-prev"`,
  `"quality-next"`, `"quality"` ou `"back"`. Rend les boutons : curseurs avec
  `slider: { x0, x1, steps }` (centre du bouton au premier et au dernier cran),
  flèches, ligne du sélecteur, « Retour ». Briques : `drawSlider`, `drawSelector`,
  `drawKnob` ; mise en page hors charte : `SETTINGS_LAYOUT` (`width` 1,2,
  `wideWidth` 1,15, `labelShare` 0,45 : à copier dans `view::SettingsTuning`).
- `tools/gallery/interface.js` : `?screen=settings&music=3&effects=0&quality=medium`
  (`music`, `effects` : 0 à 5, l'ancien `music=0` coupe toujours ; `quality` :
  `auto`, `high`, `medium`, `low`) ; `&held=music` (ou `effects`, `quality-prev`,
  `quality-next`, `back`) : un doigt tenu, pour une image fixe (avec `&at=2`) ;
  appareil `?device=small-landscape` (568 × 320). Toucher, glisser sur les curseurs,
  flèches et ligne du sélecteur fonctionnent à la souris.
- `tools/ui/menu-style.mjs` : `SETTINGS_C32`, à part de `MENU_STYLE` tant que le jeu
  ne dessine pas ces réglages (`style-cpp.test.mjs` compare `MENU_STYLE` à
  `kMenuStyle` membre à membre) ; T3 et T4 le versent dans `MENU_STYLE.settings` et
  `menu_style.hpp` dans le même commit. Valeurs : `labelGap` 14 ; `wideRow` 44 ;
  `slider` (`steps` 6, `notch` taille 6, couleurs sur le vert et sur le bleu nuit,
  `held.grow` 1,15) ; `selector` (`values` Auto, Haut, Moyen, Bas ; `size` 22 ;
  `arrow` taille 0,5 du bouton, couleur des icônes ; `shift` 16). La piste, le bouton
  blanc, le bleu nuit et la glissade restent ceux de `MENU_STYLE.settings.toggle`.

### Réglages sauvegardés (T2)

- `progress` (`progress.hpp`) : `PlayerSettings { u8 music, effects; QualityChoice
  quality }` (niveaux 0 à `kTopVolume` = 5 ; `QualityChoice` : `Auto`, `High`,
  `Medium`, `Low`, liste `kQualityChoices`, mots `name()` / `parse_quality_choice()` :
  `auto`, `high`, `medium`, `low`) ; `player_settings(settings)` lit le document
  (migration : niveau absent, pas entier ou hors 0 à 5 → l'ancien interrupteur, activé
  5, coupé 0, sinon 5 ; qualité inconnue → Auto) ; `settings_differ(settings, voulus)`
  (sans allocation : une valeur diffère, ou un ancien interrupteur est encore là) ;
  `set_player_settings(settings, voulus)` écrit ce qui diffère et efface les anciens
  interrupteurs. Clés : `keys::kMusicLevel` (`music_level`), `kEffectsLevel`
  (`effects_level`), `kQuality` (`quality`) ; `kMusic`, `kEffects` : les anciennes,
  lues seulement pour la migration.
- `save::Settings` : `number(clé)` (entier, ou rien), `word(clé)` (mot, vide sinon),
  `has(clé)`, `erase(clé)`.
- `app::GameProgress` : `settings()` et `keep_settings(réglages)` (chaque image ;
  écrit quand ils diffèrent : un changement, ou une fois au premier lancement après
  C32 pour remplacer les interrupteurs) remplacent `switches()` / `keep_switches()`.
  Pas de nouvelle version du format `settings` : les nouvelles clés s'ajoutent, les
  anciennes sont lues puis effacées.

### Volumes et écran des crédits (T3)

- Maquette : `drawSettings(kit, values, look, held)` (plus de liste de crédits ; rend
  aussi `credits` et `back`, en rangée sous le panneau, `SETTINGS_LAYOUT.buttonBelow`) ;
  `drawCredits` ouvert par « Crédits », « Retour » revient aux réglages.
- Charte : `MENU_STYLE.settings` = `row` (`wideHeight` 44), `wideTitle`, `labelGap`,
  `track` (l'ancien `toggle` sans sa largeur : hauteur, marge, bleu nuit, bouton,
  glissade), `slider` (`steps`, `notch`, `held.grow`) ; `kMenuStyle` pareil.
  `SETTINGS_C32` ne garde que `selector` (retiré en T4 : tout est dans `MENU_STYLE`).
- `view::Flow` : écran `GameScreen::Credits`, intention `FlowIntent::Credits` (depuis
  Settings ; Retour, Échap, Espace, Entrée → Settings).
- `view::CreditsScreen` (`credits_screen.hpp`) : la liste des crédits de C17, son
  propre écran (`feed`, `update`, `build`, `layout`, `scroll`, `range`).
- `view::SettingsScreen` (`settings_screen.hpp`) : `SettingRow` (`Music`, `Effects` ;
  `Quality` en T4), `SettingsValues { music, effects }` (0 à `kTopLevel` = 5),
  `set_values`, `values`, `knob(ligne)`, `chosen()` ; `SettingsInput { claimed,
  intent (Back, Credits), changed, trial }` ; `SettingsLayout` (`panel`, `rows`,
  `tracks`, `touches`, `notches` : centre du bouton au premier et au dernier cran,
  `credits`, `back`). Toucher la piste (pas le libellé) : cran le plus proche ; glisser :
  le bouton suit le doigt, le niveau change de cran en cran, lâché il glisse au cran ;
  clavier : haut/bas choisit la ligne (libellé en jaune dès qu'une touche sert),
  gauche/droite change d'un cran. `trial` : lâcher le curseur des Effets, ou un cran
  des Effets au clavier.
- `app::GameSound` : `set_music_level(n)`, `set_effects_level(n)` (gain de bus
  `level_gain(GameSoundSettings::level_gains, n)`, rampe `level_fade` 30 ms ; niveau 0 :
  les effets ne sont pas joués, la musique tourne sans être entendue, comme
  l'interrupteur coupé), `play_trial()` (une pièce, au niveau des effets) ;
  `GameSoundSettings::music_level`, `effects_level`, `level_gains` (0 · 0,10 · 0,20 ·
  0,35 · 0,60 · 1). `kVolumeLevels` = 6.
- `app::Interface` : `set_settings` / `settings()` (`view::SettingsValues`),
  `take_trial()` ; `InterfaceInput::changed`. Un curseur ne fait pas de clic de menu
  (le niveau s'entend de lui-même) ; « Crédits » et « Retour » cliquent.

### Qualité (T4)

- Charte : `MENU_STYLE.settings.selector` (`values` Auto, Haut, Moyen, Bas ; `size`,
  `arrow`, `shift`) et `kMenuStyle` ; `SETTINGS_C32` n'existe plus.
- `view::QualityChoice` (`Auto`, `High`, `Medium`, `Low`, `kQualityChoices`,
  `chosen_quality`) ; `view::QualityPolicy(appareil, option, choix)` : `choose(choix)`
  (la qualité nouvelle quand elle change), `add(intervalle_ms, compté)` (la baisse,
  seulement en Auto), `quality()`, `choice()`, `forced()` (l'option `--quality=` /
  `?quality=` décide, le choix est seulement gardé), `watched()` (Auto non forcé).
  Revenir à Auto repart du choix de l'appareil, avec une nouvelle surveillance.
- `view::SettingsScreen` : ligne `SettingRow::Quality`, `SettingsValues::quality`,
  `SettingsLayout::previous` / `next` (flèches) ; flèche de droite ou reste de la ligne :
  en avant, flèche de gauche : en arrière, en boucle ; clavier gauche/droite sur la
  ligne. Un changement de qualité fait le clic des menus.
- App (`main.cpp`) : `Options::quality` (l'option, facultative) et `device_quality`
  (lu dans `main()`) ; `App::quality_` (`QualityPolicy`), réglé par la sauvegarde avant
  l'ouverture de la fenêtre (`App::quality()` donne son rapport de pixels) ; chaque
  image, `keep_settings()` sauve le choix et, s'il change la qualité, `apply_quality()`
  (rapport de pixels, carte d'ombre refaite, particules), aussi pour une baisse.
- Vérifié : 12 changements de qualité d'affilée (carte 2048 → 1024 → tache, et retour)
  en `native-debug` par une capture qui se ferme seule (instrumentation temporaire,
  retirée) : aucune erreur sokol.

## Tâches

- [x] T1 — **Maquette** dans la galerie : nouvelle version de `drawSettings`
  (curseurs, sélecteur, panneau à trois lignes, portrait et paysage, petit écran).
  *(critère : la galerie affiche la page « Interface » sans erreur ; captures pour
  la pause)*
- ⏸ Pause : validation par l'utilisateur (forme des curseurs et du sélecteur).
- [x] T2 — **Réglages sauvegardés** : niveaux de volume (0 à 5) et qualité (Auto,
  Haut, Moyen, Bas) dans `progress`, migration des anciens interrupteurs, tests (anciennes
  clés, valeurs hors bornes, absentes). *(critère : `just test`)*
- [x] T3 — **Volumes** (d'abord : bouton « Crédits » et écran des crédits dans la
  maquette, choix 15 b, toutes tailles d'écran) : curseurs dans `SettingsScreen` (toucher, glisser, flèches),
  gain des bus selon la table des niveaux, son d'essai. *(critère : tests de l'écran
  et du passage niveau → gain ; `just check web`)*
- [x] T4 — **Qualité** : sélecteur, application immédiate, Auto avec baisse et choix
  manuel sans baisse, priorité de `?quality=`. *(critère : tests du choix et de la
  baisse selon le réglage ; `just check web`)*
- ⏸ Pause *(faite le 2026-12-16)* : l'utilisateur essaie sur ordinateur et sur téléphone (`just dev`,
  `just web`) : écoute des 6 niveaux, changement de qualité, relance pour vérifier la
  sauvegarde.
- [x] T5 — **Relecture qualité** courte par un sous-agent neuf. *(critère : rapport,
  corrections faites ou proposées)*
- ⏸ Pause : validation finale par l'utilisateur. *(faite le 2026-12-16)*

## Critères de fin

- Dans Réglages, je choisis Auto, Haut, Moyen ou Bas, et l'image change tout de suite.
- Je règle la musique et les effets sur 6 niveaux, chaque cran s'entend, 0 coupe.
- Après une relance, mes réglages sont toujours là ; mes anciens réglages
  (musique coupée, par exemple) ont été repris.
- L'écran tient sur mon téléphone, en portrait comme en paysage.

## Risques et questions ouvertes

- ~~**Place à l'écran**~~ : sans objet depuis le choix 15 b (les crédits ont leur
  propre écran) ; les trois lignes, « Crédits » et « Retour » tiennent au petit
  téléphone en paysage (568 × 320, testé).
- **Changer la carte d'ombre au titre** : `resize_shadows` n'a servi qu'en pleine
  partie (C20 T3) ; à vérifier depuis l'écran Réglages, plusieurs fois de suite.
- **Les niveaux sur le haut-parleur du téléphone** : les crans bas peuvent être
  inaudibles ; ajuster la table (décision 7) à l'écoute.

## Relecture qualité (T5)

Faite le 2026-12-16 par un sous-agent neuf, sur `git diff 83550ec..HEAD`, zone par zone.

**Vérifié sans défaut :**
- *Sauvegarde et migration* : ancien interrupteur activé → 5, coupé → 0 ; absent → 5 / 5
  et Auto ; niveau hors bornes, pas entier (`2.5`) ou mot → l'interrupteur, sinon 5 ;
  qualité inconnue → Auto ; aller-retour par le texte du document ; anciennes clés
  effacées à la première écriture, qui a lieu une seule fois (puis plus rien sans
  changement, sans allocation) ; aucune écriture au premier lancement d'un nouveau
  joueur ; document d'un jeu plus récent jamais réécrit. `settings` n'est jamais
  synchronisé : la fusion de J6 (`merge` des profils) n'est pas concernée.
- *Priorité de la qualité* : option > choix > Auto ; l'option n'est jamais écrite (la
  sauvegarde reçoit le choix de l'écran, pas `QualityPolicy::quality()`) ; un choix à la
  main n'a pas de surveillance, donc pas de baisse ; retour à Auto = choix de l'appareil
  et nouvelle surveillance (choix 20) ; la qualité est réglée avant l'ouverture de la
  fenêtre (`load_save()` dans le constructeur de `App`).
- *Application* : `choose()` ne rend une qualité que si elle change, donc rien n'est
  refait sans changement ; `resize_shadows` ne refait la carte que si sa taille change,
  l'ancienne image et ses vues sont libérées (RAII) ; `--shadows=` reste respecté ; même
  chemin pour une baisse et pour un choix.
- *Son* : niveau 0 = l'ancien interrupteur coupé (effets non joués, horloge de la musique
  qui tourne sans être entendue) ; remonter repasse par `level_fade` ; le jeu garde sa
  propre cible (`music_target_`) et ne lit pas le mélangeur ; le son d'essai ne part
  qu'en lâchant le curseur des Effets ou à un cran du clavier (pas pendant le glissé).
- *Écrans* : Réglages ↔ Crédits ↔ titre par Retour, Échap, Espace, Entrée ; un glissé qui
  sort de la piste reste au même doigt et va au premier ou au dernier cran ; un toucher
  sur le libellé ne fait rien ; aucune allocation par image (tests) ; charte JS ↔
  `kMenuStyle` comparée par `style-cpp.test.mjs` ; `SettingsTuning` et `CreditsTuning`
  égaux à `SETTINGS_LAYOUT` et à `drawCredits`.
- *Docs* : plus de `switches()`, `SoundSwitches`, `set_music_on`, `SETTINGS_C32` dans le
  code ; AGENT.md décrit les nouvelles API (§3, tableau de §5, §6, §8).

**Corrigé :**
- **La caméra quittait le plan du titre sur l'écran des Crédits** : `GameFlow::shot()` ne
  connaissait pas `GameScreen::Credits` et passait au plan de la course, derrière l'avion,
  à chaque ouverture des crédits. Corrigé, avec un test (commit « Keep the title's camera
  shot on the credits screen »).
- Les trois constantes des niveaux (`progress::kTopVolume`, `view::kTopLevel`,
  `app::kVolumeLevels`) et les deux listes de choix de qualité, dans des modules qui ne se
  voient pas, sont liées par des `static_assert` dans `main.cpp` ;
  `parse_quality_choice` parcourt `kQualityChoices` au lieu d'une copie.
- AGENT.md §8 plaçait encore les crédits CC-BY en pied de page web (retiré le
  2026-12-14) : ils sont sur l'écran Crédits ; un commentaire de `main.cpp` parlait
  encore des interrupteurs.

**Propositions** (validées par l'utilisateur le 2026-12-16, telles que recommandées) **:**
1. **Touche tenue sur Graphismes** : `SettingsScreen::feed_key` prend aussi les répétitions
   d'une touche tenue ; gauche ou droite tenue sur Graphismes fait défiler les quatre
   choix en boucle tant qu'on tient, chaque cran refaisant la carte d'ombre et le rapport
   de pixels (et un clic). Sur les curseurs, la répétition est bornée (5 crans, donc au
   plus 5 sons d'essai) et utile. *Recommandation : ignorer la répétition sur la ligne
   Graphismes seulement* (une ligne dans `feed_key`, un test). **Fait** (commit « Step the
   quality once per key press, not on the key's repeats ») : la répétition est prise et
   ignorée sur Graphismes ; les curseurs avancent toujours en touche tenue.
2. **Deux `QualityChoice`** (`progress` et `view`, traduits dans `main.cpp`) : le graphe des
   modules empêche d'en partager un seul ; les `static_assert` gardent l'ordre et le
   nombre. *Recommandation : garder ainsi.* **Gardé.**
3. **Un niveau abîmé reste dans la sauvegarde** (`music_level: 9`, lu comme 5) tant que le
   joueur ne change pas ce réglage : sans effet pour lui. *Recommandation : garder ainsi.* **Gardé.**

**Vérifications de rendu :** l'utilisateur a refusé le smoke (`just smoke`) pour ce
chantier ; le changement de qualité depuis le titre (`resize_shadows` hors partie) a été
vérifié par son propre essai, sur ordinateur et sur téléphone, en plus de la capture
instrumentée de T4.

**Risques restants :**
- Échap pendant un glissé (clavier et doigt ensemble) : le bouton est dessiné sous le
  doigt pendant le départ de l'écran au lieu de glisser à son cran, et le son d'essai ne
  part pas ; sans conséquence sur la valeur.
- Le son d'essai part en même temps que la rampe de 30 ms du bus : son tout début est
  au niveau précédent (inaudible en pratique).
- Les crans bas sur le haut-parleur d'un téléphone (décision 7) : déjà essayés par
  l'utilisateur, la table reste réglable.

## Journal

- 2026-12-16 — Fiche écrite par le chef de projet (Brouillon), à la demande de
  l'utilisateur. Décisions 1 à 11 à valider.
- 2026-12-16 — Décisions 1 à 11 validées par l'utilisateur telles quelles ; statut
  Planifié. Ne pas lancer de sous-agent sans sa demande.
- 2026-12-16 — Statut En cours : T1 (maquette de l'écran Réglages dans la galerie)
  confiée à un sous-agent, à la demande de l'utilisateur.
- 2026-12-16 — T1 faite (sous-agent) : `drawSettings` refait (trois lignes, curseurs à
  6 crans, sélecteur « ‹ Auto › »), paramètres d'URL, `SETTINGS_C32` à part de
  `MENU_STYLE`, petit téléphone en paysage dans la galerie. Choix 12 à 15 à confirmer
  (surtout la place des crédits en paysage). Reste : pause de validation, puis T2.
  Pièges : la charte JS est comparée membre à membre à `kMenuStyle` (d'où l'objet à
  part) ; « ‹ › » absents de l'atlas (flèches = icône « play ») ; la maquette n'a pas
  le clavier (flèches gauche/droite : T3, T4).
- 2026-12-16 — Pause après T1 : l'utilisateur valide la maquette et les choix 12 à 15,
  avec l'option (b) étendue à toutes les tailles d'écran (les crédits
  dans leur propre écran, ouvert par un bouton « Crédits »). Suite : T2 à T4 (code du
  jeu), par un nouveau sous-agent, à la demande de l'utilisateur.
- 2026-12-16 — T2, T3, T4 faites (sous-agent). T2 : réglages sauvegardés (`music_level`,
  `effects_level`, `quality`), migration des interrupteurs de C17. T3 : maquette mise à
  jour d'abord (bouton « Crédits », écran des crédits depuis les réglages), puis
  curseurs à 6 crans, gain des bus (table 0 · 0,10 · 0,20 · 0,35 · 0,60 · 1), son
  d'essai, écran des crédits à part (`GameScreen::Credits`, `view::CreditsScreen`).
  T4 : sélecteur, `view::QualityPolicy`, application immédiate, priorité de
  `--quality=`. Choix 16 à 20 à confirmer. Reste : pause d'essai par l'utilisateur
  (ordinateur et téléphone), puis T5. Pièges : la charte JS est comparée membre à
  membre à `kMenuStyle` (verser JS et C++ ensemble) ; un toucher sur le libellé d'un
  curseur ne doit rien faire (zone de la piste seulement) ; `resize_shadows` au titre
  marche (vérifié par une capture instrumentée), mais l'essai de l'utilisateur sur
  téléphone reste à faire ; le premier lancement après C32 réécrit une fois les
  réglages (les niveaux remplacent les interrupteurs).
- 2026-12-16 — Pause d'essai : l'utilisateur valide le résultat de T2 à T4 et les
  choix 16 à 20. Reste : T5 (relecture par un sous-agent neuf), puis la validation
  finale.
- 2026-12-16 — T5 faite (sous-agent neuf) : relecture qualité de tout le chantier, voir
  « Relecture qualité (T5) ». Corrigé : la caméra des Crédits (plan du titre), les
  constantes des niveaux liées à la compilation, AGENT.md §8 (crédits). Propositions 1 à
  3 à valider (surtout la 1 : touche tenue sur Graphismes). Reste : validation finale
  par l'utilisateur.
- 2026-12-16 — Propositions 1 à 3 de T5 validées par l'utilisateur telles que
  recommandées : la 1 est faite (la répétition d'une touche tenue est ignorée sur
  Graphismes, test), la 2 et la 3 sont gardées. Smoke refusé par l'utilisateur ; le
  changement de qualité depuis le titre est vérifié par son essai. Reste : validation
  finale.
- 2026-12-16 — **Chantier terminé**, validé par l'utilisateur (version 0.23.0). Pas de
  smoke, à sa demande : le changement de qualité depuis le titre a été vu à son propre
  essai. Restent ajustables à l'écoute : la table des gains des 6 niveaux.
