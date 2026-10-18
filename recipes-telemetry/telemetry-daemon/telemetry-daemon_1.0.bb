SUMMARY = "Daemon de telemetrie pour Zybo Z7-10"
DESCRIPTION = "Application C++17 de telemetrie embarquee"
LICENSE = "CLOSED"

SRC_URI = "file://main.cpp \
           file://telemetry-daemon.service \
          "

S = "${WORKDIR}"

inherit systemd

SYSTEMD_SERVICE:${PN} = "telemetry-daemon.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_compile() {
    ${CXX} ${CXXFLAGS} ${LDFLAGS} ${S}/main.cpp -o telemetry-daemon
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 telemetry-daemon ${D}${bindir}/telemetry-daemon

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/telemetry-daemon.service \
        ${D}${systemd_system_unitdir}/telemetry-daemon.service
}
