#!/usr/bin/env python3

import argparse
import socket
import struct
import time
import zlib


# Construire une trame binaire de 29 octets
def construire_trame(identifiant_capteur, numero_sequence,
                     temperature, vitesse, acceleration):
    horodatage_us = time.time_ns() // 1000

    # Encodage en ordre reseau : gros-boutiste
    donnees = struct.pack(
        "!BIQfff",
        identifiant_capteur,
        numero_sequence,
        horodatage_us,
        temperature,
        vitesse,
        acceleration
    )

    # Calculer le CRC32 sur les 25 octets de donnees
    somme_controle = zlib.crc32(donnees) & 0xFFFFFFFF

    return donnees + struct.pack("!I", somme_controle)


def programme_principal():
    analyseur = argparse.ArgumentParser(
        description="Simulateur de telemetrie industrielle pour Zybo Z7-10"
    )

    analyseur.add_argument(
        "--adresse", "--host",
        dest="adresse",
        default="127.0.0.1",
        help="Adresse IP de la passerelle Zybo"
    )

    analyseur.add_argument(
        "--port",
        type=int,
        default=5000,
        help="Port UDP de destination"
    )

    analyseur.add_argument(
        "--scenario",
        choices=["normal", "crc-invalide", "perte", "bad-crc", "loss"],
        default="normal",
        help="Scenario : normal, crc-invalide ou perte"
    )

    analyseur.add_argument(
        "--capteurs",
        type=int,
        default=1,
        help="Nombre de capteurs simules (1 a 255)"
    )

    analyseur.add_argument(
        "--frequence", "--rate",
        dest="frequence",
        type=float,
        default=5.0,
        help="Frequence d'envoi par capteur, en trames/s"
    )

    analyseur.add_argument(
        "--duree", "--duration",
        dest="duree",
        type=float,
        default=None,
        help="Duree du test en secondes"
    )

    arguments = analyseur.parse_args()

    if arguments.frequence <= 0:
        analyseur.error("La frequence doit etre superieure a zero")

    if arguments.duree is not None and arguments.duree <= 0:
        analyseur.error("La duree doit etre superieure a zero")

    if not 1 <= arguments.capteurs <= 255:
        analyseur.error("Le nombre de capteurs doit etre compris entre 1 et 255")

    scenario = {
        "bad-crc": "crc-invalide",
        "loss": "perte"
    }.get(arguments.scenario, arguments.scenario)

    intervalle = 1.0 / arguments.frequence
    sequences = [1] * arguments.capteurs

    # Sans duree, effectuer un court test de trois cycles
    nombre_cycles = (
        2 if scenario == "perte" else 3
    ) if arguments.duree is None else None

    print("===== SIMULATION DE TELEMETRIE =====")
    print(f"Adresse de destination : {arguments.adresse}")
    print(f"Port UDP : {arguments.port}")
    print(f"Scenario : {scenario}")
    print(f"Nombre de capteurs : {arguments.capteurs}")
    print(f"Frequence par capteur : {arguments.frequence:g} Hz")
    print(
        f"Frequence totale visee : "
        f"{arguments.capteurs * arguments.frequence:g} trames/s"
    )
    print(
        f"Duree prevue : "
        f"{arguments.duree if arguments.duree is not None else 'test court'}"
    )
    print()

    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as connexion:
        total_envoye = 0
        cycles_effectues = 0
        debut = time.monotonic()
        prochain_envoi = debut

        while True:
            maintenant = time.monotonic()

            if arguments.duree is not None:
                if maintenant - debut >= arguments.duree:
                    break
            elif cycles_effectues >= nombre_cycles:
                break

            for indice_capteur in range(arguments.capteurs):
                identifiant_capteur = indice_capteur + 1
                numero_sequence = sequences[indice_capteur]

                # Simuler une interruption dans les numeros de sequence
                if scenario == "perte":
                    if arguments.duree is None:
                        if cycles_effectues == 1:
                            numero_sequence = 3
                    elif numero_sequence % 100 == 0:
                        numero_sequence += 1

                trame = construire_trame(
                    identifiant_capteur=identifiant_capteur,
                    numero_sequence=numero_sequence,
                    temperature=35.2 + indice_capteur * 0.1,
                    vitesse=120.5 + indice_capteur,
                    acceleration=-0.1
                )

                if scenario == "crc-invalide":
                    trame = trame[:-1] + bytes([trame[-1] ^ 0xFF])

                connexion.sendto(
                    trame,
                    (arguments.adresse, arguments.port)
                )

                total_envoye += 1
                sequences[indice_capteur] = numero_sequence + 1

                if arguments.duree is None or total_envoye % 10000 == 0:
                    print(
                        f"Capteur : {identifiant_capteur} | "
                        f"Sequence : {numero_sequence} | "
                        f"Total des trames envoyees : {total_envoye}"
                    )

            cycles_effectues += 1

            prochain_envoi += intervalle
            attente = prochain_envoi - time.monotonic()

            if attente > 0:
                time.sleep(attente)
            elif time.monotonic() - prochain_envoi > intervalle:
                prochain_envoi = time.monotonic()

        duree_reelle = time.monotonic() - debut
        debit_moyen = total_envoye / duree_reelle

        print()
        print("===== BILAN DU TEST DE TELEMETRIE =====")
        print(f"Nombre de capteurs : {arguments.capteurs}")
        print(f"Frequence par capteur : {arguments.frequence:g} Hz")
        print(f"Trames envoyees : {total_envoye}")
        print(f"Duree reelle : {duree_reelle:.2f} secondes")
        print(f"Debit moyen total : {debit_moyen:.1f} trames/s")
        print("===== FIN DU TEST =====")


if __name__ == "__main__":
    programme_principal()
