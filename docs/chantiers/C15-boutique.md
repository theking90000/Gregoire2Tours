# C15 — Boutique et livrées

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J5 | C02 (catalogue), C13 (menus), C14 (pièces, profil), C22 (atelier de modèles), C30 (sauvegarde) |

## Objectif

Les pièces servent enfin à quelque chose. Quand le chantier est fini :

- un bouton **« Hangar »** en bas de l'écran titre, à gauche de « Nouveautés », ouvre
  la boutique ;
- on y fait défiler des **livrées** inventées pour l'avion, et l'avion du titre la
  porte aussitôt : on la voit en vrai, en 3D, avant de l'acheter ;
- on **achète** avec ses pièces, puis on **équipe** la livrée de son choix ; on vole
  avec en partie ;
- tout est gardé d'un lancement à l'autre.

## Périmètre

**Dans le périmètre :**
- 8 livrées inventées pour l'avion actuel (dont celle d'aujourd'hui, offerte),
  fabriquées par le script de l'avion (`tools/assets/plane-model.mjs`) ;
- leurs prix, calibrés sur ce que gagne un joueur par partie ;
- l'écran boutique (maquette dans la galerie, puis le jeu), l'achat, l'équipement ;
- la sauvegarde de ce qui est acheté et porté (déjà prévue par C30 et C14).

**Hors périmètre** (et chantier qui s'en charge) :
- **les nouveaux appareils** (autres avions, et pas seulement des avions) : nouveau
  chantier **C33**, juste après (décision 1) ; la boutique de C15 est faite pour les
  accueillir ;
- traînées et effets de crash aux couleurs choisies : idée en §7 de la roadmap ;
- les livrées débloquées par les missions : **C31** ;
- tout achat en argent réel : jamais (pas prévu au projet) ;
- la synchronisation en ligne des achats : **C28**.

## Décisions de conception

Validées par l'utilisateur le 2026-12-16 (décisions 1 et 6 revues avec lui).

### Contenu

1. **La boutique est faite pour plusieurs appareils, pas seulement des avions** (demandé
   par l'utilisateur le 2026-12-16) : on choisit un appareil, puis une de ses livrées.
   C15 livre la boutique et les livrées de l'avion actuel ; **C33 — Nouveaux
   appareils** (avions et autres engins volants, tous inventés) vient juste après et
   les ajoute à la même boutique. *Chaque appareil est un vrai travail de
   modélisation (atelier C22) et d'équilibre (même boîte de collision pour rester
   juste) : séparer garde C15 d'une taille raisonnable.*
2. **8 livrées**, toutes inventées (décision du projet, 2026-12-06) : nom de compagnie,
   couleur principale, couleur d'accent, couleur du fuselage, monogramme sur la
   dérive. Celle d'aujourd'hui (« Aerolis ») reste offerte et portée par défaut. Une
   ou deux « rares » se distinguent par le fuselage (noir mat, doré…). La liste est
   proposée en T1, sur une planche, et **choisie par l'utilisateur**.
3. **Une `.glb` par livrée**, générée par le script existant (`buildPlaneMesh(livery)`),
   environ 50 Ko chacune avant compression. *Le moteur n'a rien à apprendre ; changer
   les couleurs à la volée demanderait du code de rendu nouveau pour un gain de poids
   faible.* Chargées à la demande (C02), pas au démarrage.

### Prix

4. **Prix par paliers, calibrés sur la mesure** : T1 mesure les pièces gagnées par une
   partie typique (simulation des parties de `world-check` et statistiques du profil).
   Cible : la première livrée après environ 3 parties, la plus chère après environ
   25. Trois paliers (ex. commune, belle, rare), chiffres proposés en T1.
5. **Pas de vente, pas de remboursement**, pas d'argent réel. *Simple et sans piège.*

### Écran

6. **Ouverture par un bouton « Hangar »** dans la rangée du bas de l'écran titre, à
   gauche de « Nouveautés » (demandé par l'utilisateur le 2026-12-16 ; la maquette de
   C13 le prévoyait déjà : bleu, icône avion) ; « Retour » revient au titre. Le « + »
   à côté des pièces, prévu par C13 et C14, n'est pas utilisé.
7. **Aperçu en vrai** : l'avion du titre porte la livrée regardée et tourne doucement ;
   l'interface montre une rangée de cartes (nom, pastilles de couleur, prix, ou
   « Équipée » / « Possédée ») qu'on fait défiler (doigt, flèches). *On juge une
   livrée sur l'avion, pas sur une vignette.* Avec un seul appareil, le choix de
   l'appareil n'apparaît pas encore ; C33 l'ajoute (onglets ou rangée d'appareils,
   prévus dans la maquette de T2).
8. **Achat en deux temps** : toucher le prix → « Acheter ? » → confirmer. Trop peu de
   pièces : le prix est grisé et dit combien il manque. *Pas d'achat par erreur.*
9. **Équiper** : toucher une livrée possédée la porte tout de suite. En quittant la
   boutique sans équiper, l'avion reprend la livrée portée.

### Sauvegarde

10. **Ce qui est déjà prévu par C30 et C14** : les livrées achetées dans un ensemble
    qui ne fait que grandir (`IdSet`), la livrée portée en « dernier choix »
    (`Latest`), la dépense en `coins_spent` (solde = gagné − dépensé). *Rien de
    nouveau à inventer, et prêt pour la synchronisation de J6.*

## Interfaces

À remplir au fil des tâches.

## Tâches

- [ ] T1 — **Livrées et prix** : 8 livrées proposées sur une planche de la galerie
  (l'avion sur la grille, avec le décor des cimes, comme en jeu) ; mesure du gain par
  partie et paliers de prix proposés. *(critère : la planche s'ouvre dans la galerie ;
  chiffres du gain dans la fiche)*
- ⏸ Pause : l'utilisateur choisit les livrées (noms, couleurs) et valide les prix.
- [ ] T2 — **Maquette de la boutique** dans la galerie (portrait, paysage, petit écran ;
  carte possédée, équipée, trop chère, confirmation d'achat). *(critère : la page
  « Interface » s'affiche sans erreur)*
- ⏸ Pause : l'utilisateur valide la forme de la boutique.
- [ ] T3 — **Livrées en modèles** : une `.glb` par livrée, catalogue (identifiant,
  nom, prix, palier), chargement à la demande. *(critère : `just assets` deux fois,
  mêmes octets ; tests du catalogue)*
- [ ] T4 — **Achat et équipement** dans `progress` : acheter (solde suffisant, une
  seule fois), équiper (seulement ce qu'on possède), lecture d'une sauvegarde abîmée.
  *(critère : `just test`)*
- [ ] T5 — **Écran boutique** dans le jeu, aperçu sur l'avion du titre, livrée portée
  en partie. *(critère : tests de l'écran ; `just check web`)*
- ⏸ Pause : l'utilisateur essaie (`just dev`, `just web`) : acheter, équiper,
  relancer, jouer avec sa livrée.
- [ ] T6 — **Relecture qualité** par un sous-agent neuf. *(critère : rapport,
  corrections faites ou proposées)*
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Le bouton « Hangar » ouvre la boutique ; j'y vois chaque livrée sur l'avion.
- J'achète une livrée avec mes pièces, mon solde baisse, je l'équipe et je vole avec.
- Après une relance, mes livrées et celle que je porte sont toujours là.
- Les prix me semblent justes : la première vite, la plus chère est un objectif.

## Risques et questions ouvertes

- **Poids du web** : 8 `.glb` d'environ 50 Ko ; chargées à la demande, elles ne
  ralentissent pas le démarrage, mais la boutique doit montrer un court chargement
  si une livrée n'est pas encore là.
- **Économie** : des prix mal calibrés rendent la boutique vide d'intérêt ou
  frustrante ; c'est pour ça que T1 mesure avant de proposer.
- **Place à l'écran en paysage** : l'avion à droite, les cartes à gauche, comme les
  autres menus ; la maquette le dira.

## Journal

- 2026-12-16 — Fiche écrite par le chef de projet (Brouillon), à la demande de
  l'utilisateur. Décisions 1 à 10 à valider ; nouveaux avions proposés en C33.
- 2026-12-16 — Retours de l'utilisateur : bouton « Hangar » à gauche de « Nouveautés »
  plutôt que le « + » des pièces (décision 6) ; livrées inventées validées ; prévoir
  des appareils différents, pas seulement des avions (décision 1 : boutique prête
  pour plusieurs appareils, C33 juste après).
- 2026-12-16 — Décisions 1 à 10 validées par l'utilisateur ; C33 (nouveaux appareils)
  ajouté à la roadmap, juste après C15. Statut Planifié. Ne pas lancer de sous-agent
  sans sa demande.
- 2026-12-16 — Chantier passé En cours ; T1 commencée (livrées et prix) par un
  sous-agent.
