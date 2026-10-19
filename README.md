# Passerelle de télémétrie industrielle — Zybo Z7-10

## 1. Objet

Développement d'une passerelle de télémétrie UDP sur carte Digilent
Zybo Z7-10 (SoC Xilinx Zynq-7010).

Le système repose sur une image Linux embarquée construite avec Yocto
Project. Un service C++17 assure la réception, la validation et le suivi
des trames transmises par des capteurs simulés sur un poste externe.

## 2. Plateforme et environnement

| Élément | Configuration |
|---|---|
| Carte cible | Digilent Zybo Z7-10 |
| SoC | Xilinx Zynq-7010 |
| Conception matérielle | Vivado, export XSA |
| Système | Linux embarqué, Yocto Scarthgap |
| Distribution | Poky |
| Machine Yocto | `zybo-z7-10-sdt` |
| Image | `telemetry-image` |
| Application | `telemetry-daemon` (C++17) |
| Gestion des services | systemd |
| Générateur de trafic | Python 3 |
| Transport | UDP / Ethernet, port 5000 |

La liaison Ethernet utilisée pour les essais est directe :
`192.168.50.1/24` sur le PC Windows et `192.168.50.2/24`
sur la Zybo. L'accès à la console Linux s'effectue par UART.

## 3. Organisation du dépôt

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

La recette `telemetry-image.bb` étend `core-image-minimal` et installe
le paquet `telemetry-daemon`. La recette applicative compile `main.cpp`
avec la chaîne de compilation Yocto et installe le binaire dans
`/usr/bin/telemetry-daemon`.
<img width="803" height="739" alt="image" src="https://github.com/user-attachments/assets/b6f0f7ad-a1bb-4f22-8c68-6dcb18f6898e" />


## 4. Construction Yocto

### 4.1. Configuration

Environnement de développement : Poky Scarthgap, couches ARM et Xilinx,
et couche personnalisée `meta-telemetry`.

La configuration de compilation utilise :

```text
MACHINE = "zybo-z7-10-sdt"
DISTRO ?= "poky"
```

La couche `meta-telemetry` déclare une compatibilité avec Scarthgap
dans `conf/layer.conf`.

### 4.2. Compilation

Pour la copilation , voici les étapes 
Initialiser l'environnement sur le poste Ubuntu :

```bash
source ~/poky/oe-init-build-env ~/build
```

Vérifier la présence des couches :

```bash
bitbake-layers show-layers
```

Construire l'image :

```bash
bitbake telemetry-image
```

La construction nécessite les couches Poky, ARM et Xilinx configurées
pour la cible, ainsi que les éléments matériels issus de Vivado.
Le dépôt `meta-telemetry` ne contient pas l'ensemble de ces dépendances.

## 5. Application de télémétrie

### 5.1. Protocole

Les données sont transportées dans des datagrammes UDP de 29 octets.
L'encodage utilise l'ordre réseau (big-endian).

| Champ | Taille |
|---|---:|
| Identifiant du capteur | 1 octet |
| Numéro de séquence | 4 octets |
| Horodatage (µs) | 8 octets |
| Température | 4 octets |
| Vitesse | 4 octets |
| Accélération | 4 octets |
| CRC32 | 4 octets |

Le CRC32 couvre les 25 premiers octets de la trame.

### 5.2. Traitement

Le démon utilise un socket UDP non bloquant et `epoll` pour la
réception des événements réseau.

Les traitements comprennent :
- le contrôle de la taille et du CRC32 ;
- l'extraction des mesures ;
- le suivi des séquences par identifiant de capteur ;
- le comptage des trames reçues, perdues et invalides ;
- la journalisation des résultats.

Le code source de référence est `main.cpp`.

### 5.3. Service systemd

Le service est installé et activé par la recette Yocto. Il utilise
`DynamicUser=yes`, `NoNewPrivileges=true`, `ProtectSystem=strict`,
`ProtectHome=true` et `PrivateTmp=true`. Le redémarrage sur échec est
configuré avec `Restart=on-failure`.

Sur la Zybo :

```bash
systemctl status telemetry-daemon --no-pager
```

```bash
journalctl -u telemetry-daemon --no-pager -n 20
```

```bash
systemctl restart telemetry-daemon
```

Le redémarrage réinitialise les compteurs applicatifs.

## 6. Mise en service et essais

### 6.1. Réseau

Après le démarrage de la Zybo, configurer l'adresse IPv4 de l'interface
`end0` si elle n'est pas déjà présente :

```bash
ip addr add 192.168.50.2/24 dev end0
```

La configuration IP utilisée lors des essais n'est pas persistante.

### 6.2. Simulateur

Le script `tests/simulator.py` utilise la bibliothèque standard Python 3.
Il simule plusieurs capteurs avec des séquences indépendantes.

Afficher les paramètres :

```bash
python3 tests/simulator.py --help
```

Exemple de test : 10 capteurs, 100 Hz par capteur, 30 secondes.

```bash
python3 tests/simulator.py --adresse 192.168.50.2 --scenario normal --capteurs 10 --frequence 100 --duree 30
```

Scénarios disponibles :
- `normal` : trames valides ;
- `crc-invalide` : corruption volontaire du CRC32 ;
- `perte` : saut de numéro de séquence.

## 7. Résultats expérimentaux

### 7.1. Essai de 30 secondes — 10 capteurs

| Indicateur | Mesure |
|---|---:|
| Fréquence demandée | 100 Hz/capteur |
| Débit total visé | 1 000 trames/s |
| Trames émises | 29 550 |
| Débit moyen émis | 985 trames/s |
| Débit atteint | 98,5 % de la cible |
| UDP `InDatagrams`, avant | 115 706 |
| UDP `InDatagrams`, après | 145 256 |
| Variation `InDatagrams` | 29 550 |
| UDP `InErrors` | 0 |
| UDP `RcvbufErrors` | 0 |
| RAM après essai (`VmRSS`) | 2 288 Ko |
| CPU après essai | 0 % |

Les dix identifiants de capteurs apparaissent dans les journaux.
Les dernières lignes conservées indiquent `Perdues=0` et
`Invalides=0`.

La variation du compteur UDP correspond au nombre de datagrammes
émis pendant l'essai. `InDatagrams` reste un compteur global du
noyau : il ne constitue pas une mesure directe du nombre de trames
validées par l'application.

### 7.2. Essai prolongé — 120 secondes

Avec dix capteurs à 100 Hz demandés par capteur :
- 115 710 trames émises ;
- débit moyen émis de 964,2 trames/s ;
- aucune erreur ni aucun débordement UDP signalé.

### 7.3. Limites de mesure

La journalisation par trame entraîne une limitation des messages
conservés par `systemd-journald` à haut débit. Le dernier compteur
`Recues` visible ne correspond donc pas nécessairement au total
final traité par l'application.

Les mesures CPU et RAM ont été effectuées après les essais, au repos.
La consommation de ressources pendant la charge reste à qualifier.

## 8. Diagnostic

Dernières trames journalisées :

```bash
journalctl -u telemetry-daemon --no-pager | grep 'Capteur=' | tail -n 15
```

Statistiques UDP du noyau :

```bash
cat /proc/net/snmp | grep '^Udp:'
```

Utilisation CPU instantanée :

```bash
top -b -n 1 | grep '[t]elemetry-daemon'
```

Mémoire résidente :

```bash
grep VmRSS /proc/$(pidof telemetry-daemon)/status
```

## 9. Licence

Le dépôt contient `COPYING.MIT`. La recette de l'image déclare
`LICENSE = "MIT"` et celle du démon `LICENSE = "CLOSED"`.
