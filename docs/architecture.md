# Architecture logicielle

Ce document décrit le code existant. En cas d'écart avec DESIGN.md
(proposition initiale), il fait foi.

## Principe

Tout ce qui peut se tromper sans matériel est portable et testé sur PC.
Une seule frontière sépare ce code du matériel : `app/include/sb_hal.h`,
quatre fonctions, et deux facultatives pour la mémoire flash.

```mermaid
flowchart TD
    APP[app/ : commandes, écran, logique] --> DSP[dsp/ : moteur sonore]
    APP --> HAL{{sb_hal.h}}
    HAL -.-> ESP[firmware/main/hal_esp.c<br/>pilotes réels]
    HAL -.-> FSIM[firmware/main/hal_sim.c<br/>FreeRTOS Linux, QEMU]
    HAL -.-> SIM[sim/main.c<br/>scénarios, horloge simulée]
    HAL -.-> LIVE[sim/live.c<br/>fenêtre SDL]
```

| Dossier | Rôle |
|---|---|
| `dsp/` | `sb_engine` : oscillateurs, suréchantillonnage, filtre, volume, fondus |
| `app/` | `sb_controls` (ADC vers positions), `sb_battery` (tension vers niveau), `sb_ui` (dessin), `sb_app` (étapes des tâches) |
| `sim/` | Simulateur à scénarios, fenêtre interactive, mesures audio, WAV et PNG |
| `tests/` | Tests Unity, scénarios, références dans `golden/` |
| `firmware/` | Projet ESP-IDF : tâches, pilotes, périphériques simulés, test matériel |
| `tools/` | Installation d'ESP-IDF hors registre, simulation du firmware |

## Trajet d'un réglage

1. `controls_read` donne les valeurs ADC brutes (0 à 4095) et l'interrupteur.
2. `sb_controls_update` : bornes, filtre, zone morte, anti-rebond. Résultat :
   `sb_params_t`, positions de 0 à 1 et mode.
3. `sb_mailbox` publie un état cohérent, sans verrou. Le lecteur n'attend
   jamais : si l'écriture est en cours, il garde l'état précédent.
4. Tâche audio : `sb_engine_set_params`, puis rendu d'un bloc.
   Tâche écran : redessin seulement si une valeur a changé.

## Batterie

`controls_read` donne aussi la tension de la cellule. `sb_battery_update` la
filtre sur 5 s et donne un niveau de 0 à 4, avec hystérésis de 60 mV.

Les seuils partagent en cinq l'intervalle entre « vide » et « plein ». Avec les
valeurs de départ (3,1 V et 4,1 V) :

| Tension filtrée | Symbole |
|---|---|
| ≥ 3,9 V | Vert, 4 barres |
| ≥ 3,7 V | Vert, 3 barres |
| ≥ 3,5 V | Orange, 2 barres |
| ≥ 3,3 V | Rouge, 1 barre |
| < 3,3 V | Rouge vide, clignote à 1 Hz |
| < 2,5 V | Aucun : pas de batterie ou mesure non câblée |

### Apprentissage des limites

La jauge s'adapte à la cellule, à l'erreur de mesure et au vieillissement :

- Une tension hors des limites connues les élargit aussitôt.
- À la fin d'une décharge ou d'une charge complète, la limite se rapproche d'un
  quart de l'écart. Une variation de 100 mV en sens inverse marque cette fin.
- Une charge arrêtée sous 4,0 V ou une recharge au-dessus de 3,25 V n'apprend rien.
- Limites de sécurité : vide de 2,90 à 3,25 V, plein de 4,00 à 4,25 V.
- La chute de tension due au son est compensée (60 mV au plus, `DROP_MV`,
  estimation à régler sur l'appareil).

Un seul mot de 32 bits contient tout : il passe d'une tâche à l'autre et va en
mémoire flash (NVS) en une fois. Écriture par le superviseur, au plus toutes les
10 s et environ 30 fois par cycle. Une écriture peut arrêter brièvement les deux
cœurs : un clic rare est possible, à vérifier sur la carte.

L'ESP32 ne sait pas si la batterie charge : le niveau est alors surestimé. La
charge se lit sur les LED du SW6106, par la fenêtre du boîtier, même éteint.

## Tâches du firmware

| Tâche | Cœur | Priorité | Rythme |
|---|---:|---:|---|
| audio | 1 | 20 | Bloc de 240 échantillons (5 ms), cadencé par l'I2S |
| control | 0 | 10 | 10 ms |
| display | 0 | 3 | 50 ms, par bandes de 20 lignes |
| supervisor (`app_main`) | 0 | 1 | Statistiques et sauvegarde de la jauge toutes les 10 s |

File DMA audio : 4 blocs, soit 20 ms.

## Moteur sonore

- 48 kHz, 16 bits, mono, envoyé sur les deux canaux I2S.
- Phases entières 32 bits. Calcul en `float` : le processeur n'a pas de
  calcul `double` matériel.
- Génération à 384 kHz (x8), filtre FIR de 256 coefficients, décimation.
- Ordre : oscillateurs, filtre, suppression du continu, volume, fondu, limite.
- Changement de mode : fondu de sortie de 10 ms, bascule, fondu d'entrée.
- Progression logarithmique des fréquences ; volume au carré de la position.

## Choix et raisons

| Choix | Raison |
|---|---|
| Pas de tampon plein écran | Une bande de 9,6 Ko suffit ; pas de PSRAM nécessaire |
| Suppression du continu à 10 Hz | Le XOR de deux oscillateurs égaux est une constante |
| Filtre coupé à 20 kHz | Évite le repliement audible ; reste environ -37 dB au pire |
| Gain maximal 0,35 | Aucun écrêtage possible ; niveau réel à mesurer pour un enfant |
| Zone morte et non paliers | Le bruit ADC ne bouge pas la note, la rotation reste continue |
| Broche 3V3 pour BLK | Circuit de rétroéclairage du module inconnu |
