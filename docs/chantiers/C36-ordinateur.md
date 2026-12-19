# C36 — Version ordinateur

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Brouillon | Sortie 1.0 | C20, C34, C35 |

## Objectif

Le jeu se télécharge et se joue sur ordinateur, sans navigateur : une appli macOS
(`.app`), un programme Windows et un programme Linux. À chaque version (étiquette
`v0.N.0`), GitHub les construit et les attache à la Release GitHub de la version, à
côté de l'APK Android (C35). On décompresse, on lance, on joue au clavier et à la
souris, en fenêtre ou en plein écran ; la sauvegarde est gardée d'une version à
l'autre.

## Périmètre

**Dans le périmètre :**
- le jeu trouve ses données (`assets/`, `CHANGELOG.md`) **à côté du programme**
  (dans le `.app` sur macOS), et plus par le chemin du dépôt fixé à la compilation ;
- une préconfiguration CMake de distribution par système ;
- **macOS** : `.app` avec icône et nom, universel (Mac Apple et Intel), en `.zip` ;
- **Windows** : `Gregoire2Tours.exe` + données, en `.zip`, icône du programme ;
- **Linux** : programme + données, en `.tar.gz` ;
- construction **par GitHub Actions** sur étiquette, archives attachées à la Release
  (job séparé, comme l'APK : un échec n'empêche ni le site ni l'APK) ;
- les petites corrections pour que le jeu compile et se lance sous Windows et Linux
  (dettes connues du §7 : `fopen` d'un chemin sous Windows, lecture d'un dossier sous
  Linux).

**Hors périmètre** (et chantier qui s'en charge) :
- signature et notarisation macOS, signature Windows (plus tard : voir « Risques ») ;
- installateurs (`.dmg`, `.msi`, AppImage, Flatpak), stores (Steam, Mac App Store) :
  plus tard, à la demande ;
- mise à jour automatique dans le programme (on retélécharge la nouvelle version) ;
- manette (idée du §7).

## Décisions de conception

1. **Construction seulement sur GitHub** (même principe que C35) : les trois
   versions sont construites par les machines GitHub (macOS, Windows, Linux).
   L'ordinateur de l'utilisateur continue de construire pour ses essais habituels
   (`just dev`), mais rien n'y est installé pour Windows ou Linux.
2. **Données à côté du programme** : au lancement, le jeu cherche `assets/` près de
   son exécutable (`Contents/Resources` dans un `.app`). Le chemin du dépôt reste
   utilisé pour `just dev`, pour ne rien changer au travail quotidien.
3. **Rendu natif de chaque système**, déjà prévu par sokol et nos shaders : Metal sur
   macOS, Direct3D 11 sur Windows, OpenGL sur Linux. Rien à réécrire.
4. **macOS universel** (Apple et Intel) dans un seul `.app` : coût faible, un seul
   fichier à donner.
5. **Windows avec Clang** (`clang-cl`), le compilateur du projet, pour éviter les
   surprises de C++23 avec un autre compilateur.
6. **Sauvegarde** : déjà au bon endroit sur chaque système (C30 : `Application
   Support` sur macOS, `%APPDATA%` sur Windows, dossier XDG sur Linux) ; rien à
   changer, à vérifier.
7. **Pas de signature pour l'instant** : au premier lancement, macOS et Windows
   préviennent que l'éditeur est inconnu ; `docs/PUBLIER.md` explique comment ouvrir
   quand même (macOS : Réglages système → Confidentialité et sécurité → « Ouvrir
   quand même » ; Windows : « Informations complémentaires » → « Exécuter quand
   même »).
8. **Envois sur GitHub autorisés pendant C36** (à valider) : `git push`, `git push
   --tags`, lancement de workflows, Releases brouillons d'essai supprimées ensuite.
   Pas d'étiquette de version posée par le sous-agent ; dépôt **privé**.
9. **Vérification sans lancement sur Windows et Linux** (comme C35) : construction
   verte, contenu des archives, et un essai `--help` ou équivalent qui ne demande pas
   d'écran. Le `.app` macOS est lancé par l'utilisateur sur son Mac à la pause.

## Interfaces

Tenue à jour au fil des tâches.

## Tâches

- [ ] T1 — Données à côté du programme : recherche de `assets/` près de
  l'exécutable (et dans le `.app`), repli sur le chemin du dépôt pour `just dev` ;
  préconfiguration de distribution. *(critère : `just test` ; le programme de
  distribution, déplacé dans un autre dossier avec ses données, les trouve)*
- [ ] T2 — macOS : `.app` universel (icône, nom, numéro de version), workflow
  « Ordinateur » lancé à la main, `.zip` en pièce jointe. *(critère : exécution
  verte ; le `.app` contient les deux architectures et les données)*
- [ ] T3 — Windows et Linux : le jeu compile et s'assemble sur les deux machines
  GitHub (dettes du §7 corrigées), `.zip` et `.tar.gz` en pièces jointes. *(critère :
  exécutions vertes ; contenu des archives vérifié)*
- [ ] T4 — Release sur étiquette : job dans « Publier », les trois archives attachées
  à la Release avec l'APK. *(critère : Release brouillon d'essai avec les quatre
  fichiers, vérifiée puis supprimée)*
- [ ] T5 — Mode d'emploi : `docs/PUBLIER.md` (télécharger, lancer malgré
  l'avertissement, où est la sauvegarde), `AGENT.md`. *(critère : la procédure décrite
  est celle de T4)*
- ⏸ Pause : validation par l'utilisateur (il télécharge le `.zip` macOS de l'essai,
  lance le `.app` sur son Mac et joue)

## Critères de fin

- Envoyer une étiquette ajoute à la Release les versions macOS, Windows et Linux.
- Sur ton Mac, le `.app` téléchargé se lance (après l'avertissement) et se joue, avec
  sa sauvegarde.
- `just dev` marche comme avant.

## Risques et questions ouvertes

- **Avertissements de sécurité** sans signature : gênant pour un joueur, pas
  bloquant. Signer pour macOS demande un compte développeur Apple (99 $/an) ; pour
  Windows, un certificat payant. Plus tard.
- **Windows et Linux jamais lancés** avant qu'un joueur essaie (pas de machine pour
  ça) ; un défaut se corrigera en 0.N.x.
- **Linux** : dépendances du système (X11, OpenGL, son ALSA) à indiquer dans le mode
  d'emploi ; selon la distribution, il peut manquer quelque chose.
- **Minutes Actions** : les machines macOS et Windows de GitHub comptent plus de
  minutes que Linux (×10 et ×2 pour un dépôt privé) ; une publication coûtera plus
  cher (estimée en T4).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet.
