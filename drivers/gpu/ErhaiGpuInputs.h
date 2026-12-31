// SPDX-License-Identifier: BSD-2-Clause-Patent
// Origin: https://github.com/lenzhang/UniXNU-xiaomipad8pro 2438556c77c90c22c7b76e57eb8b40c44b35f1af (table generator)
// GPU of the OnePlus 13. The values are the SoC's: OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750 at d50b305f7da9,
// graphics-devicetree sun-gpu.dtsi, sun-v2-gpu.dtsi and sun-v2-gpu-pwrlevels.dtsi, and sun.dtsi for what is outside the GPU's own nodes.
// Interrupts are GIC INTIDs (SPI + 32). Level tables are ascending (GMU level = index + 1, level 0 is off);
// SM8750_GPU_BIN_INITIAL is qcom,initial-pwrlevel, the DT index (0 = fastest), as KGSL reads it.
#pragma once
#define SM8750_GPU_INPUTS_DIGEST "none"  // no device tree dump of a phone behind these values
#define SM8750_GPU_RUNTIME_DT_DIGEST "none"
#define SM8750_GPU_WINDOW_GPU {0x3d00000ULL, 0x40000ULL}  // kgsl_3d0_reg_memory
#define SM8750_GPU_WINDOW_RSCC {0x3d50000ULL, 0x10000ULL}  // gpu reg rscc
#define SM8750_GPU_WINDOW_CX_DBGC {0x3d61000ULL, 0x3000ULL}  // gpu reg cx_dbgc
#define SM8750_GPU_WINDOW_CX_MISC {0x3d9e000ULL, 0x2000ULL}  // gpu reg cx_mem (KGSL cx_misc)
#define SM8750_GPU_WINDOW_GMU {0x3d37000ULL, 0x68000ULL}  // gmu reg gmu
#define SM8750_GPU_WINDOW_GMU_AO {0x3d40000ULL, 0x10000ULL}  // gmu reg gmu_ao_blk_dec0
#define SM8750_GPU_WINDOW_GPUCC {0x3d90000ULL, 0x9800ULL}  // gpucc reg
#define SM8750_GPU_WINDOW_GCC {0x100000ULL, 0x1f4200ULL}  // gcc reg
#define SM8750_GPU_WINDOW_SMMU {0x3da0000ULL, 0x40000ULL}  // adreno smmu reg
#define SM8750_GPU_WINDOW_CMD_DB {0x81c60000ULL, 0x20000ULL}  // aop-cmd-db@81c60000 reg, no-map
#define SM8750_GPU_WINDOW_SMEM {0x81d00000ULL, 0x200000ULL}  // smem@81d00000 reg, no-map
#define SM8750_GPU_WINDOW_ZAP {0x9b09a000ULL, 0x2000ULL}  // gpu zap-shader memory-region /reserved-memory/gpu-micro-code@9b09a000, no-map
#define SM8750_GPU_WINDOW_QFPROM {0x221c8000ULL, 0x1000ULL}  // qfprom reg
#define SM8750_GPU_WINDOW_LLCC_COUNT 6u
#define SM8750_GPU_WINDOW_LLCC {{0x24800000ULL, 0x200000ULL}, {0x25800000ULL, 0x200000ULL}, {0x24c00000ULL, 0x200000ULL}, {0x25c00000ULL, 0x200000ULL}, {0x26800000ULL, 0x200000ULL}, {0x26c00000ULL, 0x200000ULL}}  // llcc reg llcc0_base, llcc1_base, llcc2_base, llcc3_base, llcc_broadcast_base, llcc_broadcast_and_base
#define SM8750_GPU_CHIP_ID 0x44050001u  // gpu compatible "qcom,adreno-44050001"
#define SM8750_GPU_IRQ_GPU 332u  // gpu interrupt (INTID)
#define SM8750_GPU_IRQ_CX_HOST 112u  // gpu interrupt cx_host_irq (INTID)
#define SM8750_GPU_IRQ_HFI 336u  // gmu interrupt hfi (INTID)
#define SM8750_GPU_IRQ_GMU 337u  // gmu interrupt gmu (INTID)
#define SM8750_GPU_IRQ_SMMU_GLOBAL 706u  // adreno smmu global interrupt (INTID)
#define SM8750_GPU_IRQ_SMMU_CB_COUNT 4u
#define SM8750_GPU_IRQ_SMMU_CB {710u, 711u, 712u, 713u}  // adreno smmu context banks 0..3 (INTID)
#define SM8750_GPU_SID_GPU 0u  // gpu iommus 0
#define SM8750_GPU_SID_LPAC 1u  // gpu iommus 1
#define SM8750_GPU_SID_GMU 5u  // gmu iommus
#define SM8750_GPU_QFPROM_SPEEDBIN_OFFSET 0x138u  // qfprom gpu-speed-bin reg
#define SM8750_GPU_SPEEDBIN_BITS 9u  // qfprom gpu-speed-bin bits
#define SM8750_GPU_SOC_ID 639u  // qcom,msm-id 0x27f, SM8750P
#define SM8750_GPU_SOC_IDS {618u, 639u}  // qcom,msm-id SoCs
#define SM8750_GPU_SOC_IDS_TEXT "618/639"
#define SM8750_GPU_ZAP_FIRMWARE "qcom/sm8750/oneplus/dodge/gen80000_zap.mbn"
#define SM8750_GPU_WINDOW_RSC_DRV2 {0x16520000ULL, 0x10000ULL}  // apps_rsc reg drv-2
#define SM8750_GPU_WINDOW_AOSS_MSGRAM {0xc300000ULL, 0x400ULL}  // aoss_qmp reg (message RAM)
#define SM8750_GPU_WINDOW_IPCC {0x406000ULL, 0x1000ULL}  // ipcc_mproc reg
#define SM8750_GPU_WINDOW_TSENS_TM {0xc22a000ULL, 0x1ffULL}  // tsens2@c22a000 TM region (sensors of gpuss-0..7)
#define SM8750_GPU_IRQ_SCM_WAITQ 0u  // SCM reports the wait-queue interrupt; no DT fallback
#define SM8750_GPU_SMMU_ACTLR_DT 0x32bu  // kgsl-smmu qcom,actlr value (KGSL); KGSL setting
#define SM8750_GPU_UBWC_MODE 5u  // qcom,ubwc-mode
#define SM8750_GPU_MIN_ACCESS_LENGTH 32u  // qcom,min-access-length
#define SM8750_GPU_DDR_KBPS_COUNT 12u
#define SM8750_GPU_DDR_KBPS {0u, 781250u, 2136718u, 5285156u, 6074218u, 6671875u, 8171875u, 10687500u, 12449218u, 14398437u, 16500000u, 18597656u}  // qcom,bus-table-ddr
#define SM8750_GPU_CNOC_LEVELS_COUNT 2u
#define SM8750_GPU_CNOC_LEVELS {0u, 100u}  // qcom,bus-table-cnoc
#define SM8750_GPU_GMU_KHZ_COUNT 2u
#define SM8750_GPU_GMU_KHZ {500000u, 650000u}  // qcom,gmu-freq-table (Hz / 1000)
#define SM8750_GPU_GMU_VLVL_COUNT 2u
#define SM8750_GPU_GMU_VLVL {0x40u, 0x80u}  // qcom,gmu-freq-table levels
#define SM8750_GPU_BIN_COUNT 6u  // qcom,gpu-pwrlevel-bins, DT order
#define SM8750_GPU_BIN0_COUNT 11u  // qcom,gpu-pwrlevels-0
#define SM8750_GPU_BIN0_LEVELS {{160000u, 0x32u, 2u, 2u, 2u, 0u, 0x00000000u}, {222000u, 0x34u, 2u, 2u, 2u, 0u, 0x00000000u}, {342000u, 0x38u, 2u, 3u, 3u, 0u, 0x00000000u}, {389000u, 0x3cu, 2u, 4u, 6u, 0u, 0xc8285ffdu}, {443000u, 0x40u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {525000u, 0x50u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {607000u, 0x80u, 4u, 6u, 8u, 0u, 0xa82e5ffdu}, {660000u, 0x90u, 4u, 6u, 8u, 0u, 0x882c5ffdu}, {734000u, 0xc0u, 6u, 8u, 10u, 0u, 0xa82a5ffdu}, {832000u, 0xe0u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {900000u, 0x100u, 11u, 11u, 11u, 0u, 0x882a5ffdu}}
#define SM8750_GPU_BIN1_COUNT 14u  // qcom,gpu-pwrlevels-1
#define SM8750_GPU_BIN1_LEVELS {{160000u, 0x32u, 2u, 2u, 2u, 0u, 0x00000000u}, {222000u, 0x34u, 2u, 2u, 2u, 0u, 0x00000000u}, {342000u, 0x38u, 2u, 3u, 3u, 0u, 0x00000000u}, {389000u, 0x3cu, 2u, 4u, 6u, 0u, 0xc8285ffdu}, {443000u, 0x40u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {525000u, 0x50u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {607000u, 0x80u, 4u, 6u, 8u, 0u, 0xa82e5ffdu}, {660000u, 0x90u, 4u, 6u, 8u, 0u, 0x882c5ffdu}, {734000u, 0xc0u, 6u, 8u, 10u, 0u, 0xa82a5ffdu}, {832000u, 0xe0u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {900000u, 0x100u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {967000u, 0x140u, 11u, 11u, 11u, 0u, 0x882a5ffdu}, {1050000u, 0x1a0u, 11u, 11u, 11u, 0u, 0xa8295ffdu}, {1050000u, 0x1a0u, 11u, 11u, 11u, 0u, 0xa8295ffdu}}
#define SM8750_GPU_BIN2_COUNT 14u  // qcom,gpu-pwrlevels-2
#define SM8750_GPU_BIN2_LEVELS {{160000u, 0x32u, 2u, 2u, 2u, 0u, 0x00000000u}, {222000u, 0x34u, 2u, 2u, 2u, 0u, 0x00000000u}, {342000u, 0x38u, 2u, 3u, 3u, 0u, 0x00000000u}, {389000u, 0x3cu, 2u, 4u, 6u, 0u, 0xc8285ffdu}, {443000u, 0x40u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {525000u, 0x50u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {607000u, 0x80u, 4u, 6u, 8u, 0u, 0xa82e5ffdu}, {660000u, 0x90u, 4u, 6u, 8u, 0u, 0x882c5ffdu}, {734000u, 0xc0u, 6u, 8u, 10u, 0u, 0xa82a5ffdu}, {832000u, 0xe0u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {900000u, 0x100u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {967000u, 0x140u, 11u, 11u, 11u, 0u, 0x882a5ffdu}, {1050000u, 0x1a0u, 11u, 11u, 11u, 0u, 0xa8295ffdu}, {1100000u, 0x1c0u, 11u, 11u, 11u, 0u, 0x88295ffdu}}
#define SM8750_GPU_BIN3_COUNT 14u  // qcom,gpu-pwrlevels-3
#define SM8750_GPU_BIN3_LEVELS {{160000u, 0x32u, 2u, 2u, 2u, 0u, 0x00000000u}, {222000u, 0x34u, 2u, 2u, 2u, 0u, 0x00000000u}, {342000u, 0x38u, 2u, 3u, 3u, 0u, 0x00000000u}, {389000u, 0x3cu, 2u, 4u, 6u, 0u, 0xc8285ffdu}, {443000u, 0x40u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {525000u, 0x50u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {607000u, 0x80u, 4u, 6u, 8u, 0u, 0xa82e5ffdu}, {660000u, 0x90u, 4u, 6u, 8u, 0u, 0x882c5ffdu}, {734000u, 0xc0u, 6u, 8u, 10u, 0u, 0xa82a5ffdu}, {832000u, 0xe0u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {900000u, 0x100u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {967000u, 0x140u, 11u, 11u, 11u, 0u, 0x882a5ffdu}, {1050000u, 0x1a0u, 11u, 11u, 11u, 0u, 0xa8295ffdu}, {1100000u, 0x1c0u, 11u, 11u, 11u, 0u, 0x88295ffdu}}
#define SM8750_GPU_BIN4_COUNT 14u  // qcom,gpu-pwrlevels-4
#define SM8750_GPU_BIN4_LEVELS {{160000u, 0x32u, 2u, 2u, 2u, 0u, 0x00000000u}, {222000u, 0x34u, 2u, 2u, 2u, 0u, 0x00000000u}, {342000u, 0x38u, 2u, 3u, 3u, 0u, 0x00000000u}, {389000u, 0x3cu, 2u, 4u, 6u, 0u, 0xc8285ffdu}, {443000u, 0x40u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {525000u, 0x50u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {607000u, 0x80u, 4u, 6u, 8u, 0u, 0xa82e5ffdu}, {660000u, 0x90u, 4u, 6u, 8u, 0u, 0x882c5ffdu}, {734000u, 0xc0u, 6u, 8u, 10u, 0u, 0xa82a5ffdu}, {832000u, 0xe0u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {900000u, 0x100u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {967000u, 0x140u, 11u, 11u, 11u, 0u, 0x882a5ffdu}, {1050000u, 0x1a0u, 11u, 11u, 11u, 0u, 0xa8295ffdu}, {1150000u, 0x1c0u, 11u, 11u, 11u, 0u, 0x88295ffdu}}
#define SM8750_GPU_BIN5_COUNT 15u  // qcom,gpu-pwrlevels-5
#define SM8750_GPU_BIN5_LEVELS {{160000u, 0x32u, 2u, 2u, 2u, 0u, 0x00000000u}, {222000u, 0x34u, 2u, 2u, 2u, 0u, 0x00000000u}, {342000u, 0x38u, 2u, 3u, 3u, 0u, 0x00000000u}, {389000u, 0x3cu, 2u, 4u, 6u, 0u, 0xc8285ffdu}, {443000u, 0x40u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {525000u, 0x50u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {607000u, 0x80u, 4u, 6u, 8u, 0u, 0xa82e5ffdu}, {660000u, 0x90u, 4u, 6u, 8u, 0u, 0x882c5ffdu}, {734000u, 0xc0u, 6u, 8u, 10u, 0u, 0xa82a5ffdu}, {832000u, 0xe0u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {900000u, 0x100u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {967000u, 0x140u, 10u, 10u, 11u, 0u, 0x882a5ffdu}, {1050000u, 0x1a0u, 11u, 11u, 11u, 0u, 0xa8295ffdu}, {1100000u, 0x1c0u, 11u, 11u, 11u, 0u, 0x88295ffdu}, {1200000u, 0x1c4u, 11u, 11u, 11u, 0u, 0x88295ffdu}}
#define SM8750_GPU_BIN_SPEED {0xbeu, 0xddu, 0xe8u, 0x0u, 0xf2u, 0x0u}  // qcom,speed-bin (0: SKU bin)
#define SM8750_GPU_BIN_SKU_COUNT {0u, 0u, 0u, 2u, 0u, 2u}  // qcom,sku-codes count
#define SM8750_GPU_BIN_SKU {{0u, 0u, 0u, 0u}, {0u, 0u, 0u, 0u}, {0u, 0u, 0u, 0u}, {1u, 2u, 0u, 0u}, {0u, 0u, 0u, 0u}, {3u, 0u, 0u, 0u}}  // qcom,sku-codes
#define SM8750_GPU_BIN_INITIAL {9u, 11u, 12u, 12u, 12u, 13u}  // qcom,initial-pwrlevel
#define SM8750_GPU_COMMON_LEVEL_COUNT 11u  // the <= 900 MHz levels every bin shares
#define SM8750_GPU_COMMON_LEVELS {{160000u, 0x32u, 2u, 2u, 2u, 0u, 0x00000000u}, {222000u, 0x34u, 2u, 2u, 2u, 0u, 0x00000000u}, {342000u, 0x38u, 2u, 3u, 3u, 0u, 0x00000000u}, {389000u, 0x3cu, 2u, 4u, 6u, 0u, 0xc8285ffdu}, {443000u, 0x40u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {525000u, 0x50u, 2u, 4u, 6u, 0u, 0xc02e5ffdu}, {607000u, 0x80u, 4u, 6u, 8u, 0u, 0xa82e5ffdu}, {660000u, 0x90u, 4u, 6u, 8u, 0u, 0x882c5ffdu}, {734000u, 0xc0u, 6u, 8u, 10u, 0u, 0xa82a5ffdu}, {832000u, 0xe0u, 7u, 10u, 10u, 0u, 0x882a5ffdu}, {900000u, 0x100u, 7u, 10u, 10u, 0u, 0x882a5ffdu}}
