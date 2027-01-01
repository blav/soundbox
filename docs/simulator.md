# Développement sans matériel

Tout le code applicatif s'exécute sur Mac, Linux et en CI. Seul
`firmware/main/hal_esp.c` dépend du matériel.

    dsp/       moteur sonore (C17 portable)
    app/       commandes, écran, logique ; sb_hal.h = seule frontière matérielle
    sim/       simulateur : soundbox-sim (scénarios), soundbox-live (fenêtre SDL)
    tests/     tests Unity, scénarios, références (golden/)
    firmware/  projet ESP-IDF : tâches, pilotes, test matériel

## Commandes

    brew install cmake ninja sdl2            # Mac, une seule fois
    cmake -S . -B build -G Ninja && cmake --build build
    ctest --test-dir build -j4 --output-on-failure
    ./build/soundbox-live                    # souris sur les boutons, Espace = mode
    ./build/soundbox-sim tests/scenarios/helicopter.txt   # résultats dans out/

Après un changement de son ou d'écran volontaire :
`cmake --build build --target update-golden`, puis relire les différences.

## Langage des scénarios

Une instruction par ligne, temps en secondes, `#` pour un commentaire.
`-` comme nom de fichier lit l'entrée standard.

| Instruction | Effet |
|---|---|
| `duration 5` | Durée ; à placer en premier |
| `set T COMMANDE VALEUR` | Commandes : `volume`, `a`, `b`, `c` (0 à 1, ou `440hz`), `mode` (`wave`, `xor`) |
| `ramp T0 T1 COMMANDE V0 V1` | Rotation continue d'un bouton |
| `shot T NOM` | Image de l'écran (PNG), par ordre de temps |
| `oversample 1` | Suréchantillonnage, 1 à 8 (8 par défaut) |
| `noise N` | Bruit ADC, ± N pas |
| `range MIN MAX` | Potentiomètres qui n'atteignent pas 0 ou 4095 |
| `bounce MS` | Rebonds de l'interrupteur de mode |
| `stall T MS` | Calcul d'un bloc audio retardé |
| `seed N` | Graine du bruit |
| `expect MESURE T0 T1 MIN MAX` | Vérification |

`hz` est converti selon le mode actif à cette ligne du fichier. En mode
`wave`, seul `a` est une fréquence.

Mesures : `peak`, `rms`, `dc`, `step` (plus grand saut entre deux
échantillons : clics), `freq` (Hz), `centroid` (brillance, Hz), `alias` (dB).
Totaux sur toute la durée : `clipped`, `late` (blocs en retard), `frames`.

## Firmware

    . $IDF_PATH/export.sh                    # ESP-IDF v5.5.7
    idf.py -C firmware build flash monitor

Test matériel, à lancer en premier sur la carte câblée :

    idf.py -C firmware -B build-hwtest \
      -D SDKCONFIG="$PWD/build-hwtest/sdkconfig" \
      -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.hwtest" build flash monitor

| Étape | Attendu | Sinon |
|---|---|---|
| `cpu` | x8 sous 60 % d'un cœur | Réduire `SOUNDBOX_OVERSAMPLE` |
| `screen` | Rouge, vert, bleu, puis carré blanc en haut à gauche et rouge en haut à droite | Ordre des couleurs, inversion ou miroir dans `init_display()` ; image instable : réduire `BOARD_LCD_HZ` |
| `audio` | Sinus 440 Hz faible et propre, 2 s | Câblage BCLK, LRC, DIN |
| `controls` | Sous 120 et au-dessus de 3900 aux butées, bruit ± 15 au plus | `RAW_LO`, `RAW_HI`, `DEADBAND` dans `app/sb_controls.c` |

Ensuite, l'application affiche toutes les 10 s le temps de calcul maximal,
les blocs en retard et les sous-alimentations audio (`underruns`).

## Ce que le simulateur ne prouve pas

Charge CPU réelle, ordonnancement des tâches, signaux I2S et SPI, bruit ADC
réel, niveau sonore, alimentation et température. Un simulateur vert ne valide
pas le montage.

## Choix à confirmer à l'écoute

- Mode onde, C : vibrato de ± 4 demi-tons, 0,5 à 30 Hz ; arrêté en butée basse.
- Mode onde, A : 40 à 2000 Hz ; B : passage continu sinus, triangle, scie, carré.
- Gain maximal : `SB_MAX_GAIN` = 0,35. À ajuster par mesure du niveau sonore.
