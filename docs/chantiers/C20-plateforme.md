# C20 — Plateforme et performance

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J4 | C17 (son), C19 (compteur `?perf`), C21 (bord à bord), C30 (cycle de vie) |

Le stockage et la sauvegarde ont été séparés dans **C30** à la demande de l'utilisateur
(2026-12-14) : C20 garde la plateforme et l'optimisation.

## Objectif

Rendre le jeu **rapide et propre sur chaque appareil**. Quand le chantier est fini :

- on **connaît le coût du jeu** sur téléphone, avec un budget chiffré et un moyen de le
  mesurer, et la baisse vers 54 images/s est expliquée ;
- le jeu **s'adapte à l'appareil** : un profil de qualité (bas, moyen, haut) est choisi
  au démarrage et baissé tout seul si l'appareil peine ;
- le **jeu installé sur l'écran d'accueil de l'iPhone** s'affiche proprement ;
- la version web se télécharge plus vite, et la barre de chargement compte tout ;
- `just web` marche directement sur téléphone ;
- le son réagit plus vite (fil dédié au son, idée notée pendant C17).

## Périmètre

**Dans le périmètre :**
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
- stockage, sauvegarde, cycle de vie de l'app : **C30** ;
- **choix du profil de qualité dans l'écran des réglages** : à décider après la mesure
  (décision 1) ; par défaut, réglage automatique seul ;
- les vibrations du téléphone : idée en §7 (l'iPhone ne les permet pas depuis le web) ;
- les paquets natifs (signature, archive par système) : idée en §7 ;
- les niveaux de détail des modèles : idée en §7, à reprendre si la mesure le demande.

## Décisions de conception

Validées par l'utilisateur le 2026-12-15, telles que recommandées.

### Performance et qualité

1. **Budget de performance** : 60 images/s stables sur ton iPhone (et un Android
   moyen si tu en as un), pas plus de 1 % d'images au-delà de 20 ms sur une partie de
   3 minutes, chargement jusqu'au titre en moins de 3 s sur une connexion correcte. La
   mesure passe par `?perf` (C19), qui gagne un **enregistrement** d'une partie et un
   rapport. Le choix du profil dans les réglages se décidera après cette mesure.
2. **Profils de qualité** : bas, moyen, haut. Ils jouent sur la résolution (limite du
   `devicePixelRatio`), les ombres, le nombre de particules et la distance de vue.
   Choisi au démarrage selon l'appareil, baissé d'un cran si les images ralentissent
   longtemps (jamais remonté pendant une partie, pour éviter le va-et-vient). Option
   `--quality=` / `?quality=` pour forcer.
3. **Outils web** : `just web` construit et surveille aussi WebGL2 (fin de l'erreur
   « Failed to resolve import » sur téléphone) ; une option HTTPS locale permet
   d'essayer WebGPU sur téléphone.

### Son

4. **Fil dédié au son en natif** : sokol_audio en mode rappel, ordres du jeu passés
   par une file sans verrou ; viser 10 à 20 ms de délai (idée de §7).
5. **AudioWorklet sur le web : un essai mesuré d'abord** (recommandé) : un prototype
   compare le délai réel sur ton téléphone ; on l'adopte seulement s'il gagne nettement
   sans demander d'en-têtes spéciaux au serveur. Sinon, on garde l'actuel.
6. **Interrupteur silencieux de l'iPhone** : on garde le comportement actuel (le jeu
   se tait en mode silencieux, comme la plupart des jeux), sauf si tu préfères
   l'inverse.

## Interfaces

### Outils web (T1)

- `just web [base]` : compile `web-webgpu` et `web-webgl2`, puis les recompile l'un
  après l'autre (WebGPU d'abord) à chaque changement de `engine/`, `game/`, `app/`,
  `shaders/`, `cmake/` (watchexec), et lance `vite dev --host`. Plus de « Failed to
  resolve import ./generated/g2t-webgl2.mjs » sur téléphone. Coût : un changement de
  C++ compile deux fois (environ le double d'avant avant que le téléphone recharge).
- `just web-https [base]` : la même chose servie en HTTPS (`G2T_WEB_HTTPS=1` →
  `@vitejs/plugin-basic-ssl` dans `web/vite.config.ts`, certificat auto-signé gardé
  dans `web/node_modules/.vite/basic-ssl/`). Contexte sécurisé : WebGPU sur un
  téléphone qui l'a. Avertissement de certificat à accepter une fois sur le téléphone.
- La console de la page dit quelle version tourne (`g2t: WebGPU build` /
  `g2t: WebGL2 build (not a secure context: no WebGPU)`).
- Mode d'emploi sur téléphone : AGENT.md §8, « Ouvrir le jeu sur téléphone ».

## Tâches

Découpage des sous-agents : un pour T1 à T5 (outils web, performance, qualité, poids,
iPhone), un pour T6 (son), un neuf pour T7.

- [x] T1 — **Outils web** : `just web` avec WebGL2, HTTPS local. *(critère : `just
  build` ; l'utilisateur ouvre le jeu sur téléphone sans manipulation)*
- [ ] T2 — **Mesure de performance** : enregistrement d'une partie par `?perf`, rapport
  (images/s, pires images, mémoire, chargement), budget écrit ; enquête sur les
  54 images/s. *(critère : rapport sur ordinateur ; le reste à la pause)*
- ⏸ Pause : l'utilisateur mesure sur son téléphone, avec la commande donnée.
- [ ] T3 — **Profils de qualité** automatiques, baisse d'un cran si l'appareil peine,
  option pour forcer. *(critère : tests du choix et de la baisse ; `just check web`)*
- [ ] T4 — **Poids et chargement web** : poids du `.wasm` mesuré et allégé si utile
  (dont les ~38 Ko gzip du writer de yyjson ajouté par C30, précision 4 de sa fiche),
  téléchargement compté dans la barre. *(critère : chiffres avant / après)*
- [ ] T5 — **Mode installé sur iPhone** : barre d'état, fond de page, enquête sur le gel
  au glissement. *(critère : à la pause)*
- ⏸ Pause : l'utilisateur essaie le jeu installé sur l'iPhone et les profils de qualité.
- [ ] T6 — **Son** : fil dédié en natif ; prototype AudioWorklet mesuré ; choix de
  l'interrupteur silencieux. *(critère : tests du passage d'ordres entre fils, sans
  allocation ; délai mesuré)*
- ⏸ Pause : l'utilisateur écoute la réactivité, sur ordinateur et sur téléphone.
- [ ] T7 — **Relecture qualité** par un sous-agent neuf : AGENT.md, coût sur
  téléphone, fil du son (courses de données), solidité des profils de qualité.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Un rapport chiffré dit ce que coûte le jeu sur ton téléphone, et le budget est tenu
  (ou l'écart est expliqué et accepté).
- Le jeu choisit sa qualité tout seul et ne saccade pas sur ton téléphone.
- Le jeu installé sur l'iPhone s'affiche sans bande ni dégradé.
- `just web` s'ouvre sur téléphone sans manipulation.
- Le son réagit plus vite qu'à la fin de C17, sans craquement.

## Risques et questions ouvertes

- **Chantier large** : si la mesure de T2 révèle un gros problème de performance, il
  peut mériter son propre chantier ; le chef de projet le proposera alors.
- **AudioWorklet** : gain incertain sur téléphone ; c'est pour ça qu'on mesure avant
  d'adopter.
- **Gel au glissement en mode installé** : cause probablement côté iOS (C19 T3) ; on
  peut ne trouver qu'un contournement.

## Journal

- 2026-12-14 — Fiche écrite par le chef de projet (Brouillon). Après discussion, la
  partie stockage et sauvegarde est séparée dans **C30**, à la demande de
  l'utilisateur ; C20 garde la plateforme, l'optimisation et le son. Décisions 1 à 6
  à valider.
- 2026-12-15 — C30 et C14 terminés : la dépendance au cycle de vie (C30) est livrée.
  Ajouté à T4 : le coût du writer de yyjson (C30). Décisions 1 à 6 toujours à valider.
- 2026-12-15 — Décisions 1 à 6 validées par l'utilisateur telles quelles ; statut
  Planifié. Mise en œuvre plus tard, à la demande de l'utilisateur (ne pas lancer de
  sous-agent sans qu'il le demande).
- 2026-12-15 — Statut En cours : un sous-agent réalise T1 (outils web) et T2 (mesure de
  performance), jusqu'à la première pause.
