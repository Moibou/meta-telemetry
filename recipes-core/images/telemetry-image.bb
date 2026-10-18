SUMMARY = "Image Linux embarquee pour la passerelle telematique Zybo Z7-10"
DESCRIPTION = "Image personnalisee avec systemd et le daemon C++17 de telemetrie"
LICENSE = "MIT"

require recipes-core/images/core-image-minimal.bb

IMAGE_INSTALL:append = " telemetry-daemon"
