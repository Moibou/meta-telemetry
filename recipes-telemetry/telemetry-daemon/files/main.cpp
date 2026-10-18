#include <array>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

// Format de la trame : ID(1) + sequence(4) + temps(8)
// + trois mesures float(12) + CRC32(4) = 29 octets
constexpr std::size_t FRAME_SIZE = 29;
constexpr std::size_t DATA_SIZE = 25;

// Lire un entier 32 bits en ordre réseau (big-endian)
std::uint32_t read_u32(const std::uint8_t* p)
{
    return (std::uint32_t(p[0]) << 24) |
           (std::uint32_t(p[1]) << 16) |
           (std::uint32_t(p[2]) << 8) |
            std::uint32_t(p[3]);
}

// Lire un entier 64 bits en ordre réseau
std::uint64_t read_u64(const std::uint8_t* p)
{
    return (std::uint64_t(read_u32(p)) << 32) |
            read_u32(p + 4);
}

// Calculer le CRC32 standard sur les 25 premiers octets
std::uint32_t crc32(const std::uint8_t* data, std::size_t size)
{
    std::uint32_t crc = 0xFFFFFFFFu;

    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];

        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^
                  ((crc & 1u) ? 0xEDB88320u : 0u);
        }
    }

    return crc ^ 0xFFFFFFFFu;
}

// Décoder un flottant IEEE 754 transmis en big-endian
float read_float(const std::uint8_t* p)
{
    std::uint32_t bits = read_u32(p);
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

int main()
{
    // 1. Créer un socket UDP non bloquant
    int udp_fd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);

    if (udp_fd == -1) {
        std::cerr << "Erreur : creation socket UDP\n";
        return 1;
    }

    // 2. Écouter sur toutes les interfaces, port UDP 5000
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(5000);

    if (bind(udp_fd, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) == -1) {
        std::cerr << "Erreur : bind UDP\n";
        close(udp_fd);
        return 1;
    }

    // 3. Créer epoll et surveiller le socket UDP
    int epoll_fd = epoll_create1(EPOLL_CLOEXEC);

    if (epoll_fd == -1) {
        std::cerr << "Erreur : creation epoll\n";
        close(udp_fd);
        return 1;
    }

    epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = udp_fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, udp_fd, &event) == -1) {
        std::cerr << "Erreur : epoll_ctl\n";
        close(epoll_fd);
        close(udp_fd);
        return 1;
    }

    // 4. Initialiser les statistiques et les séquences par capteur
    std::uint64_t received = 0;
    std::uint64_t lost = 0;
    std::uint64_t invalid = 0;

    std::array<std::uint32_t, 256> last_sequence{};
    std::array<bool, 256> sensor_seen{};

    std::cout << "Telemetry UDP : port 5000\n";

    // 5. Attendre les événements sans boucle active
    while (true) {
        epoll_event events[4]{};
        int count = epoll_wait(epoll_fd, events, 4, -1);

        if (count == -1) {
            if (errno == EINTR)
                continue;

            std::cerr << "Erreur : epoll_wait\n";
            break;
        }

        for (int i = 0; i < count; ++i) {
            if (events[i].data.fd != udp_fd)
                continue;

            // 6. Lire tous les datagrammes UDP disponibles
            while (true) {
                std::uint8_t buffer[2048];

                ssize_t bytes = recvfrom(
                    udp_fd, buffer, sizeof(buffer),
                    MSG_TRUNC, nullptr, nullptr
                );

                if (bytes == -1) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK)
                        break;

                    if (errno == EINTR)
                        continue;

                    std::cerr << "Erreur : recvfrom\n";
                    break;
                }

                // 7. Vérifier la taille exacte de la trame
                if (bytes != static_cast<ssize_t>(FRAME_SIZE)) {
                    ++invalid;
                    std::cerr << "Trame rejetee : taille incorrecte\n";
                    continue;
                }

                // 8. Vérifier le CRC32 avant de décoder les mesures
                std::uint32_t expected_crc = read_u32(buffer + 25);
                std::uint32_t actual_crc = crc32(buffer, DATA_SIZE);

                if (expected_crc != actual_crc) {
                    ++invalid;
                    std::cerr << "Trame rejetee : CRC32 incorrect\n";
                    continue;
                }

                // 9. Extraire les champs de la trame binaire
                std::uint8_t sensor_id = buffer[0];
                std::uint32_t sequence = read_u32(buffer + 1);
                std::uint64_t timestamp = read_u64(buffer + 5);

                float temperature = read_float(buffer + 13);
                float speed = read_float(buffer + 17);
                float acceleration = read_float(buffer + 21);

                // 10. Détecter les pertes de séquence par capteur
                if (sensor_seen[sensor_id]) {
                    std::uint32_t difference =
                        sequence - last_sequence[sensor_id];

                    if (difference == 0 || difference >= 0x80000000u) {
                        ++invalid;
                        std::cerr << "Trame rejetee : sequence ancienne\n";
                        continue;
                    }

                    if (difference > 1)
                        lost += difference - 1;
                }

                last_sequence[sensor_id] = sequence;
                sensor_seen[sensor_id] = true;
                ++received;

                // 11. Journaliser les mesures et statistiques
                std::cout
                    << "Capteur=" << unsigned(sensor_id)
                    << " Seq=" << sequence
                    << " Temps_us=" << timestamp
                    << " Temperature=" << temperature
                    << " Vitesse=" << speed
                    << " Acceleration=" << acceleration
                    << " Recues=" << received
                    << " Perdues=" << lost
                    << " Invalides=" << invalid
                    << std::endl;
            }
        }
    }

    // 12. Libérer les ressources en cas d'erreur
    close(epoll_fd);
    close(udp_fd);
    return 1;
}
