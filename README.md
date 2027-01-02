# Boîte à son

Petit synthétiseur autonome pour enfant, construit autour d'un ESP32-S3.
Quatre potentiomètres, un sélecteur de mode, un écran rond et un haut-parleur.
Batterie rechargeable, avec niveau affiché.

- **Mode onde** : sinus, triangle, scie, carré, avec passage continu et vibrato.
- **Mode XOR** : trois oscillateurs carrés combinés par XOR, pour retrouver les
  sons d'un montage électronique d'enfance (hélicoptère, moteur, robot).

## Essayer sans matériel

    brew install cmake ninja sdl2        # Mac ; Linux : ninja-build libsdl2-dev
    cmake -S . -B build -G Ninja && cmake --build build
    ./build/soundbox-live                # souris sur les boutons, Espace = mode

## État

Logiciel complet et testé en simulation. **Aucune carte réelle n'a encore
exécuté ce code** : le câblage, les pilotes et l'alimentation restent à valider.

## Documentation

| Document | Contenu |
|---|---|
| [DESIGN.md](DESIGN.md) | Objectif, matériel, achats, plan de réalisation |
| [docs/architecture.md](docs/architecture.md) | Organisation du code, tâches, choix techniques |
| [docs/simulator.md](docs/simulator.md) | Simulateurs, scénarios, test matériel |
| [docs/deployment.md](docs/deployment.md) | De la modification au programme dans la carte |
| [docs/pinout.md](docs/pinout.md) | Schéma de câblage, soudures, contrôles électriques |
| [docs/bom.md](docs/bom.md) | Nomenclature : pièces, valeurs, statuts |
| [CLAUDE.md](CLAUDE.md) | Règles de travail pour Claude Code |
