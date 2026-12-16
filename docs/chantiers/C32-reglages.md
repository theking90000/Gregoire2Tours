# C32 — Réglages : qualité et volumes

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J5 (avant C15) | C17 (son, écran Réglages), C14 (réglages sauvegardés), C20 (profils de qualité) |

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

## Interfaces

À remplir au fil des tâches.

## Tâches

- [ ] T1 — **Maquette** dans la galerie : nouvelle version de `drawSettings`
  (curseurs, sélecteur, panneau à trois lignes, portrait et paysage, petit écran).
  *(critère : la galerie affiche la page « Interface » sans erreur ; captures pour
  la pause)*
- ⏸ Pause : validation par l'utilisateur (forme des curseurs et du sélecteur).
- [ ] T2 — **Réglages sauvegardés** : niveaux de volume (0 à 5) et qualité (Auto,
  Haut, Moyen, Bas) dans `progress`, migration des anciens interrupteurs, tests (anciennes
  clés, valeurs hors bornes, absentes). *(critère : `just test`)*
- [ ] T3 — **Volumes** : curseurs dans `SettingsScreen` (toucher, glisser, flèches),
  gain des bus selon la table des niveaux, son d'essai. *(critère : tests de l'écran
  et du passage niveau → gain ; `just check web`)*
- [ ] T4 — **Qualité** : sélecteur, application immédiate, Auto avec baisse et choix
  manuel sans baisse, priorité de `?quality=`. *(critère : tests du choix et de la
  baisse selon le réglage ; `just check web`)*
- ⏸ Pause : l'utilisateur essaie sur ordinateur et sur téléphone (`just dev`,
  `just web`) : écoute des 6 niveaux, changement de qualité, relance pour vérifier la
  sauvegarde.
- [ ] T5 — **Relecture qualité** courte par un sous-agent neuf. *(critère : rapport,
  corrections faites ou proposées)*
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Dans Réglages, je choisis Auto, Haut, Moyen ou Bas, et l'image change tout de suite.
- Je règle la musique et les effets sur 6 niveaux, chaque cran s'entend, 0 coupe.
- Après une relance, mes réglages sont toujours là ; mes anciens réglages
  (musique coupée, par exemple) ont été repris.
- L'écran tient sur mon téléphone, en portrait comme en paysage.

## Risques et questions ouvertes

- **Place à l'écran** : une troisième ligne raccourcit les crédits ; sur un petit écran
  en paysage, il faudra peut-être serrer (la maquette le dira).
- **Changer la carte d'ombre au titre** : `resize_shadows` n'a servi qu'en pleine
  partie (C20 T3) ; à vérifier depuis l'écran Réglages, plusieurs fois de suite.
- **Les niveaux sur le haut-parleur du téléphone** : les crans bas peuvent être
  inaudibles ; ajuster la table (décision 7) à l'écoute.

## Journal

- 2026-12-16 — Fiche écrite par le chef de projet (Brouillon), à la demande de
  l'utilisateur. Décisions 1 à 11 à valider.
- 2026-12-16 — Décisions 1 à 11 validées par l'utilisateur telles quelles ; statut
  Planifié. Ne pas lancer de sous-agent sans sa demande.
- 2026-12-16 — Statut En cours : T1 (maquette de l'écran Réglages dans la galerie)
  confiée à un sous-agent, à la demande de l'utilisateur.
