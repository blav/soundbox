# Nomenclature (BOM)

Quantités pour **un appareil**. Les repères de câblage sont dans
[pinout.md](pinout.md). Prix unitaires : commandes de décembre 2026
([DESIGN.md](../DESIGN.md), section 13) ou, avec *, prix affiché dans
l'annonce. « — » : inconnu.

## 1. Modules

| Composant | Référence | Qté | Alimentation | Prix unitaire | Statut | Capture |
|---|---|---:|---|---:|---|---|
| Microcontrôleur | ESP32-S3 N8R2, 2 × 22 broches soudées, double USB-C | 1 | 5 V sur 5VIN | 9,45 € | Reçu (4) | [03](images/commandes/03-esp32-s3-n8r2.jpg) |
| Amplificateur I2S | MAX98357A, mono, classe D | 1 | 5 V | 2,24 € | Reçu (5) | [04](images/commandes/04-ampli-max98357a.jpg) |
| Écran rond | GC9A01, 1,28", 240 × 240, SPI, 8 broches | 1 | 3,3 V | 4,90 €* | Acheté (5) | [06](images/commandes/06-ecran-gc9a01.jpg) |
| Charge et 5 V | SW6106, 1S, USB-C et USB-A | 1 | Cellule 1S | 6,79 € | Reçu (3) | [02](images/commandes/02-module-sw6106.jpg) |
| Protection (BMS) | 1S, JH-886138-88230, 2 × 8205A, environ 5 A | 1 | Cellule 1S | — | Reçu | [05](images/commandes/05-protection-bms-1s.jpg), [pièce reçue](images/pieces/bms-face-pastilles.jpg) |

## 2. Résistances, condensateurs, potentiomètres

À acheter pour un appareil : **2 × 100 kΩ**, **1 × 100 Ω** (facultative),
**6 × 100 nF**, **1 × 470 µF**, **4 × B10K**.

### Résistances

| Valeur | Qté | Emplacement | Statut |
|---|---:|---|---|
| **100 kΩ**, 1 %, 1/4 W | 2 | Pont de mesure de la batterie : SW6106 B+ vers GPIO8, et GPIO8 vers GND | Achat non confirmé |
| **100 Ω**, 1 W | 0 ou 1 | Entre rails 5 V et GND, seulement si le SW6106 se coupe seul | Facultatif |

Aucune autre résistance n'est nécessaire : l'interrupteur de mode utilise la
résistance interne de l'ESP32, et les modules contiennent déjà les leurs.

### Condensateurs

| Valeur | Qté | Emplacement | Statut |
|---|---:|---|---|
| **100 nF**, céramique X7R, ≥ 10 V | 4 | Cosses 2 et 1 de chaque potentiomètre | Achat non confirmé |
| **100 nF**, céramique X7R, ≥ 10 V | 1 | Vin/GND de l'ampli | Achat non confirmé |
| **100 nF**, céramique X7R, ≥ 10 V | 1 | GPIO8/GND, mesure de la batterie | Achat non confirmé |
| **470 µF**, électrolytique, ≥ 10 V, polarisé | 1 | Vin/GND de l'ampli | Achat non confirmé |

### Potentiomètres

| Valeur | Qté | Emplacement | Statut |
|---|---:|---|---|
| **B10K**, 10 kΩ linéaire, 3 cosses, montage façade | 4 | Volume, A, B, C | Valeur confirmée |

- Ne pas prendre de potentiomètre A10K (logarithmique) : le logiciel applique
  déjà les courbes de volume et de fréquence.

## 3. Batterie et support

| Composant | Référence | Qté | Prix unitaire | Statut | Capture |
|---|---|---:|---:|---|---|
| Cellule lithium-ion | 18650, marquée LG HG2 (LGABHG21865), 3000 mAh, 4,2 V max, charge 1,5 A standard, 4 A max | 1 | 2,33 € | Reçue (10), authenticité **à vérifier** | [pièce reçue](images/pieces/cellule-hg2.jpg) |
| Support | 18650, 1 emplacement, fils rouge et noir | 1 | 0,49 €* | Reçu | [01](images/commandes/01-support-18650.jpg) |

Les courants sont ceux d'une HG2 authentique. Avant la première charge, suivre
[pinout.md](pinout.md), « Qualifier les cellules » et « Courant de charge ».

## 4. Autres pièces nécessaires

| Composant | Référence | Qté | Statut |
|---|---|---:|---|
| Haut-parleur | **4 Ω**, 3 W | 1 | Valeur confirmée |
| Interrupteur de mode | SPST | 1 | Achat non confirmé |
| Interrupteur général | SPST, ≥ 2 A | 1 | Achat non confirmé |
| Poussoir K (SW6106) | Momentané, normalement ouvert | 1 | Achat non confirmé |
| Fiche USB-A mâle | À souder, pour prendre le 5 V du SW6106 | 1 | Achat non confirmé |
| Bouton de potentiomètre | Selon l'axe reçu | 4 | Achat non confirmé |
| Plaque de prototypage | — | 1 | À vérifier |
| Fils et connecteurs | — | Divers | À vérifier |
| Inserts laiton et vis | M3 | Divers | Achat non confirmé |
| Fenêtre des LED du SW6106 | Plexiglas ou PETG transparent, 1 à 2 mm | 1 | À concevoir |
| Boîtier | PLA, impression 3D | 1 | À concevoir |
