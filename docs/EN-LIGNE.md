# Essayer le jeu en ligne sur son ordinateur

Par défaut, le jeu fonctionne hors ligne. Pour essayer les comptes, la
sauvegarde partagée et le classement, lancer le serveur sur son ordinateur
et compiler le jeu avec son adresse. Aucune publication n’est nécessaire.

## 1. Lancer le serveur

Depuis la racine du dépôt, avec Go 1.23 ou plus récent et un compilateur C.
Le dossier de test reste à l’écart de la sauvegarde habituelle.

```sh
umask 077
mkdir -p build/j6
(cd server && go build -o ../build/j6/serveur .)
build/j6/serveur -db build/j6/comptes.db \
  -listen 127.0.0.1:8080 -origins http://localhost:5173
```

Laisser ce terminal ouvert. Pour simuler une coupure, arrêter le serveur
avec Ctrl+C, puis le relancer avec le même fichier. Pour conserver des données
durablement, utiliser un dossier privé et persistant hors de `build/`.
Le [guide du serveur](../server/README.md) décrit les sauvegardes, les
données enregistrées, les contrôles des scores et le protocole.

## 2. Préparer deux appareils de test

### Sur Fedora

Ouvrir un autre terminal à la racine du dépôt. Le client natif connecté
utilise les bibliothèques de développement de libcurl et d’OpenSSL 3
(`libcurl-devel`, `openssl-devel`).

```sh
cmake --preset native-debug -B build/j6/native \
  -DG2T_ONLINE_URL=http://127.0.0.1:8080
cmake --build build/j6/native --target g2t
build/j6/native/app/g2t --save-dir="$PWD/build/j6/pilote-a"
```

Pour le deuxième appareil, utiliser `pilote-b` au lieu de `pilote-a`.
Les deux dossiers conservent chacun leur identité. Le mode `--save=memory`
ne convient pas à cet essai.

### Dans le navigateur

Utiliser deux profils de navigateur distincts pour séparer leurs données.
Deux onglets du même profil partagent les mêmes données. Choisir un
navigateur qui prend en charge Ed25519 dans WebCrypto.

```sh
just web /greg/ http://127.0.0.1:8080
```

Ouvrir [le jeu local](http://localhost:5173/greg/). En cas de port
différent, corriger aussi `-origins` au lancement du serveur. L’adresse
`127.0.0.1` désigne toujours la machine qui lance le jeu. Pour un autre
ordinateur ou un téléphone, utiliser une adresse HTTPS accessible et une
origine web autorisée.

### Choisir le serveur à la compilation web

Le premier argument fixe le chemin du site. Le second indique l’origine
publique du serveur, sans chemin ni barre finale. Utiliser HTTPS, sauf
sur la boucle locale. Ces arguments sont communs à `just build`, `just web`
et `just web-https`.

```sh
just build /greg2/ https://api.example.org

# Définir les valeurs par défaut pour ce terminal
export G2T_WEB_BASE=/greg2/
export G2T_ONLINE_URL=https://api.example.org
just build

# Revenir au mode hors ligne pour une seule compilation
just build /greg2/ ""
```

Les arguments priment sur les variables d’environnement. Sans adresse
configurée, le jeu fonctionne hors ligne. Changer de serveur entraîne
une nouvelle compilation des deux variantes web et un cache distinct,
même si le commit est le même. L’adresse est intégrée aux fichiers
publics du jeu. Ne jamais y mettre de secret.

Sur GitHub Actions, la variable de dépôt `G2T_ONLINE_URL` définit le serveur
des deux sites web. Le [guide de publication](PUBLIER.md#héberger-le-jeu-sous-greg2)
décrit le ZIP pour `/greg2/` et les exécutables Linux du serveur.

## 3. Lier deux appareils

1. Sur A, ouvrir **Réglages → Compte → Créer un compte**.
   Choisir un pseudo public, confirmer et noter le **code de secours à huit
   chiffres**, zéros compris. Garder ce code hors de l’appareil et ne le
   communiquer à personne.
2. Sur B, demander la liaison. B affiche six chiffres valables trois minutes.
3. Sur A, saisir les six chiffres de B, y compris les éventuels zéros au
   début, puis approuver la liaison.
   N’approuver que le code affiché sur son propre appareil.
4. Sur B, actualiser le compte. Vérifier que les deux appareils affichent le
   même compte et deux identifiants d’appareil distincts.

Chaque appareil signe ses propres demandes. Il n’y a jamais de clé privée à
copier. En cas de perte d’un appareil, le retirer depuis un autre appareil
lié.

La suppression du compte efface les données actives sur le serveur. Elle
ne supprime pas les copies locales déjà présentes sur les appareils.

### Choisir ou changer son pseudo

La création d’un compte demande un pseudo public de 3 à 16 caractères.
Utiliser des lettres de A à Z sans accent, des chiffres, des tirets ou des
tirets bas. Les majuscules et les minuscules ne distinguent pas deux pseudos.
Si le pseudo est pris, en choisir un autre. Le compte est créé seulement
quand le serveur accepte le pseudo. Pour le changer ensuite, ouvrir
**Réglages → Compte → Modifier le pseudo**. Les anciens comptes sans pseudo
peuvent toujours en choisir un depuis ce même écran.

Le changement s’applique à tous les appareils liés. Il conserve le record,
le rang et la sauvegarde. L’ancien pseudo redevient disponible.

### Récupérer son compte

Si tous les appareils sont perdus, ouvrir **Réglages → Compte** sur un
appareil neuf.

- **Code de secours** demande le pseudo actuel et les huit chiffres. Si
  le pseudo a changé, utiliser le nouveau avec le même code. Pour un ancien
  compte sans pseudo, saisir l’identifiant affiché avec le code.
- **Ancien code** accepte les 32 caractères d’un ancien code encore valide,
  sans demander de pseudo.

**La récupération retire tous les anciens appareils et remplace le code de
secours.** Noter les huit nouveaux chiffres. Après cinq erreurs de code sur
le même compte, attendre 30 minutes avant de réessayer.

## 4. Retrouver sa progression

La synchronisation se fait entre les vols, au démarrage, à la liaison et
après une modification locale. Utiliser « Actualiser » pour récupérer les
derniers changements d’un autre appareil resté ouvert. Le jeu garde le meilleur record,
réunit les objets acquis et les missions terminées, additionne les compteurs
par appareil et retient le choix le plus récent d’avion ou de livrée.
La qualité, la musique et le volume des effets restent propres à l’appareil.

Pour un essai à deux, changer de livrée sur A et de volume sur B. Une fois
le profil envoyé par A, actualiser le compte sur B. La livrée doit suivre
le compte et le volume doit rester celui de B. En cas de coupure, la
progression reste sur l’appareil. À la reconnexion, le jeu relit les
changements de l’autre appareil avant d’envoyer la progression fusionnée.

Les achats restent disponibles hors ligne. Avec 200 pièces avant la coupure,
A peut améliorer l’aimant pour 150 pièces et B le bouclier pour 150 pièces.
Les deux achats sont conservés. Le solde disponible affiche zéro. Les
100 premières pièces gagnées ensuite comblent la différence.

En changeant de compte sur une installation déjà associée, vérifier le
compte affiché avant d’accepter la fusion de la progression locale.
Pour garder deux progressions distinctes, utiliser deux dossiers de
sauvegarde ou deux profils de navigateur.

Un dossier d’essai utilisé avec `--coins=` ou après une partie assistée
comptabilisée reste local, même au prochain lancement. Utiliser un dossier
distinct pour ce type d’essai. Le compteur de performances seul ne marque
pas la sauvegarde.

## 5. Consulter le classement

Le **trophée** de l’accueil affiche les dix premiers. La consultation
reste anonyme en invité. Une fois le compte lié, le jeu affiche aussi
le rang personnel, même au-delà de la dixième place. En cas d’égalité,
l’identifiant permanent du compte détermine l’ordre.

### Créer un compte après un vol

Sur un profil invité, le jeu garde le meilleur vol admissible sur cet
appareil pour ce serveur. Un vol inférieur, un abandon ou un essai assisté
ne le remplace pas. Le ×2 et le jetpack achetés en vol comptent.

Sur **le même appareil**, ouvrir **Réglages → Compte → Créer un compte**,
confirmer le pseudo et noter le code de secours. Dès que la création
et le rattachement du profil sont confirmés, le jeu envoie le résultat
automatiquement. Le trophée se met à jour après acceptation, même s’il
est déjà ouvert. Le rang dépend des autres scores à cet instant.

Lier l’appareil à un compte existant ou récupérer un compte permet de
retrouver sa progression. Ces opérations n’inscrivent pas le vol invité
au classement. Après le retrait d’un appareil, les résultats du profil
déjà lié ne passent pas à un nouveau compte.

### En cas de coupure

- **Création confirmée.** Revenir au menu une fois la connexion rétablie.
  Le jeu reprend la vérification de l’appareil et l’envoi du meilleur
  résultat en attente, même après redémarrage.
- **Confirmation de création manquante.** Dans **Réglages → Compte**,
  choisir **Actualiser**. Si le compte existe et que le code de secours
  manque, en demander un nouveau dans **Sécurité du compte**. Le jeu
  garde le record personnel. Sans confirmation de création, il ne peut
  pas attribuer le vol invité à ce compte. Si la création a échoué, le
  vol reste disponible pour une nouvelle tentative.

### Record personnel et score classé

Le classement retient le meilleur résultat accepté pour le compte, tous
appareils confondus. Le serveur vérifie ensemble les points, la distance,
la durée de vol hors pauses et le multiplicateur de départ. Il peut refuser
un résultat impossible, mais ne distingue pas un résultat inventé qui
respecte ces limites.

Jusqu’à la 0.41.0 incluse, un vol invité ne laissait pas assez
d’informations pour le classer après coup. Le record personnel reste
acquis. Pour entrer au classement, il suffit de terminer un vol admissible
avec le compte lié, même si le score est inférieur au record. Le jeu
reprend l’envoi des résultats complets déjà en attente pour ce compte.
