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
- `public/assets/` — modèles 3D, décodeurs Draco, frames de l'explosion

## Crédits

- *boeing 767* par [1883](https://sketchfab.com/1883) —
  [Sketchfab](https://sketchfab.com/3d-models/boeing-767-5c79b4502bb9415a9ce5aa30d93767af),
  licence [CC-BY-4.0](http://creativecommons.org/licenses/by/4.0/)
- Police Fixel (MacPaw)
