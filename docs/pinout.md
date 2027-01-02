# Câblage et liste des soudures

Établi d'après les photos des annonces, pas d'après les cartes en main :
comparer chaque sérigraphie avant de souder. **Montage non encore testé.**

![Schéma de câblage](images/cablage.svg)

Impression A3 : [cablage.pdf](images/cablage.pdf). Pièces : [bom.md](bom.md).

## 1. Liste des soudures

Toutes les liaisons ESP32 sont sur la rangée gauche (antenne en haut,
USB en bas). « N° » = position depuis l'antenne.

### Signaux

| ✓ | N° | ESP32 | Vers | Fil |
|---|---:|---|---|---|
| ☐ | 1 | 3V3 | Cosse 3 des 4 potentiomètres | rouge |
| ☐ | 2 | 3V3 | Écran VCC et BLK | rouge |
| ☐ | 4 | GPIO4 | Cosse 2, potentiomètre volume | orange |
| ☐ | 5 | GPIO5 | Cosse 2, potentiomètre A | vert |
| ☐ | 6 | GPIO6 | Cosse 2, potentiomètre B | bleu |
| ☐ | 7 | GPIO7 | Cosse 2, potentiomètre C | violet |
| ☐ | 8 | GPIO15 | Interrupteur de mode (autre borne à GND) | jaune |
| ☐ | 9 | GPIO16 | MAX98357A **BCLK** | turquoise |
| ☐ | 10 | GPIO17 | MAX98357A **LRC** | rose |
| ☐ | 11 | GPIO18 | MAX98357A **DIN** | marron |
| ☐ | 12 | GPIO8 | Milieu du pont de mesure de la batterie | bleu foncé |
| ☐ | 15 | GPIO9 | Écran DC | indigo |
| ☐ | 16 | GPIO10 | Écran CS | mauve |
| ☐ | 17 | GPIO11 | Écran SDA (MOSI) | vert clair |
| ☐ | 18 | GPIO12 | Écran SCL (SCK) | vert-bleu |
| ☐ | 20 | GPIO14 | Écran RES | gris |
| ☐ | 21 | 5VIN | Rail 5 V | rouge |
| ☐ | 22 | GND | Rail GND | noir |

- Cosse 1 des 4 potentiomètres : GND.
- 100 nF entre les cosses 2 et 1 de chaque potentiomètre (B10K).
- Fils des cosses 2 éloignés du haut-parleur et de l'ampli.
- Potentiomètre vu de l'arrière, cosses en bas : 3 – 2 – 1 de gauche à droite.
  Si la rotation est inversée, permuter les cosses 1 et 3.

### Écran rond GC9A01

Écran vu de face, barrette en haut, de gauche à droite :
GND, VCC, SCL, SDA, RES, DC, CS, BLK.

- C'est du **SPI**, malgré les noms SCL/SDA.
- Alimenter en **3,3 V**, pas en 5 V, pour garder les niveaux de l'ESP32.
- BLK (rétroéclairage) sur 3,3 V : allumé en permanence. Ne pas le piloter
  directement par un GPIO sans connaître son circuit sur le module.
- Fils SPI courts : 10 à 15 cm au plus.
- Premier essai : contrôler que le 3V3 reste à environ 3,3 V, écran allumé,
  et que le régulateur de l'ESP32 ne chauffe pas anormalement.

### Ampli MAX98357A

| ✓ | Broche | Vers |
|---|---|---|
| ☐ | Vin | Rail 5 V |
| ☐ | GND | Rail GND |
| ☐ | SD | Libre : la résistance du module sélectionne (G+D)/2 |
| ☐ | GAIN | Libre : 9 dB (relié à Vin : 6 dB, moins fort) |
| ☐ | + / − | Haut-parleur, **jamais à GND** |

Haut-parleur **4 Ω, 3 W**, un seul : c'est l'impédance minimale de l'ampli, ne pas
en ajouter un second en parallèle. Avant de souder, mesurer environ 3 à 4 Ω à ses
bornes. Premier essai à faible volume ; si le son est trop fort, relier GAIN à Vin.

Au plus près de Vin/GND : 470 µF (≥ 10 V, + sur Vin) et 100 nF.

### Mesure de la batterie

    SW6106 B+ ---[100 kΩ]---+---[100 kΩ]--- GND
                            |
                            +--- GPIO8
                            |
                          100 nF
                            |
                           GND

- Résistances à 1 %. La tension sur GPIO8 est la moitié de celle de la cellule,
  2,1 V au plus. **Jamais B+ directement sur un GPIO.**
- Prendre B+ côté SW6106 (P+ du BMS), pas sur la cellule.
- Cellule retirée, vérifier au multimètre que B− du SW6106 et GND de la fiche
  USB-A sont reliés.
- Avant de brancher GPIO8 : mesurer 1,5 à 2,1 V au milieu du pont, cellule en place.
- Le pont consomme en permanence environ 0,02 à 0,04 mA, sans effet notable.

### Alimentation

| ✓ | De | Vers |
|---|---|---|
| ☐ | Support, fil rouge | BMS B+ |
| ☐ | Support, fil noir | BMS B− |
| ☐ | BMS P+ | SW6106 B+ |
| ☐ | BMS P− | SW6106 B− |
| ☐ | SW6106 K | Poussoir, autre borne sur SW6106 B− |
| ☐ | Fiche USB-A broche 1 (+5 V) | Interrupteur général, puis rail 5 V |
| ☐ | Fiche USB-A broche 4 (GND) | Rail GND |

Le SW6106 n'a **pas de pastille 5 V** visible : prendre le 5 V sur son port
USB-A avec une fiche mâle. Isoler D+ et D− séparément, sans les relier, pour
qu'aucune charge rapide (9/12 V) ne soit négociée vers le montage.

#### BMS reçu (JH-886138-88230)

![BMS, face des pastilles](images/pieces/bms-face-pastilles.jpg)

Face des pastilles, de gauche à droite : **B+, P+, P−, B−**.

![BMS, face des composants](images/pieces/bms-face-composants.jpg)

Face des composants, **l'ordre est inversé** : B− à gauche, B+ à droite.

- Fils du support sur les deux carrés des extrémités, B+ et B−. Fils du SW6106
  sur les deux plots étamés, P+ et P−. P+ et P− ne sont séparés que de quelques
  millimètres : isoler.
- Les languettes de nickel servent à souder une cellule par points. Les couper
  au ras du circuit, ou les isoler : elles sont reliées à B+ et B−.
- Mettre ensuite le circuit sous gaine thermorétractable.

Ne pas utiliser B− du BMS comme masse : la masse du montage est côté P−.

## 2. Ordre de montage et contrôles

Cellule retirée et USB débranchés pendant toute soudure.

1. **Signaux, ampli, condensateurs.** Au multimètre : pas de court-circuit
   5 V/GND, 3V3/GND, 5 V/3V3, ni HP+/HP− vers GND.
2. **Premier essai sans batterie.** Brancher la fiche USB-A sur un chargeur
   5 V simple. Mesurer le rail avant de brancher l'ESP32 et l'ampli :
   4,75 à 5,25 V. Ensuite 3V3 doit donner environ 3,3 V.
3. **Ampli.** Mesurer SD sous tension : 0,16 à 0,77 V = mono ; au-dessus,
   un seul canal est joué. Premier son à faible volume.
4. **Étage batterie, non relié au montage.** Vérifier la polarité du support,
   puis P+/P−, puis le 5 V sur l'USB-A. Si P+/P− reste à 0 V à la première
   insertion, le BMS est peut-être verrouillé : brancher brièvement le
   chargeur USB, sous surveillance et avec une cellule qualifiée.
5. **Assemblage**, puis mesure du courant sur le rail 5 V (voir ci-dessous).

## 3. Points critiques

### Courant de charge

Selon la fiche technique, le SW6106 charge à **2,5 A sous 5 V** et à
**4 A sous 9/12 V**.

- Une HG2 authentique admet 4 A (1,5 A en charge standard). Les 2,5 A du
  SW6106 conviennent donc, mais seulement après qualification de la cellule.
- Le BMS reçu porte **deux puces 8205A** : environ 4 à 5 A en continu
  (estimation usuelle, annonce : 5–6 A). Les 2,5 A sous 5 V conviennent. Les 4 A
  sous 9/12 V sont trop proches de la limite : toujours charger en 5 V.
- Utiliser un chargeur 5 V simple avec un câble USB-A vers USB-C, pas un
  chargeur USB-C PD ni un chargeur rapide.
- Contrôler l'échauffement du support et de ses fils à 2,5 A.

### Qualifier les cellules

![Cellule reçue](images/pieces/cellule-hg2.jpg)

Marquage : LGABHG21865 / U055B242A7. C'est celui d'une LG HG2, un modèle souvent
contrefait, et le prix (2,33 €) est bas. Les documents trouvés citent plutôt
LGDBHG21865 comme marquage d'origine : ce n'est pas une preuve, mais un doute.

Pour chaque cellule :

1. Aspect : gaine intacte, aucune bosse, fuite, rouille ou trace de soudure.
2. Tension à réception : 3,3 à 3,8 V (première cellule mesurée : 3,6 V). Sous
   2,5 V : ne pas utiliser.
3. Masse : environ 45 à 48 g (première cellule : 47 g). Nettement moins : contrefaçon probable.
4. Chargeur de test avec mesure : charge à 1 A ou moins, jusqu'à 4,2 V, sur une
   surface ininflammable et sous surveillance. Tiède au plus.
5. Décharge à 0,5–1 A jusqu'à 2,8 V : au moins 2700 mAh. Autour de 2000 à
   2500 mAh : autre cellule regainée, ne pas lui appliquer les 2,5 A.
6. Résistance interne : environ 15 à 30 mΩ.
7. Repos de 7 jours après charge : perte de quelques centièmes de volt au plus.

Une cellule qui échoue à un seul contrôle va au recyclage. Sans chargeur de
test, acheter une cellule chez un revendeur spécialisé reconnu.

### Bruit des potentiomètres

Avant de souder, mesurer environ 10 kΩ entre les cosses 1 et 3.

Si l'étape `controls` du test matériel montre plus de ± 15 : raccourcir les
fils, puis déplacer le 100 nF côté ESP32, entre le GPIO et GND.

### Coupure automatique

Le SW6106 coupe l'USB-A si la charge reste sous environ 60 mA pendant 32 s.
L'ESP32 au repos peut passer sous ce seuil ; le rétroéclairage de l'écran
ajoute une marge, à mesurer.

- Mesurer le courant total, son coupé.
- S'il est inférieur à 100 mA environ : ajouter 100 Ω / 1 W entre les rails
  5 V et GND (+50 mA, 0,25 W, chauffe légèrement).
- Appui court sur K : rallume la sortie. Double appui : l'éteint.

### USB de l'ESP32

D'après le schéma d'une carte très proche (YD-ESP32-S3), des diodes isolent
5VIN et les ports USB **tant que le pont IN-OUT reste ouvert**. Ne pas le
ponter, et vérifier qu'il est ouvert. Par prudence, tant que ce n'est pas
confirmé sur la carte reçue, éteindre l'interrupteur général avant de brancher
l'USB ; l'ampli est alors non alimenté et reste muet.

## 4. Captures des commandes

| Article | Capture |
|---|---|
| Support 18650, 1 emplacement | [01](images/commandes/01-support-18650.jpg) |
| SW6106, 1S | [02](images/commandes/02-module-sw6106.jpg) |
| ESP32-S3 N8R2, broches soudées | [03](images/commandes/03-esp32-s3-n8r2.jpg) |
| MAX98357A | [04](images/commandes/04-ampli-max98357a.jpg) |
| BMS 1S, 8205A + DW01 | [05](images/commandes/05-protection-bms-1s.jpg) |
| Écran GC9A01 1,28", lot de 5 | [06](images/commandes/06-ecran-gc9a01.jpg) |

## 5. Sources

- [LG HG2, mesures et valeurs constructeur](https://lygte-info.dk/review/batteries2012/LG%2018650%20HG2%203000mAh%20(Brown)%20UK.html)
- [Contrefaçons de la HG2](https://budgetlightforum.com/t/lg-hg2-counterfeit-warning/39595)
- [SW6106, fiche technique v2.2](https://files.waveshare.com/wiki/common/SW6106%20Datasheet.pdf)
- [Schéma et brochage YD-ESP32-S3](https://github.com/deepcoder/YD-ESP32-23)
- [MAX98357A, brochage Adafruit](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts)
