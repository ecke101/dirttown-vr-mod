#pragma once

// Function fingerprints from Demo build 26690600 and full-game build 27140130.
// The masks skip four-byte RIP-relative operands and branches leaving a
// function. All other bytes, including stack/object offsets and branches
// inside the function, participate in the hash.
namespace dtvr {
inline constexpr CodeSignature vertexCode{183,
    "68c54fcc4cdbb526e840ff8ce1f8e4989b8a56a6bd6f84163ce763446a6febb8",
    "/KDDBTFDDFMDF"};

inline constexpr CodeSignature fragmentCode{183,
    "8a921139f7f878ff1d828b36fe237fb696a86bd79a064386084e64a94737d983",
    "/KDDBTFDDFMDF"};

inline constexpr CodeSignature projectionCode{482,
    "0652d2929eeb3e30f0ab69e984722f0b074f46182fed6cb3bd6d24c872b9ab56",
    "0EJEGE"};

inline constexpr CodeSignature submitCode{1016,
    "6302b877537a4cc7414367a3a4c8cdd6627c1c85e01c626dd1f82ca3c033639c",
    "s////Xz////S/3MIhrGiIEQIEM"};

inline constexpr CodeSignature sdlInitCode{449,
    "9dec1c2a452ed4ff8be9eaec98e87e8c3c1d382708d65f6bf9ac49357f675ec0",
    "WHfD/FRrVDEDPQDCG/iDE"};

inline constexpr CodeSignature sdlPopulateCode{19751,
    "a471a7bb17cefc43a8c4c1d26f31de543fa4c9695ad5b20ee22cb4275bcbc43f",
    "jDDIMDJDIMDJDIMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDE"
    "MDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMD"
    "EMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEM"
    "DEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDE"
    "MDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMD"
    "EMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEM"
    "DEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDE"
    "MDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMD"
    "EMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEM"
    "DEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDE"
    "MDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMD"
    "EMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEM"
    "DEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDE"
    "MDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMD"
    "EMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEM"
    "DEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDE"
    "MDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMD"
    "EMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEM"
    "DEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDE"
    "MDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMD"
    "EMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMDEMEHEHEHEHEHJ"};

inline constexpr CodeSignature demoRenderCode{42715,
    "bdffd9aedb7e3f72efdf6fe50101b5ff0be36d8d3597d76e686bff65ece128cf",
    "S/////N/3EFXpEo/viK//QZEXIJ//EFUzENV/cHPPMM/Cg/F/2/W/z/////0//c////8//zpr//l////////Uuj/////"
    "////jfh///l/lXRIU///////h//K1/N/oE///N/1///h//q/L//s///3mEHQ7///JJ/nE//PXKJUh///YJ/aE/V/A/R/"
    "//zXKJUh///////IJ/nE1/qXKJU8R///q/aJ/uE/tXKJU///rviJ/wM/qXKJU//AXKJU//N/QOS/REPPsVSJ/oE5cP7w"
    "bVSJ//JRoh////REq/5/U//FPOtiB/f/B+NE/pYIEj////TOOOOOOOXI//xV////3//q///C/hgP//lIJ////B//T///"
    "/u//T/////ilOnocQM/G//bbwWka/Xm5L5s//Mhj/Y/w1ZU/VZb/Dp///////E/X/fZ2WB5L5/C///ZWZXy//3WZX///"
    "///2JLJNEMIzRE//3////QfENNNNN//6/c///h/Cd//mmNNNNNN//4/S///d+daKX/PJJ/34hl/pY///jY////J2xvm/"
    "/P///PP/jEe//ss//////pGIHO+F//////9//6////FWbgMMkZVvJYEFFlKKPKUT1X2O//////v/Zq//I///gkQZWucT"
    "W/Tfc/////////////////////////////////////y/4t/guOYYcc/SZq/Bl/Q/nMPyUUkL/Xx4j/HjtZXfMMkZYm//"
    "f/IZUr/McMQWTaT/lZUj/NTWZcQ/Kq3l/dMUZZ5RzQQ/lpQQ/Z/lJY/t/jXQQZWbNG//////GM///UJ////////2WZa8"
    "M/MR///NE////dJ////Z/bsO/8gUX/bc8c/odEBW/w/K1TagvZUmbM////XiS/b/////////I/T0///X/j/Ck////7//"
    "I//////xE////v/DRE////EY////iY///nV////1X/WTV///iEJJEGBcIEbEiIE"};

inline constexpr CodeSignature demoResizeCode{159,
    "dcaf05a557279eea08cd92a7961abd934f966db9bf463a482bf92e16c4e94559",
    "vR4"};

inline constexpr CodeSignature demoAnalogCode{1139,
    "7246f241526f99f5c1121dca40c7afb2a572ee16fcfc1c6e9f103db74de26c19",
    "//oLL//FcGDO///SdDDuXJK//IcHDK/qdDD"};

inline constexpr CodeSignature demoOnFootCode{183,
    "ffc31be70f58c3725870535d788837c56ba0f3db4d614eb273bb7718a218a4c2",
    {}};

inline constexpr CodeSignature demoFindLoaderCode{182,
    "8fb676ea939e63352c93f4f2345d5cbf130f88cb33d66ed44279d95388e97ea9",
    {}};

inline constexpr CodeSignature demoFindDozerCode{86,
    "92e8e4620f44e1fd6e4ce90348e0f44d5ca7f2222aa57c30aa30e66b1b5b4a08",
    {}};

inline constexpr CodeSignature demoPlay1Code{511,
    "f545362e9ac96b06fcce6cf2bc7943b449d8ba340e116fcd765f516084ea6363",
    "SZOd/L/F/MH/CMVLfE"};

inline constexpr CodeSignature demoPlay2Code{854,
    "b30e41ef1465c99208e72d236491688f9dafdcb5d30c99df5acd7bade776ebe2",
    "/K/V/M//S/Tcy8NnIgH"};

inline constexpr CodeSignature demoTargetsCode{653,
    "4317894c6b399fcba3ed033265d229fa8226b64d38a775a550c8f3fb297017b7",
    "/32Y/DXfX/k+pqDEG"};

inline constexpr CodeSignature fullRenderCode{61012,
    "6d63d03590ecbd879925007adb862cf80c453605b74fa71e987bedea7fed8800",
    "S////////bb///a////////t//5//U/Y//qEFewEh//R1q//xZkEN//NFa3EME////AMUUUUMMU//Fl/z//t/r/7////"
    "//F///G///6//////5////////O6s/////////Vln//I/y/wnUVU///////E//U4/E/n///B/2///i/rz////dkEHQ/C"
    "///Iu/dOEN//o/xFa/Vdn////Udf/v////rJ/nE//qnSRUx////xJ/bE///NnSRUx///////VJ/hE/o//BnSRU/Na/J/"
    "///q//aJ/rE/9nSRU///z/AyJ/5U//CnSRU//QnSRU//d/bWS/PUf0VSJ/oE/Kfc/M/BrVSJ//ekzm////QP//x/X//h"
    "PMb/YF//yZC//C/G/jW/lYIEkE//s/W///wOOOOOOh//1V/////E//F/w///K/ps/q/o///HIJ/Q/L//G/////W//T//"
    "///Npl5kcQM//D//S//VnVOU/QOSJ/gE3//SnVOU/QOSJ/VE/eZE/QML4U3xLE/8/fO//LMLUaU///MS//BXr/u//yUU"
    "/Op//////xxLE/8/2Vn/ZWB/Hu/H/X8///PUXX/i////NUXX/////a/6JLJNEMI4VfL///X/////MqENNNNN///i/V//"
    "/1/Jt//4qNNNNNN//r//D///l/Ft//xqNNNNNN////C///p/Kt//EKm/jP7MQz/a/WJJ///5dc/xdn/wlMBX/////x9O"
    "//AMNyUUtn/Ub/R6/////JRV/zE///Ms//////vUIeF/C/////5Um6MMkXYy/B9d/l8///b/E//ZvMXU2qTU/aOc////"
    "/////////////////////////////////x//M/lyjc///I7MM/5/iMNyUUtL/yn/Qq3lo/F//nMM/x6//MTUXcgqUba/"
    "/F//j6//yUUv/Fk3/Pcg/6Uq/Jl/MuEggcW2ZcnMMkXa/F/Rj/Fj//N/Y9//cSx/Dl/55ds/N/Q9////CX6//G4/Zb//"
    "//////t///+//6iMMXUjn/Hh/H2G////x//7+////0//////LUXa/HV/VEMEE/I/K/z/Vczj///////DzU/c///////k"
    "//mE/////////H/y4sO/8//w/RgsJ/U/////////bZ/3g//5r/m//Mdc/F/F//ME/////////C//olvUUkbxl/5UU/D/"
    "FLnccM/yUU/xb/Gae///DqS/R//7/g1///b/zUU//Y3Z/pj//2/Y/9///WXX///R/Df///////////6E///9e/yE////"
    "///////////4//gdm/EhVJ///////////ASTBDEKRJJJEDEFEv/HoEDEDE"};

inline constexpr CodeSignature fullResizeCode{159,
    "32377dc66a31723af69331626cbd7dfca163836b489cfb852ae39da0afab737e",
    "vR4"};

inline constexpr CodeSignature fullAnalogCode{1596,
    "b2bae3215d15be848121dc7fce12d506877ee8e8d4db3f2b22f852a745cf534b",
    "//i/rUD//vlDDI////AjhjDDkcLL//ikDDI//viihDD"};

inline constexpr CodeSignature fullOnFootCode{89,
    "620c5e751922a96d248cb2d3cbb3ee713d9036408309349d7f95b1e4d387db32",
    "/O"};

inline constexpr CodeSignature fullFindLoaderCode{61,
    "0f890447061adc7c25535d04dbde6d0b7a83498a4de0d73ad68df127bf2af1cd",
    "Uh"};

inline constexpr CodeSignature fullFindDozerCode{12,
    "4273cb91d64fbb96e2328364bcb953dbb348d20bc5b829a6b27e5d09c6a1f7c7",
    "I"};

inline constexpr CodeSignature fullPlay1Code{837,
    "8f67946d4c0b7715769d45d601dc849b4c3e4df2be2e0a2489b5cb039b35c1f0",
    "cdO3/e/hm//OE0L/MkMVLtE"};

inline constexpr CodeSignature fullPlay2Code{859,
    "6961c1686ce0a116ea3a20ab5266074e8fd31ba61fa4b10cece139647b317074",
    "/W//eZOgH//1y3/hk"};

inline constexpr CodeSignature fullTargetsCode{643,
    "2cac7eb71b4e557f0a653792d0186efce40ac4ac910734b8db1c81566ad510e1",
    "/32Y/DXfX/k+pqDE"};

inline constexpr CodeSignature fullViewCode{6559,
    "978d4414063f3dd3bd36abecf2b0202390644c28cb79da048fd5de31030ee97a",
    "//T//////Z/j/CrEO///////O/c/N//eZEV/EKRB/////////////Pf//NE////////lJ////GO/2J/9///////K///N"
    "///////HL////////5Ec"};

inline constexpr CodeSignature fullWalkerLookupCode{86,
    "2684fb8a8d0ad8a7857fc317a6b8e6f10a8292eb2631131b8399a224799074ad",
    {}};

inline constexpr CodeSignature fullLoaderLookupCode{1075,
    "8a4e29a4ff8c8a6582818e7232d2d2e12067dfa5e3183dd852a45c7bf2d45c3b",
    "//UH/////////////U"};

inline constexpr CodeSignature fullDozerLookupCode{1075,
    "8a4e29a4ff8c8a6582818e7232d2d2e12067dfa5e3183dd852a45c7bf2d45c3b",
    "//UH/////////////U"};

inline constexpr CodeSignature sdlAttachVirtualJoystickWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlAttachVirtualJoystickImpl{200,
    "e0672a54b6b8a3b233cdcce028d903073c8603e2837f290f2e4c2beb69e680f8",
    "RBDBIBFCEFDJBTBHEDBGFE"};

inline constexpr CodeSignature sdlDetachVirtualJoystickWrapper{78,
    "ad9485c999a8239d9f8fde9a47e30545411fdce6892d37d5708014076e9479e8",
    "KBCGBKLC"};

inline constexpr CodeSignature sdlDetachVirtualJoystickImpl{200,
    "32e4a68c9d200f4d6df70505d57b43d6fa9f01b5c27583368d334fda225a4728",
    "QBDBIBECEFDJBVBHEDBGFE"};

inline constexpr CodeSignature sdlGetErrorWrapper{70,
    "4623603f20206ea0778b31c36ccc0ae58c2f85b224c002d1cd5647a833764b02",
    "HBCGBIIC"};

inline constexpr CodeSignature sdlGetErrorImpl{92,
    "6d509eaa1dcb9186d287c5853acb53dfa10068d3238cd02fee4d5a16d10fdf93",
    "HeDf"};

inline constexpr CodeSignature sdlGetKeyboardStateWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlGetKeyboardStateImpl{19,
    "25ef12765310bcefe2c61ad477725922186ff1b299c61fd9985646bb54b36a15",
    "O"};

inline constexpr CodeSignature sdlIsGamepadWrapper{78,
    "ad9485c999a8239d9f8fde9a47e30545411fdce6892d37d5708014076e9479e8",
    "KBCGBKLC"};

inline constexpr CodeSignature sdlIsGamepadImpl{212,
    "3779bcb58869a67058180adaa3df90e19ec203be36bbee03d0913debc2a881b9",
    "JDNMDcBaUDVDJ"};

inline constexpr CodeSignature sdlOpenJoystickWrapper{78,
    "ad9485c999a8239d9f8fde9a47e30545411fdce6892d37d5708014076e9479e8",
    "KBCGBKLC"};

inline constexpr CodeSignature sdlOpenJoystickImpl{3053,
    "7be39f98718f3f5a311384c44009faf42812647daf427201c9882079365b40e2",
    "bBDBIBCM4qFDNBrBCFDNDSbRDzSlRRR/eHCQ/////hHcVNVBkE1/lS/HBSBLdVBSL/SLt/EGBDNUdE/MUBLEDBGFEIL/"
    "KJeBS/SL3IIEoPn/HBLEDBGFGRE+igOIMMEPGU"};

inline constexpr CodeSignature sdlSetJoystickVirtualAxisWrapper{94,
    "a85850b676249d103aed909f229a7f191c27612597549a1bc52d45af1d77a9e5",
    "NGCGBTKC"};

inline constexpr CodeSignature sdlSetJoystickVirtualAxisImpl{477,
    "78db6d110afd4222d91faa23bd98f06ed75ef72c08099eb6ab8c8ebdcb898090",
    "QJDBIBCJcEFDNBaHDBCFDJBXDVBPBLEDBGFERGDBGFE"};

inline constexpr CodeSignature sdlSetJoystickVirtualButtonWrapper{94,
    "8267a2f714fd8ef7972bf783cd0538fecaa1e075a1aaef22caf853ad5ae1dd61",
    "NGCGBTKC"};

inline constexpr CodeSignature sdlSetJoystickVirtualButtonImpl{477,
    "c1145b8388f9d3ae5d1a45661cc6857244979b535d8dc668f0a19adda7cc41a7",
    "QJDBIBCJcEFDNBaHDBCFDJBXDVBPBLEDBGFERGDBGFE"};

inline constexpr SdlApiSignature sdlApis[]{
    {"SDL_AttachVirtualJoystick", SdlSlot::AttachVirtualJoystick, 0x34, 0x41, 0x21f, 0x236, true,
     sdlAttachVirtualJoystickWrapper, sdlAttachVirtualJoystickImpl},
    {"SDL_DetachVirtualJoystick", SdlSlot::DetachVirtualJoystick, 0x32, 0x41, 0x8d8, 0x999, false,
     sdlDetachVirtualJoystickWrapper, sdlDetachVirtualJoystickImpl},
    {"SDL_GetError", SdlSlot::GetError, 0x2d, 0x39, 0x123a, 0x1251, true,
     sdlGetErrorWrapper, sdlGetErrorImpl},
    {"SDL_GetKeyboardState", SdlSlot::GetKeyboardState, 0x34, 0x41, 0x17fb, 0x18bc, false,
     sdlGetKeyboardStateWrapper, sdlGetKeyboardStateImpl},
    {"SDL_IsGamepad", SdlSlot::IsGamepad, 0x32, 0x41, 0x253d, 0x2554, true,
     sdlIsGamepadWrapper, sdlIsGamepadImpl},
    {"SDL_OpenJoystick", SdlSlot::OpenJoystick, 0x32, 0x41, 0x27f7, 0x28b8, false,
     sdlOpenJoystickWrapper, sdlOpenJoystickImpl},
    {"SDL_SetJoystickVirtualAxis", SdlSlot::SetJoystickVirtualAxis, 0x43, 0x51, 0x31a7, 0x3268, false,
     sdlSetJoystickVirtualAxisWrapper, sdlSetJoystickVirtualAxisImpl},
    {"SDL_SetJoystickVirtualButton", SdlSlot::SetJoystickVirtualButton, 0x43, 0x51, 0x31c6, 0x3287, false,
     sdlSetJoystickVirtualButtonWrapper, sdlSetJoystickVirtualButtonImpl}};

} // namespace dtvr
