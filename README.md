# Grégoire2Tours

Jeu web 3D de type *endless runner* (Three.js + Vite + TypeScript) : l'avion avance
sur 3 couloirs et doit éviter les tours. Collision = fin de partie, le score dépend
de la distance parcourue.

## Commandes

```sh
bun install
bun run dev        # serveur de dev
bun run typecheck  # vérification TypeScript
bun run build      # build de production dans dist/ (servi sous /greg/)
bun run preview    # prévisualiser le build
bun run optimize:models  # régénérer les modèles 3D (nécessite ImageMagick)
```

## Contrôles

| Action             | Clavier          | Mobile               |
| ------------------ | ---------------- | -------------------- |
| Changer de couloir | ← → / A D        | glisser gauche/droite |
| Monter             | ↑ / W            | glisser vers le haut  |
| Redescendre vite   | ↓ / S            | glisser vers le bas   |

## Structure

- `src/load.ts` — file de chargement des ressources + progression
- `src/main.ts` — écran de chargement et écran titre
- `src/game/` — moteur (boucle, entrées, monde, entités, HUD, chargement GLTF)
- `src/game/greg/` — le jeu : avion, tours, génération procédurale, collisions, score
- `public/assets/` — modèles 3D optimisés (`.glb`, meshopt) et planche de l'explosion
- `assets-src/models/` — modèles sources, non servis
- `scripts/optimize-models.mjs` — génère `plane.glb` et `tower.glb` depuis les sources
  (`scripts/plane-model.mjs` : géométrie et livrée de l'avion, `scripts/generate-plane.mjs` : export)
- `dev/plane-compare.html` — page de dev (hors build) : compare l'avion source et
  `plane.glb` côte à côte, placés comme dans le jeu (`bun run dev`, puis
  `/dev/plane-compare.html`)

## Modèles 3D

Les fichiers servis sont générés par `bun run optimize:models` : ne pas les
modifier à la main.

- **Avion** : reconstruit en low-poly (~5,6k triangles, ~50 Ko, un matériau, couleurs
  par sommet) à partir de mesures du modèle source (~198k triangles) : mêmes
  proportions, même boîte englobante. Livrée inventée et paramétrable (nom de la
  compagnie peint en géométrie, deux bandes de couleur, monogramme sur la dérive) :

  ```sh
  bun run generate:plane                       # livrée par défaut → public/assets/models/plane.glb
  bun run generate:plane -- --text "Nordwind" --color "#7B2CBF" \
    [--accent "#F2A900"] [--monogram "NW"] [--body "#C8CCD2"] [--out autre.glb]
  ```

  ou en JS : `generatePlane({ text, color, accent?, monogram?, body? }, out)` depuis
  `scripts/generate-plane.mjs`. Sans `accent`, la teinte opposée de `color` est utilisée ;
  sans `monogram`, les initiales du nom. La livrée par défaut est `LIVERY` dans
  `scripts/plane-model.mjs`.
- **Tour** : reconstruite en volume texturé de 58 triangles, aux dimensions
  mesurées sur le modèle source, avec la bande de façade d'origine (64×512 WebP).

## Crédits

- *boeing 767* par [1883](https://sketchfab.com/1883) —
  [Sketchfab](https://sketchfab.com/3d-models/boeing-767-5c79b4502bb9415a9ce5aa30d93767af),
  licence [CC-BY-4.0](http://creativecommons.org/licenses/by/4.0/) ;
  `plane.glb` en est une version modifiée (reconstruite en low-poly, livrée différente)
- Tour : reconstruite à partir d'un modèle de tour dont la source et la licence
  ne sont pas documentées dans le dépôt
- Police Fixel (MacPaw)
