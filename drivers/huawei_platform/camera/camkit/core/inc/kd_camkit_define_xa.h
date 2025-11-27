/*
 * kd_camkit_define_xa.h
 *
 * Copyright (c) 2020-2020 Huawei Technologies Co., Ltd.
 *
 * define image sensor parameters
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */

#ifndef KD_CAMKIT_DEFINE_XA_H
#define KD_CAMKIT_DEFINE_XA_H

/*
 * define sensor normalized parameters as follow:
 */
// sensor id wn Main:577 Sub:441 Wide:646 Macro:562
// IMX
#define C645WMR_M010_WN_SENSOR_ID            0x0258011
#define C645WMR_M0A0_WN_SENSOR_ID            0x02580A1

#define C633KES_M020_CP_SENSOR_ID            0xC0682021
#define C633KES_M020_NTX_SENSOR_ID           0xC0682022
#define C633KES_M060_CP_SENSOR_ID            0xC0682061
#define C633KES_M060_NTX_SENSOR_ID           0xC0682062

#define C658JDI_M020_CP_SENSOR_ID            0xC0471021
#define C658JDI_M020_NTX_SENSOR_ID           0xC0471022

#define C606DBC_M010_CP_SENSOR_ID            0xC0582010

#define C606DBC_M020_CP_SENSOR_ID            0xC0582020

#define C628BDH_M090_CP_SENSOR_ID            0xC0355090
// OV
#define C585WGU_WN_SENSOR_ID                 0x002B001
#define C585WGU_CP_SENSOR_ID                 0xC002B002
#define C830WGU_NTX_SENSOR_ID                0xC002B003

#define C658FUV_M060_CP_SENSOR_ID            0xC1641061
#define C658FUV_M060_NTX_SENSOR_ID           0xC1641062

#define C562YGA_M010_WN_SENSOR_ID            0x2509011
#define C637YGA_M010_CP_SENSOR_ID            0xC2509012
#define C698YGA_M010_NTX_SENSOR_ID           0xC2509013

#define C633GHA_M020_CP_SENSOR_ID            0xC6443020

#define C606DVY_M060_CP_SENSOR_ID            0xC4842060

#define C606DVY_M030_CP_SENSOR_ID            0xC4842030

#define C628JWG_M020_CP_SENSOR_ID            0xC885A020

#define C628JWG_M060_CP_SENSOR_ID            0xC885A060

#define C9909QUV_M180_BRT_SENSOR_ID          0xC002B180
#define C830QUV_M100_CAR_SENSOR_ID           0xC002B100
#define C874URA_M120_CAR_SENSOR_ID           0xC002B120

#define C9922QCP_M100_CAR_SENSOR_ID          0xC0D42100

// Hynix
#define C645UAI_M090_WN_SENSOR_ID            0x1336091
#define C9908UAI_M190_BRT_SENSOR_ID          0xC1336190
#define C9922UAI_M330_CAR_SENSOR_ID          0xC1336330

#define C441UVO_M060_WN_SENSOR_ID            0x0846061
#define C441UVO_M030_WN_SENSOR_ID            0x0846031

#define C646HQF_M0B0_WN_SENSOR_ID            0x05560B1
#define C9910HQF_M180_BRT_SENSOR_ID          0xC0556180
#define C9920HQF_M330_CAR_SENSOR_ID          0xC0556330

#define C637QVV_M0B0_CP_SENSOR_ID            0xC00E10B1

#define C637QVV_M0C0_WN_SENSOR_ID            0x00E10C1
#define C637QVV_M0C0_CP_SENSOR_ID            0xC00E10C2

#define C628UVO_M010_CP_SENSOR_ID            0xC8846010

// GC
#define C646KEH_M030_WN_SENSOR_ID            0x5035031
#define C9910KEH_M100_BRT_SENSOR_ID          0xC5035100
#define C9920KEH_M190_CAR_SENSOR_ID          0xC5035190
#define C9920KEH_M180_CAR_SENSOR_ID          0xC5035180

#define C441FZB_M050_WN_SENSOR_ID            0x8054051

#define C585GFI_WN_SENSOR_ID                 0x2375001
#define C585GFI_CP_SENSOR_ID                 0xC2375002
#define C585GFI_NTX_SENSOR_ID                0xC2375003

#define C562EOY_M020_WN_SENSOR_ID            0x2375021
#define C637EOY_M020_CP_SENSOR_ID            0xC2375022
#define C698EOY_M020_NTX_SENSOR_ID           0xC2375023

#define C562EOY_M0B0_WN_SENSOR_ID            0x23750b1
#define C637EOY_M0B0_CP_SENSOR_ID            0xC23750B2
#define C698EOY_M0B0_NTX_SENSOR_ID           0xC23750B3

#define C585RWP_CP_SENSOR_ID                 0xC002E001
#define C830RWP_NTX_SENSOR_ID                0xC002E002
#define C9909RWP_M320_BRT_SENSOR_ID          0xC02E0320
#define C830RWP_CAR_SENSOR_ID                0xC02E0002
#define C874RWP_CAR_SENSOR_ID                0xC02E0100


// Sumsung
#define C645XBA_M0C0_WN_SENSOR_ID            0x30C60c1
#define C9908XBA_M180_BRT_SENSOR_ID          0xC30C6180
#define C9922XBA_M340_CAR_SENSOR_ID          0xC30C6340

#define C441FAH_M0C0_WN_SENSOR_ID            0x487B0c1

#define C646TBQ_M050_WN_SENSOR_ID            0x059b051

#define C658OGU_M010_CP_SENSOR_ID            0xC3109011
#define C658OGU_M010_NTX_SENSOR_ID           0xC3109012

// SENSOR_DRVNAME
// IMX
#define SENSOR_DRVNAME_C645WMR_M010_WN       "c645wmr_m010_wn"
#define SENSOR_DRVNAME_C645WMR_M0A0_WN       "c645wmr_m0a0_wn"

#define SENSOR_DRVNAME_C633KES_M020_CP       "c633kes_m020_cp"
#define SENSOR_DRVNAME_C633KES_M060_CP       "c633kes_m060_cp"
#define SENSOR_DRVNAME_C633KES_M020_NTX      "c633kes_m020_ntx"
#define SENSOR_DRVNAME_C633KES_M060_NTX      "c633kes_m060_ntx"

#define SENSOR_DRVNAME_C658JDI_M020_CP       "c658jdi_m020_cp"
#define SENSOR_DRVNAME_C658JDI_M020_NTX      "c658jdi_m020_ntx"
#define SENSOR_DRVNAME_C606DBC_M010_CP       "c606dbc_m010_cp"
#define SENSOR_DRVNAME_C606DBC_M020_CP       "c606dbc_m020_cp"
#define SENSOR_DRVNAME_C628BDH_M090_CP       "c628bdh_m090_cp"
// OV
#define SENSOR_DRVNAME_C585WGU_WN            "c585wgu_wn"
#define SENSOR_DRVNAME_C585WGU_CP            "c585wgu_cp"
#define SENSOR_DRVNAME_C830WGU_NTX           "c830wgu_ntx"

#define SENSOR_DRVNAME_C658FUV_M060_CP       "c658fuv_m060_cp"
#define SENSOR_DRVNAME_C658FUV_M060_NTX      "c658fuv_m060_ntx"

#define SENSOR_DRVNAME_C562YGA_M010_WN       "c562yga_m010_wn"
#define SENSOR_DRVNAME_C633GHA_M020_CP       "c633gha_m020_chl"
#define SENSOR_DRVNAME_C606DVY_M060_CP       "c606dvy_m060_cp"
#define SENSOR_DRVNAME_C606DVY_M030_CP       "c606dvy_m030_cp"
#define SENSOR_DRVNAME_C628JWG_M020_CP       "c628jwg_m020_cp"
#define SENSOR_DRVNAME_C628JWG_M060_CP       "c628jwg_m060_cp"

#define SENSOR_DRVNAME_C637YGA_M010_CP       "c637yga_m010_cp"
#define SENSOR_DRVNAME_C698YGA_M010_NTX      "c698yga_m010_ntx"
#define SENSOR_DRVNAME_C9909QUV_M180_BRT     "c9909quv_m180_brt"
#define SENSOR_DRVNAME_C830QUV_M100_CAR      "c830quv_m100_car"
#define SENSOR_DRVNAME_C874URA_M120_CAR      "c874ura_m120_car"

#define SENSOR_DRVNAME_C9922QCP_M100_CAR     "c9922qcp_m100_car"

// Hynix
#define SENSOR_DRVNAME_C645UAI_M090_WN       "c645uai_m090_wn"
#define SENSOR_DRVNAME_C9908UAI_M190_BRT     "c9908uai_m190_brt"
#define SENSOR_DRVNAME_C9922UAI_M330_CAR     "c9922uai_m330_car"

#define SENSOR_DRVNAME_C441UVO_M060_WN       "c441uvo_m060_wn"
#define SENSOR_DRVNAME_C441UVO_M030_WN       "c441uvo_m030_wn"

#define SENSOR_DRVNAME_C646HQF_M0B0_WN       "c646hqf_m0b0_wn"
#define SENSOR_DRVNAME_C9910HQF_M180_BRT     "c9910hqf_m180_brt"
#define SENSOR_DRVNAME_C9920HQF_M330_CAR     "c9920hqf_m330_car"

#define SENSOR_DRVNAME_C637QVV_M0B0_CP       "c637qvv_m0b0_cp"

#define SENSOR_DRVNAME_C637QVV_M0C0_WN       "c637qvv_m0c0_wn"
#define SENSOR_DRVNAME_C637QVV_M0C0_CP       "c637qvv_m0c0_cp"
#define SENSOR_DRVNAME_C628UVO_M010_CP       "c628uvo_m010_cp"

// GC
#define SENSOR_DRVNAME_C646KEH_M030_WN       "c646keh_m030_wn"
#define SENSOR_DRVNAME_C9910KEH_M100_BRT     "c9910keh_m100_brt"
#define SENSOR_DRVNAME_C9920KEH_M190_CAR     "c9920keh_m190_car"
#define SENSOR_DRVNAME_C9920KEH_M180_CAR     "c9920keh_m180_car"

#define SENSOR_DRVNAME_C441FZB_M050_WN       "c441fzb_m050_wn"

#define SENSOR_DRVNAME_C637EOY_M020_CP       "c637eoy_m020_cp"
#define SENSOR_DRVNAME_C637EOY_M0B0_CP       "c637eoy_m0b0_cp"
#define SENSOR_DRVNAME_C698EOY_M020_NTX      "c698eoy_m020_ntx"
#define SENSOR_DRVNAME_C698EOY_M0B0_NTX      "c698eoy_m0b0_ntx"

#define SENSOR_DRVNAME_C585GFI_WN            "c585gfi_wn"
#define SENSOR_DRVNAME_C585GFI_CP            "c585gfi_cp"
#define SENSOR_DRVNAME_C585GFI_NTX           "c585gfi_ntx"

#define SENSOR_DRVNAME_C562EOY_M020_WN       "c562eoy_m020_wn"
#define SENSOR_DRVNAME_C562EOY_M0B0_WN       "c562eoy_m0b0_wn"

#define SENSOR_DRVNAME_C585RWP_CP            "c585rwp_cp"
#define SENSOR_DRVNAME_C830RWP_NTX           "c830rwp_ntx"
#define SENSOR_DRVNAME_C9909RWP_M320_BRT     "c9909rwp_m320_brt"
#define SENSOR_DRVNAME_C830RWP_CAR           "c830rwp_car"
#define SENSOR_DRVNAME_C874RWP_CAR           "c874rwp_car"

// Sumsung
#define SENSOR_DRVNAME_C645XBA_M0C0_WN       "c645xba_m0c0_wn"
#define SENSOR_DRVNAME_C9908XBA_M180_BRT     "c9908xba_m180_brt"
#define SENSOR_DRVNAME_C9922XBA_M340_CAR     "c9922xba_m340_car"

#define SENSOR_DRVNAME_C441FAH_M0C0_WN       "c441fah_m0c0_wn"

#define SENSOR_DRVNAME_C646TBQ_M050_WN       "c646tbq_m050_wn"

#define SENSOR_DRVNAME_C658OGU_M010_CP       "c658ogu_m010_cp"
#define SENSOR_DRVNAME_C658OGU_M010_NTX      "c658ogu_m010_ntx"


// Tiffany sensor id
// 0xCXXXXYYY:X is product serial num, Y is the sensor id serial num
#define C845DBC_M010_TFY_SENSOR_ID           0xC0001001
#define C845DBC_M060_TFY_SENSOR_ID           0xC0001002
#define C651JDI_M030_TFY_SENSOR_ID           0xC0001003
#define C651FUV_M090_TFY_SENSOR_ID           0xC0001004
#define C828WGU_TFY_SENSOR_ID                0xC0001005
#define C828YGA_TFY_SENSOR_ID                0xC0001006
#define C828RWP_TFY_SENSOR_ID                0xC0001007
#define C827YGA_M010_TFY_SENSOR_ID           0xC0001008
#define C827RWP_M020_TFY_SENSOR_ID           0xC0001009
#define C827RWP_M0B0_TFY_SENSOR_ID           0xC000100A
#define C834OGI_M060_TFY_SENSOR_ID           0xC000100B
#define C843URA_M0C0_TFY_SENSOR_ID           0xC000100C
#define C844URA_TFY_SENSOR_ID                0xC000100D
#define C844RWP_TFY_SENSOR_ID                0xC000100E
#define C843RWP_M060_TFY_SENSOR_ID           0xC000100F
#define C843RWP_M050_TFY_SENSOR_ID           0xC0001010
#define C695UVO_M0C0_TFY_SENSOR_ID           0xC0001011
#define C695UVY_M0B0_TFY_SENSOR_ID           0xC0001012
#define C695BDH_M060_TFY_SENSOR_ID           0xC0001013

// Tiffany drvname
#define SENSOR_DRVNAME_C845DBC_M010_TFY      "c845dbc_m010_tfy" // main
#define SENSOR_DRVNAME_C845DBC_M060_TFY      "c845dbc_m060_tfy"
#define SENSOR_DRVNAME_C651JDI_M030_TFY      "c651jdi_m030_tfy" // front
#define SENSOR_DRVNAME_C651FUV_M090_TFY      "c651fuv_m090_tfy"
#define SENSOR_DRVNAME_C834OGI_M060_TFY      "c834ogi_m060_tfy"
#define SENSOR_DRVNAME_C828WGU_TFY           "c828wgu_tfy" // depth
#define SENSOR_DRVNAME_C828YGA_TFY           "c828yga_tfy"
#define SENSOR_DRVNAME_C828RWP_TFY           "c828rwp_tfy"
#define SENSOR_DRVNAME_C827YGA_M010_TFY      "c827yga_m010_tfy" // macro
#define SENSOR_DRVNAME_C827RWP_M020_TFY      "c827rwp_m020_tfy"
#define SENSOR_DRVNAME_C827RWP_M0B0_TFY      "c827rwp_m0b0_tfy"
#define SENSOR_DRVNAME_C843URA_M0C0_TFY      "c843ura_m0c0_tfy"
#define SENSOR_DRVNAME_C844URA_TFY           "c844ura_tfy" // depth
#define SENSOR_DRVNAME_C844RWP_TFY           "c844rwp_tfy"
#define SENSOR_DRVNAME_C843RWP_M060_TFY      "c843rwp_m060_tfy" // macro
#define SENSOR_DRVNAME_C843RWP_M050_TFY      "c843rwp_m050_tfy" // macro
#define SENSOR_DRVNAME_C695UVO_M0C0_TFY      "c695uvo_m0c0_tfy" // front
#define SENSOR_DRVNAME_C695UVY_M0B0_TFY      "c695uvy_m0b0_tfy"
#define SENSOR_DRVNAME_C695BDH_M060_TFY      "c695bdh_m060_tfy"

// krj2 sensor id
#define C9906UAI_KRJ2_SENSOR_ID              0xC0004001
#define C9907UVO_KRJ2_SENSOR_ID              0xC0004002
#define C9907HRJ_KRJ2_SENSOR_ID              0xC0004003
#define C9906XBA_KRJ2_SENSOR_ID              0xC0004004

// krj2 drvname
#define SENSOR_DRVNAME_C9907HRJ_KRJ2         "c9907hrj_krj2"
#define SENSOR_DRVNAME_C9907UVO_KRJ2         "c9907uvo_krj2"
#define SENSOR_DRVNAME_C9906UAI_KRJ2         "c9906uai_krj2"
#define SENSOR_DRVNAME_C9906XBA_KRJ2         "c9906xba_krj2"

// Andy sensor id
#define C816MXW_M090_ANY_SENSOR_ID           0xC000C001
#define C816MXW_M010_ANY_SENSOR_ID           0xC000C002
#define C834JDI_M030_ANY_SENSOR_ID           0xC000C003
#define C834OGI_M060_ANY_SENSOR_ID           0xC000C004
#define C695UVO_M090_ANY_SENSOR_ID           0xC000C005
#define C695JWG_M060_ANY_SENSOR_ID           0xC000C006
#define C695UVY_M030_ANY_SENSOR_ID           0xC000C007
#define C844WGU_ANY_SENSOR_ID                0xC000C008
#define C844RWP_ANY_SENSOR_ID                0xC000C009
#define C843RWP_M060_ANY_SENSOR_ID           0xC000C00A
#define C843RWP_M0A0_ANY_SENSOR_ID           0xC000C00B
#define C843YGA_M0C0_ANY_SENSOR_ID           0xC000C00C

// Andy drvname
#define SENSOR_DRVNAME_C816MXW_M090_ANY      "c816mxw_m090_any" // main
#define SENSOR_DRVNAME_C816MXW_M010_ANY      "c816mxw_m010_any"
#define SENSOR_DRVNAME_C834JDI_M030_ANY      "c834jdi_m030_any" // front
#define SENSOR_DRVNAME_C834OGI_M060_ANY      "c834ogi_m060_any"
#define SENSOR_DRVNAME_C695UVO_M090_ANY      "c695uvo_m090_any" // wide
#define SENSOR_DRVNAME_C695JWG_M060_ANY      "c695jwg_m060_any"
#define SENSOR_DRVNAME_C695UVY_M030_ANY      "c695uvy_m030_any"
#define SENSOR_DRVNAME_C844WGU_ANY           "c844wgu_any" // depth
#define SENSOR_DRVNAME_C844RWP_ANY           "c844rwp_any"
#define SENSOR_DRVNAME_C843RWP_M060_ANY      "c843rwp_m060_any" // macro
#define SENSOR_DRVNAME_C843RWP_M0A0_ANY      "c843rwp_m0a0_any"
#define SENSOR_DRVNAME_C843YGA_M0C0_ANY      "c843yga_m0c0_any"

//kkg sensor id
#define C816MXW_M090_KKG_SENSOR_ID           0xC000E001
#define C816MXW_M010_KKG_SENSOR_ID           0xC000E002
#define C835UVO_M030_KKG_SENSOR_ID           0xC000E003
#define C835UVY_M100_KKG_SENSOR_ID           0xC000E004
#define C830QUV_KKG_SENSOR_ID                0xC000E005
#define C830RWP_KKG_SENSOR_ID                0xC000E006

//kkg drvname
#define SENSOR_DRVNAME_C816MXW_M090_KKG      "c816mxw_m090_kkg" // main
#define SENSOR_DRVNAME_C816MXW_M010_KKG      "c816mxw_m010_kkg"
#define SENSOR_DRVNAME_C835UVO_M030_KKG      "c835uvo_m030_kkg" // front
#define SENSOR_DRVNAME_C835UVY_M100_KKG      "c835uvy_m100_kkg"
#define SENSOR_DRVNAME_C830QUV_KKG           "c830quv_kkg" // depth
#define SENSOR_DRVNAME_C830RWP_KKG           "c830rwp_kkg"

//Gina sensor id
#define C816FDU_M010_GINA_SENSOR_ID          0xC000F001
#define C816FDU_M090_GINA_SENSOR_ID          0xC000F002
#define C816OUO_M010_GINA_SENSOR_ID          0xC000F003
#define C834JDI_M030_GINA_SENSOR_ID          0xC000F004
#define C834OGI_M060_GINA_SENSOR_ID          0xC000F005
#define C646TBQ_M050_GINA_SENSOR_ID          0xC000F006
#define C646KEH_M030_GINA_SENSOR_ID          0xC000F007
#define C873RWP_M100_GINA_SENSOR_ID          0xC000F008
#define C873RWP_M060_GINA_SENSOR_ID          0xC000F009
#define C873URA_M120_GINA_SENSOR_ID          0xC000F010

//Gina drvname
#define SENSOR_DRVNAME_C816FDU_M010_GINA      "c816fdu_m010_gina" // main
#define SENSOR_DRVNAME_C816FDU_M090_GINA      "c816fdu_m090_gina"
#define SENSOR_DRVNAME_C816OUO_M010_GINA      "c816ouo_m010_gina"
#define SENSOR_DRVNAME_C834JDI_M030_GINA      "c834jdi_m030_gina" // front
#define SENSOR_DRVNAME_C834OGI_M060_GINA      "c834ogi_m060_gina"
#define SENSOR_DRVNAME_C646TBQ_M050_GINA      "c646tbq_m050_gina" // wide
#define SENSOR_DRVNAME_C646KEH_M030_GINA      "c646keh_m030_gina"
#define SENSOR_DRVNAME_C873RWP_M100_GINA      "c873rwp_m100_gina" // macro
#define SENSOR_DRVNAME_C873RWP_M060_GINA      "c873rwp_m060_gina"
#define SENSOR_DRVNAME_C873URA_M120_GINA      "c873ura_m120_gina"

#endif // KD_CAMKIT_MERIDA2CAM_H
