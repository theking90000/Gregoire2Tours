# C43 — Achat des améliorations des power-ups

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | J5 | C14, C15, C25 |

## Objectif

« J’ai 450 pièces. Au Hangar, je vois que mon aimant peut durer 22 secondes
au lieu de 20. Je dépense 150 pièces et il me reste 300 pièces. Dès mon
prochain vol, chaque aimant ramassé dure 22 secondes, quel que soit mon avion. »

## Périmètre

- Cinq bonus, chacun avec son propre niveau permanent de 1 à 6. Achat en
  pièces, sauvegarde locale, durée en vol et jauge à l'écran.
- Deux onglets dans le Hangar. Les appareils et leurs livrées restent ensemble.
  L'accueil garde sa place pour le futur bouton « Classement ».

Restent hors périmètre le classement et les règles de compétition (C29), la synchronisation
entre appareils (C28), les nouveaux bonus, les changements de fréquence ou de puissance
(C25), les nouveaux avions et livrées (C33). Aucun achat en argent réel.

## Décisions de conception

Le propriétaire a validé l'accès, l'interface et les prix le 2026-12-25 et
demandé de doubler les durées initiales. Il a validé les gains croissants
le même jour.

### 1. Accès par le Hangar

**Accueil → Hangar → Bonus**. Garder le bouton « Hangar » à sa place, avec
son nom et son avion. Tous les achats restent au même endroit. Aucun bouton
supplémentaire, pastille ou raccourci sur le solde de l'accueil.

Dans le Hangar, remplacer le titre fixe en haut à gauche par deux onglets
**Appareils | Bonus**. Le solde reste à droite. Les deux libellés sont toujours
visibles. L'onglet actif est bleu avec le texte jaune, l'autre gris avec le
texte blanc. On évite ainsi un écran de choix supplémentaire
et on ne cache pas les bonus au bout du défilement des avions.

- À l'entrée, ouvrir **Appareils** directement sur l'appareil équipé, comme
  aujourd'hui. Conserver le carrousel, les livrées et leurs gestes.
- Changer d'onglet par toucher, clic ou Tab. Garder l'aperçu au retour dans
  Appareils, même si on regardait un avion verrouillé. Les bonus sont accessibles
  dans tous les cas. Changer d'onglet n'équipe rien et ne déplace pas la caméra.
- « Retour » ou Échap depuis chaque onglet ramène à l'accueil en un geste.
  Si une confirmation est ouverte, la fermer d'abord et bloquer le reste de l'écran.

### 2. Comparer les cinq bonus avant de dépenser

Les cinq bonus sont regroupés comme les missions. Chaque ligne associe
le symbole du bonus en vol, son nom, sa durée actuelle, une jauge de
six segments et le prix du **prochain achat** en pièces.

Chaque segment vert correspond à un niveau acquis, y compris le niveau
offert. Sur la ligne sélectionnée, un liseré jaune indique le prochain
segment. Avec trois segments verts, l'aimant dure 26 s. Le prochain
achat le fera passer à 32 s pour 550 pièces.

- Toucher une ligne ou utiliser les flèches
  haut/bas change le détail sans dépenser de pièces. À l'ouverture, sélectionner
  le premier bonus améliorable, ou le premier si tous sont au maximum.
- En portrait, liste au-dessus du détail. En paysage, liste à gauche et détail
  à droite. Les cinq lignes restent visibles ensemble. Si la hauteur manque,
  masquer le grand titre. La flèche de retour et le bouton d'achat restent
  sous le détail, comme dans Missions.
- **Si le solde suffit**, « Améliorer » ouvre la confirmation du Hangar. Exemple
  « Aimant · Niveau 2 », « 20 s → 22 s », « 150 pièces », « Solde après achat
  300 pièces », puis « Annuler » et le prix sur le bouton vert. Entrée ouvre puis confirme
  sur un second appui distinct. Après achat, rester sur l'aimant, actualiser
  la jauge, le solde et le prochain prix, et faire briller le segment acquis.
- **Si le solde est insuffisant**, laisser le détail consultable, griser l'action et
  indiquer « Il manque 30 pièces » pour un solde de 120 et un prix de 150.
  **Au niveau 6**, afficher la durée finale et « Niveau max. » sans prix ni action d'achat.

### 3. Prix et durées des cinq bonus

Le niveau 1 est offert à tous, anciens profils compris. Il dure le double du
niveau 1 de C25. Chaque achat avance d'un seul niveau. Les prix restent
communs aux cinq bonus.

**Progression arithmétique des gains.** Chaque achat apporte
2 secondes de plus que l'achat précédent. Les cinq achats ajoutent 30 secondes
en tout. Le dernier apporte à lui seul 10 secondes. En doublant chaque gain
(progression géométrique), le dernier apporterait 32 secondes et l'aimant
atteindrait 82 secondes, ce qui laisserait peu de temps sans bonus.

| Niveau | Prix | Cumul | Gain | Postcombustion | Aimant, score ×2, super-saut | Bouclier au plus |
|---|---:|---:|---:|---:|---:|---:|
| 1 | Offert | 0 | — | 12 s | 20 s | 30 s |
| 2 | 150 | 150 | +2 s | 14 s | 22 s | 32 s |
| 3 | 300 | 450 | +4 s | 18 s | 26 s | 36 s |
| 4 | 550 | 1 000 | +6 s | 24 s | 32 s | 42 s |
| 5 | 1 000 | 2 000 | +8 s | 32 s | 40 s | 50 s |
| 6 | 1 500 | 3 500 | +10 s | 42 s | 50 s | 60 s |

- **Premier achat** après environ 3 vols à 57 pièces par vol (11 parties
  relevées dans [C31](C31-missions.md)). Un défi du jour réussi rapporte
  250 pièces et suffit à lui seul. La première livrée coûte 400 pièces.
- **Pour 750 pièces**, les cinq bonus passent au niveau 2.
  Avec 2 000 pièces, on peut pousser son favori au niveau 5 ou acheter le biplan.
- **Un bonus complet** coûte autant qu'une livrée rare, soit 3 500 pièces.
  Les cinq coûtent **17 500 pièces** pour 25 achats. À 140 pièces par vol
  (hypothèse de [C15](C15-boutique.md)), compter 25 vols pour un bonus,
  125 pour tous. À 57 pièces, compter environ 62 et 308 vols. Ces repères
  excluent les récompenses et les autres dépenses.

### 4. Effet en vol

Utiliser le niveau acquis à chaque départ, en partie ordinaire et en défi du
jour comme les autres avantages du profil. Aucun équipement supplémentaire.
Seule la durée change. Le bouclier absorbe toujours **un seul choc** et le
score ×2 double toujours le score. Reprendre le même bonus remet sa jauge
à sa durée pleine. Les autres bonus actifs gardent leur propre compte à rebours.

## Interfaces

La boutique et les règles partagent les mêmes durées.

- Galerie — `bun run --cwd tools/gallery dev`, puis
  [Interface → Hangar → Bonus](http://localhost:5180/interface.html?screen=shop&tab=bonus&shop=rich).
  Utiliser `shop=start` pour un petit solde et `device=small-landscape` pour
  le petit téléphone horizontal. Tab change d'onglet, haut et bas sélectionnent
  le bonus. Entrée propose puis confirme. Échap annule ou quitte le Hangar.
  La maquette ne lit et n'écrit aucune sauvegarde du jeu.
- `g2t/progress/shop.hpp` — `power_up_levels(profile)` lit les maximums
  `power.afterburner`, `power.magnet`, `power.double`, `power.super-jump` et
  `power.shield` de `Profile::best`. Niveaux bornés à 1…6, niveau 1 par défaut,
  clés inconnues conservées. `upgrade_price(level)` vaut zéro au maximum.
  `buy(profile, device, power_up, target)` n'accepte que le niveau suivant.
  La dépense rejoint `coins_spent`, sans changer le format de la sauvegarde.
- `app/game_shop.hpp` — `GameShop::upgrade` enregistre l'achat réussi
  immédiatement. `levels()` fournit les cinq niveaux à la création du jeu et
  à chaque départ via `Game::set_power_up_levels`, défi et nouvelle partie inclus.
- `g2t/rules/game.hpp` — `PowerUpRules::levels` suit l'ordre de `world::PowerUp`.
  `duration(bonus, niveau)` pour la boutique et `duration(bonus)` pour le vol
  et les jauges utilisent la même table `durations`.
- `g2t/world/power_ups.hpp` — `SkyCoins` suit jusqu'à 1 024 pièces dans 128
  octets de bits. Les rangées se prolongent pendant l'accélération. L'espacement
  reste à 120 m sauf si la projection à la vitesse finale menace de dépasser
  cette capacité. Le parcours des pièces visibles commence à la rangée voulue.
- `g2t/view/shop_screen.hpp` — `ShopFrame::bonuses` contient cinq offres
  `ShopBonus`. `ShopScreen::bonuses()` indique l'onglet et `selected_bonus()`
  donne la sélection. Après confirmation, `ShopInput::upgrade` transmet un
  `UpgradeOrder` avec le bonus et le niveau visé via `GameFlow::take_shop`.
  Le profil reste hors de la vue. `ShopLayout` expose les zones des onglets,
  des cinq lignes et du détail. `bonus_gauges` et `bonus_faces` délimitent
  les jauges et les icônes. Chaque segment reprend `view::progress_bar` de
  Missions.
- `g2t/view/hud.hpp` — `power_up_badge` dessine le même symbole au Hangar
  et en vol. La jauge de temps n'apparaît qu'en vol.

## Tâches

Réalisation en une passe à la demande du propriétaire le 2026-12-25.
T1 à T5 sont livrées. Les cases de contrôle restent ouvertes tant que
`just check` échoue sur le dépôt. Le journal détaille les essais séparés.

- [ ] T1 — Maquette interactive dans la galerie de C15. Vérifier les deux
  onglets, la confirmation, le manque de pièces et le maximum en portrait
  et paysage, dont une largeur utile de 280 points.

- [ ] T2 — Achats et sauvegarde. Tester les 25 passages, l'ancien profil,
  la relecture, le solde exact, le refus à une pièce près, le niveau maximal
  et deux confirmations du même niveau. Un refus ne modifie rien.
- [ ] T3 — Appliquer la nouvelle table au départ et aux jauges. Tester les 30 durées,
  deux bonus simultanés de niveaux différents, une reprise, le premier choc
  du bouclier et le niveau 1 doublé sans achat sur un ancien profil.
- [ ] T3b — Vérifier les 42 s de postcombustion à grande vitesse. Adapter si
  nécessaire la gestion des pièces en altitude pour conserver des rangées
  jusqu'à la descente sans dépasser la capacité de stockage. Vérifier la
  reprise du pilotage et l'atterrissage.
- [ ] T4 — Intégrer les onglets et le détail au Hangar, avec commandes tactiles,
  souris et clavier. Vérifier l'achat de bout en bout, le retour, le maintien
  de la sélection, les achats d'avions et livrées et l'absence de débordement.
- [ ] T5 — Vérifier sur profil isolé un achat suivi d'un vol ordinaire, d'un
  défi et d'une relance. Comparer les durées annoncées et jouées, vérifier
  l'accueil intact et présenter le résultat pour validation finale.

Avant chaque case cochée, appliquer les contrôles de `AGENT.md` §10 dont
`just check` adapté à la tâche. Pour l'essai du propriétaire dans le Hangar
sans toucher à sa sauvegarde, utiliser `just dev --save=memory --coins=450`.
La persistance après fermeture se vérifie séparément sur un profil de test.

## Critères de fin

- Depuis l'accueil inchangé, j'atteins les bonus en deux pressions et je
  retrouve mes avions et mes livrées sans repasser par l'accueil.
- Je comprends ce que je gagne et combien il me restera avant de payer.
  Annuler ne coûte rien. Un achat ne peut être débité qu'une fois.
- Je retrouve mes niveaux en relançant le jeu et en changeant d'avion.
  L'amélioration ne touche que le bonus choisi et sa jauge correspond au temps annoncé.

## Risques et questions ouvertes

- À 42 s de postcombustion, le joueur survole longtemps les obstacles et
  les bonus au sol. Vérifier le rythme à l'essai.
- Le rythme et les décors ont changé depuis les relevés C15 et C31. Vérifier
  le temps du premier achat et l'intérêt des derniers niveaux à l'essai.
- Sur petit écran, tester « Postcombustion », les grands soldes et les zones
  tactiles. Un glissement de la liste ne doit jamais changer d'appareil.
- Pour C28, la fusion par maximum conserve le niveau mais deux achats hors
  ligne sur deux appareils peuvent cumuler leurs dépenses. Pour C29, décider
  si les compétitions imposent des niveaux communs.

## Journal

- 2026-12-25 — Brouillon demandé par le propriétaire. Proposition de deux
  onglets dans le Hangar pour préserver l'accueil, avec cinq prix communs
  de 150 à 1 500 pièces. En attente de validation avant T1.
- 2026-12-25 — Accès, interface et prix validés. Durées de départ doublées
  à la demande du propriétaire. Gains proposés de +2, +4, +6, +8 puis +10 s
  pour chaque bonus, à confirmer avant T1.
- 2026-12-25 — Gains validés et réalisation lancée en une passe. Prévenir
  le propriétaire dès que la maquette est prête et enchaîner sans pause.
- 2026-12-25 — T1 consultable dans la galerie. Vérification sous Chromium
  en portrait et petit paysage. Un achat de l'aimant fait passer le solde de
  9 800 à 9 650 et propose ensuite 22 à 26 s. Les 180 tests JS passent.
  Sur la base 6b0787c, le formatage de `flight.cpp` empêche déjà `just check`
  de passer. En exécution séparée, 929 tests natifs passent et 9 échouent
  avec le réglage de vitesse actuel, avant les modifications C++ de C43.
- 2026-12-25 — T2, T3 et T3b intégrées dans `b0552ea`. 89 tests ciblés
  réussis dont les 25 achats, la relecture du profil, les niveaux indépendants,
  les 30 durées et la reprise du pilotage après 42 s de postcombustion.
  L'essai en simulation à grande vitesse atteint la descente à 90 594 m.
- 2026-12-25 — T4 et T5 réalisées. Les 92 tests ciblés passent, dont six
  formats d'écran et la vérification d'un aimant à 26 s après relecture du
  profil en vol ordinaire, en défi du jour et en rejouant.
- 2026-12-25 — Essai WebGL2 dans Chromium avec une copie du profil de test
  `tests/data/save/profile.v1.json`. Annulation sans débit puis deux achats de
  l'aimant (700 → 550 → 250). Le niveau 3 et le solde de 250 pièces restent
  après rechargement. Vol ordinaire et défi lancés. Autre profil en mémoire,
  3 500 pièces dépensées pour la postcombustion, 42 s affichées au maximum.
  Contrôle en portrait, en paysage et à 280 points de large. Journaux et
  captures de ce clone dans `build/c43/`.
- 2026-12-25 — Clôture locale en 0.35.0. Annulation, confirmation et retour
  aux livrées vérifiés entièrement au toucher sous Chromium. Pas d'essai
  sur téléphone physique. WebGPU compilé uniquement. Les 180 tests JS et
  le formatage des fichiers C++ modifiés passent. Les 936 tests natifs
  réussis sur 945 incluent les sept nouveaux tests. Avec le réglage Linux
  `ASAN_OPTIONS=alloc_dealloc_mismatch=0`, les 9 échecs et 22 assertions
  en échec sont identiques à la base. `just check world web` s'arrête sur
  le formatage de `game/sim/src/flight.cpp`. Vérifié séparément, le contrôle
  du monde passe sur les 177 tronçons et 20 départs de 60 s. À 180 s,
  17 des 20 départs aux cimes signalent des placements comme avant C43.
- 2026-12-25 — Retouche demandée par le propriétaire après la 0.35.0.
  Dans le jeu et la galerie, les niveaux se lisent sur des jauges à six
  segments. Panneau, titre et retour reprennent la présentation de Missions.
  Prix et durées inchangés. Vérification en WebGL2 de 280 à 1 280 points,
  dont le bouclier au maximum. 106 tests natifs ciblés et 3 905 cas de
  disposition dans la galerie passent. Captures dans `build/c43/gauges/`.
