# Passerelle de télémétrie industrielle sur Zybo Z7-10

**Conception matérielle sous Vivado | Linux embarqué Yocto | C++17 | UDP | Python**

## 1. Présentation

Ce projet consiste à développer et déployer une passerelle de télémétrie sur une carte **Digilent Zybo Z7-10**, équipée d'un SoC Xilinx Zynq-7010.

Le système reçoit des mesures émises par plusieurs capteurs simulés sur un PC. Ces mesures sont transportées par UDP sur une liaison Ethernet, puis traitées par une application C++17 exécutée sous Linux embarqué.

La réalisation couvre la chaîne de développement, depuis la configuration du Processing System sous Vivado jusqu'à l'intégration du logiciel dans une image Linux construite avec Yocto Project, puis sa validation sur la carte.

### Environnement technique

| Composant | Technologie |
|---|---|
| Carte cible | Digilent Zybo Z7-10 |
| SoC | Xilinx Zynq-7010 |
| Conception matérielle | AMD Vivado |
| Distribution Linux | Yocto Project — Scarthgap |
| Construction de l'image | BitBake |
| Application embarquée | C++17 |
| Interface réseau | Ethernet / UDP |
| Gestion du service | systemd |
| Simulateur de capteurs | Python |
| Console de diagnostic | UART |

## 2. Architecture générale

L'architecture repose sur deux équipements reliés directement par Ethernet.

Le PC Windows exécute un simulateur Python qui génère les mesures de plusieurs capteurs virtuels. La Zybo Z7-10 reçoit les datagrammes UDP, vérifie leur intégrité et assure le suivi des séquences pour chaque capteur.

**Chaîne de traitement :**

```text
PC Windows
  Simulateur Python
  Capteurs virtuels
        |
        | Trames UDP — port 5000
        | Ethernet
        v
Zybo Z7-10 — Zynq-7010
  Linux embarqué Yocto
        |
        v
  telemetry-daemon (C++17)
        |
        +-- Vérification de la taille
        +-- Contrôle CRC32
        +-- Décodage des mesures
        +-- Suivi des séquences
        +-- Comptage des pertes
        +-- Journalisation systemd
```

### Configuration réseau utilisée pour les essais

| Équipement | Adresse IPv4 |
|---|---|
| PC Windows | `192.168.50.1/24` |
| Zybo Z7-10 | `192.168.50.2/24` |
| Port UDP | `5000` |

## 3. Conception matérielle — Vivado

La conception matérielle repose sur le bloc ZYNQ7 Processing System du SoC Zynq-7010, configuré sous Vivado pour la carte Zybo Z7-10.
Le Block Design présenté ci-dessous montre les interfaces externes DDR et FIXED_IO du Processing System. Les périphériques utilisés par Linux embarqué, notamment l'Ethernet et l'UART, sont configurés dans les paramètres internes du bloc Zynq.
À l'issue de la configuration matérielle, le design est exporté au format XSA pour son intégration dans l'environnement de développement Linux embarqué.


<img width="800" height="260" alt="lin1" src="https://github.com/user-attachments/assets/5a52e7bd-3f8e-4a71-b22e-a0e645c67be9" />

## 4. Construction du Linux embarqué — Yocto Project

Le système Linux destiné à la Zybo Z7-10 a été construit avec Yocto Project, branche Scarthgap.

L'environnement de construction s'appuie sur Poky et les couches nécessaires au support du processeur ARM et de la plateforme Xilinx.

Une couche personnalisée, meta-telemetry, regroupe les recettes spécifiques à l'application.

L'image Linux produite est nommée telemetry-image.


<img width="627" height="413" alt="lin3" src="https://github.com/user-attachments/assets/7e6f5e29-d1ad-4574-a7ec-f5b997f48ff8" />


*Figure 3 — Environnement de construction et couches utilisées pour la Zybo Z7-10.*

La figure 3 présente le fichier de configuration `bblayers.conf` utilisé pour construire le système Linux embarqué. Il référence les couches de base de Poky, les couches de support de l'architecture ARM et de la plateforme Xilinx, ainsi que la couche personnalisée `meta-telemetry`. Cette dernière contient les recettes nécessaires à l'intégration de l'application de télémétrie dans l'image Linux. Cette configuration permet à BitBake de prendre en compte l'ensemble des composants logiciels nécessaires à la construction du système destiné à la Zybo Z7-10.







<img width="1157" height="214" alt="Capture d’écran du 2026-10-31 21-57-50" src="https://github.com/user-attachments/assets/10960a78-cbe1-4826-8db9-e93aabdc0a58" />


*Figure 4 — Résultat de la construction Yocto : fichiers de l'image telemetry-image générés pour la Zybo Z7-10.*

La figure 4 présente les fichiers générés à l'issue de la construction de l'image `telemetry-image` avec Yocto Project. Le répertoire de déploiement contient notamment l'image du système de fichiers, les archives associées et une image destinée à la carte SD (`.wic.qemu-sd`). La présence de ces fichiers confirme que les artefacts nécessaires au déploiement du système Linux embarqué ont été produits pour la cible Zybo Z7-10.

## 5. Organisation de la couche `meta-telemetry`

La couche Yocto développée pour le projet contient la recette de l'image Linux, la recette du démon de télémétrie, le code source C++ et l'unité systemd.

```text
meta-telemetry/
├── conf/
│   └── layer.conf
├── recipes-bsp/
│   └── device-tree/
├── recipes-core/
│   ├── images/
│   │   └── telemetry-image.bb
│   └── systemd/
├── recipes-telemetry/
│   └── telemetry-daemon/
│       ├── telemetry-daemon_1.0.bb
│       └── files/
│           ├── main.cpp
│           └── telemetry-daemon.service
└── tests/
    └── simulator.py
```

Le fichier layer.conf déclare la couche auprès de BitBake et précise sa compatibilité avec Scarthgap.

La recette telemetry-daemon_1.0.bb assure l'intégration de l'application et de son unité systemd dans l'image Linux.


## 6. Démarrage du système sur la Zybo Z7-10

L'image Linux construite est déployée sur une carte SD utilisée pour démarrer la Zybo.

La console série UART permet de suivre le démarrage du système, d'accéder au terminal Linux et de vérifier les interfaces réseau et les services.



<img width="943" height="316" alt="image" src="https://github.com/user-attachments/assets/7729a12c-76f0-4ba1-91c6-456417a788b3" />


*Figure 5 — Démarrage de Linux embarqué sur la Zybo Z7-10.*

Cette figure confirme le démarrage du système Linux embarqué sur la Zybo Z7-10 et l'accès à la console série UART. La commande `uname -a` identifie le noyau Linux 6.18.10-xilinx exécuté sur l'architecture ARM 32 bits (`armv7l`). Le fichier `/etc/os-release` confirme l'utilisation de la distribution Poky 5.0.21, issue de Yocto Project dans sa branche Scarthgap. Ces informations permettent de vérifier que le système déployé correspond à l'environnement logiciel prévu pour le projet.


<img width="651" height="154" alt="image" src="https://github.com/user-attachments/assets/6e53b98c-63c9-4d48-bd2c-89dccd688bee" />


*Figure 6 — Configuration réseau de la carte utilisée pour les essais UDP.*

La figure 6 présente la configuration de l'interface Ethernet `end0` de la Zybo Z7-10. L'interface est active (`UP`, `LOWER_UP`) et possède l'adresse IPv4 `192.168.50.2/24`. Cette configuration permet la communication avec le PC utilisé pour les essais, configuré à l'adresse `192.168.50.1/24` sur le même sous-réseau. Elle constitue la liaison réseau utilisée pour transmettre les trames UDP du simulateur Python vers le service `telemetry-daemon`.
### 7.3. Intégration systemd

L'application est installée comme service Linux sous le nom `telemetry-daemon`.

L'unité systemd permet son lancement au démarrage, son redémarrage en cas d'échec et l'application de restrictions de privilèges.

## 7. État du service 

<img width="792" height="211" alt="image" src="https://github.com/user-attachments/assets/71a7abd7-ecfc-4cca-85d6-f30dc477e461" />


*Figure 7 — Service de télémétrie exécuté sur la Zybo Z7-10.*

 Réception des mesures :

<img width="1448" height="264" alt="image" src="https://github.com/user-attachments/assets/968e902f-fb4d-419f-936c-aa2f0e8fded5" />


*Figure 8 — Réception et décodage des trames UDP par telemetry-daemon sur la Zybo Z7-10 : 40 trames reçues, aucune perte et aucune trame invalide..*

Les journaux du service telemetry-daemon confirment la réception et le décodage des trames UDP transmises par le simulateur Python. Lors de cet essai, deux capteurs simulés ont envoyé 40 trames au total, toutes reçues et traitées par la Zybo Z7-10. Les mesures de température, de vitesse et d'accélération sont correctement extraites des messages binaires. Les compteurs Perdues=0 et Invalides=0 confirment qu'aucune perte de séquence ni aucune trame invalide n'a été détectée pendant cet essai.

## 8. Simulateur Python

Un simulateur de capteurs a été développé en Python pour produire les trames utilisées lors des essais.

Il s'exécute sur le PC Windows et permet de régler le nombre de capteurs, la fréquence d'émission et la durée de simulation.

Trois scénarios de test sont prévus :

| Scénario | Objectif |
|---|---|
| Normal | Vérifier la réception de trames valides |
| CRC invalide | Vérifier le rejet des trames corrompues |
| Perte | Vérifier la détection des interruptions de séquence |

Le simulateur permet de reproduire les conditions d'émission sans utiliser de capteurs physiques.

Simulateur Python :

<img width="364" height="280" alt="image" src="https://github.com/user-attachments/assets/c2c848f6-aab3-4ab9-8b68-444e7d24b248" />


figure 9 — Exécution du simulateur Python sous Windows : scénario normal, 2 capteurs à 2 Hz, 40 trames UDP envoyées vers la Zybo Z7-10.


## 9. Validation expérimentale

Les essais ont été réalisés sur la Zybo Z7-10 avec le système Linux et le démon intégrés dans l'image Yocto.

### 9.1. Essais fonctionnels

Les scénarios du simulateur permettent d'exercer les mécanismes de validation du protocole : contrôle CRC32, vérification des séquences et comptage des trames invalides ou manquantes.



<img width="726" height="316" alt="image" src="https://github.com/user-attachments/assets/d09b1728-ba88-4ea0-abad-05039cc1387a" />


*Figure 10 — Détection d'une erreur d'intégrité.*

Le scénario crc-invalide du simulateur Python permet de vérifier le mécanisme de contrôle d'intégrité des trames UDP. Lors de ce test, des trames contenant un CRC32 incorrect ont été envoyées à la Zybo Z7-10. Le service telemetry-daemon a détecté ces erreurs et rejeté les trames concernées, comme le montrent les messages « Trame rejetee : CRC32 incorrect » dans les journaux systemd. Ce résultat confirme le bon fonctionnement de la vérification du CRC32 avant le traitement des mesures.

### Capture 11 — Détection des pertes

<img width="1437" height="242" alt="image" src="https://github.com/user-attachments/assets/d26359d2-26d2-447a-b74c-fdac255dde85" />


*Figure 11 — Suivi des pertes de séquence par capteur.*

Le scénario `perte` du simulateur Python permet de vérifier le suivi des numéros de séquence pour chaque capteur. Lors de cet essai, le simulateur a volontairement sauté la séquence 2 pour les deux capteurs. Le service `telemetry-daemon` a détecté ces interruptions et incrémenté le compteur `Perdues` jusqu'à 2. Les quatre trames transmises ont été reçues et décodées correctement, sans erreur d'intégrité (`Invalides=0`). Ce résultat confirme le bon fonctionnement du mécanisme de détection des trames manquantes.

### 9.2. Essai avec dix capteurs simulés

Un essai a été réalisé avec dix capteurs virtuels, configurés à 100 Hz chacun, pendant 30 secondes.

| Paramètre | Valeur |
|---|---:|
| Nombre de capteurs | 10 |
| Fréquence par capteur | 100 Hz |
| Durée | 30 s |
| Trames émises | 29 360 |
| Débit moyen effectif | 978,7 trames/s |

Un essai de charge a été réalisé avec dix capteurs virtuels émettant chacun à une fréquence cible de 100 Hz pendant 30 secondes. Le simulateur Python a envoyé 29 360 trames UDP, soit un débit moyen effectif de 978,7 trames/s. Ces résultats montrent que le simulateur a généré un trafic proche de 1 000 trames par seconde à destination de la Zybo Z7-10. La réception par la pile réseau Linux sera examinée séparément à partir des compteurs UDP.
### Essai de charge

<img width="340" height="121" alt="bba" src="https://github.com/user-attachments/assets/6df12ac7-d0e6-4394-bf4d-9b369b43266f" />


*Figure 12 — Essai de réception UDP avec dix capteurs simulés.*

Un nouvel essai de charge a été réalisé avec dix capteurs virtuels émettant chacun à une fréquence cible de 100 Hz pendant 30 secondes. Le simulateur Python a envoyé 29 360 trames UDP, soit un débit moyen effectif de 978,7 trames/s. Ces résultats sont proches de ceux de l'essai initial et illustrent le débit d'émission obtenu dans cette configuration.
### Compteurs réseau

<img width="958" height="152" alt="image" src="https://github.com/user-attachments/assets/f7156bbb-cd9b-46cb-a3b7-812f06c51535" />


*Figure 13 — Relevé des datagrammes reçus par la pile réseau Linux.*
Un essai complémentaire a été réalisé pour vérifier la réception des datagrammes UDP par la pile réseau Linux de la Zybo Z7-10. Le simulateur Python a envoyé 20 trames UDP à partir de deux capteurs virtuels. Le compteur `InDatagrams`, consulté dans `/proc/net/snmp`, est passé de 29 484 à 29 504, soit une augmentation de 20 datagrammes. Le compteur `InErrors` est resté à zéro. Cette observation confirme la réception des 20 datagrammes par la pile UDP Linux pendant cet essai. Elle ne constitue pas, à elle seule, une mesure du nombre de trames validées par le démon.

### 9.3. Ressources système

Les observations ponctuelles effectuées après l'essai ont donné les valeurs suivantes :

| Indicateur | Valeur observée |
|---|---:|
| Mémoire résidente du démon | 2 288 Ko |
| Utilisation CPU à l'instant du relevé | 0 % |

Ces relevés ne représentent pas des valeurs maximales mesurées pendant la charge.

### CPU et mémoire

<img width="653" height="133" alt="image" src="https://github.com/user-attachments/assets/8fee9bd0-df55-4bdb-8757-892a5e62b13e" />

*Figure 14 — Observation de la consommation CPU et mémoire après l'essai.*

Un relevé ponctuel des ressources système a été effectué sur la Zybo Z7-10 à l'aide de la commande `top`. Le processus `telemetry-daemon` présentait une utilisation CPU de 0 % et une taille de mémoire virtuelle (VSZ) de 3 520 Ko au moment de l'observation. Ces valeurs correspondent à un instant précis et ne représentent pas les consommations maximales du service pendant l'essai de charge.

## 10. Bilan technique

La réalisation a permis de mettre en œuvre une chaîne complète de développement sur Zynq-7010 : configuration matérielle sous Vivado, construction d'un Linux embarqué avec Yocto, intégration d'une application C++17 et validation des communications UDP sur la carte cible.

Le démon intègre les contrôles de longueur et de CRC32, le décodage des mesures et le suivi des séquences par capteur.

Les essais réalisés comprennent une simulation avec dix capteurs virtuels et des observations des compteurs réseau et des ressources système. Les résultats sont présentés avec leurs conditions de mesure afin de distinguer les observations expérimentales des performances non caractérisées.

Le dépôt contient les fichiers de la couche Yocto, le code source de l'application et le simulateur utilisés pour cette réalisation.
