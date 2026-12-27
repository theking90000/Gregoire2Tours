# C42 — Tutoriel du premier vol

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J5 | C03, C09, C14, C38 |

## Objectif

Apprendre à piloter en jouant dès la première partie. L’avion approche lentement
de quelques obstacles simples. Le jeu montre le geste, ralentit puis attend
le joueur si nécessaire. Au bout de 30 secondes au plus, le vol continue
normalement. Le tutoriel ne revient jamais sur ce profil.

## Décisions du propriétaire — 25/12/2026

- Une seule séquence, au début de la toute première partie.
- Montrer le geste à faire à l’approche de chaque obstacle. Ralentir le vol,
  puis l’arrêter avant le choc tant que le geste attendu manque.
- Limiter le tutoriel à 30 secondes. Aucun rappel après un échec, un abandon,
  un changement de décor ou une relance du jeu.
- Conserver les réglages actuels de vitesse et de difficulté hors tutoriel.

## Déroulé

| Obstacle | Geste montré | Résultat |
|---|---|---|
| Piliers au centre et à droite | Glisser vers la gauche | L’avion change de voie. |
| Bloc bas | Glisser vers le haut | L’avion saute par-dessus le bloc. |
| Traverse basse | Glisser vers le bas | L’avion passe dessous. |
| Portion dégagée après la traverse (C46) | « Hoverboard » puis « Double tap » ou « Double clic » | Un Hoverboard d’essai se déploie gratuitement. |

Afficher l’action en ivoire et la commande en jaune directement dans le
décor, un peu au-dessus du centre de l’écran. Une fois la consigne en
place, garder le texte fixe. Laisser l’obstacle visible.

Pour les trois esquives, une flèche dorée indique la direction du geste.
Un court sillage accompagne son mouvement. Sur écran tactile, le doigt
glisse le long de la flèche en laissant sa pointe visible. Pour le
Hoverboard, deux impulsions sur l’icône montrent le rythme du double
appui. Elles sont espacées de 0,24 s.

Dès le bon geste, l’appliquer une seule fois et reprendre le vol, même
si le joueur agit pendant le ralenti. Un autre geste ne valide pas
l’étape. Retirer l’aide dès le déploiement du Hoverboard et montrer
la durée restante. Garder les achats désactivés pendant ce vol.

**Durée maximale.** Compter 30 secondes réelles à partir du début
du vol guidé, attente et ralenti compris. À l’échéance, même si le joueur
n’a pas bougé, retirer l’aide et reprendre sur une portion dégagée. Le joueur
ne doit pas s’écraser à cause de la fin du tutoriel.

## Interfaces et périmètre

- C03 fournit les gestes et les touches. Pendant l’arrêt, continuer à lire
  les commandes et à animer l’indication pendant que l’avion et le monde restent figés.
- `app::GameProgress::first_departure` écrit `departed` dès le décollage pour
  mémoriser le premier départ même en cas de fermeture avant le score. Un profil
  ayant déjà joué avant la mise à jour passe directement au vol normal.
- `world::World::start_tutorial` place trois rangées dans l’approche du décor.
  `clear_tutorial` dégage la voie à l’échéance. `app::GameFlow::flight_frame`
  règle le temps de simulation et `view::FlightHint` donne au HUD le geste à montrer.
  Sur Android et dans les navigateurs qui signalent un pointeur principal
  peu précis (`pointer: coarse`), le doigt animé et les consignes de glissement
  sont actifs dès le départ. Un toucher, même sur le titre, active aussi ces
  consignes pour tout le tutoriel. Un clic ou une touche ne les remplace plus.
  Sur ordinateur sans interaction tactile, les consignes indiquent les touches.
- C09 et C38 peuvent déjà placer un obstacle inédit dès le premier tronçon.
  Garder cette génération ordinaire sans déclencher d’aide sur les vols suivants.
  Conserver le parcours commun du défi du jour (C31).
- Réutiliser les obstacles et les collisions existants. Aucune modification
  des modèles, de la vitesse générale ou de la courbe de difficulté.

## Tâches

- [x] T1 — Préparer les trois exemples et le passage au vol libre. Préciser
  le cas où le tout premier départ est un défi du jour.
- [x] T2 — Réserver la séquence au premier départ. Vérifier les profils existants,
  l’abandon et le redémarrage en cours de séquence.
- [x] T3 — Montrer les gestes, ralentir, attendre puis exécuter la commande.
  Vérifier la réponse anticipée, le mauvais geste et l’absence de réponse.
- [x] T4 — Vérifier les cinq décors, le tactile et le clavier, puis une deuxième
  partie et une relance.

## Critères de fin

- Le joueur franchit les obstacles avec ses propres gestes. Il peut agir
  dès l’apparition de la consigne et ne percute rien pendant l’attente.
- La séquence se termine au dernier geste ou à 30 secondes au plus tard.
- Aucun vol ultérieur ne déclenche de consigne, de ralenti ou d’arrêt guidé.

## Journal

- 2026-12-25 — Création du brouillon à la demande du propriétaire.
- 2026-12-25 — Le propriétaire limite le tutoriel à la première partie et
  à 30 secondes. Cette décision remplace les pistes de rappels entre les vols.
  Le décompte pendant l’arrêt et la sortie dégagée restent proposés.
- 2026-12-25 — Le propriétaire valide les trois gestes, le délai de 30 secondes
  attente comprise et la reprise dégagée. Lancement en une passe avec tests ciblés.
- 2026-12-25 — T1 à T4 terminées, version 0.34.0. Le premier défi garde son
  parcours sans aide et compte comme premier départ. Les options qui faussent
  la partie désactivent le tutoriel. Pour l’essayer sur un profil neuf,
  `just dev --save=memory --seed=3` puis lancer une partie ordinaire.
- 2026-12-25 — 112 tests ciblés réussis en natif, dont les gestes simulés
  dans les cinq décors, la pause, les profils existants et la fermeture.
  En paysage dans le canyon, une mauvaise direction laisse la première consigne
  visible. Gauche, haut puis bas permettent de franchir les trois obstacles.
  En portrait sans commande, la voie se dégage à 30 s. La copie du profil
  enregistrée au décollage ouvre un vol ordinaire dès la relance.
- Les journaux sont dans `build/c42/validation/` sur ce clone. Les trois essais
  graphiques quittent avec le code 1 à la fermeture de l’affichage privé.
  LeakSanitizer signale les mêmes 368 octets que pendant C40. Pas de test
  sur téléphone physique ni de vérification web ou exhaustive pour cette passe.
- 2026-12-25 — À la demande du propriétaire, suppression du panneau et des
  repères de progression. L’action en ivoire et la commande en jaune restent
  fixes pendant que la flèche montre le geste. Contrôle en paysage dans le
  canyon et en portrait sur la côte, avec un test de mise en page à 280 points
  de large. La limite de 30 s et les règles du premier départ restent inchangées.
- 2026-12-25 — À la demande du propriétaire, priorité au glissement sur mobile
  pour les trois gestes, y compris après une pause. La flèche animée montre
  la direction. Le texte indique « Glissez à gauche », « Glissez vers le haut »
  ou « Glissez vers le bas ». Détection web contrôlée séparément dans Chromium
  en simulant téléphone, tablette et ordinateur.
- 2026-12-26 — [C46](C46-tapis.md) ajoute une quatrième commande
  à la demande de l’utilisateur. L'essai gratuit préserve les pièces et le
  stock du profil. La limite globale reste de 30 secondes.
- 2026-12-26 — Finition des quatre consignes demandée pendant C46.
  La main dégage la pointe de la flèche et montre les deux appuis sur
  le Hoverboard. Contrôle du premier vol en WebGL2 dans Chromium à
  393 × 852, 280 × 540 et 500 × 280. Comparaison sur la graine 3 dans
  `build/c46/polish/Comparaison.mp4`. Les 77 groupes de `just test` et
  les 23 tests ciblés passent. Aucun changement de geste ou de durée.
