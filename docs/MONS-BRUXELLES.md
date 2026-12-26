# Décors de Mons et Bruxelles

`just belgium` reconstruit les modèles et la [galerie hors ligne](../build/belgium.html).
Ouvrir cette dernière dans un navigateur avec WebGL 2. Un clic agrandit la vue.
Glisser pour tourner, pincer ou utiliser la molette pour zoomer. Les flèches passent
d’un modèle à l’autre dans la sélection. **Depuis la rue** donne une perspective
sur les huit compositions, la gare, la Polytech, la cité Houzeau et les bâtiments A, J et U.

| Dossier | Usage |
| --- | --- |
| [assets-src/models/belgium](../assets-src/models/belgium/) | Un GLB par objet, compressé comme ceux du jeu. L’[index](../assets-src/models/belgium/index.json) donne l’identifiant, le nom, les dimensions en mètres (largeur, hauteur, profondeur), le nombre de triangles et le poids en octets. |
| [build/belgium](../build/belgium/) | Les mêmes objets en glTF binaire sans compression, pour les éditeurs qui ne lisent pas les extensions `EXT_meshopt_compression` et `KHR_mesh_quantization`. |
| [tools/assets/belgium](../tools/assets/belgium/) | Géométrie d’origine, fonctions de [maçonnerie](../tools/assets/belgium/masonry.mjs) et [liste des groupes](../tools/assets/belgium/export.mjs). |
| [tools/gallery/belgium](../tools/gallery/belgium/) | [Assemblages](../tools/gallery/belgium/scenes.js) et vues. Les placements rapprochent des bâtiments pour juger les proportions. |

Les maillages sont construits en mètres, axe Y vertical, façade vers +Z, origine
au centre de la base. Ils utilisent les couleurs de sommets de l’atelier. Les
photos servent de références visuelles. Les arrières, dimensions et ornements
sont interprétés, en particulier les statues. Les vitres sont opaques ou ajourées.

## Composer un décor

- **Mons** regroupe vingt pièces. Pour prolonger la gare, tourner `mons.platform`
  et `mons.track` d’un quart de tour et les répéter tous les 24 m à partir de
  x = ±82 m. Les cinq quais ont pour z −36, −18, 0, 18 et 36 m. Les axes des
  sept voies sont à −41,95, −30,05, −23,95, −12,05, −5,95, 5,95 et 12,05 m.
  Poser la rame à y = 0,26 m. Les quais sont raccourcis dans `mons.station`.
- **Bruxelles** comprend dix-sept pièces. Les maisons de la Grand-Place sont
  indépendantes. La fonction `row` de la galerie les aligne sur leur façade
  en tenant compte des largeurs et des profondeurs de l’index.
- **Ixelles** réunit treize pièces autour de Flagey et des étangs. Le tram,
  l’arrêt, la friterie et les maisons peuvent être déplacés séparément.
- **Solbosch** comprend douze pièces. Pour le Janson, la vue de face montre
  l’ancienne Maison des étudiants, la vue depuis la rue donne sur la salle
  arrondie côté campus. Le bâtiment U se regarde depuis le square Groupe G.
  Les plaques Ua, Ub et Uc reprennent le dessin de celle d’Ud. Les bâtiments
  A, K, NB et S et le mobilier des allées complètent le campus.
- **Mobilier** réunit quatre éléments de rue communs aux lieux.

## Essayer les biomes

Les deux villes participent au tirage ordinaire et au défi du jour.
Pour piloter sur un départ précis sans affecter sa progression, utiliser
`just dev --biome=mons --seed=41 --save=memory` ou
`just dev --biome=bruxelles --seed=41 --save=memory`. Sur le web,
les paramètres correspondants sont `?biome=mons&seed=41&save=memory`
et `?biome=bruxelles&seed=41&save=memory`.

| Départ | Première manœuvre | Option de relecture | Ambiances |
|---|---|---|---|
| [Mons](chantiers/C54-mons.md) | Se baisser sous le portique, rester au centre | `--moves=down@3.70` | `mons-golden`, `mons-morning` |
| [Bruxelles](chantiers/C55-bruxelles.md) | Contourner les kiosques à gauche, revenir au centre | `--moves=left@3,right@8` | `bruxelles-clear`, `bruxelles-pearl` |

Sur une sauvegarde vierge, le tutoriel précède le parcours. Ajouter
l’option de relecture pour passer directement au premier tronçon et le
franchir automatiquement. Sur le web, ajouter `&moves=down@3.70` ou
`&moves=left@3,right@8`. L’option `--ambiance=` force une lumière pour
toute la partie. Pour tester les changements de ville et leurs
fondus, laisser la lumière libre et suivre le [guide des biomes](GUIDE-BIOMES.md#vérifier-le-passage-en-vol).

### Passer de la maquette au vol

La galerie conserve les 66 GLB détaillés. Le catalogue du jeu utilise
[des versions adaptées au vol](../tools/assets/cities.mjs). Chaque ensemble
latéral tient en un seul maillage de 1 000 triangles au plus.

- [Mons](../assets/world/biomes/mons.json) aligne six ensembles, dont la gare
  avec ses cinq quais et sa rame, le beffroi et les façades de la Grand-Place,
  la Polytech et la cité Houzeau. Le [lot 12](../tools/world/segments/lot-12.mjs)
  commence par `mons-station`.
- [Bruxelles](../assets/world/biomes/bruxelles.json) en place huit.
  Flagey et le tram font face aux étangs. Le U et le Janson encadrent
  l’avenue du campus, avec le A dans le prolongement. Le
  [lot 13](../tools/world/segments/lot-13.mjs) commence par `brussels-flagey`.
- Les deux lots fournissent chacun dix familles locales, soit dix-huit
  tronçons avec les miroirs. Les grilles partagées gardent un seul identifiant.
  Les monuments reviennent à intervalles fixes le long des dalles de 240 m,
  indépendamment du choix des obstacles. Les maquettes des fiches illustrent
  la composition et rapprochent certains monuments pour le cadrage.
- Les portiques, kiosques, bras de caténaire et immeubles de la grille
  portent les collisions. Le sol, les rails et les repères latéraux sont
  décoratifs. Les silhouettes conservent le niveau de la chaussée et les
  ouvertures des obstacles pendant le chargement.

Pour modifier les décors, partir de [mons-landmark.mjs](../tools/assets/families/mons-landmark.mjs)
ou [brussels-landmark.mjs](../tools/assets/families/brussels-landmark.mjs).
Régénérer avec `just assets` pour le vol et `just belgium` pour la galerie.
Rejouer `just segments` après toute modification des lots.

## Repères photographiques et plans

- [Gare de Mons, Train World, p. 7–8](https://trainworld.be/wp-content/uploads/2025/10/Gare-de-Mons_FR_V1.pdf#page=7),
  [vue du parvis](https://fr.wikipedia.org/wiki/Gare_de_Mons) et
  [quais, SNCB](https://press.sncb.be/la-gare-de-mons-sera-mise-en-service-ce-18-decembre).
  La galerie de 165 m se prolonge par deux auvents en éventail.
- [Polytech, 9 rue de Houdain](https://mumons.be/piecesdumois/des-oeuvres-a-la-faculte-polytechnique/),
  [cour](https://mumons.be/collection/patrimoine-artistique-et-monumental/) et
  [inventaire wallon](https://inventairepatrimoine.wallonie.be/fr/inventaire-regional-du-patrimoine/fiche/53053-INV-0359-02).
  Le modèle s’arrête aux trois ailes de la cour d’honneur et au jardin côté
  rue. Il conserve les neuf arcades du collège et le groupe Guibal-Devillez.
- [Cité Pierre Houzeau de Lehaie, 69 boulevard Dolez](https://web.umons.ac.be/fr/vie-campus/le-logement/les-residences/cite-pierre-houzeau-de-lehaie/),
  [photos, maquette et plans de René Panis](https://www.guides.archi/fr/projets/mons/cite-estudiantine-pierre-houzeau-de-lehaie),
  [orthophoto 2024 du SPW](https://geoservices.wallonie.be/arcgis/rest/services/IMAGERIE/ORTHO_2024/MapServer/export?bbox=3.95390,50.44755,3.95672,50.44935&bboxSR=4326&imageSR=3857&size=1000,1000&format=jpg&f=image).
  Les deux ailes décalées, les redents des loggias et le restaurant vitré
  donnent sa silhouette au site.
- Mons historique. [Beffroi](https://www.visitmons.be/fr/sites-et-musees/site-du-beffroi-de-mons-791662),
  [Grand-Place](https://commons.wikimedia.org/wiki/File:Place_Mons.jpg),
  [Sainte-Waudru](https://wordpress-v2.waudru.be/le-plan/),
  [Singe du Grand Garde](https://www.visitmons.be/fr/que-faire/article/le-singe-du-grandgarde-020939),
  [Ropieur](https://commons.wikimedia.org/wiki/File:Mons_Fontaine_du_Ropieur.jpg)
  et [Doudou](https://www.mons.be/fr/doudou/accueil-doudou).
- Bruxelles. [Façades de la Grand-Place](https://en.wikipedia.org/wiki/Grand-Place#Buildings_around_the_square),
  [Maison du Roi](https://commons.wikimedia.org/wiki/File:Maison_du_Roi%2C_Brussels_%28DSCF1978%29.jpg),
  [tapis de fleurs](https://www.tapisdefleurs.brussels/fr) avec motif original,
  [plaque de rue](https://commons.wikimedia.org/wiki/File:Grote_Markt_Brussel_26.jpg)
  et [Atomium](https://atomium.be/the_atomium_in_figures?lang=fr).
- Ixelles. [Maison de la Radio](https://www.flagey.be/en/the-flagey-building-jg6y),
  [place Flagey](https://fr.wikipedia.org/wiki/Place_Flagey),
  [maisons et écoles des étangs](https://www.ixelles.be/site/downloads/publications/histoire04-etangs-abbaye-fr.pdf),
  [atelier Sterner](https://yvesrouyet.wordpress.com/2020/12/12/rue-du-lac-la-facade-de-la-maison-delune-restauree/),
  [Sainte-Croix](https://www.admirable-facades.brussels/fr/facades/eglise-ste-croix/)
  et [ligne 81](https://fr.wikipedia.org/wiki/Ligne_81_du_tramway_de_Bruxelles).
- [Plan du Solbosch](https://www.ulb.be/fr/solbosch/plan-du-campus),
  [bâtiment A](https://monument.heritage.brussels/fr/Bruxelles_Extension_Sud/ULB_Campus_Solbosch/A003/15749),
  [bâtiment U](https://histoiresdixelles.wordpress.com/2018/09/17/1924-le-batiment-u-de-lulb/),
  [porte Ud](https://www.autonomia.org/batiment/campus-du-solbosch-batiment-u),
  [Janson, photos de l’existant](https://actus.ulb.be/fr/presse/communiques-de-presse/institution/auditoire-janson-galerie-photo)
  et [toiture en selle](https://monument.heritage.brussels/fr/Bruxelles_Extension_Sud/Avenue_Franklin_Roosevelt/48/15748),
  [bâtiment S](https://solbosch.wordpress.com/2016/05/19/1963-batiment-s/),
  [auditoire K](https://www.montois.be/projets/auditoire-k-ulb),
  [bibliothèque NB](https://www.pss-archi.eu/immeubles/BE-21004-14388.html),
  [monument du Groupe G](https://collections.heritage.brussels/fr/objects/86515),
  [borne](https://www.flickr.com/photos/universite_libre_bruxelles/54185140805/)
  et [abri à vélos](https://www.flickr.com/photos/universite_libre_bruxelles/54184983494/).
