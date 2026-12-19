# Publier le jeu

Le jeu est en ligne à l'adresse **https://theking90000.github.io/Gregoire2Tours/**
(GitHub Pages). C'est GitHub qui construit le jeu et le met en ligne : il n'y a aucune
commande à lancer sur ton ordinateur, à part envoyer l'étiquette de la version.

Le dépôt reste **privé** ; seul le site est public.

## Publier une nouvelle version

Une version terminée porte une **étiquette** (`v0.25.0`…), posée par le chef de
projet à la clôture d'un chantier. Pour la mettre en ligne, l'envoyer sur GitHub :

```sh
git push origin main --tags
```

C'est tout. GitHub voit l'étiquette, construit le jeu (les deux versions web, WebGPU
et WebGL2) et le publie. Compter **5 à 6 minutes**. Le site passe d'un coup de
l'ancienne version à la nouvelle : personne ne voit un mélange des deux.

Pour suivre la publication :

- sur le site de GitHub : onglet **Actions** du dépôt, ligne « Publier » la plus
  récente (rond jaune : en cours ; coche verte : publié ; croix rouge : échec) ;
- ou dans le terminal : `gh run watch` (choisir la publication en cours).

Pour vérifier : ouvrir le site ; le numéro de version est affiché par le jeu (écrans
Nouveautés et Crédits). Le numéro de la version en ligne est aussi lisible à
https://theking90000.github.io/Gregoire2Tours/version.json.

## Revenir à la version précédente

Republier l'étiquette précédente, avec le bouton de GitHub :

1. onglet **Actions** → « Publier » (dans la liste de gauche) ;
2. bouton **Run workflow** à droite ;
3. laisser « Use workflow from » sur **main** ;
4. dans « Version à publier », écrire l'étiquette voulue, par exemple `v0.24.0` ;
5. **Run workflow**. Le site redevient cette version 5 à 6 minutes plus tard.

Ou dans le terminal :

```sh
gh workflow run publish.yml -f ref=v0.24.0
gh run watch
```

Pour remettre ensuite la dernière version : la même chose avec sa propre étiquette.
Les téléphones prennent la version republiée à leur lancement suivant, comme une
mise à jour.

Cas particulier : revenir à **`v0.24.0` ou avant** (versions d'avant cette
publication automatique). Ces versions ne savent ni se mettre à jour toutes seules
ni se lancer sans réseau. Après leur retour, puis la republication d'une version
récente, un appareil qui les a ouvertes peut encore les montrer pendant une dizaine
de minutes (le temps que le navigateur oublie la page) ; il reprend ensuite la
version en ligne. Rien de tel entre deux versions récentes.
On peut aussi publier `main` (le travail en cours, pas encore une version) pour un
essai : `gh workflow run publish.yml -f ref=main`. À éviter hors essai : `main` peut
contenir un chantier à moitié fait.

## Sur le téléphone

- **Installer** : ouvrir le site, puis sur iPhone (Safari) « Partager » → « Sur
  l'écran d'accueil » ; sur Android (Chrome) menu ⋮ → « Installer l'application »
  (ou « Ajouter à l'écran d'accueil »). Le jeu s'ouvre alors en plein écran, comme
  une appli.
- **Sans réseau** : après un premier lancement avec réseau, le jeu se lance aussi en
  mode avion (il garde sa version sur le téléphone).
- **Mises à jour** : à chaque lancement, avant de démarrer, le jeu demande au site
  quelle version est en ligne. Si c'est une autre, il la télécharge entièrement (la
  barre affiche « Mise à jour… ») puis la lance. Sans réseau, ou si le site ne répond
  pas en 3 secondes, il lance la version qu'il a gardée. Jamais de changement pendant
  une partie : une appli restée ouverte en arrière-plan garde sa version jusqu'au
  lancement suivant (la fermer tout à fait pour la relancer).
- **Sauvegardes** : elles sont rangées par adresse de site. Le record et les pièces
  gagnés sur l'ancien site (`/greg2/`) ne sont pas repris sur celui-ci. Un retour
  arrière ne touche pas aux sauvegardes.

## Quand une publication échoue

Une croix rouge dans l'onglet **Actions** (et un e-mail de GitHub). Le site, lui, n'a
pas bougé : il reste sur la version d'avant.

1. Cliquer sur la publication en échec, puis sur l'étape marquée d'une croix rouge
   (`build` ou `deploy`) : la fin du texte dit ce qui ne va pas.
   Dans le terminal : `gh run view --log-failed`.
2. Cas connus :
   - **« Build the web game »** en échec : le jeu ne compile pas sur la machine de
     GitHub (Linux). À donner tel quel au chef de projet ; le site n'est pas touché.
   - **« Install Emscripten »** ou **« Install … »** en échec : un téléchargement a
     raté (réseau de GitHub). Relancer : bouton **Re-run jobs** → **Re-run failed
     jobs**.
   - **« deploy »** refusé avec « not allowed to deploy to github-pages due to
     environment protection rules » : l'étiquette ne commence pas par `v`. Seules
     `main` et les étiquettes `v…` ont le droit de publier (Settings → Environments →
     github-pages).
   - « You have exceeded… » / plus de minutes : le compte a droit à 3 000 minutes par
     mois de machines GitHub ; une publication en prend environ 6.
3. Une publication qui tombe pendant qu'une autre tourne attend son tour (jamais deux
   à la fois).

## Comment c'est fait (pour les agents)

- Le workflow : `.github/workflows/publish.yml` (« Publier »). Il se lance sur une
  étiquette `v*` envoyée, ou à la main avec le champ `ref`. Il tourne toujours depuis
  le fichier de `main` mais construit la version demandée : on peut donc republier
  une étiquette plus ancienne que lui (comme `v0.24.0`, d'avant cette publication).
- Construction : `just build /Gregoire2Tours/` sur Ubuntu, Emscripten de
  `.emsdk-version` de la version publiée, bun et just aux versions fixées en tête du
  workflow ; pas de tests (ils restent locaux, `AGENT.md` §10).
- Ce que contient le site et comment la mise à jour au démarrage marche :
  `AGENT.md` §8 (« Une adresse par version », « Jeu sans réseau et mise à jour au
  démarrage ») et la fiche `docs/chantiers/C34-publication.md`.
- Réglages GitHub : Pages, source « GitHub Actions » ; environnement `github-pages`
  ouvert à `main` et aux étiquettes `v*`.

## Plus tard : ton serveur

L'envoi sur ton propre serveur par SSH (C34 T7) attend la création d'un utilisateur
dédié et de sa clé. L'ancien site `/greg2/` reste tel quel en attendant.
