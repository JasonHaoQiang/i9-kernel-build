#!/bin/bash
# Build MT6572 (hexing72_cwet_kk / OrangePi 3G-IoT) kernel for the I9 phone.
# Replicates the official OrangePi3G-iot_scripts/lib/compilation.sh kernel flow.
set -ex

ROOT="$PWD"
mkdir -p output

# ---------------------------------------------------------------- CUSTGEN
# Copy the prebuilt CUSTGEN snapshot (per-project generated custom code)
# into output/obj, exactly like compile_uboot does.
mkdir -p output/obj
cp -rfa external/hexing72_cwet_kk/. output/obj/
rm -rf output/obj/KERNEL_OBJ
mkdir -p output/obj/KERNEL_OBJ
# preserve custgen-generated headers from the snapshot (dfo_boot.h etc.)
if [ -d external/hexing72_cwet_kk/KERNEL_OBJ/include ]; then
    cp -rfa external/hexing72_cwet_kk/KERNEL_OBJ/include/. output/obj/KERNEL_OBJ/include/
fi

# ---------------------------------------------------------------- LCM
# I9 panel registers as "st7789v_qvga" (ST7789V QVGA DBI). The OrangePi
# project ships st7701_fwvga_dsi_vdo_boe - switch project + CUSTGEN to the
# ST7789 QVGA DBI driver present in mediatek/custom/common/kernel/lcm.
PCFG=external/mediatek/config/hexing72_cwet_kk/ProjectConfig.mk
sed -i 's/^CUSTOM_KERNEL_LCM=.*/CUSTOM_KERNEL_LCM=st7789_qvga_dbi/' "$PCFG"
sed -i 's/^CUSTOM_LK_LCM=.*/CUSTOM_LK_LCM=st7789_qvga_dbi/' "$PCFG"

# Rename the registered driver name so the kernel probe matches I9 stock.
sed -i 's/\.name          = "st7789s"/\.name          = "st7789v_qvga"/' \
    external/mediatek/custom/common/kernel/lcm/st7789_qvga_dbi/st7789.c

# CUSTGEN snapshot lcm list: point it at the st7789 driver.
LCMLIST=output/obj/CUSTGEN/custom/kernel/lcm/mt65xx_lcm_list.c
sed -i -e 's/ST7701_FWVGA_DSI_VDO_BOE/ST7789_QVGA_DBI/g' \
       -e 's/st7701_fwvga_dsi_vdo_boe_lcm_drv/st7789_lcm_drv/g' "$LCMLIST"
cp external/mediatek/custom/common/kernel/lcm/st7789_qvga_dbi/st7789.c \
   output/obj/CUSTGEN/custom/kernel/lcm/

# ---------------------------------------------------------------- toolchain
chmod +x external/make/make || true
external/make/make --version || {
    echo "bundled make failed, building GNU make 3.82";
    curl -fsSL -o /tmp/make-3.82.tar.gz http://ftp.gnu.org/gnu/make/make-3.82.tar.gz
    tar -xzf /tmp/make-3.82.tar.gz -C /tmp
    cd /tmp/make-3.82 && ./configure --prefix=/tmp/mk && make -j2 && make install
    cd "$ROOT"
    export PATH="/tmp/mk/bin:$PATH"
}
export PATH="$ROOT/external/make:$PATH"
export CROSS_COMPILE="$ROOT/toolchain/arm-linux-androideabi-4.7/bin/arm-linux-androideabi-"
export TARGET_PRODUCT=hexing72_cwet_kk
export MTK_PROJECT=hexing72_cwet_kk
export KBUILD_OUTPUT_SUPPORT=yes
make --version | head -1

K=kernel
OBJ="$ROOT/output/obj/KERNEL_OBJ"
MK="make -C $K ARCH=arm CROSS_COMPILE=$CROSS_COMPILE O=$OBJ TARGET_PRODUCT=hexing72_cwet_kk"

# toolchain sanity check
chmod +x "$ROOT"/toolchain/arm-linux-androideabi-4.7/bin/* || true
"${CROSS_COMPILE}gcc" --version || { echo "TOOLCHAIN BROKEN"; ls -la "$ROOT/toolchain/arm-linux-androideabi-4.7/bin/" | head -20; exit 1; }

$MK 3g-iot-B_linux_defconfig
$MK silentoldconfig
$MK -j"$(nproc)" > "$ROOT/output/full_build.log" 2>&1 || {
    echo "BUILD FAILED, last 100 lines:"; tail -100 "$ROOT/output/full_build.log"; exit 1; }
make -C $K ARCH=arm CROSS_COMPILE=$CROSS_COMPILE O=$OBJ TARGET_PRODUCT=hexing72_cwet_kk modules > "$ROOT/output/modules_build.log" 2>&1 || {
    echo "MODULES FAILED"; tail -50 "$ROOT/output/modules_build.log"; exit 1; }

# ---------------------------------------------------------------- pack
python3 pack_mtk_image.py "$OBJ/arch/arm/boot/zImage" output/kernel_i9.bin

# static ioctl test tool for on-device audio register access
${CROSS_COMPILE}gcc -static -O2 -o output/eac_ioctl_test eac_ioctl_test.c 2>/dev/null || \
    gcc -static -O2 -o output/eac_ioctl_test eac_ioctl_test.c

cp "$OBJ/.config" output/.config
cp "$OBJ/System.map" output/System.map 2>/dev/null || true
tail -50 "$ROOT/output/full_build.log" > output/build_tail.log || true

ls -la output/
