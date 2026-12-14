# Musiques du jeu (C17)

Trois boucles fournies par l'utilisateur le 2026-12-14 (fiche
[C17](../../docs/chantiers/C17-audio.md), décisions 15 et 16), versionnées ici par sa
décision. `just sounds` les encode telles quelles en OGG Vorbis dans `assets/sounds/`
(aucun gain, aucune normalisation : la couche de poursuite est plus faible exprès).

| Fichier | Son du jeu | Longueur |
|---|---|---|
| `Menu.wav` | `music.menu` | 18 mesures, 1 323 000 trames (30 s) |
| `Backbeat.wav` | `music.race` | 18 mesures, 1 323 000 trames (30 s) |
| `Jet-Chase.wav` | `music.jet-chase` | 6 mesures, 441 000 trames (10 s) |

WAV PCM 16 bits stéréo, 44 100 Hz, 144 bpm en 4/4 (une mesure = 73 500 trames), même
départ musical pour les trois : le jeu les lit sur une seule horloge
([spécification](../../docs/chantiers/C17-musique-interactive.md)).

**Provenance** : mashups d'extraits de musiques de *Bad Piggies* (Rovio) et de
*Subway Surfers* (SYBO), faits par l'utilisateur. **Droits de diffusion à vérifier avant
toute publication** du jeu.
