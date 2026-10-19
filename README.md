# Industrial Embedded Linux Telemetry Daemon (Zybo Z7-10)

## 📌 Aperçu du Projet
Ce projet met en œuvre le cycle de développement complet d'un système Linux embarqué industriel (« Full-Stack »), de la configuration matérielle du SoC FPGA jusqu'à l'application utilisateur haute performance en C++17. L'objectif est de simuler et de superviser une centrale de télémétrie multi-capteurs en temps réel sur une cible matérielle contrainte.

---

## 🛠️ Stack Technique & Compétences Clés
* **Matériel (SoC) :** Xilinx / AMD Zynq-7000 (Carte Zybo Z7-10).
* **Build System & OS :** Yocto Project (Version 5.0 - *Scarthgap*), distribution Poky.
* **Device Tree :** Flux moderne **System Device Tree (SDT)**.
* **Application :** C++17 (Daemon réseau UDP, parsing, gestion de flux).
* **Système & Outils :** Linux Embarqué, `systemd`, `journalctl`, Bash / Shell scripting.

---

## 🏗️ Architecture du Dépôt (`meta-telemetry`)
L'ensemble du projet est encapsulé dans une couche Yocto personnalisée et modulaire :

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
