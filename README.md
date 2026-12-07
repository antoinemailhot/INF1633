# INF1633 — Programmation de systèmes embarqués en C/C++

## Automne 2026

## PROJET DE FIN DE SESSION — [50 %]

### LECTURE DES DONNÉES DE CAPTEURS SUR ÉCRAN LCD VIA LA CARTE KL27Z

**Délai de remise :** Lundi 08 décembre 2026 à 8 h 00
**Présentations :** Jeudi 10 décembre 2026 (20 min de présentation + 10 min de questions)

---

### 👥 Membres de l'équipe

- **Antoine Mailhot**
- **William Lamoureux**
- **Micaël Racine-Leblanc**

---

### 📝 Titre du projet

**Groupe 1 : Idée 1 et idée 7 — Projet unifié : Station de surveillance environnementale (Température, Pression et CO₂)**

---

### 🎯 Objectif général

Développer un programme en langage C/C++ sur la carte NXP FRDM-KL27Z (microcontrôleur MKL27Z64VLH4) permettant de surveiller différentes conditions environnementales.

Le système utilise notamment :

- Le capteur BMP280 pour mesurer la température et la pression atmosphérique via le bus I²C.
- Le module MQ-135 (*Flying-Fish*) pour estimer la concentration de CO₂ au moyen d'une entrée analogique ADC.
- Un écran LCD 16x2 avec module I²C (PCF8574) pour l'affichage local des mesures.
- Une console série UART pour la transmission des données.
- Des DEL pour signaler le fonctionnement normal et les situations d'alerte.

L'architecture logicielle doit permettre de prendre en charge différents capteurs avec des pilotes distincts, sans rendre la logique applicative dépendante d'un modèle particulier.

---

### 🛠️ Matériel et capteurs utilisés

- **Microcontrôleur :** Carte NXP FRDM-KL27Z (`MKL27Z64VLH4`).

- **Capteur de température et de pression :** BMP280 (module HW-611).
  - Interface : bus I²C1, adresse `0x76`.
  - Alimentation : **3,3 V seulement** (le module n'a pas de régulateur).
  - Mesures : température en °C et pression atmosphérique en hPa.

- **Capteur de CO₂ :** module MQ-135 (*Flying-Fish*).
  - Module bleu à quatre broches : `AO`, `DO`, `GND` et `VCC` (seule `AO` est utilisée).
  - Alimentation : 5 V (élément chauffant).
  - `AO` peut atteindre 5 V : elle passe par un **pont diviseur 1 kΩ / 1 kΩ** (ratio 0,5) avant l'entrée `A0`, donc au plus 2,5 V sur l'ADC.
  - La résistance du capteur diminue lorsque la concentration de gaz augmente : la tension sur `A0` monte.
  - Calibration de `R0` en air ambiant (voir la section *Calibration du MQ-135*).

- **Écran :** LCD 16x2 (contrôleur HD44780) avec module I²C PCF8574.
  - Interface : bus I²C1 (partagé avec le BMP280), adresse `0x27`.
  - Alimentation : **5 V** (en 3,3 V, rien ne s'affiche).

- **Capteur prévu initialement :** DFRobot Gravity SEN0159 (sonde MG-811). Il n'a pas été utilisé, faute de matériel disponible. Le code de conversion correspondant est conservé dans `atom_conversion.c`, et le capteur actif est choisi avec `CO2_SENSOR_SELECTION_MODE` dans `config.h` (actuellement `CO2_SENSOR_MQ135`).

---

### 🔍 Alignement avec les exigences générales du cours

- **Utilisation de la carte KL27Z :** le microcontrôleur MKL27Z64VLH4 orchestre le système.
- **Communication avec les capteurs :** bus I²C pour le BMP280 et l'écran LCD, entrée ADC pour le MQ-135.
- **Affichage LCD :** présentation locale des mesures environnementales.
- **Communication série :** transmission des données par UART.
- **Indicateurs visuels :** utilisation des DEL verte et rouge pour indiquer l'état du système et les alarmes.
- **Horloge interne :** utilisation des compteurs et mécanismes temporels du microcontrôleur pour gérer les cycles d'acquisition et l'horodatage.

**Note concernant l'exigence de deux capteurs I²C :** deux périphériques partagent le bus I²C (le BMP280 et l'écran LCD), mais le MQ-135 utilise une sortie analogique ADC. Le système ne comporte donc qu'un seul *capteur* I²C. Si l'exigence pédagogique impose strictement deux capteurs I²C, une validation doit être obtenue auprès de l'enseignant.

---

### ⚙️ Fonctionnalités principales

#### 1. Acquisition des données

Le système prévoit un cycle d'acquisition nominal toutes les cinq secondes.

- **BMP280 :**
  - Lecture de la température en °C.
  - Lecture de la pression atmosphérique en hPa.
  - Communication par I²C.

- **MQ-135 :**
  - Lecture de la tension analogique sur `A0` par l'ADC (12 bits).
  - Conversion en ppm dans une couche logicielle distincte (`atom_conversion.c`), avec la courbe du MQ-135 et la valeur `R0` calibrée.
  - Préchauffage de 60 secondes au démarrage avant les premières mesures.

#### 2. Affichage des mesures

- **Local (LCD 16x2), rafraîchi toutes les 5 secondes :**
  ```text
  23.8C  1000hPa
  CO2: 456ppm  12m
  ```
  La ligne 2 indique aussi le nombre de minutes depuis le démarrage. Pendant le préchauffage, l'écran affiche `Preparation...` / `Patientez  55 s`.
- **À distance (console série UART, 115200 bauds) :** chaque ligne commence par la date et l'heure.
  ```text
  [2026-11-28 21:45:04] Temperature : 23.92 C | Pression : 1000.19 hPa
  [2026-11-28 21:45:04] Concentration CO2 : 467.4 ppm
  ```

#### 3. Indicateurs visuels et alertes

- **Fonctionnement normal :** clignotement de la DEL verte à chaque cycle de lecture réussi, nominalement toutes les cinq secondes.
- **Alerte température :** activation de la DEL rouge si la température dépasse 30 °C (`TEMP_ALERT_THRESHOLD_C`).
- **Alerte CO₂ :** activation de la DEL rouge à partir de 1000 ppm, désactivation sous 950 ppm (hystérésis).
- La DEL rouge reste allumée tant qu'au moins une des deux alertes est active.
- **Gestion des erreurs :** possibilité de signaler une erreur d'acquisition ou une défaillance d'initialisation d'un capteur.

---

### 🧩 Architecture logicielle et pilotes

Le logiciel doit être organisé en modules indépendants afin de faciliter l'ajout, le remplacement et la maintenance des capteurs.

Les modules du dossier `INF1633/source/` sont les suivants :

| Module | Rôle |
|---|---|
| `main.c` | Boucle principale : préchauffage, cycle de 5 s, affichage et alertes |
| `config.h` | Paramètres du projet (seuils, capteur actif, calibration) |
| `system_time.c/.h` | Base de temps de 1 ms (SysTick) et minuteries non bloquantes |
| `led_driver.c/.h` | DEL verte et rouge |
| `sensor_mg811.c/.h` | Lecture de l'ADC sur `A0` (utilisé pour le MQ-135) |
| `atom_conversion.c/.h` | Conversion tension → ppm (MQ-135 ou SEN0159) |
| `co2_decision.c/.h` | Seuil d'alerte CO₂ avec hystérésis |
| `co2_formatter.c/.h` | Mise en forme de la ligne CO₂ pour l'UART |
| `i2c_bus.c/.h` | Bus I²C1 partagé (lecture et écriture de registres) |
| `sensor_bmp280.c/.h` | BMP280 : calibration d'usine et compensation entière de la fiche technique Bosch |
| `lcd_i2c.c/.h` | Écran LCD 16x2 par le PCF8574 (mode 4 bits) |
| `horodatage.c/.h` | `Log_Printf()` : ajoute la date et l'heure à chaque message UART |

Les pilotes spécifiques doivent rester indépendants de la logique applicative. Les fonctions d'acquisition brute doivent être séparées des fonctions de calibration, de filtrage et de conversion en unités physiques.

La compatibilité entre différents capteurs doit également tenir compte de leurs interfaces électriques, de leur alimentation, de leurs tensions de sortie et de leur brochage.

---

### 🔌 Interfaces matérielles

| Composant | Interface | Broches FRDM-KL27Z | Alimentation |
|---|---|---|---|
| BMP280 (HW-611) | I²C1, `0x76` | SDA = D14 (PTD6, J2[18]), SCL = D15 (PTD7, J2[20]) | 3,3 V |
| Écran LCD 16x2 + PCF8574 | I²C1, `0x27` | mêmes SDA / SCL que le BMP280 | 5 V |
| MQ-135 | ADC0_SE1 | `AO` → pont 1 kΩ / 1 kΩ → A0 (PTE16, J4[2]) | 5 V |
| Console série | UART (OpenSDA) | port USB `SDA` de la carte, 115200 bauds | — |

Les broches, les canaux ADC et les paramètres de communication doivent être documentés dans les pilotes correspondants.

Toute entrée analogique doit respecter les limites électriques du microcontrôleur.

---

### ⏱️ Gestion temporelle

- Période nominale d'acquisition : 5 secondes.
- Gestion des délais d'initialisation et de stabilisation propres aux capteurs.
- Horodatage des messages UART : la carte n'a pas de pile pour garder l'heure. L'heure de départ est celle de la compilation (`__DATE__`, `__TIME__`), à laquelle on ajoute les secondes depuis le démarrage. Il faut donc compiler et flasher juste avant l'utilisation.
- Séparation entre l'acquisition des données et leur affichage afin de limiter les blocages de la boucle principale.

---

### 💻 Environnement de développement

Cette section documente l'environnement utilisé pour développer, compiler et maintenir le projet. Elle vise à permettre à chaque membre de l'équipe de reproduire les opérations sur son propre poste de travail.

#### 1. Environnement recommandé

| Outil | Utilité | Configuration |
|---|---|---|
| Windows 11 | Système de développement utilisé | Recommandé pour reproduire l'environnement actuel |
| PowerShell 7 | Terminal et automatisation des commandes | Version 7 ou supérieure |
| MCUXpresso IDE | Environnement de développement NXP | Version 25.6 utilisée pour le développement |
| MCUXpresso SDK | Bibliothèques et pilotes NXP | SDK correspondant au MKL27Z |
| ARM GNU Toolchain | Compilation et liaison ARM | Fournie avec MCUXpresso IDE |
| GNU Make | Exécution des Makefiles générés | Fournie avec MCUXpresso IDE |
| Git | Gestion des versions | Requis pour récupérer et contribuer au dépôt |

Les versions indiquées correspondent à l'environnement de développement utilisé pendant le projet. Les membres de l'équipe peuvent utiliser une installation différente, à condition de conserver la compatibilité avec le microcontrôleur, le SDK et les paramètres du projet.

#### 2. Utilisation de PowerShell

Les commandes documentées dans ce README utilisent **PowerShell 7**.

PowerShell sert à :
- naviguer dans le dépôt ;
- vérifier la présence des outils ;
- compiler le projet ;
- inspecter les fichiers et les résultats ;
- gérer les branches et les commits Git.

PowerShell n'est pas une dépendance du programme embarqué. Le code C/C++ ne dépend pas de Windows ni de PowerShell.

**Ouvrir le dépôt :**

```powershell
# Se placer à la racine du dépôt
Set-Location "C:\Users\<UTILISATEUR>\Desktop\INF1633"

# Confirmer le répertoire courant
Get-Location

# Afficher les fichiers et dossiers du dépôt
Get-ChildItem
```

Remplacer `<UTILISATEUR>` par le nom du dossier utilisateur de la machine concernée.

**Vérifier les outils :**

```powershell
# Vérifier la version de PowerShell
$PSVersionTable.PSVersion

# Vérifier Git
git --version

# Vérifier ARM GCC si la commande est accessible dans le PATH
arm-none-eabi-gcc --version

# Vérifier GNU Make si la commande est accessible dans le PATH
make --version
```

Il est possible que `arm-none-eabi-gcc` et `make` ne soient pas reconnus directement dans le terminal. Dans l'installation utilisée pour ce projet, les exécutables sont fournis avec MCUXpresso IDE et ne sont pas nécessairement ajoutés au `PATH` de Windows.

Cela ne signifie pas que les outils sont absents.

#### 3. Détection des outils MCUXpresso

Exemple de configuration utilisée sur le poste de développement initial :

```powershell
# Chemin d'installation de MCUXpresso IDE
$MCUXpresso = "C:\nxp\MCUXpressoIDE_25.6.136"

# Rechercher l'exécutable principal de l'IDE
$Ide = Join-Path $MCUXpresso "ide\mcuxpressoidec.exe"

# Vérifier que l'exécutable existe
Test-Path $Ide
```

Pour retrouver l'installation sur un autre poste, vérifier les dossiers d'installation NXP ou utiliser une recherche Windows.

Les chemins doivent être adaptés à l'installation locale de chaque membre de l'équipe.

**Localiser les outils de compilation :**

```powershell
# Rechercher les exécutables ARM GCC dans l'installation MCUXpresso
Get-ChildItem `
    -Path $MCUXpresso `
    -Filter "arm-none-eabi-gcc.exe" `
    -Recurse `
    -ErrorAction SilentlyContinue |
    Select-Object -ExpandProperty FullName

# Rechercher GNU Make
Get-ChildItem `
    -Path $MCUXpresso `
    -Filter "make.exe" `
    -Recurse `
    -ErrorAction SilentlyContinue |
    Select-Object -ExpandProperty FullName
```

Il est recommandé de conserver les chemins trouvés dans des variables PowerShell plutôt que de les recopier dans toutes les commandes.

#### 4. Structure du projet

Le dépôt contient notamment le projet MCUXpresso dans le sous-dossier `INF1633`.

Structure simplifiée :

```text
INF1633/
│
├── README.md
├── .gitignore
│
└── INF1633/
    ├── .cproject
    ├── .project
    │
    ├── source/
    │   ├── main.c
    │   ├── sensor_mg811.c
    │   ├── sensor_mg811.h
    │   └── ...
    │
    ├── drivers/
    │   ├── fsl_adc16.c
    │   ├── fsl_adc16.h
    │   └── ...
    │
    ├── board/
    │   ├── pin_mux.c
    │   └── ...
    │
    ├── device/
    ├── startup/
    ├── utilities/
    │
    ├── Debug/
    └── Release/
```

Cette représentation est indicative : les dossiers et fichiers évoluent avec l'implémentation du projet.

**Important :**
- Les fichiers `.project` et `.cproject` contiennent des métadonnées importantes pour MCUXpresso.
- Les fichiers du SDK NXP ne doivent pas être remplacés arbitrairement par des versions provenant d'autres projets.
- Les Makefiles des configurations `Debug` et `Release` sont générés par l'environnement de développement.
- Il faut privilégier les modifications des paramètres du projet MCUXpresso plutôt que l'édition manuelle des Makefiles générés.
- Les répertoires de compilation contiennent des fichiers intermédiaires et des exécutables générés.

#### 5. Compilation avec GNU Make

Lorsque les Makefiles sont disponibles, il est possible de compiler directement depuis PowerShell.

Exemple de compilation de la configuration `Debug` :

```powershell
# Définir le chemin de GNU Make
$Make = Join-Path $MCUXpresso `
    "ide\plugins\com.nxp.mcuxpresso.tools.win32_25.6.0.202501151204\buildtools\bin\make.exe"

# Vérifier que GNU Make existe
Test-Path $Make

# Ajouter temporairement les outils nécessaires au PATH
$env:PATH = "$(Split-Path $Make);C:\Program Files\Git\usr\bin;$env:PATH"

# Compiler la configuration Debug
& $Make -C ".\INF1633\Debug" all
```

Pour compiler la configuration `Release` :

```powershell
# Compiler la configuration Release
& $Make -C ".\INF1633\Release" all
```

Les chemins internes de MCUXpresso peuvent varier selon la version installée. Si le chemin de GNU Make diffère, il faut utiliser celui trouvé sur la machine.

Une compilation réussie doit notamment produire un fichier `.axf` et afficher un résultat sans erreur.

#### 6. Compilation avec MCUXpresso en mode commande

Il est également possible d'utiliser le mécanisme de compilation sans interface graphique de MCUXpresso IDE.

Cette méthode est utile lorsqu'on souhaite compiler le projet depuis PowerShell ou automatiser une validation.

**Exemple de configuration :**

```powershell
# Définir le chemin de MCUXpresso IDE
$MCUXpresso = "C:\nxp\MCUXpressoIDE_25.6.136"

# Définir le chemin de l'exécutable en mode commande
$Ide = Join-Path $MCUXpresso "ide\mcuxpressoidec.exe"

# Définir un espace de travail temporaire distinct
$WorkspaceTemp = Join-Path $env:TEMP "MCUXpresso-INF1633-build"

# Créer le dossier s'il n'existe pas
New-Item -ItemType Directory -Path $WorkspaceTemp -Force | Out-Null

# Importer et reconstruire le projet
& $Ide `
    -nosplash `
    -application org.eclipse.cdt.managedbuilder.core.headlessbuild `
    -data $WorkspaceTemp `
    -import (Resolve-Path ".\INF1633").Path `
    -cleanBuild INF1633
```

**Pourquoi utiliser un espace de travail temporaire ?**

MCUXpresso repose sur Eclipse et utilise un espace de travail qui peut être verrouillé lorsqu'il est déjà ouvert dans une autre instance.

Un message comme `Workspace already in use!` indique généralement qu'un autre processus utilise déjà cet espace de travail.

L'utilisation d'un dossier temporaire distinct évite de devoir fermer l'environnement de développement habituel.

Le résultat de compilation doit être vérifié dans la sortie de l'outil. Il faut notamment rechercher :
- `Build Finished`;
- `0 errors`;
- `0 warnings`;
- la génération du fichier `.axf`.

Le code de retour du processus peut parfois ne pas refléter fidèlement le résultat affiché dans le journal de compilation. En cas de divergence, il faut examiner le journal complet et confirmer la présence du fichier de sortie avant de conclure.

**Attention :** la commande de reconstruction utilise la configuration sélectionnée par le projet importé dans l'espace de travail. Il faut donc vérifier le nom du fichier de liaison généré (`INF1633_Debug.ld` ou `INF1633_Release.ld`) pour savoir quelle configuration a réellement été compilée.

#### 7. Résultat de compilation validé

Une compilation complète de la configuration `Release` a été effectuée avec les pilotes MG-811 et ADC16 intégrés.

Résultat observé :

| Indicateur | Résultat |
|---|---:|
| Configuration | Release |
| Fichier généré | `INF1633.axf` |
| Erreurs | 0 |
| Avertissements | 0 |
| Flash utilisée | 3 088 octets |
| Flash disponible | 64 Ko |
| Utilisation de la Flash | 4,71 % |
| SRAM utilisée | 2 236 octets |
| SRAM disponible | 16 Ko |
| Utilisation de la SRAM | 13,65 % |

La commande de liaison contenait notamment :

```text
./source/sensor_mg811.o
./drivers/fsl_adc16.o
```

Cela confirme que le pilote MG-811 et le pilote ADC16 ont été compilés et intégrés à l'édition de liens de cette compilation.

**Limite de cette validation :** une compilation réussie confirme la cohérence de la compilation et de l'édition de liens. Elle ne confirme pas encore le fonctionnement électrique du capteur, la précision des mesures ni le fonctionnement sur la carte physique.

---

### 🧪 Pilote MG-811 — Acquisition ADC

#### 1. Rôle du pilote

Le pilote `sensor_mg811.c/.h` fournit une interface d'acquisition analogique brute pour le MG-811.

Il sépare l'accès matériel ADC de la logique applicative et ne réalise pas directement la conversion de la valeur brute en concentration de CO₂.

Malgré son nom, ce pilote lit simplement l'entrée `A0` : il sert aujourd'hui à lire le MQ-135.

#### 2. Configuration matérielle actuelle

| Paramètre | Valeur |
|---|---|
| Convertisseur | ADC0 |
| Canal | ADC0_SE1 |
| Broche | PTE16 |
| Connecteur | J4[2] / A0 |
| Résolution | 12 bits |
| Mode | Conversion simple |
| Acquisition | Polling |
| Groupe de conversion | 0 |

La correspondance entre PTE16 et ADC0_SE1 est définie dans la configuration de broches du projet (`board/pin_mux.c`).

#### 3. Interface publique

Le fichier `sensor_mg811.h` expose actuellement deux fonctions :

```c
bool MG811_Init(void);

bool Read_Sensor_Raw(uint16_t *rawValue);
```

- `MG811_Init()` configure les ressources matérielles nécessaires à l'utilisation de l'ADC.
- `Read_Sensor_Raw()` déclenche une conversion et récupère la valeur brute.
- Le paramètre `rawValue` reçoit la valeur convertie sur 12 bits.
- La fonction retourne `true` lorsque la conversion est terminée avec succès.
- Si le pointeur est invalide, si le pilote n'est pas initialisé ou si le délai d'attente est dépassé, la fonction retourne `false`.
- Lorsque le pointeur est valide, sa valeur est initialisée à zéro avant la tentative de conversion.

#### 4. Gestion de la fin de conversion

Le pilote utilise le drapeau :

```c
kADC16_ChannelConversionDoneFlag
```

La fonction attend que le matériel signale la fin de conversion.

La boucle de polling est limitée par un compteur d'itérations afin d'éviter une attente infinie.

La lecture du résultat est effectuée avec :

```c
ADC16_GetChannelConversionValue(ADC0, 0U);
```

Sur ce périphérique, la lecture du registre de résultat permet également d'effacer le drapeau de fin de conversion.

#### 5. Dépendances NXP

Le pilote utilise notamment :

```c
#include "fsl_adc16.h"
#include "fsl_clock.h"
#include "fsl_port.h"
```

Les fonctions ADC sont fournies par le SDK NXP.

Le fichier `fsl_adc16.c` doit donc être présent dans le projet et intégré à la compilation.

#### 6. Calibration et conversion en ppm

La lecture ADC fournit une valeur numérique brute. Elle ne représente pas directement une concentration de CO₂.

La conversion en ppm nécessite notamment :
- une caractérisation du signal analogique ;
- une calibration appropriée ;
- la prise en compte des caractéristiques de la sonde ;
- une stabilisation suffisante du capteur ;
- une validation des résultats avec une référence fiable.

La calibration automatique du convertisseur ADC n'est pas encore effectuée par le pilote actuel. La fonction `ADC16_Init()` du SDK retourne `void`, ce qui signifie que `MG811_Init()` confirme l'exécution de la séquence de configuration logicielle, et non une validation complète du fonctionnement matériel.

---

### 🧪 Calibration du MQ-135

La valeur `R0` (résistance du capteur dans l'air ambiant à 400 ppm) varie d'un module à l'autre. Elle a été mesurée sur notre module :

1. Laisser chauffer le capteur 15 à 20 minutes à l'air ambiant.
2. Lire la tension stable sur `A0` : **94 mV**.
3. Tension à la sortie du capteur : 94 mV ÷ 0,5 (pont diviseur) = **0,188 V**.
4. Résistance du capteur : Rs = RL × (5 V − 0,188 V) ÷ 0,188 V = 1 kΩ × 25,6 = **25,6 kΩ**.
5. Sur la courbe du MQ-135 (ppm = 116,6 × (Rs/R0)^−2,769), le rapport Rs/R0 vaut 0,64 à 400 ppm, donc R0 = 25,6 kΩ ÷ 0,64 = **40 kΩ**.

Cette valeur est enregistrée dans `config.h` : `MQ135_R0_DEFAULT_KOHM (40.0f)`.

Le MQ-135 n'est pas un capteur spécifique au CO₂ : il réagit aussi à d'autres gaz. Les valeurs en ppm sont donc une estimation.

---

### 🔒 Sécurité et branchement des capteurs

Avant tout branchement sur la FRDM-KL27Z :

1. Vérifier la tension d'alimentation requise par le module.
2. Vérifier la tension maximale de sa sortie.
3. Vérifier les limites absolues et les caractéristiques électriques de l'entrée du microcontrôleur dans la documentation NXP.
4. Vérifier le brochage du connecteur et la référence de masse.
5. Calculer et valider tout circuit d'adaptation de tension nécessaire.
6. Vérifier la capacité de l'alimentation disponible.

**La sortie `AO` du MQ-135 ne doit pas être branchée directement sur l'entrée ADC du KL27Z.** Elle peut atteindre 5 V. Le pont diviseur 1 kΩ / 1 kΩ est obligatoire.

**Le BMP280 (HW-611) doit être alimenté en 3,3 V.** Il n'a pas de régulateur et serait détruit en 5 V.

**Écran LCD :** il doit être alimenté en 5 V. Son module PCF8574 contient des résistances de rappel (environ 4,7 kΩ) vers 5 V sur SDA et SCL, ce qui met environ 4 V sur D14 et D15, au-dessus de la limite de 3,6 V du KL27Z. Le montage fonctionne, mais il est conseillé de débrancher le 5 V du LCD quand il n'est pas utilisé. Une solution conforme serait un convertisseur de niveau I²C 3,3 V ↔ 5 V.

Le fait qu'un capteur utilise une sortie analogique ne signifie pas que sa sortie est électriquement compatible avec l'entrée ADC.

---

### 📌 État d'avancement

**Validé sur la carte FRDM-KL27Z :**
- Lecture du BMP280 par I²C (température et pression cohérentes).
- Lecture du MQ-135 sur `A0` avec le pont diviseur, calibration de `R0` et conversion en ppm.
- Affichage sur l'écran LCD 16x2 par I²C.
- Console série avec horodatage de chaque message.
- Cycle de 5 secondes, préchauffage de 60 secondes, DEL verte à chaque cycle.
- DEL rouge pour les alertes de CO₂ (1000 / 950 ppm) et de température (> 30 °C).

**Reste à faire :**
- Filtre à moyenne glissante sur les lectures du MQ-135 (issue #8).
- Tests (issue #19) et documentation finale (issue #20).

---

### 🤝 Contribution et gestion des versions

Le dépôt Git constitue la source de référence du projet.

Avant de commencer une modification :

```powershell
# Vérifier le répertoire courant
Get-Location

# Vérifier la branche active
git branch --show-current

# Vérifier l'état du dépôt
git status
```

Pour récupérer les dernières modifications :

```powershell
# Récupérer les références du dépôt distant
git fetch origin

# Mettre à jour la branche principale locale
git pull
```

Pour travailler sur une fonctionnalité, utiliser une branche dédiée :

```powershell
# Créer une branche de fonctionnalité
git switch -c feature/nom-de-la-fonctionnalite
```

Avant de créer un commit :

```powershell
# Examiner les fichiers modifiés
git status --short

# Examiner les modifications
git diff

# Vérifier les erreurs de whitespace
git diff --check
```

Ajouter uniquement les fichiers pertinents :

```powershell
# Exemple : ajouter explicitement les fichiers concernés
git add README.md
git add INF1633/source/sensor_mg811.c
git add INF1633/source/sensor_mg811.h

# Vérifier le contenu préparé pour le commit
git diff --cached
```

Créer ensuite un commit descriptif :

```powershell
git commit -m "drivers: ajouter la lecture brute du MG-811"
```

Publier la branche :

```powershell
git push -u origin HEAD
```

**Bonnes pratiques :**
- Éviter `git add .` sans avoir préalablement examiné tous les fichiers.
- Ne pas versionner les fichiers temporaires, les sauvegardes locales ou les exécutables de compilation, sauf si cela est explicitement nécessaire.
- Conserver les fichiers de configuration MCUXpresso requis pour reproduire le projet.
- Vérifier le contenu du commit avant de pousser les changements.
- Utiliser des messages de commit qui décrivent clairement la fonctionnalité ou la correction apportée.

---

### 📚 Documentation technique

Pour les détails matériels et logiciels, consulter les documentations officielles correspondant aux composants réellement utilisés :

- Documentation NXP FRDM-KL27Z et MKL27Z64VLH4.
- Documentation du SDK MCUXpresso.
- Documentation du pilote ADC16 du SDK NXP.
- Fiche technique du capteur BMP280 (Bosch).
- Fiche technique du capteur MQ-135.
- Fiches techniques du contrôleur LCD HD44780 et de l'expandeur I²C PCF8574.

Les limites électriques, les caractéristiques de conversion et les procédures de calibration doivent toujours être validées à partir des fiches techniques correspondant aux références matérielles exactes.

---

### 🗺️ Diagrammes d'architecture et de flux (Mermaid)

#### 1. Architecture matérielle et bus de communication
```mermaid
flowchart LR
    subgraph FRDM["Carte NXP FRDM-KL27Z (MKL27Z64VLH4)"]
        ADC["ADC0_SE1 (A0 / PTE16)"]
        I2C["Bus I2C1 (D14 PTD6 SDA / D15 PTD7 SCL)"]
        GPIO_LED["GPIO PORTB (PTB18 Rouge / PTB19 Verte)"]
        GPIO_BTN["Boutons (SW1 PTA4 / SW3 PTC1)"]
        UART["Debug UART0 (115200 bauds)"]
    end

    CO2["Capteur CO2 (SEN0159 / MQ-135)"] -->|"Analogique (Pont diviseur <= 3.3V)"| ADC
    BMP["Capteur BMP280 (0x76)"] <-->|"3.3V I2C"| I2C
    LCD["Ecran LCD 16x2 PCF8574 (0x27/0x3F)"] <-->|"5V I2C"| I2C
    GPIO_LED --> LEDS["DEL Verte (Cycle) & DEL Rouge (Alerte)"]
    GPIO_BTN -->|"Selection page LCD"| FRDM
    UART --> PC["Terminal Serie PC"]
```

#### 2. Architecture logicielle modulaire
```mermaid
graph TD
    MAIN["main.c (Boucle non-bloquante 5 s)"]
    CFG["config.h (Seuils, calibration, warm-up)"]
    TIME["system_time.{h,c} (SysTick 1 ms & timers sans derive)"]
    
    ADC_DRV["sensor_mg811.{h,c} (Acquisition ADC)"]
    CONV["atom_conversion.{h,c} (Tension -> PPM)"]
    DEC["co2_decision.{h,c} (Hysteresis 1000 / 950 ppm)"]
    FMT["co2_formatter.{h,c} (Formatage texte)"]
    
    I2C_DRV["i2c_bus.{h,c} (Pilote I2C1)"]
    BMP_DRV["sensor_bmp280.{h,c} (Temp & Pression)"]
    LCD_DRV["lcd_i2c.{h,c} (Affichage 16x2)"]
    LED_DRV["led_driver.{h,c} (DEL Verte & Rouge)"]
    LOG["horodatage.{h,c} (Logs UART)"]

    MAIN --> CFG
    MAIN --> TIME
    MAIN --> ADC_DRV
    MAIN --> CONV
    MAIN --> DEC
    MAIN --> FMT
    MAIN --> BMP_DRV
    MAIN --> LCD_DRV
    MAIN --> LED_DRV
    MAIN --> LOG

    BMP_DRV --> I2C_DRV
    LCD_DRV --> I2C_DRV
    CONV --> CFG
    DEC --> CFG
```

#### 3. Machine à états du cycle système (5 secondes)
```mermaid
stateDiagram-v2
    [*] --> Initialisation
    Initialisation --> Prechauffage : Materiel pret
    
    state Prechauffage {
        [*] --> AttenteChauffe
        AttenteChauffe --> AttenteChauffe : Clignotement DEL Verte (250 ms)\n& Decompte UART/LCD
    }
    
    Prechauffage --> RegimeNominal : Temps ecoule (60 s)
    
    state RegimeNominal {
        [*] --> Attente5s
        Attente5s --> Acquisition : Echeance 5000 ms (SysTick)
        Acquisition --> Evaluation : Lecture ADC + BMP280\nCalcul PPM & Affichage
        
        Evaluation --> EtatNormal : CO2 < 950 ppm\net Temp <= 30 C
        Evaluation --> EtatAlerte : CO2 >= 1000 ppm\nou Temp > 30 C
        
        EtatNormal --> Attente5s : DEL Rouge OFF + Impulsion Verte
        EtatAlerte --> Attente5s : DEL Rouge ON + Impulsion Verte
    }
```
