
# Boîte à son — Dossier technique

Version 0.2 — 13 décembre 2026
Statut : conception et approvisionnement

## 1. Objectif du projet

Construire un petit synthétiseur numérique autonome, ludique
et pédagogique, destiné principalement à Anna (7 ans).

L'appareil doit permettre d'expérimenter la synthèse sonore
et de produire des sons variés en manipulant directement
des commandes physiques.

Le projet s'inspire notamment d'un montage électronique
réalisé durant mon enfance, dans lequel trois oscillateurs
à signaux carrés étaient combinés par des portes XOR,
produisant des textures sonores complexes : hélicoptères,
marteaux-piqueurs, vibrations et sons métalliques.

Le montage sera reproduit numériquement sur un ESP32-S3.

### Caractéristiques générales

- Fonctionnement autonome.
- Batterie lithium-ion rechargeable.
- Recharge USB-C.
- Haut-parleur intégré.
- Quatre potentiomètres.
- Sélecteur de mode.
- Interrupteur général.
- Écran TFT rond GC9A01.
- Boîtier personnalisé imprimé en 3D.
- Aucun ordinateur nécessaire à l'utilisation.
- Firmware développé avec Claude Code.
- Moteur audio testable indépendamment sur Mac.

## 2. Interface utilisateur

### Commandes physiques

| Commande | Fonction |
|---|---|
| Potentiomètre 1 | Volume général |
| Potentiomètre 2 | Paramètre sonore A |
| Potentiomètre 3 | Paramètre sonore B |
| Potentiomètre 4 | Paramètre sonore C |
| Commutateur SPST | Sélection du mode |
| Interrupteur général | Marche / arrêt |
| Bouton poussoir | Facultatif |
| Écran TFT rond 1,28" | Affichage |

Les trois paramètres sonores changent de signification
selon le mode sélectionné.

Le son doit pouvoir évoluer en temps réel pendant
la manipulation des potentiomètres.

## 3. Modes de fonctionnement

### 3.1. Mode 1 : synthèse sonore conventionnelle

Génération numérique de formes d'onde classiques.

Formes d'onde envisagées :

- Sinusoïdale.
- Triangulaire.
- Dent de scie.
- Carrée.

Affectation envisagée :

| Paramètre | Fonction |
|---|---|
| A | Fréquence fondamentale |
| B | Sélection de la forme d'onde |
| C | Modulation ou enveloppe |

La nature exacte de la modulation reste à définir.

Possibilités :

- Modulation d'amplitude (AM).
- Modulation de fréquence (FM).
- Vibrato.
- Trémolo.
- Modulation de largeur d'impulsion (PWM).
- Enveloppe périodique.

Le passage entre les formes d'onde peut être discret
ou progressif.

### 3.2. Mode 2 : générateur de textures XOR

Reproduction numérique du montage électronique historique.

Trois oscillateurs indépendants produisent des signaux
carrés à des fréquences réglables.

Le signal de sortie résulte de leur combinaison XOR.

    Oscillateur A ----+
                      XOR ----+
    Oscillateur B ----+       XOR ---- Sortie
                              |
    Oscillateur C ------------+

Expression logique :

    output = oscillator_a ^ oscillator_b ^ oscillator_c

Chaque oscillateur produit une valeur binaire 0 ou 1.

La sortie binaire est convertie en signal audio bipolaire :

    0 -> -1.0
    1 -> +1.0

Affectation des commandes :

| Paramètre | Fonction | Plage proposée |
|---|---|---|
| A | Fréquence oscillateur A | 20–2000 Hz |
| B | Fréquence oscillateur B | 20–2000 Hz |
| C | Fréquence oscillateur C | 0,5–100 Hz |

Les plages pourront être ajustées expérimentalement.

Utiliser une progression logarithmique des fréquences
pour obtenir une manipulation naturelle des commandes.

    frequency = f_min * pow(f_max / f_min, position)

Avec position comprise entre 0 et 1.

### Propriétés sonores

La combinaison de fréquences proches peut produire
des battements et des textures périodiques complexes.

Les fréquences basses permettent d'introduire des
variations rythmiques et des interruptions périodiques.

Sons recherchés :

- Hélicoptère.
- Marteau-piqueur.
- Moteur.
- Robot.
- Bourdonnement.
- Vibrations métalliques.
- Sons électroniques rétro.
- Textures bruitistes.

### Évolutions possibles

Non retenues obligatoirement pour la première version :

- Combinaisons AND, OR, NAND et XNOR.
- Quatrième oscillateur.
- Modulation croisée des oscillateurs.
- Oscillateurs non carrés.
- Générateur pseudo-aléatoire.
- Séquenceur.
- Presets.
- Effets de filtrage.
- Mode aléatoire.

## 4. Architecture matérielle

### 4.1. Vue générale

    USB-C 5 V
        |
        v
    Module SW6106 <---- Protection 1S <---- Batterie 18650
        |
        | 5 V régulé
        |
    Interrupteur général
        |
        +--------------------------+
        |                          |
        v                          v
    ESP32-S3                  MAX98357A
        |                          |
        +--------- I2S ----------->|
        |                          |
        |                          v
        |                     Haut-parleur
        |
        +---- ADC : potentiomètre volume
        +---- ADC : potentiomètre A
        +---- ADC : potentiomètre B
        +---- ADC : potentiomètre C
        +---- GPIO : sélecteur de mode
        +---- SPI : écran TFT rond GC9A01

Schéma fonctionnel, non encore validé électriquement.

### 4.2. Diagramme Mermaid

```mermaid
flowchart LR
    USB[USB-C 5V] --> PM[SW6106]
    BAT[Batterie Li-ion 1S] <--> BMS[Protection 1S]
    BMS <--> PM
    PM --> SW[Interrupteur général]
    SW --> MCU[ESP32-S3]
    SW --> AMP[MAX98357A]
    POT[4 potentiomètres] --> MCU
    MODE[Sélecteur de mode] --> MCU
    MCU -->|I2S| AMP
    AMP --> HP[Haut-parleur 8 ohms]
    MCU -->|SPI| TFT[Écran GC9A01]
```

## 5. Microcontrôleur

### ESP32-S3 N8R2

Configuration commandée :

- Processeur Xtensa LX7 double cœur.
- Fréquence maximale : 240 MHz.
- Flash : 8 Mo.
- PSRAM : 2 Mo.
- Interfaces USB.
- ADC.
- I2S.
- SPI.
- I2C.
- GPIO.
- Broches déjà soudées.

Quatre cartes commandées.

La variante N8R2 est largement suffisante pour
le moteur de synthèse sonore envisagé.

Le brochage exact de la carte reçue devra être vérifié.

## 6. Amplification audio

### MAX98357A

Amplificateur numérique classe D avec entrée I2S.

Avantages :

- Pas de DAC externe.
- Pas de chaîne analogique intermédiaire.
- Connexion directe à l'ESP32.
- Alimentation 5 V possible.
- Faible encombrement.
- Bon rendement.
- Adapté au fonctionnement sur batterie.

Cinq modules commandés.

### Haut-parleur

Caractéristiques retenues :

- Impédance : 8 ohms.
- Puissance nominale : 3 W.
- Mono.
- Dimensions à déterminer.

La puissance effectivement disponible sous 5 V
est de l'ordre de 1,8 W sur 8 ohms, selon le module
et le niveau de distorsion accepté.

### Attention

La sortie du MAX98357A est différentielle.

    SPK+ ---- Haut-parleur ---- SPK-

Aucune des deux bornes du haut-parleur ne doit
être reliée à la masse.

Le niveau maximal devra être limité pour un appareil
destiné à un enfant.

## 7. Potentiomètres

Quatre potentiomètres linéaires B10K.

Caractéristiques :

- Résistance : 10 kilo-ohms.
- Courbe linéaire.
- Trois broches.
- Montage sur façade.
- Axe compatible avec des boutons amovibles.

Câblage de chaque potentiomètre :

    3,3 V
      |
      |
    [ 10K ] ---- Curseur ---- GPIO ADC
      |                         |
      |                       100 nF
      |                         |
     GND ---------------------- GND

Le condensateur de 100 nF permet de réduire le bruit
sur la mesure analogique.

Ne jamais alimenter les potentiomètres en 5 V
lorsqu'ils sont directement connectés aux ADC.

Le volume est réglé numériquement dans le moteur DSP.
Il n'est pas nécessaire d'insérer un potentiomètre
dans la chaîne de puissance du haut-parleur.

## 8. Affectation des GPIO

Schéma de câblage et liste des soudures :
[docs/pinout.md](docs/pinout.md).

Proposition pour une carte ESP32-S3 générique.

| Fonction | GPIO |
|---|---|
| Volume | GPIO4 |
| Paramètre A | GPIO5 |
| Paramètre B | GPIO6 |
| Paramètre C | GPIO7 |
| Sélecteur de mode | GPIO15 |
| I2S BCLK | GPIO16 |
| I2S WS / LRC | GPIO17 |
| I2S DOUT | GPIO18 |
| Écran DC | GPIO9 |
| Écran CS | GPIO10 |
| Écran SDA (MOSI) | GPIO11 |
| Écran SCL (SCK) | GPIO12 |
| Écran RES | GPIO14 |

Les quatre potentiomètres utilisent ADC1.

Vérifier que ces GPIO sont disponibles sur le modèle
exact de carte commandé.

### Sélecteur de mode

    GPIO15 ---- Interrupteur SPST ---- GND

Configuration logicielle :

- Entrée numérique.
- Pull-up interne.
- Anti-rebond logiciel.
- Interrupteur ouvert : mode 1.
- Interrupteur fermé : mode 2.

### Connexion MAX98357A

| Broche MAX98357A | Connexion |
|---|---|
| VIN | 5 V |
| GND | Masse commune |
| BCLK | GPIO16 |
| LRC | GPIO17 |
| DIN | GPIO18 |
| GAIN | Libre (9 dB) |
| SD | Libre (mono, à contrôler) |
| SPK+ | Haut-parleur + |
| SPK- | Haut-parleur - |

### Connexion écran GC9A01

| Broche écran | Connexion |
|---|---|
| GND | Masse commune |
| VCC | 3,3 V |
| SCL | GPIO12 |
| SDA | GPIO11 |
| RES | GPIO14 |
| DC | GPIO9 |
| CS | GPIO10 |
| BLK | 3,3 V |

TFT IPS rond 1,28 pouce, 240 × 240 pixels, interface SPI.
Module annoncé : 38 × 45,5 × 3,2 mm ; zone d'affichage : 32,4 mm.

## 9. Alimentation

### 9.1. Architecture retenue

- Une cellule lithium-ion 18650.
- Configuration 1S.
- Protection électronique indépendante.
- Module de recharge et conversion SW6106.
- Rail de sortie 5 V.
- Alimentation commune ESP32 et amplificateur.

### 9.2. Batterie

Référence étudiée : LG HG2.

Caractéristiques annoncées :

- Format 18650.
- Tension nominale : 3,6–3,7 V.
- Tension maximale : 4,2 V.
- Capacité : 3000 mAh.
- Courant de décharge annoncé : 20 A.
- Cellule non protégée.
- Pôle positif plat.

Dix batteries ont été commandées.

La référence exacte des batteries commandées n'est
pas confirmée par le récapitulatif des commandes.

Vérifier leur authenticité, leur capacité, leur état
et leur documentation avant toute utilisation.

Le prix particulièrement bas justifie une vigilance
accrue sur leur provenance et leurs caractéristiques.

### 9.3. Protection BMS 1S

Module de protection annoncé pour 5 à 6 A.

Fonctions attendues :

- Protection contre la surcharge.
- Protection contre la décharge excessive.
- Protection contre les surintensités.
- Protection contre les courts-circuits.

Câblage de principe :

    Batterie + ---- B+
    Batterie - ---- B-

    P+ ---- Module SW6106 BAT+
    P- ---- Module SW6106 BAT-

Vérifier les inscriptions et la documentation
du module effectivement reçu.

Le BMS ne régule pas le courant de charge.

### 9.4. Module SW6106

Module de gestion de batterie et de conversion
de tension destiné notamment aux power banks.

Trois modules commandés.

Caractéristiques commerciales annoncées :

- Batterie lithium-ion 1S.
- Recharge USB.
- USB-C.
- Protocoles de charge rapide.
- Puissance annoncée : 18 W.

Le projet utilisera uniquement une sortie 5 V.

Points impérativement à vérifier :

- Courant de charge réel de la cellule.
- Compatibilité avec la batterie choisie.
- Fonctionnement simultané charge et alimentation.
- Stabilité de la sortie 5 V.
- Arrêt automatique en cas de faible consommation.
- Comportement lors du branchement USB.
- Comportement lorsque la batterie est déchargée.
- Échauffement.
- Protection contre les retours de courant.

Ne pas supposer que la valeur commerciale de 4 A
correspond au courant de sortie USB.

Ne pas négocier de tension USB-PD supérieure à 5 V
vers l'ESP32 ou le MAX98357A.

### 9.5. Découplage

Prévoir près de l'amplificateur :

- Condensateur électrolytique 470 µF.
- Condensateur céramique 100 nF.

Le dimensionnement définitif dépendra de la stabilité
du convertisseur et des appels de courant mesurés.

Prévoir des fils courts pour l'alimentation audio
et une distribution propre de la masse.

### 9.6. Autonomie estimée

Pour une cellule authentique de 3000 mAh :

    Énergie nominale = 3,6 V × 3 Ah
                      = 10,8 Wh

Avec un rendement de conversion supposé de 85 % :

    Énergie utile = environ 9,2 Wh

| Consommation moyenne | Autonomie théorique |
|---|---|
| 0,5 W | 18,4 h |
| 1 W | 9,2 h |
| 2 W | 4,6 h |
| 3 W | 3,1 h |

Estimation initiale d'utilisation : 3 à 10 heures.

À confirmer par mesure réelle.

### 9.7. Sécurité

L'appareil étant destiné à un enfant :

- Utiliser une cellule authentique et documentée.
- Préférer un pack protégé de provenance fiable.
- Ne pas souder directement sur une cellule 18650.
- Utiliser un support de batterie adapté.
- Empêcher tout accès à la batterie sans outil.
- Isoler toutes les connexions électriques.
- Empêcher les courts-circuits.
- Assurer la fixation mécanique de la batterie.
- Superviser la recharge.
- Vérifier le courant de charge admissible.
- Contrôler les températures.
- Ne pas utiliser une cellule endommagée.
- Éviter les petites pièces facilement détachables.
- Limiter le volume sonore maximal.

Ne pas connecter simultanément l'USB de programmation
de l'ESP32 et son alimentation externe sans vérifier
le risque de retour de courant.

## 10. Architecture logicielle

### 10.1. Environnement de développement

- Langage C17.
- ESP-IDF.
- FreeRTOS.
- CMake.
- Ninja.
- Git.
- Claude Code.
- Framework Unity pour les tests unitaires.
- Développement sur Mac.

### 10.2. Principes d'architecture

Séparer strictement :

1. Le moteur DSP portable.
2. La gestion des commandes physiques.
3. Les pilotes matériels ESP32.
4. L'affichage.
5. La supervision.

Le moteur DSP ne doit dépendre ni d'ESP-IDF,
ni de FreeRTOS, ni du matériel.

Il doit pouvoir être compilé et exécuté sur Mac
pour générer des fichiers WAV et tester les algorithmes.

### 10.3. Organisation proposée du dépôt

Proposition initiale. Organisation réelle :
[docs/architecture.md](docs/architecture.md).

    soundbox/
    ├── README.md
    ├── CLAUDE.md
    ├── CMakeLists.txt
    ├── docs/
    │   ├── architecture.md
    │   ├── electronics.md
    │   └── pinout.md
    ├── dsp/
    │   ├── include/
    │   │   ├── oscillator.h
    │   │   ├── synthesizer.h
    │   │   └── xor_generator.h
    │   ├── oscillator.c
    │   ├── synthesizer.c
    │   ├── xor_generator.c
    │   ├── filter.c
    │   └── audio_engine.c
    ├── firmware/
    │   ├── CMakeLists.txt
    │   └── main/
    │       ├── app_main.c
    │       ├── board_config.h
    │       ├── controls.c
    │       ├── audio_output.c
    │       ├── display.c
    │       └── supervisor.c
    ├── tools/
    │   └── wav_generator/
    ├── tests/
    │   ├── test_oscillator.c
    │   ├── test_xor.c
    │   └── test_audio_engine.c
    └── enclosure/
        ├── enclosure.scad
        ├── front_panel.scad
        └── exports/

Cette arborescence est une proposition.

### 10.4. Tâches FreeRTOS

#### Audio task

- Priorité élevée.
- Production continue de blocs PCM.
- Transmission vers I2S.
- Utilisation du DMA.
- Pas d'allocation dynamique dans la boucle audio.
- Pas d'accès bloquant aux périphériques.
- Pas de journalisation intensive.
- Détection des underruns.

#### Control task

- Lecture des quatre potentiomètres.
- Fréquence de lecture : environ 100 Hz.
- Filtrage des valeurs ADC.
- Calibration.
- Normalisation entre 0 et 1.
- Transformation logarithmique des fréquences.
- Lecture et anti-rebond du sélecteur de mode.
- Publication d'un état cohérent des commandes.

#### Display task

Facultative.

- Affichage du mode actif.
- Affichage des fréquences.
- Affichage du volume.
- Fréquence de rafraîchissement modérée.
- Aucun impact sur la production audio.

#### Supervisor task

- Surveillance du fonctionnement.
- Mesure des performances.
- Détection des erreurs.
- Watchdog.
- Diagnostic des underruns audio.

### 10.5. Format audio

Configuration initiale :

- Fréquence d'échantillonnage : 48 kHz.
- PCM signé 16 bits.
- Mono.
- I2S standard.
- Blocs DMA.

Vérifier la sélection du canal sur le MAX98357A.

La duplication du signal sur les deux slots I2S
est possible si nécessaire.

## 11. Moteur DSP

### 11.1. Accumulateur de phase

Chaque oscillateur possède une phase indépendante.

Principe :

    phase_increment = frequency / sample_rate

    phase += phase_increment

    if phase >= 1:
        phase -= 1

La phase est normalisée entre 0 et 1.

Une implémentation en virgule fixe avec accumulateur
32 bits est également envisageable.

### 11.2. Formes d'onde

Sinus :

    output = sin(2 * PI * phase)

Carré :

    output = phase < 0.5 ? 1 : -1

Triangle :

    output = 1 - 4 * abs(phase - 0.5)

Dent de scie :

    output = 2 * phase - 1

Ces expressions représentent les versions naïves.

Des méthodes anti-aliasing pourront être utilisées
pour les formes d'onde discontinues.

### 11.3. Générateur XOR

Pseudo-code :

    uint8_t a = phase_a < 0.5;
    uint8_t b = phase_b < 0.5;
    uint8_t c = phase_c < 0.5;

    uint8_t result = a ^ b ^ c;

    float sample = result ? 1.0f : -1.0f;

Chaque phase évolue indépendamment.

La fréquence des oscillateurs est contrôlée par
les trois potentiomètres de paramètres.

### 11.4. Suréchantillonnage

Les signaux carrés et leurs combinaisons XOR
produisent des harmoniques hautes fréquences.

Une génération directe à 48 kHz introduit
du repliement spectral.

Deux approches :

#### Version initiale

- Génération directe à 48 kHz.
- Implémentation simple.
- Aliasing accepté comme composante expérimentale
  du caractère sonore.

#### Version améliorée

- Suréchantillonnage ×8.
- Fréquence interne : 384 kHz.
- Filtrage passe-bas anti-aliasing.
- Décimation vers 48 kHz.

L'ESP32-S3 devrait permettre cette approche avec
une implémentation adaptée, mais la charge CPU
devra être mesurée.

Un filtre de décimation approprié est indispensable.
Une simple moyenne de huit échantillons ne garantit
pas une suppression suffisante de l'aliasing.

### 11.5. Volume et protection audio

    output = sample * gain

Le gain dépend du potentiomètre de volume.

Prévoir :

- Courbe de volume perceptuelle.
- Lissage des changements de gain.
- Limitation de l'amplitude maximale.
- Suppression des clics.
- Mise en sourdine au démarrage.
- Transition progressive lors du changement de mode.
- Suppression éventuelle de la composante continue.
- Limite de niveau sonore adaptée aux enfants.

### 11.6. Filtrage des commandes

Les valeurs ADC peuvent être bruitées.

Solutions envisagées :

- Condensateur 100 nF sur chaque entrée.
- Moyenne glissante.
- Filtre exponentiel.
- Hystérésis.
- Calibration des valeurs minimales et maximales.
- Interpolation des paramètres dans la boucle audio.

Exemple de filtre exponentiel :

    filtered += alpha * (raw - filtered)

Les paramètres doivent évoluer sans discontinuités
audibles involontaires.

## 12. Tests logiciels sur Mac

Réalisé : voir [docs/simulator.md](docs/simulator.md). Les scénarios
remplacent l'outil `soundbox-wav` envisagé ci-dessous.

Le moteur DSP doit être utilisable sans ESP32.

Développer un outil CLI capable de générer un WAV.

Exemple d'interface envisagée :

    soundbox-wav \
      --mode xor \
      --frequency-a 440 \
      --frequency-b 445 \
      --frequency-c 8 \
      --duration 10 \
      --output helicopter.wav

Fonctionnalités :

- Génération de fichiers WAV.
- Tests des formes d'onde.
- Tests des fréquences.
- Comparaison du rendu avec et sans suréchantillonnage.
- Analyse spectrale FFT.
- Vérification des amplitudes.
- Détection de clipping.
- Tests des transitions.
- Mesure des performances.

### Tests unitaires

- Accumulateurs de phase.
- Fréquences générées.
- Table de vérité XOR.
- Normalisation des paramètres.
- Conversion logarithmique.
- Limites d'amplitude.
- Continuité des transitions.
- Filtrage.
- Décimation.
- Reproductibilité.

## 13. Commandes AliExpress

Commandes confirmées le 13 décembre 2026.

État connu : préparation des commandes.

Aucune date de livraison ferme connue.

### 13.1. ESP32-S3

- Variante : N8R2.
- Broches soudées.
- Quantité : 4.
- Prix total : 37,81 €.
- Prix unitaire moyen : 9,45 €.
- Commande : 3078958546777129.

### 13.2. Modules SW6106

- Quantité : 3.
- Prix total : 20,37 €.
- Prix unitaire : 6,79 €.
- Commande : 3078958546757129.

### 13.3. Modules de protection 1S

- Protection annoncée : 5–6 A.
- Quantité : 1 lot.
- Nombre de modules dans le lot à confirmer.
- Prix total : 9,19 €.
- Commande : 3078958546737129.

### 13.4. Amplificateurs MAX98357A

- Quantité : 5.
- Prix total : 11,19 €.
- Prix unitaire moyen : 2,24 €.
- Commande : 3078958546717129.

### 13.5. Batteries lithium-ion

- Tension nominale : 3,7 V.
- Quantité : 10.
- Prix total : 23,34 €.
- Prix unitaire moyen : 2,33 €.
- Commande : 3078958546677129.
- Référence exacte et authenticité à confirmer.

### 13.6. Flux de soudure à la colophane

- Quantité : 90 g.
- Prix total : 8,48 €.
- Commande : 3078958546697129.

### 13.7. Flux YF-RMA-223

- Quantité : 100 cc.
- Prix total : 13,99 €.
- Commande : 3078958546657129.

### Récapitulatif financier

| Article | Quantité | Prix total |
|---|---:|---:|
| ESP32-S3 N8R2 | 4 | 37,81 € |
| SW6106 | 3 | 20,37 € |
| Protection 1S | 1 lot | 9,19 € |
| MAX98357A | 5 | 11,19 € |
| Batteries | 10 | 23,34 € |
| Flux colophane | 90 g | 8,48 € |
| Flux RMA-223 | 100 cc | 13,99 € |
| TOTAL | | 124,37 € |

Ces données proviennent du récapitulatif des e-mails
de confirmation précédemment consultés.

## 14. Nomenclature par appareil

| Composant | Qté | Statut |
|---|---:|---|
| ESP32-S3 N8R2 | 1 | Reçu |
| SW6106 | 1 | Reçu |
| Protection 1S | 1 | Reçue, calibre 3 A ou 5–6 A à confirmer |
| Batterie 18650 | 1 | Commandée, à qualifier |
| MAX98357A | 1 | Reçu |
| Potentiomètre B10K | 4 | Achat non confirmé |
| Bouton de potentiomètre | 4 | Achat non confirmé |
| Haut-parleur 8 ohms 3 W | 1 | Achat non confirmé |
| Support 18650 | 1 | Reçu |
| Commutateur SPST | 1 | Achat non confirmé |
| Interrupteur général | 1 | Achat non confirmé |
| Condensateur 100 nF | 5 | Achat non confirmé |
| Condensateur 470 µF | 1 | Achat non confirmé |
| Écran GC9A01 1,28" | 1 | Acheté (lot de 5) |
| Bouton poussoir | 1 | Facultatif |
| Fils électriques | Divers | À vérifier |
| Connecteurs | Divers | À vérifier |
| Plaque de prototypage | 1 | À vérifier |
| Inserts laiton | Divers | Achat non confirmé |
| Vis M3 | Divers | Achat non confirmé |
| Boîtier PLA | 1 | À concevoir |

## 15. Achats complémentaires

### Électronique

Mots-clés AliExpress :

- B10K linear potentiometer panel mount
- Potentiometer knob 6mm shaft
- 8 ohm 3W speaker
- 18650 battery holder single cell
- SPST toggle switch
- Mini rocker power switch
- 100nF ceramic capacitor
- 470uF electrolytic capacitor
- Prototype PCB board
- Silicone wire assortment
- JST connector assortment

### Visserie pour impression 3D

Privilégier les inserts filetés en laiton
thermofusibles (heat-set inserts).

Dimensions envisagées :

- M2 × 3 mm.
- M2.5 × 4 mm.
- M3 × 4 mm.
- M3 × 5,7 mm.
- M4 × 6 mm.

Pour le boîtier, standardiser principalement sur M3.

Vis BTR M3 :

- 6 mm.
- 8 mm.
- 10 mm.
- 12 mm.
- 16 mm.
- 20 mm.

Prévoir des embouts de fer à souder spécialement
conçus pour la pose des inserts.

Mots-clés :

- M3 heat set inserts 3D printing
- Brass threaded inserts assortment
- M3 hex socket screw assortment
- Heat set insert soldering iron tips

Budget indicatif : 20 à 30 € pour un assortiment.

## 16. Imprimante 3D

### Bambu Lab A1 Combo

Imprimante commandée le 13 décembre 2026.

Fournisseur : Atome3D.

Commande : A3D-219978.

Transporteur : TNT.

Caractéristiques :

- Volume d'impression : 256 × 256 × 256 mm.
- Technologie FDM.
- Buse standard : 0,4 mm.
- AMS Lite inclus.
- Impression jusqu'à quatre couleurs.
- Calibration automatique.
- Utilisation avec Bambu Studio.
- Utilisation possible avec Bambu Handy.

L'A1 a été préférée à l'A1 Mini notamment pour
son volume d'impression, mieux adapté au boîtier.

### Filaments commandés

Cinq bobines recharge R3D High Speed PLA de 1 kg,
avec identification TigerTag RFID annoncée.

| Article | Prix HT |
|---|---:|
| Bambu Lab A1 Combo | 307,91 € |
| PLA or soie 1 kg | 16,66 € |
| PLA vert avocat mat 1 kg | 13,50 € |
| PLA jaune 1 kg | 13,50 € |
| PLA blanc 1 kg | 13,50 € |
| PLA noir 1 kg | 13,50 € |
| Livraison | 17,90 € |
| TVA | 75,71 € |
| TOTAL TTC | 472,18 € |

Attention : les filaments sont des recharges.
Vérifier la disponibilité de bobines réutilisables
compatibles avec leur format et l'AMS Lite.

La reconnaissance TigerTag par l'AMS Lite
n'est pas confirmée.

### Budget global engagé

| Catégorie | Montant |
|---|---:|
| Électronique AliExpress | 124,37 € |
| Imprimante et filaments | 472,18 € |
| TOTAL | 596,55 € |

L'imprimante, les filaments, les outils et les pièces
commandées en plusieurs exemplaires sont réutilisables.

Ce total ne représente donc pas le coût unitaire
de fabrication de la boîte à son.

## 17. Conception du boîtier

### Dimensions initiales

- Largeur : 200 mm.
- Profondeur : 100 mm.
- Hauteur : 50 à 60 mm.
- Épaisseur des parois : environ 2 mm.

Dimensions à ajuster après réception des composants.

### Disposition envisagée

    +----------------------------------------+
    |                                        |
    |   VOLUME      A       B       C        |
    |     O         O       O       O        |
    |                                        |
    |   MODE          +------------------+   |
    |    /            |                  |   |
    |                 |   HAUT-PARLEUR   |   |
    |   ÉCRAN ROND    |                  |   |
    |                 +------------------+   |
    |                                        |
    +----------------------------------------+

Disposition indicative, non validée.

### Éléments mécaniques

- Corps principal.
- Façade démontable.
- Quatre perçages pour les potentiomètres.
- Ouverture du sélecteur de mode.
- Ouverture de l'interrupteur général.
- Ouverture USB-C.
- Grille du haut-parleur.
- Fenêtre ronde pour l'écran GC9A01.
- Supports internes des PCB.
- Logement sécurisé de la batterie.
- Passage des fils.
- Bossages pour inserts filetés.
- Pieds antidérapants facultatifs.
- Angles arrondis.

### Conception paramétrique

Utiliser OpenSCAD.

Avantages :

- Modèle exprimé sous forme de code.
- Facilement modifiable par Claude Code.
- Dimensions paramétrables.
- Versionnement Git.
- Génération reproductible des fichiers STL.
- Adaptation aux composants effectivement reçus.

Paramètres à prévoir :

    enclosure_width = 200;
    enclosure_depth = 100;
    enclosure_height = 55;
    wall_thickness = 2;
    corner_radius = 8;

    potentiometer_hole_diameter = ...;
    speaker_diameter = ...;
    speaker_mount_spacing = ...;
    usb_opening_width = ...;
    usb_opening_height = ...;

    insert_outer_diameter = ...;
    insert_length = ...;

Les valeurs manquantes doivent être mesurées.

Ne pas finaliser le modèle avant réception
des composants physiques.

### Paramètres d'impression initiaux

- Matériau : PLA.
- Buse : 0,4 mm.
- Hauteur de couche : 0,2 mm.
- Parois : environ 2 mm.
- Remplissage : à déterminer.
- Impression en plusieurs pièces.
- Inserts laiton posés après impression.

Estimations initiales :

- Durée : 3 à 4 heures.
- Masse : 150 à 200 g.
- Coût filament : 3 à 4 €.

Ces valeurs devront être recalculées dans Bambu Studio.

### Validation mécanique

Imprimer d'abord des éprouvettes pour vérifier :

- Diamètres des trous.
- Tolérances.
- Ajustement des boutons.
- Pose des inserts.
- Résistance des bossages.
- Position des connecteurs.

Éviter d'imprimer le boîtier complet avant validation.

## 18. Finition et peinture

Pour obtenir un aspect plus lisse sur le PLA :

1. Ponçage au grain 180.
2. Ponçage au grain 240.
3. Application d'un apprêt garnissant.
4. Séchage.
5. Ponçage au grain 400 à 600.
6. Peinture acrylique.
7. Vernis protecteur facultatif.

Produits envisagés :

| Produit | Usage |
|---|---|
| Motip Filler Primer | Apprêt garnissant |
| Vallejo Plastic Putty | Rebouchage des défauts |
| Vallejo Surface Primer | Apprêt pour peinture |

Pour les défauts importants, utiliser un mastic
de finition adapté au plastique.

Pour les activités avec les enfants, préférer
les apprêts à l'eau et peintures adaptées.

Aérosols et ponçage réservés aux adultes,
dans un environnement correctement ventilé.

## 19. Ressources

### Modèles 3D

- https://makerworld.com
- https://www.printables.com
- https://www.thingiverse.com
- https://thangs.com
- https://cults3d.com
- https://www.myminifactory.com

MakerWorld est particulièrement adapté
à l'écosystème Bambu Lab.

Recherches utiles :

- ESP32 enclosure
- Synthesizer enclosure
- Parametric electronics enclosure
- Potentiometer knob
- Speaker grille
- Heat set insert enclosure

### Développement

- https://openscad.org
- https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/
- https://github.com/ThrowTheSwitch/Unity

## 20. Plan de réalisation

### Phase 1 — Approvisionnement

- [x] Commander les ESP32-S3.
- [x] Commander les MAX98357A.
- [x] Commander les SW6106.
- [x] Commander les protections 1S.
- [x] Commander les batteries.
- [x] Commander les flux de soudure.
- [x] Commander l'imprimante 3D.
- [x] Commander les filaments.
- [ ] Acheter les potentiomètres.
- [ ] Acheter les boutons.
- [ ] Acheter le haut-parleur.
- [x] Acheter le support de batterie.
- [ ] Acheter les interrupteurs.
- [ ] Acheter les condensateurs.
- [ ] Acheter la visserie et les inserts.
- [x] Choisir l'écran : GC9A01, SPI.

### Phase 2 — Développement DSP sur Mac

- [x] Initialiser le dépôt Git.
- [x] Configurer CMake et les tests.
- [x] Implémenter les accumulateurs de phase.
- [x] Implémenter les formes d'onde.
- [x] Implémenter les trois oscillateurs XOR.
- [x] Développer le générateur WAV.
- [ ] Tester les textures sonores.
- [ ] Ajuster les plages de fréquences.
- [x] Implémenter le volume.
- [x] Implémenter le suréchantillonnage si nécessaire.
- [ ] Mesurer les performances.

### Phase 3 — Prototype électronique

- [ ] Identifier les cartes reçues.
- [ ] Vérifier les brochages.
- [ ] Alimenter le prototype sans batterie.
- [ ] Tester la sortie I2S.
- [ ] Générer un sinus à faible volume.
- [ ] Tester le haut-parleur.
- [ ] Connecter les potentiomètres.
- [ ] Calibrer les ADC.
- [ ] Tester le sélecteur de mode.
- [ ] Intégrer le moteur DSP.
- [ ] Mesurer la charge CPU.
- [ ] Vérifier l'absence d'underruns.

### Phase 4 — Alimentation autonome

- [ ] Qualifier les cellules reçues.
- [ ] Vérifier les protections 1S.
- [ ] Vérifier le SW6106.
- [ ] Mesurer le courant de charge.
- [ ] Vérifier la tension de sortie.
- [ ] Tester la stabilité sous charge.
- [ ] Tester le fonctionnement pendant la recharge.
- [ ] Tester l'arrêt automatique.
- [ ] Vérifier les températures.
- [ ] Mesurer l'autonomie.

### Phase 5 — Boîtier

- [ ] Mesurer tous les composants.
- [ ] Définir la disposition de la façade.
- [ ] Développer le modèle OpenSCAD.
- [ ] Imprimer les éprouvettes.
- [ ] Valider les inserts et tolérances.
- [ ] Imprimer le boîtier.
- [ ] Installer les composants.
- [ ] Fixer et isoler la batterie.
- [ ] Vérifier l'accessibilité de la recharge.
- [ ] Réaliser les finitions.

### Phase 6 — Validation finale

- [ ] Tester tous les modes.
- [ ] Tester les commandes sur toute leur plage.
- [ ] Vérifier les transitions sonores.
- [ ] Mesurer le niveau sonore maximal.
- [ ] Vérifier la résistance mécanique.
- [ ] Tester les redémarrages.
- [ ] Tester le fonctionnement prolongé.
- [ ] Vérifier la recharge.
- [ ] Vérifier la sécurité pour les enfants.
- [ ] Faire tester l'appareil par Anna.

## 21. Décisions et points ouverts

### Décisions retenues

- Synthétiseur numérique.
- ESP32-S3.
- Amplificateur I2S MAX98357A.
- Haut-parleur mono.
- Quatre potentiomètres.
- Deux modes sonores principaux.
- Reproduction du montage XOR historique.
- Batterie lithium-ion 1S.
- Module SW6106 à qualifier.
- Firmware ESP-IDF / FreeRTOS.
- Moteur DSP portable en C17.
- Tests audio sur Mac.
- Boîtier imprimé sur Bambu Lab A1.
- Conception paramétrique OpenSCAD.
- Développement assisté par Claude Code.

### Points restant à définir

- Référence exacte et fiabilité des batteries.
- Brochage exact des cartes reçues.
- Caractéristiques réelles du SW6106.
- Schéma électrique définitif.
- Choix précis du haut-parleur.
- Fonctionnement pendant la recharge.
- Paramètres définitifs du mode conventionnel.
- Plages définitives des oscillateurs XOR.
- Nécessité du suréchantillonnage.
- Présence ou non d'un bouton poussoir.
- Dimensions définitives du boîtier.
- Disposition et esthétique de la façade.
- Niveau sonore maximal.
- Autonomie réelle.
- Dates de livraison.

## 22. État de validation du dossier

Ce document consolide les discussions et les commandes
connues au 13 décembre 2026.

Aucun montage électronique ni firmware n'a encore
été validé expérimentalement.

Les schémas sont des schémas de principe.

Les affectations GPIO, les choix de filtres,
l'organisation du dépôt, les estimations d'autonomie
et les dimensions du boîtier restent à valider.

La conception de l'alimentation doit impérativement
être qualifiée avant utilisation par un enfant.

