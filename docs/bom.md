# Nomenclature (BOM)

Quantités pour **un appareil**. Les repères de câblage sont dans
[pinout.md](pinout.md). Prix unitaires : commandes de décembre 2026
([DESIGN.md](../DESIGN.md), section 13) ou, avec *, prix affiché sur la
capture de l'annonce. « — » : inconnu.

## 1. Modules

| Composant | Référence | Qté | Alimentation | Prix unitaire | Statut | Capture |
|---|---|---:|---|---:|---|---|
| Microcontrôleur | ESP32-S3 N8R2, 2 × 22 broches soudées, double USB-C | 1 | 5 V sur 5VIN | 9,45 € | Reçu (4) | [03](images/commandes/03-esp32-s3-n8r2.jpg) |
| Amplificateur I2S | MAX98357A, mono, classe D | 1 | 5 V | 2,24 € | Reçu (5) | [04](images/commandes/04-ampli-max98357a.jpg) |
| Écran rond | GC9A01, 1,28", 240 × 240, SPI, 8 broches | 1 | 3,3 V | 4,90 €* | Acheté (5) | [06](images/commandes/06-ecran-gc9a01.jpg) |
| Charge et 5 V | SW6106, 1S, USB-C et USB-A | 1 | Cellule 1S | 6,79 € | Reçu (3) | [02](images/commandes/02-module-sw6106.jpg) |
| Protection (BMS) | 1S, DW01 + 8205A | 1 | Cellule 1S | — | Reçu, calibre 3 A ou 5–6 A à confirmer | [05](images/commandes/05-protection-bms-1s.jpg) |

## 2. Résistances, condensateurs, potentiomètres

| Composant | Valeur | Qté | Emplacement | Statut |
|---|---|---:|---|---|
| Potentiomètre | **B100K**, 100 kΩ **linéaire**, 3 cosses, montage façade | 4 | Volume, A, B, C | Valeur confirmée : les 4 sont des B100K |
| Condensateur céramique | 100 nF, X7R, ≥ 10 V | 4 | Cosses 2 et 1 de chaque potentiomètre, **obligatoire** | Achat non confirmé |
| Condensateur céramique | 100 nF, X7R, ≥ 10 V | 1 | Vin/GND de l'ampli | Achat non confirmé |
| Condensateur céramique | 100 nF, X7R, ≥ 10 V | 1 | GPIO8/GND, mesure de la batterie | Achat non confirmé |
| Résistance | 100 kΩ, 1 %, 1/4 W | 2 | Pont de mesure de la batterie | Achat non confirmé |
| Condensateur électrolytique | 470 µF, ≥ 10 V, polarisé | 1 | Vin/GND de l'ampli | Achat non confirmé |
| Résistance | 100 Ω, 1 W | 0 ou 1 | Entre rails 5 V et GND, seulement si le SW6106 se coupe seul | Facultatif |

- Ne pas prendre de potentiomètre A100K (logarithmique) : le logiciel applique
  déjà les courbes de volume et de fréquence.

## 3. Batterie et support

| Composant | Référence | Qté | Prix unitaire | Statut | Capture |
|---|---|---:|---:|---|---|
| Cellule lithium-ion | 18650, 3,6–3,7 V, 4,2 V max, **charge ≥ 2,5 A admise** | 1 | 2,33 € | Commandée (10), référence inconnue, **à qualifier** | — |
| Support | 18650, 1 emplacement, fils rouge et noir | 1 | 0,49 €* | Reçu | [01](images/commandes/01-support-18650.jpg) |

Ne pas charger une cellule non qualifiée : le SW6106 charge à 2,5 A sous 5 V
et à 4 A sous 9/12 V. Voir [pinout.md](pinout.md), « Courant de charge ».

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
