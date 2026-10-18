do_configure:append() {
    sed -i 's/"xlnx,zybo-z7-10-microblaze"/"digilent,zybo-z7-10", "xlnx,zynq-7000"/' "${DT_FILES_PATH}/${BASE_DTS}.dts"
}
