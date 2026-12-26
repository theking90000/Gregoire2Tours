# Service en ligne de Grégoire2Tours

Un seul processus Go et un fichier SQLite local en [mode WAL](https://www.sqlite.org/wal.html).
Le jeu hors ligne n'en dépend pas. Aucun déploiement n'est déclenché par ces commandes.

## Lancement local

Depuis `server/`, avec Go 1.23 ou ultérieur, un compilateur C et CGO actif.
Le pilote SQLite est inclus par le module Go.

```sh
go test ./...
go build -o server .
umask 077
./server -listen 127.0.0.1:8080 -db game.db -origins http://localhost:5173
```

En exploitation, placer le processus derrière un reverse proxy HTTPS qui
transmet `/v1/` sans réécriture. Garder l'écoute sur la boucle locale.
Donner à `-origins` la liste exacte des origines web autorisées séparées par
des virgules (protocole, hôte, port si nécessaire, sans chemin ni barre
finale). La liste vide refuse toute origine de navigateur. Les clients
natifs ne fournissent pas d'en-tête Origin.

## Installation sur Linux avec systemd

À partir de la première release contenant le serveur, télécharger le
script depuis [la dernière release](https://github.com/theking90000/Gregoire2Tours/releases/latest).
Il faut Bash, curl, jq, les utilitaires GNU usuels et systemd sur x86-64 ou ARM64.
Le script s'exécute sur la machine qui héberge le serveur.

```sh
curl -fL -O https://github.com/theking90000/Gregoire2Tours/releases/latest/download/greg2-deploy.sh
sudo bash greg2-deploy.sh 'https://theking90000.github.io,https://jeu.example.org'
```

Remplacer `https://jeu.example.org` par l'origine du site qui sert le ZIP,
sans `/greg2/`. Indiquer les sites qui affichent le jeu, pas l'adresse de
l'API. Sans argument, la première installation autorise uniquement GitHub
Pages. La liste est enregistrée dans `/etc/greg2-origins`. Relancer avec
un argument pour la remplacer.

Le script vérifie le SHA-256 du binaire fourni par [l'API GitHub](https://docs.github.com/en/rest/releases/releases#get-the-latest-release)
avant de remplacer `/usr/local/bin/greg2-server`. Le service `greg2.service`
démarre automatiquement, sous un compte dédié géré par systemd. La base
reste dans `/var/lib/greg2/game.db`. Le serveur écoute sur `127.0.0.1:8080`.
Configurer le proxy HTTPS pour transmettre `/v1/` à cette adresse.

Pour mettre à jour le serveur, relancer le script sans argument. Il conserve
les origines, démarre le service s'il est arrêté et ne le redémarre que si
le binaire, l'unité ou la liste des origines a changé.

```sh
sudo bash greg2-deploy.sh
systemctl status greg2.service
curl -f http://127.0.0.1:8080/v1/leaderboard
```

## Exploitation

Le serveur limite par adresse de connexion et minute à 240 requêtes, dont
12 pour la création, la liaison, l'approbation, la récupération et le
renouvellement du code de secours réunis.
Derrière un proxy le quota est partagé. Limiter aussi par IP réelle au proxy,
ne pas journaliser les corps ni les en-têtes de signature. Utiliser un
répertoire privé sur un disque local persistant. Les coûts sont ceux de la
machine, du disque et des sauvegardes. Aucun service externe à payer par joueur.

## Données et sauvegarde

Le compte conserve un identifiant aléatoire de huit chiffres hexadécimaux, les clés
publiques des appareils, l'empreinte du code de secours, le dernier profil
partagé, le pseudo et son meilleur score en ligne. Le classement
public expose l'identifiant, le pseudo choisi, le score et le rang. Les défis
et quotas par adresse restent en mémoire. SQLite conserve les échecs de
récupération par compte. Les codes de liaison expirent après trois minutes
et sont purgés à la prochaine création ou demande de liaison.
La suppression du compte efface ses données actives. Les copies de sauvegarde
suivent leur politique de rétention. Avant ouverture publique, définir le
responsable du service, un contact, la durée de conservation des copies et les
informations fournies au joueur.

Avec le client `sqlite3`, produire une [copie cohérente](https://www.sqlite.org/backup.html)
dans un répertoire privé hors du site, puis en vérifier l'intégrité.

```sh
umask 077
sqlite3 game.db ".backup 'snapshot.db'"
sqlite3 snapshot.db 'PRAGMA integrity_check'
```

Conserver des instantanés datés sur un autre disque protégé. Pour restaurer,
arrêter le service, garder l'ancien dossier intact et restaurer l'instantané
dans un **nouveau** dossier vide. Relancer avec `-db` pointant sur la copie.
Ne pas mélanger de vieux fichiers `-wal` ou `-shm` avec la copie. Une
restauration peut rétablir des droits révoqués ou des comptes effacés depuis
la copie. Vérifier ce point avant réouverture.

## Protocole HTTP v1

Une clé [Ed25519](https://pkg.go.dev/crypto/ed25519) par appareil.
La clé privée reste sur l'appareil. Toutes les valeurs binaires sont en
hexadécimal minuscule. Corps et réponses en JSON UTF-8. Utiliser HTTPS hors
boucle locale et ne pas suivre les redirections avec ces informations.

1. `POST /v1/challenge` avec `{"key":"…"}` (clé publique de 64 caractères).
   Réponse `{"challenge":"…"}` de 64 caractères, valable une minute, à usage unique.
2. Signer les octets de `g2t-v1\nMÉTHODE\n/chemin\ndéfi\n` suivis immédiatement
   du corps exact. Chaque `\n` représente un octet LF. Exemple sans corps,
   `g2t-v1\nGET\n/v1/devices\n…\n`.
3. Envoyer la requête avec les en-têtes `X-Key`, `X-Challenge` et
   `X-Signature` (128 caractères). Renouveler le défi à chaque tentative.
   POST prend `{}` par défaut, GET et DELETE n'ont pas de corps.

Les succès renvoient 200 et un objet JSON (`{}` par défaut).
Les erreurs renvoient `{"error":"code"}`. Les cas communs sont 400 `invalid`,
401 `unauthorized` (signature, défi, appareil non lié ou révoqué),
409 `conflict`, 413 `too_large`, 429 `rate_limited` et 500 `internal`.
Sur erreur réseau après une écriture, relire l'état avant de réessayer.

| Requête signée | Entrée et résultat |
|---|---|
| POST /v1/account | Crée un compte avec `{"username":"Pilote_7"}` et renvoie `{"username":"Pilote_7","recovery":"00123456"}`. |
| POST /v1/link | Nouvel appareil, renvoie `{"code":"012345"}`. Le code à six chiffres est une chaîne valable trois minutes. Une nouvelle demande remplace la précédente. |
| POST /v1/approve | Appareil déjà lié, `{"code":"012345"}` associe la clé du nouvel appareil. Conserver les zéros initiaux. Code inconnu, expiré ou utilisé, 404 `invalid_code`. Limite de 16 appareils. |
| GET /v1/devices | `{"name":"1234abcd","username":"Pilote_7","devices":["…","…"]}` contient les clés publiques liées. Le nouvel appareil peut vérifier son association ici. |
| PUT /v1/username | Définit ou change le pseudo du compte avec `{"username":"Pilote_7"}`. Renvoie le même objet. |
| POST /v1/revoke | `{"key":"…"}` révoque un autre appareil. Clé absente du compte, 404 `device_not_found`. |
| POST /v1/recovery | Remplace le code de secours et renvoie le même format que la création. |
| POST /v1/recover | Sur un appareil neuf, `{"username":"Pilote_7","recovery":"00123456"}` remplace **tous** les appareils par celui-ci et renvoie le pseudo et un nouveau code. |
| DELETE /v1/account | Supprime le compte, révoque tous ses appareils. |

Un appareil déjà associé ne peut ni créer un compte, ni demander une
liaison, ni récupérer un autre compte (409). En cas de perte de la réponse
de création ou de récupération, vérifier l'association avec `GET /v1/devices`
puis régénérer le code avec `POST /v1/recovery`.

### Code de secours

Mettre à jour le jeu et le serveur ensemble. Les anciennes versions du jeu
ne demandent pas de pseudo à la création et attendent un code de 32 caractères.

Conserver hors de l'appareil les huit chiffres, y compris les zéros initiaux.
La récupération demande le pseudo actuel sans distinction de casse. Pour un
ancien compte sans pseudo, le champ `username` renvoyé avec le code contient
l'identifiant permanent. Dès le choix d'un pseudo, seul celui-ci est accepté.
Les anciens codes hexadécimaux de 32 caractères restent utilisables avec
`{"recovery":"…"}` jusqu'à leur utilisation ou leur remplacement.

Le pseudo est public. Le seul secret est le code, dont le serveur conserve
une empreinte bcrypt. Un pseudo inconnu ou un code erroné renvoie 403
`invalid_recovery`. Après cinq erreurs de code sur le même compte, le serveur
refuse la récupération pendant 30 minutes (429 `recovery_limited`), même
après redémarrage. Un appareil lié peut toujours renouveler le code, ce qui
efface le compteur.

### Pseudo public

Le champ `name` est l'identifiant permanent du compte. Le champ `username`
est obligatoire à la création. Si le pseudo est refusé, aucun compte n'est
créé et le même appareil peut réessayer avec un autre pseudo. Pour les
anciens comptes sans pseudo, afficher `name` jusqu'au premier choix.
Un pseudo contient 3 à 16 lettres sans accent (A à Z, a à z), chiffres,
tirets ou tirets bas. Le serveur renvoie 400 `invalid_username` si le format
est incorrect et 409 `username_taken` si le pseudo appartient à un autre compte
ou correspond à un identifiant permanent, sans distinction de casse.

La table SQLite `usernames` est créée automatiquement au démarrage, y compris
pour les bases existantes. Changer de pseudo conserve le compte, les appareils,
le profil et le rang. L'ancien pseudo devient disponible. Prévenir les joueurs
que le pseudo est public.

### Profil partagé

Les opérations suivantes demandent un appareil lié et une signature.
Chaque corps de requête est limité à 2 Kio, sauf `PUT /v1/profile` (2 Mio,
échappement JSON compris).

- `GET /v1/profile` renvoie `{"revision":0,"profile":null}` pour un nouveau
  compte. Ensuite, `profile` est une **chaîne** contenant le fichier JSON
  complet du profil, en UTF-8, avec sa somme de contrôle. L'envoi sous
  forme de chaîne préserve les octets et les compteurs entiers de 64 bits.
- `PUT /v1/profile` prend `{"revision":0,"profile":"…"}` pour la première
  écriture, puis la dernière révision lue sur le serveur. Cette révision
  est indépendante de celle du fichier local. La réponse donne la nouvelle
  révision, par exemple `{"revision":1}`. Si la révision a changé, le serveur
  renvoie 409 `conflict` sans rien écraser. Relire, fusionner sur l'appareil
  puis réessayer avec la révision relue et un nouveau défi.

Le serveur limite le fichier décodé à 256 Kio et vérifie que le JSON
indique `"document":"profile"` et une version entière positive. L'appareil
vérifie la somme de contrôle, le contenu et la compatibilité de la version
avant toute fusion. Les réglages restent locaux.

### Score et classement

`POST /v1/score` prend quatre entiers positifs, par exemple
`{"score":125,"distance":1250,"duration_ms":6100,"multiplier":1}`.

- `score` et `distance` sont les points et les mètres du vol, arrondis
  chacun à l'entier le plus proche.
- `duration_ms` mesure le temps de simulation en vol hors pauses, en
  millisecondes, dans la limite de 24 heures.
- `multiplier` est le multiplicateur des missions au départ (1 à 30),
  avant le bonus temporaire qui double les points.

Le serveur renvoie 422 `implausible_score` si le résultat sort des bornes.
Il compare la distance à la durée en tenant compte des ralentissements,
de la courbe de vitesse et de la postcombustion (jusqu'à ×3). Il vérifie
les points à partir de la distance, de 0,1 point par mètre, du multiplicateur
et du bonus possible, avec une marge pour les arrondis. Ces bornes de
[scores.go](scores.go) sont à revoir si les règles de vol changent.
La signature identifie l'appareil. Un client modifié peut toujours inventer
un résultat plausible. Le serveur ne rejoue aucune partie et ne consulte
pas le profil pour valider un score. Le jeu doit exclure les parties aidées
par les outils de développement.

Un score accepté renvoie `{}`. Seul le meilleur score du compte est
conservé, même si plusieurs appareils envoient le même résultat.

`GET /v1/leaderboard` sans signature ni défi renvoie seulement `top`. Un
visiteur peut donc consulter les dix premiers sans créer de compte ni de clé.
Si l’un des en-têtes d’identité est présent, le serveur exige une signature
valide d'un appareil lié. La réponse signée contient aussi `me`, par exemple

```json
{
  "me": {"name":"1234abcd","username":"Pilote_7","score":125,"rank":1},
  "top": [{"name":"1234abcd","username":"Pilote_7","score":125,"rank":1}]
}
```

`top` contient au plus dix comptes, par score décroissant puis par identifiant
permanent croissant en cas d'égalité. Le premier a le rang 1. `me` indique le rang
du compte même au-delà du dixième. Sans score enregistré, son score et son
rang valent zéro et il est absent de `top`.
