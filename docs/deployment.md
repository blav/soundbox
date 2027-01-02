# De la modification à la carte

## 1. Modifier et vérifier sur PC

    cmake -S . -B build -G Ninja && cmake --build build
    ctest --test-dir build -j4 --output-on-failure

## 2. Vérifier le firmware sans carte

Il faut ESP-IDF v5.5.7, la même version qu'en CI.

- Mac ou PC : [installation officielle](https://docs.espressif.com/projects/esp-idf/en/v5.5.7/esp32s3/get-started/),
  puis `. $IDF_PATH/export.sh`.
- Session cloud sans accès à espressif.com : `tools/setup-idf.sh`, puis la
  commande `. …/env.sh` qu'il affiche.

      tools/fw-sim.sh linux
      tools/fw-sim.sh qemu

## 3. CI

`.github/workflows/ci.yml` s'exécute à chaque mise à jour d'une pull
request et à chaque push sur `main`. Une branche sans pull request n'est pas
testée en CI.

| Travail | Rôle |
|---|---|
| `host` (Linux, macOS) | Tests et scénarios ; sons et images dans les artefacts |
| `firmware` (app, hwtest) | Compilation des deux programmes |
| `firmware-sim` (linux, qemu) | Exécution des tâches du firmware |

La CI ne livre aucun programme à la carte : le chargement est manuel.

## 4. Charger la carte

Depuis l'ordinateur relié à la carte, jamais depuis une session cloud.

1. **Éteindre l'interrupteur général** avant de brancher l'USB de l'ESP32
   (voir [pinout.md](pinout.md), « USB de l'ESP32 »).
2. Première mise en service, ou après un changement de câblage : test matériel.

       idf.py -C firmware -B build-hwtest \
         -D SDKCONFIG="$PWD/build-hwtest/sdkconfig" \
         -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.hwtest" build flash monitor

   Résultats attendus : [simulator.md](simulator.md), « Firmware ».
   L'ampli n'a pas de 5 V tant que l'interrupteur général est éteint : l'étape
   audio demande l'alimentation du montage, après les contrôles de pinout.md.
3. Application :

       idf.py -C firmware build flash monitor

   `Ctrl+]` quitte le moniteur. Si la carte n'est pas trouvée : ajouter
   `-p PORT`, ou maintenir BOOT, appuyer sur RST, relâcher BOOT.
4. Lire la ligne de statistiques (toutes les 10 s) : `late` et `underruns`
   doivent rester stables.

## 5. Revenir en arrière

Extraire le dernier commit valide et recharger.

La carte n'enregistre que les limites apprises de la batterie. Après un
changement de cellule, les effacer puis recharger l'application :

    idf.py -C firmware erase-flash flash
