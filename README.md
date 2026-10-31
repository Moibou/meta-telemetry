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


*Figure 1 — Configuration du Processing System Zynq-7010 sous Vivado.*

### Capture 2 — Validation et export matériel

**[EMPLACEMENT CAPTURE — Validation du design ou export XSA]**

*Figure 2 — Validation de la configuration matérielle et préparation de l'export XSA.*

## 4. Construction du Linux embarqué — Yocto Project

Le système Linux destiné à la Zybo Z7-10 a été construit avec **Yocto Project, branche Scarthgap**.

L'environnement de construction s'appuie sur Poky et les couches nécessaires au support du processeur ARM et de la plateforme Xilinx.

Une couche personnalisée, `meta-telemetry`, regroupe les recettes spécifiques à l'application.

L'image Linux produite est nommée `telemetry-image`.

### Capture 3 — Configuration de l'environnement Yocto

**[EMPLACEMENT CAPTURE — Configuration des couches Yocto / bblayers.conf]**

*Figure 3 — Environnement de construction et couches utilisées pour la Zybo Z7-10.*

### Capture 4 — Construction de l'image avec BitBake

Commande utilisée :

```bash
bitbake telemetry-image
```

**[EMPLACEMENT CAPTURE — Compilation BitBake terminée]**

*Figure 4 — Construction de l'image Linux personnalisée avec BitBake.*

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

Le fichier `layer.conf` déclare la couche auprès de BitBake et précise sa compatibilité avec Scarthgap.

La recette `telemetry-daemon_1.0.bb` assure l'intégration de l'application et de son unité systemd dans l'image Linux.

## 6. Démarrage du système sur la Zybo Z7-10

L'image Linux construite est déployée sur une carte SD utilisée pour démarrer la Zybo.

La console série UART permet de suivre le démarrage du système, d'accéder au terminal Linux et de vérifier les interfaces réseau et les services.

### Capture 5 — Démarrage Linux

**[EMPLACEMENT CAPTURE — Console UART après démarrage de Linux]**

*Figure 5 — Démarrage de Linux embarqué sur la Zybo Z7-10.*

### Capture 6 — Interface Ethernet

**[EMPLACEMENT CAPTURE — Interface end0 et adresse IPv4 de la Zybo]**

*Figure 6 — Configuration réseau de la carte utilisée pour les essais UDP.*

## 7. Développement de l'application C++17

L'application `telemetry-daemon` assure la réception et le traitement des trames de télémétrie.

Elle utilise un socket UDP non bloquant et l'interface Linux **epoll** pour attendre les événements réseau sans effectuer de boucle d'interrogation active.

### 7.1. Format des trames

Le protocole applicatif repose sur une trame binaire de **29 octets**.

| Champ | Taille |
|---|---:|
| Identifiant du capteur | 1 octet |
| Numéro de séquence | 4 octets |
| Horodatage | 8 octets |
| Température | 4 octets |
| Vitesse | 4 octets |
| Accélération | 4 octets |
| CRC32 | 4 octets |
| **Total** | **29 octets** |

Les champs numériques sont encodés en ordre réseau (*big-endian*). Les trois mesures sont représentées en virgule flottante IEEE 754 simple précision.

Le CRC32 couvre les 25 premiers octets de la trame.

### 7.2. Traitement des datagrammes

Le démon effectue les opérations suivantes :

1. Vérification de la longueur exacte du datagramme.
2. Calcul et comparaison du CRC32.
3. Extraction de l'identifiant du capteur, de la séquence, de l'horodatage et des mesures.
4. Comparaison de la séquence reçue avec la dernière séquence acceptée pour le capteur concerné.
5. Mise à jour des compteurs de trames reçues, perdues et invalides.
6. Écriture des résultats dans le journal du service.

Le suivi des séquences est indépendant pour chaque identifiant de capteur.

### 7.3. Intégration systemd

L'application est installée comme service Linux sous le nom `telemetry-daemon`.

L'unité systemd permet son lancement au démarrage, son redémarrage en cas d'échec et l'application de restrictions de privilèges.

### Capture 7 — État du service

**[EMPLACEMENT CAPTURE — systemctl status telemetry-daemon]**

*Figure 7 — Service de télémétrie exécuté sur la Zybo Z7-10.*

### Capture 8 — Réception des mesures

**[EMPLACEMENT CAPTURE — Journaux du démon affichant les trames reçues]**

*Figure 8 — Décodage et journalisation des mesures UDP.*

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

### Capture 9 — Simulateur Python

**[EMPLACEMENT CAPTURE — Exécution du simulateur sous Windows]**

*Figure 9 — Génération et émission des trames UDP par le simulateur.*

## 9. Validation expérimentale

Les essais ont été réalisés sur la Zybo Z7-10 avec le système Linux et le démon intégrés dans l'image Yocto.

### 9.1. Essais fonctionnels

Les scénarios du simulateur permettent d'exercer les mécanismes de validation du protocole : contrôle CRC32, vérification des séquences et comptage des trames invalides ou manquantes.

### Capture 10 — Contrôle CRC32

**[EMPLACEMENT CAPTURE — Rejet d'une trame avec CRC32 invalide]**

*Figure 10 — Détection d'une erreur d'intégrité.*

### Capture 11 — Détection des pertes

**[EMPLACEMENT CAPTURE — Compteur de trames perdues]**

*Figure 11 — Suivi des pertes de séquence par capteur.*

### 9.2. Essai avec dix capteurs simulés

Un essai a été réalisé avec dix capteurs virtuels, configurés à 100 Hz chacun, pendant 30 secondes.

| Paramètre | Valeur |
|---|---:|
| Nombre de capteurs | 10 |
| Fréquence par capteur | 100 Hz |
| Durée | 30 s |
| Trames émises | 29 550 |
| Débit moyen effectif | 985 trames/s |

Pendant cet essai, le compteur réseau Linux `InDatagrams` a augmenté de **29 550 datagrammes**.

Cette observation confirme la réception des datagrammes par la pile UDP de Linux pendant l'essai. Elle ne constitue pas, à elle seule, une mesure du nombre de trames validées par le démon.

### Capture 12 — Essai de charge

**[EMPLACEMENT CAPTURE — Simulateur configuré avec 10 capteurs à 100 Hz]**

*Figure 12 — Essai de réception UDP avec dix capteurs simulés.*

### Capture 13 — Compteurs réseau

**[EMPLACEMENT CAPTURE — Compteur UDP InDatagrams avant/après l'essai]**

*Figure 13 — Relevé des datagrammes reçus par la pile réseau Linux.*

### 9.3. Ressources système

Les observations ponctuelles effectuées après l'essai ont donné les valeurs suivantes :

| Indicateur | Valeur observée |
|---|---:|
| Mémoire résidente du démon | 2 288 Ko |
| Utilisation CPU à l'instant du relevé | 0 % |

Ces relevés ne représentent pas des valeurs maximales mesurées pendant la charge.

### Capture 14 — CPU et mémoire

**[EMPLACEMENT CAPTURE — Relevé des ressources du service]**

*Figure 14 — Observation de la consommation CPU et mémoire après l'essai.*

## 10. Bilan technique

La réalisation a permis de mettre en œuvre une chaîne complète de développement sur Zynq-7010 : configuration matérielle sous Vivado, construction d'un Linux embarqué avec Yocto, intégration d'une application C++17 et validation des communications UDP sur la carte cible.

Le démon intègre les contrôles de longueur et de CRC32, le décodage des mesures et le suivi des séquences par capteur.

Les essais réalisés comprennent une simulation avec dix capteurs virtuels et des observations des compteurs réseau et des ressources système. Les résultats sont présentés avec leurs conditions de mesure afin de distinguer les observations expérimentales des performances non caractérisées.

Le dépôt contient les fichiers de la couche Yocto, le code source de l'application et le simulateur utilisés pour cette réalisation.
