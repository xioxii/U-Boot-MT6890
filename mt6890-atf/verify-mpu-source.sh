#!/bin/sh
# MT6890 CPE only; exact reviewed source baseline; fail closed on drift.
set -eu
[ "$#" -eq 2 ] || exit 2
src=$1
pkg=$2
(
    cd "$pkg"
    sha256sum -c <<'HASHES'
c4d6b70b8189dc0b4f17e5c327c6e27dd763275a50f783a60a93754f96363127  source-fixes/0002-preserve-existing-mpu-dispatcher-fixes.patch
31f89393d464f7bf150f7f0561e303af290c30ab544fb5304bc80aab39c984f5  source-fixes/0003-preserve-existing-mpu-mblock-validation.patch
0d82d07ae0aa3440becaa9de7d4e7d4b9a50d33bf8173f481f701df5282f7bbf  source-fixes/0004-preserve-mpu-service-size-validation.patch
HASHES
)
(
    cd "$src"
    sha256sum -c <<'HASHES'
0ed462112d487f544622064256d8be34f862f5699f7686c5d4d2f2b1b95c2dfa  v1.6/plat/mediatek/common/mpu_ctrl/mpu_dispatcher.c
d0a7836ff823b299067765573f0953a51751a7aed7a4c73301cf741aeb1cae73  v1.6/plat/mediatek/common/mpu_ctrl/mpu_mblock.c
b24fc19c5966e6c5db918cb0372534f3620754dbaf9abec5f15c4a23ed799b18  v1.6/plat/mediatek/common/mpu_ctrl/mpu_svc_entry.c
79db04a1689fc4fd1a125db49878fafb671ab301ab8ccf7008516c1892935b5c  v1.6/plat/mediatek/mt6890/include/plat_mpu_zone.h
f799fdfa75825494d224fe08b606145824fb77ab2ce6b7292aa8d8801681ffac  v1.6/plat/mediatek/mt6890/include/plat_mpu_perms.h
HASHES
)
echo "MT6890 ATF reviewed source baseline verified (not hardware qualification)"
