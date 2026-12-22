# 3Dash DS - compiler et ajouter des niveaux

## Prérequis
`sudo apt install gcc-arm-none-eabi python3 python3-pil make gcc`

## Compiler
```
make -j$(nproc)      # -> 3Dash.nds  (NitroFS = dossiers Audio/ et Graphics/ du repo, sans Png/ ni Pngs/)
make verify          # prouve (bot BFS) que chaque niveau est faisable avec la physique du jeu
```

## Ajouter un niveau (compilation rapide)
1. Dans l'éditeur (`tools/level-editor.html`, v12) : Export C -> enregistrer `MonNiveau.c`.
2. Le copier dans `Levels/` (un fichier = un niveau, rien d'autre à modifier).
3. `make -j` : `tools/mkregistry.py` l'enregistre tout seul, et **seul ce fichier** est recompilé
   (chaque `Levels/*.c` devient son propre `build/obj/lvl_*.o`, les typedefs sont partagés via `Levels/LevelFormat.h`).
4. Optionnel : ligne `// difficulty: 0..5` dans le .c (sinon estimée).

Les sons : `Audio/AudioDatabase.h` (= ton ancien `Audio/SongsIds.c`) ; les IDs `AUDIO_*` sont utilisables dans `.audioId`.

## Textures et sons (tout est lu depuis le NitroFS)
Le jeu n'embarque plus aucun PNG : au démarrage il charge les fichiers natifs du repo (`.ntft/.ntfp/.ntfi`, `.nsbtx`, `.nftr` via la table de polices) :
- 3D (VRAM native, formats A5I3 / 4x4 compressé / 16 couleurs) : Block, BlockFill, portails de gravité, checkpoint, orbes + Ring (Orbs.nsbtx), joueur (PlayerTextures.nsbtx), **Ground** (teintable).
- Fond : **SkyBox** / **SkyBox2** (SkyBox, SkyBox2, SkyBox3, choisi par `bgTexture` du niveau) et sol **Ground / Ground2 / Ground3** (choisi par `groundTexture`) teintés par `bgColor16`; sol teinté par `groundColor16`. Menu : tout teinté en bleu.
- Menu : Logo.ntft, visages de difficulté (DifficultyFaces.nsbtx).
- Musique : si le WAV contient un chunk `smpl` (ex. MenuLoop.wav), la lecture en boucle revient à *loop start* quand elle atteint *loop end*.
`python3 tools/textest.py` vérifie les textures natives contre les PNG (même décodeur C que le jeu).
Debug : `EXTRA=-DDEBUG_FREEZE tools/dbg.sh <index niveau> <bloc de départ>` -> /tmp/dbg.nds.

SpikeTexture.ntft est utilisé sur la face des spikes.
