# C01 — Note de conception (T0)

Note de conception du chantier [C01 — Rendu 3D et scène](C01-rendu.md), écrite avant
le code (T1–T3), à relire par le chef de projet. Les points marqués **« à confirmer
par l'utilisateur »** s'écartent de la fiche ou la précisent (récapitulés au §10).

Vérifié dans le sokol figé du dépôt (`floooh/sokol` 53d67d8, 2026-12-03,
`build/_deps/sokol/`), pas supposé.

---

## 1. Modules et API publiques

Règle (décision 6) : **`gfx` dessine des maillages, des copies, une caméra et une
lumière, sans rien savoir du jeu** ; `view` traduit l'état du jeu en choses à dessiner.
Les dépendances d'`AGENT.md` §4 ne changent pas (`gfx` ne voit pas `assets`).

### `core` (boîte à outils, pur, testé)

| Ajout | Rôle |
|---|---|
| `math/vec3d.hpp` : `Vec3d` (`f64`), `+`, `-`, `lerp`, `to_vec3()` | positions du monde loin de l'origine (décision 7, §4) |
| `math/frustum.hpp` : `Frustum::from(const Mat4& view_projection, ClipDepth)`, `intersects(const Frustum&, const Sphere&)`, `Sphere { Vec3 center; f32 radius; }`, `bounding_sphere(const Box&)` | culling, géométrie générique |
| `Mat4::perspective(…, Vec2 lens_shift = {})` | décalage optique (cadrage sur la zone sûre, §2) |

### `gfx` (moteur, générique)

```cpp
namespace g2t::gfx {
// Le format de sommet du style « faces plates, couleurs de sommets » : 28 octets.
struct Vertex { Vec3 position; Vec3 normal; std::array<u8, 4> color; }; // couleur linéaire

struct MeshData { std::span<const Vertex> vertices; std::span<const u32> indices;
                  Box bounds; std::string_view label; };

using MeshId = u16;                       // indice dans MeshStore, kNoMesh = 0xFFFF
class MeshStore {                         // possède tous les maillages GPU (RAII, Buffer)
public:
    explicit MeshStore(u32 capacity);     // emplacements réservés une fois
    [[nodiscard]] MeshId add(const MeshData&);   // sg_make_buffer immuable ; kNoMesh si plein (journal)
    [[nodiscard]] const MeshInfo& info(MeshId) const; // index_count, triangles, Sphere locale
};

struct Transform { Vec3 position; Quat rotation; f32 scale = 1.0f; }; // relatif à la caméra
struct Instance  { Vec4 rows[3]; };       // matrice affine 3×4, 48 octets (§3)
[[nodiscard]] Instance to_instance(const Transform&) noexcept;

struct Camera {                           // toujours à l'origine (rendu relatif, §4)
    Quat orientation; f32 fov_y; f32 aspect; f32 z_near; f32 z_far; Vec2 lens_shift;
    [[nodiscard]] Mat4 view_projection(ClipDepth) const noexcept;
};
struct Lighting { … };  struct Sky { … };  // blocs de paramètres du shader (§3)

class DrawList {                          // pur CPU, sans GPU, testé
public:
    DrawList(u32 max_instances, u32 max_meshes);   // tout alloué ici
    void begin(const Frustum&) noexcept;
    bool add(MeshId, const Sphere& local_bounds, const Transform&) noexcept; // false : coupé ou plein
    void finish() noexcept;               // regroupe par maillage (tri par comptage)
    [[nodiscard]] std::span<const Instance>  instances() const noexcept;
    [[nodiscard]] std::span<const DrawBatch> batches() const noexcept; // {mesh, first, count}
    [[nodiscard]] const DrawStats& stats() const noexcept; // soumis, coupés, refusés
};

class SceneRenderer {                     // shaders, pipelines, tampon de copies
public:
    explicit SceneRenderer(u32 max_instances);
    // Entre Device::begin_frame et end_frame : un envoi, puis les dessins.
    void draw(const FrameParams& frame, const DrawList&, const MeshStore&) noexcept;
    [[nodiscard]] const RenderCounters& counters() const noexcept; // appels, triangles
};
} // namespace g2t::gfx
```

`Device` (existant) gagne : effacement couleur **et** profondeur, `clip_depth()` déduit
du backend, `assert` qu'on n'a pas reçu une swapchain sRGB (§4), pools sokol agrandis
(`buffer_pool_size = 512`). Le shader `shaders/lit.glsl` appartient à `gfx`.

### `view` (le jeu → liste de rendu)

```cpp
namespace g2t::view {
class ModelCache {                        // (AssetId, variante) → MeshId, silhouette puis modèle
public:
    explicit ModelCache(MeshUploader&);   // interface d'envoi : gfx::MeshStore en jeu, factice en test
    void update(const assets::Library&, u32 max_uploads = 2); // nouveaux Ready → GPU
    [[nodiscard]] ModelRef find(AssetId, u32 variant = 0) const noexcept; // {mesh, bounds, is_silhouette}
};
class SceneView {                         // remplace AnimationLabView
public:
    void render(const sim::Simulation&, anim::StateBlend, const FrameContext&) noexcept;
};
}
```

`ModelCache` convertit `assets::Vertex` → `gfx::Vertex` **sans copie** : même
disposition, vérifiée par `static_assert` (`sizeof`, `offsetof`) dans `view`.

### `sim`

- `sim/lanes.hpp` : `struct Lanes { f32 lane_spacing = 56, altitude_spacing = 18,
  low_altitude = 14, obstacle_spacing = 150; }`, `kLanes`, `lane_x(i32 lane)` et
  `altitude_y(i32 altitude)` avec les mêmes indices que `lanes.mjs` (0 = gauche / bas).
- `sim/demo_flight.hpp` (**provisoire**, remplacé par C05/C07) : distance parcourue en
  `f64`, case visée (reprise de `GridDemo`), motif répétitif des objets du décor
  (fonction pure : objets entre deux distances). Dans `sim` plutôt que `view` parce
  que c'est du contenu du monde que C07 remplacera au même endroit.

---

## 2. Flux d'une frame

```
app : fichiers → Library.update → sim.step × n            (inchangé)
view: ModelCache.update(library)        ≤ 2 envois GPU, seulement si un modèle est arrivé
      SceneView.render(sim, StateBlend):
        caméra (Vec3d, derrière l'avion, lissée par anim) → gfx::Camera à l'origine
        lumière, ciel                    → FrameParams
        draw_list.begin(frustum)
        pour chaque objet : position monde (Vec3d) − caméra → Transform f32
                            draw_list.add(mesh, sphère, transform)   (culling ici)
        sol : un grand quadrilatère sous la caméra, même pipeline
        draw_list.finish()               (regroupement par maillage)
gfx : device.begin_frame(effacement couleur + profondeur)
      renderer.draw : sg_write_buffer_transient (toutes les copies, un bloc)
                      pipeline « lit » + uniforms une fois
                      par lot : sg_apply_bindings (sommets, indices, copies à l'offset) + sg_draw
                      pipeline « sky » : un triangle plein écran, à la profondeur maximale
      device.end_frame
stats: compteurs cumulés, écrits au journal toutes les 5 s
```

- **Chargement** : au démarrage, `ModelCache` envoie toutes les silhouettes (une boîte
  par variante, déjà chargées) puis les modèles indispensables. Ensuite, à chaque frame,
  il compare l'état de la `Library` ; un modèle passé `Ready` est envoyé (2 au plus par
  frame, pour éviter un à-coup) et sa variante pointe désormais vers le vrai `MeshId` :
  le changement est immédiat la frame suivante. `Failed` garde la silhouette.
  `view` appelle `library.request(id, priorité)` pour ce qui approche.
- **Cadrage** : la caméra garde une **largeur visible minimale** (les trois couloirs à
  la distance de lecture, ~150 m devant l'avion) : en portrait, le champ vertical
  s'élargit jusqu'à 75°, puis la caméra recule. La zone sûre (C21) décale le centre
  optique (`lens_shift`) pour que l'avion soit centré dans la partie visible, sans
  rogner l'image. Réglages fins en T3, jugés à la pause.

---

## 3. Formats GPU

**Sommet** (tampon 0, par sommet, 28 octets) : `position` FLOAT3, `normal` FLOAT3,
`color` UBYTE4N. C'est exactement `assets::Vertex` : aucune conversion. Pas de
quantification en C01 : tous les modèles du catalogue tiennent en ~1,5 Mo (§6) ; on y
viendra si C07 multiplie les modèles (position en SHORT4N, normale en BYTE4N → 16 o).
Indices UINT32 (ceux de `assets::Mesh`). Une normale par face, déjà dans les sommets.

**Copie** (tampon 1, par instance, 48 octets) : trois lignes `vec4` d'une matrice
affine 3×4 (rotation × échelle, translation en `w`), **relative à la caméra**.
`Transform` n'a qu'une échelle uniforme : la normale se transforme alors par la même
matrice puis se normalise, exactement. Pas de couleur par copie (livrées, biomes : un
second flux par copie s'ajoutera si besoin, sans toucher au premier).

**Blocs de paramètres** (uniforms sokol-shdc, uniquement des `vec4` et `mat4` : la
disposition std140 est alors triviale ; `static_assert` entre nos structs et celles
générées) :

| Bloc | Étape | Contenu | Taille |
|---|---|---|---|
| `frame` | sommets | `mat4 view_projection` ; `vec4 fog_scale` (1 / fin du brouillard) | 80 o |
| `lighting` | fragments | `sun_direction` (vers le soleil), `sun_color` (rgb × intensité), `sky_ambient`, `ground_ambient`, `horizon_color`, `zenith_color`, `fog` (début, fin, —, —), `output` (exposition, —, —, —) | 8 × 16 o |
| `sky` | sommets | `mat4 inverse_view_projection` (rotation seule) | 64 o |

Le shader (`shaders/lit.glsl`, commenté terme par terme) :

```
albedo  = couleur du sommet (linéaire)
ambient = mix(ground_ambient, sky_ambient, n.y * 0.5 + 0.5)      // hémisphère ciel/sol
diffuse = sun_color * max(dot(n, sun_direction), 0)              // soleil
lit     = albedo * (ambient + diffuse)
fog     = smoothstep(fog.start, fog.end, distance)               // 1 à la fin : rien ne « pop »
color   = mix(lit, sky_color(direction), fog)                    // le brouillard prend la couleur du ciel
sortie  = linear_to_srgb(color * exposure)                       // la seule conversion (§4)
```

`sky_color(direction)` (dégradé horizon → zénith) est **la même fonction** dans le
shader du ciel et dans le brouillard (`@block` partagé) : l'horizon se fond sans
couture. Brouillard en `smoothstep` début/fin plutôt qu'exponentiel : il atteint 1 à la
fin, que le plan lointain et le culling prennent comme limite.

**Précision `mediump`** : sokol-shdc écrit `precision mediump float` dans les fragment
shaders GLSL ES (vérifié dans `quads.glsl.h`) ; sur Mali/Adreno/Apple, c'est du `f16`
(max 65 504) : `length()` d'une position à 1 000 m déborde (10⁶). Le sommet envoie
donc la position relative **déjà divisée par la fin du brouillard** (`fog_scale`) ;
toutes les grandeurs du fragment restent de l'ordre de 1.

---

## 4. Couleurs, gamma, profondeur, faces

**Gamma : conversion dans le shader, sur les trois backends.** Ce que fait sokol :

| Backend | Swapchain par défaut | Avec `sapp_desc.srgb = true` |
|---|---|---|
| Metal (natif) | `BGRA8Unorm` | `BGRA8Unorm_sRGB` (conversion matérielle) |
| WebGPU | `RGBA8Unorm`/`BGRA8Unorm` | vue `…UnormSrgb` |
| WebGL2 | `RGBA8` | **non supporté** (sokol_app, note 5 : « only WebGPU, not WebGL2 ») |

WebGL2 impose la conversion dans le shader. Pour **une seule règle et la même image
partout**, on la fait dans le shader sur les trois : `srgb = false` explicite,
`linear_to_srgb()` exacte (par morceaux) en fin de shader, et `Device` vérifie au
démarrage que la swapchain n'est pas sRGB (`assert` : pas de double gamma possible).
La couleur d'effacement est convertie côté CPU par la même formule (testée). Les
couleurs des sommets et de la lumière sont linéaires de bout en bout. Coût accepté :
l'anticrénelage moyenne des valeurs déjà encodées (bords très légèrement plus sombres),
comme three.js sur le canvas de la galerie. Si un jour on rend dans une cible
intermédiaire (post-traitement, C16), la conversion passe dans la passe finale, même
fonction.

**Anticrénelage 4×** : `sapp_desc.sample_count = 4` (nouveau champ de
`platform::WindowConfig`). Metal et WebGPU : sokol_app crée lui-même la texture MSAA
et la profondeur à 4 échantillons et résout en fin de passe ; WebGPU n'accepte que 1
ou 4 (4 tombe juste). WebGL2 : sokol passe `antialias: true` au contexte ; le
navigateur choisit le nombre réel (souvent 4, parfois moins) et résout lui-même. Les
pipelines prennent `sample_count` et le format de profondeur de
`sglue_environment()` : ils correspondent à la passe, sinon WebGPU refuse. Le nombre
d'échantillons est fixé au lancement (C20 : changer exige de recréer la fenêtre).

**Profondeur** : `SAPP_PIXELFORMAT_DEPTH` → `Depth32Float` sur Metal et WebGPU, mais
**24 bits entiers** sur WebGL2 (choix du navigateur). **Pas de reversed-Z** : il
n'apporte rien sans profondeur flottante, WebGL2 n'a ni profondeur flottante par défaut
ni contrôle du clip (`EXT_clip_control` pas garanti), et deux conventions selon le
backend doubleraient les cas à tester. Profondeur classique, `ClipDepth` choisi selon le
backend (déjà dans `Mat4::perspective`), comparaison `LESS_EQUAL`, effacement à 1.
**Plans : near = 1 m, far = fin du brouillard** (~1 200 m). En 24 bits, l'écart
minimal distinguable vaut ≈ d² / (near · 2²⁴) : 2,4 mm à 200 m, 6 cm à 1 000 m (déjà
dans le brouillard). Rien n'est à moins de quelques mètres de la caméra (l'avion est à
~30 m). Un test vérifie ces ordres de grandeur. Le reversed-Z reste possible plus tard
sur Metal/WebGPU seuls (projection + état de pipeline, isolés dans `gfx`).

**Faces** : `SG_CULLMODE_BACK` et **`SG_FACEWINDING_CCW`** explicite (le défaut de
sokol est CW), conformément à la convention des modèles (sens trigonométrique vus de
l'extérieur, `assets::Mesh`). Le ciel, un triangle plein écran, n'a pas de culling.

**Rendu relatif à la caméra (décision 7)** : la caméra est **toujours à l'origine** du
GPU ; sa matrice de vue n'est qu'une rotation. Les positions du monde sont des `Vec3d`
(ou, après C07, locales à un tronçon) ; `view` calcule `objet − caméra` en `f64` puis
passe en `f32` : de petits nombres, précis au centième de millimètre même à 100 km.
Bonus : la distance au fragment pour le brouillard est simplement `length(position)`.

---

## 5. Culling, regroupement, tampon de copies

- **Culling** : par copie, sphère englobante du maillage (tirée de la `Box`, × échelle)
  contre les 6 plans du frustum (extraits de `view_projection`, Gribb-Hartmann,
  `ClipDepth` respecté, décalage optique compris). Test conservatif et peu coûteux. Le
  plan lointain est la fin du brouillard : ce qui est coupé était déjà invisible.
- **Regroupement** : `DrawList::finish()` fait un **tri par comptage** sur `MeshId`
  (compte par maillage, sommes préfixes, placement) : O(n), stable, sans allocation.
  Un lot = un maillage = un appel de dessin. Deux pipelines en tout (`lit`, `sky`),
  appliqués une fois ; uniforms une fois par pipeline ; entre deux lots, seulement
  `sg_apply_bindings`. Ordre des lots : du plus proche au plus lointain (tri de
  quelques dizaines de lots, utile au early-z sur ordinateur ; à mesurer en T4).
- **Tampon de copies** : un seul `gfx::Buffer` `vertex_buffer + write_transient`, de
  capacité fixe (`max_instances` × 48 o), et un tableau CPU de même capacité dans
  `DrawList`. **Contrainte sokol vérifiée** dans cette version : il n'y a plus
  d'`sg_update_buffer` ; `sg_write_buffer_transient` peut être appelé plusieurs fois
  **jusqu'au premier `bind` du tampon dans la frame**, plus après, et un tampon
  transient lié sans avoir été écrit dans la frame est une erreur de validation. D'où :
  **une seule écriture par frame, avant le premier dessin**, puis chaque lot lie le même
  tampon avec `vertex_buffer_offsets[1] = first × 48`. Frame sans copie : on ne lie
  pas le tampon (sinon erreur). sokol double le tampon en interne (2 frames en vol).
- **Dépassement** : `DrawList::add` refuse au-delà de la capacité, compte les refus et
  `log::warning` (au plus une fois par seconde, sans allocation) ; le compteur apparaît
  dans les statistiques. Jamais silencieux, jamais de plantage en jeu ; les tests
  vérifient le refus. `MeshStore` plein : `log::error` + silhouette conservée.

---

## 6. Budgets et dimensions

| Quoi | Budget | Dimension retenue | Remarque |
|---|---|---|---|
| Appels de dessin | ≤ 40 (alerte au journal > 64) | — | ~15 modèles + silhouettes en transit + sol + ciel ≈ 20–30 |
| Copies dessinées | quelques centaines (démo ~600) | `max_instances = 4096` | 192 Ko CPU, 384 Ko GPU (×2 sokol) ; marge pour C07 |
| Triangles / frame | ≤ 500 k sur téléphone | — | ~600 copies × ~500 tri ; avion 5,6 k |
| Maillages GPU | — | `MeshStore` 256 emplacements, pool sokol 512 tampons | aujourd'hui 15 variantes + 15 silhouettes |
| Mémoire maillages | < 4 Mo | — | 14 k triangles au catalogue ≈ 1,2 Mo sommets + 0,2 Mo indices |
| Uniforms / frame | < 1 Ko | défaut sokol 4 Mo | 3 blocs |
| Swapchain | voir risque §10 | — | MSAA 4× : 32 o/pixel (couleur + profondeur) |

Comptés et écrits au journal toutes les 5 s : appels de dessin, lots, copies soumises /
dessinées / coupées / refusées, triangles, temps de frame moyen et maximal.

---

## 7. Extension de la lumière (décision 11)

Tout le calcul de lumière est dans **un `@block lighting`** du shader (une fonction
`shade(albedo, normal, position)`), alimenté par **un seul bloc de données**
`gfx::Lighting`, une struct simple que `view` remplit. Pour aller plus loin sans tout
refaire :
- **Lumière par biome (C16)** : `Lighting` et `Sky` sont des données ; une fonction
  `interpolate(Lighting, Lighting, t)` (trouvée par `anim`) fond un biome dans l'autre.
  Rien à changer dans `gfx`.
- **Contour (rim)** et **exposition** : un terme et un champ de plus (le bloc a déjà
  `output.x` = exposition, à 1 en C01) ; l'exposition est appliquée avant la conversion
  sRGB, au seul endroit où une courbe de tons (tone mapping) viendra aussi.
- **Ombres (C16)** : une passe de profondeur vue du soleil avant la passe principale
  (`gfx` gagne une cible de rendu), un bloc `shadow` (matrice, réglages) et une texture ;
  `shade()` multiplie le terme `diffuse` par la visibilité. La liste de rendu sert telle
  quelle aux deux passes (culling refait avec le frustum du soleil).
- **Cible intermédiaire HDR (si C16/C18 en ont besoin)** : la passe actuelle écrit en
  linéaire dans une texture `RGBA16F`, une passe finale applique exposition, tons et
  sRGB. La règle « une seule conversion » ne bouge pas, seul son lieu change.

---

## 8. Robustesse

- **Redimensionnement, rotation** : sokol_app recrée lui-même la swapchain (couleur
  MSAA, profondeur) ; `Device::begin_frame` relit `sglue_swapchain()` à chaque frame ;
  aspect et zone sûre sont relus à chaque frame. C01 n'a aucune ressource GPU dépendant
  de la taille de l'écran : rien à recréer. (Le jour où il y en aura : détection de
  changement de taille dans `Device`.)
- **Onglet caché** : le navigateur arrête `requestAnimationFrame` ; au retour,
  `FixedStepClock` plafonne déjà le temps rattrapé. Rien à faire côté rendu (le tampon
  transient est réécrit à chaque frame). Perte du périphérique WebGPU : sokol ne sait
  pas la récupérer, on la journalise (hors périmètre).
- **Rapport de pixels** : `high_dpi = true` ; tout est en pixels de framebuffer ; la
  projection ne dépend que de l'aspect. Coût sur téléphone : voir risque §10.
- **Validation WebGPU** (zéro message dans la console, vérifié à chaque `just web`) :
  pipelines au `sample_count` et format de profondeur de la passe ; format d'index
  UINT32 identique au tampon ; strides et offsets multiples de 4 (28 et 48) ; uniforms
  en `vec4` (tailles multiples de 16) ; tampon transient écrit avant d'être lié, jamais
  après ; pas de lot vide.

---

## 9. Tests sans GPU et découpage

**Tests** (`just test`, doctest ; les parties pures de `gfx` se testent sans créer de
`Device`) :
- `core` : `Vec3d` (précision à 100 km : `objet − caméra` exact au 1/10 mm) ; frustum
  (points et sphères dedans, dehors, à cheval, pour chaque plan, les deux `ClipDepth`,
  avec décalage optique) ; projection avec décalage optique.
- `gfx` : `to_instance` (lignes, normale correcte après rotation et échelle) ; matrices
  de `Camera` (avant vers −Z, point de visée au centre, aspect portrait) ; `DrawList` :
  regroupement (lots contigus, ordre stable, comptes exacts), culling compté, dépassement
  refusé et compté, **zéro allocation** (`allocation_count()`) ; `linear_to_srgb` CPU
  contre des valeurs de référence ; ordre de grandeur de la précision de profondeur.
- `view` : `ModelCache` avec un envoyeur factice (silhouette au départ, vrai modèle
  quand `Ready`, `Failed` garde la silhouette, au plus 2 envois par frame) ;
  `SceneView` : pour un état donné, l'avion est au centre du cadre, les objets coupés
  ne sont pas soumis.
- `sim` : `lanes.hpp` identique à `lanes.mjs` (un test `bun` qui importe `LANES` et lit
  les constantes de l'en-tête C++, lancé par `just test`) ; motif de la démo
  déterministe.

**Découpage en commits** (chacun compile, passe `just test` et tourne) :

- **T1 — `gfx`**
  1. `Add Vec3d, bounding spheres and frustum culling math` (+ décalage optique, tests)
  2. `Enable 4x MSAA and depth on the window and clear depth each frame` (`WindowConfig`,
     `srgb = false` + assert, pools ; le labo tourne toujours)
  3. `Add GPU meshes, instances and the camera to gfx` (`Vertex`, `MeshStore`,
     `Transform`/`Instance`, `Camera`, tests)
  4. `Add the draw list with culling and grouping by mesh` (tests, zéro allocation)
  5. `Add the lit and sky shaders and the scene renderer` (`lit.glsl`, `Lighting`,
     `Sky`, `SceneRenderer`, compteurs ; compile pour natif, WebGPU, WebGL2)
- **T2 — `view`**
  1. `Add the model cache: silhouettes first, models as they arrive` (tests)
  2. `Count draw calls, objects and triangles in the log` (statistiques périodiques)
- **T3 — scène**
  1. `Add the flight grid dimensions to sim, checked against lanes.mjs`
  2. `Add the provisional demo flight and scenery pattern to sim` (tests)
  3. `Draw the demo scene: plane, scenery, ground, sky and chase camera` (`SceneView`,
     cadrage portrait et zone sûre, lissage `anim`, câblage dans `app/`)
  4. `Remove the animation lab` (`AnimationLab`, `AnimationLabView`, `lab_layout`,
     `QuadBatch`, `quads.glsl`, leurs tests ; `AGENT.md` §1)

---

## 10. Risques et écarts avec la fiche

| # | Sujet | Proposition | Statut |
|---|---|---|---|
| 1 | **Mémoire et remplissage sur téléphone** : à rapport de pixels 3 (iPhone, 1170 × 2532), MSAA 4× = ~95 Mo de swapchain et 12 M d'échantillons par image | plafonner le rapport de pixels à 2 sur le web dès C01 (~42 Mo, image encore nette) ; le réglage fin reste à C20 | **validé par l'utilisateur le 2026-12-06** (un seul réglage nommé, ×2 / ×3) |
| 2 | Gamma dans le shader même sur Metal/WebGPU (où le matériel pourrait le faire) | une seule règle, même image partout ; anticrénelage en espace encodé, comme la galerie | **validé par l'utilisateur le 2026-12-06** |
| 3 | Pas de reversed-Z | profondeur 24 bits sur WebGL2 ; near 1 m / far = fin du brouillard suffisent | justifié §4 |
| 4 | Nouveaux outils : `Vec3d`, `Frustum`, `Sphere` dans `core` ; scène de démo dans `sim` (pas `view`) | boîte à outils générique ; contenu du monde là où C07 le remplacera | **validé par l'utilisateur le 2026-12-06** |
| 5 | Silhouette → modèle : remplacement sec (un « pop ») | acceptable (souvent dans le brouillard) ; fondu éventuel en C18 | à noter |
| 6 | Couleurs 8 bits **linéaires** (C02/C22) : peu de nuances dans les tons sombres | palette pastel claire, impact faible ; à revoir si C16 assombrit (passer en 8 bits sRGB décodés dans le shader) | à surveiller |
| 7 | `mediump` sur GPU mobiles | position relative mise à l'échelle avant le fragment (§3) | traité |
| 8 | Écart de lumière avec la galerie (three.js) | mêmes ingrédients (hémisphère + soleil, linéaire, sRGB en sortie) ; réglage à la pause | déjà dans la fiche |
| 9 | Copie CPU des modèles gardée par la `Library` après envoi | ~1,5 Mo, sans importance aujourd'hui ; libération à prévoir si C07 multiplie les modèles | dette §7 de la roadmap |
| 10 | `gfx` expose encore `sokol_gfx.h` publiquement | après C01, `view` n'en a plus besoin ; le rendre privé est l'affaire de C12 | à noter |
