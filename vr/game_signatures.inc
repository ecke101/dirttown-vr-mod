#pragma once

// Generated from Demo build 26690600 and full-game builds 27140130, 27184849, 27290801, 27366926, 27489676, 27535554 and 27700264.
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

inline constexpr CodeSignature drawUiCode{1180,
    "8c101c6612dd5a61c942c9387df1965292c6d8db48622e80dff69ab78f43d8c3",
    "///Ba/N/W/E////f/Fr/d//c"};

inline constexpr CodeSignature uiNewFrameCode{4623,
    "16cf33f440feee089f813c14480d8fd01c1a14f3814c0b7820f3bf517863215e",
    "mKIUEW/fHBJm/GuKIbRDpBHUNBEK/jO/N8jI1QDIGIGIGIGEh/iWyWyWyWyWvWlWyWyWyWyWyUjdoUjRoUoWyUkERuVk"
    "ERuVkEUuVkERuVkERuVkERuVkERuVkEhu6IJIzILMJSNNccbN+3aJDDBS///I/FKQBE"};

inline constexpr CodeSignature syncUiScaleCode{187,
    "dfa6dd7cee2ac5bd9982efe9f2f5b81e5f7961b102d323c8c182abc208e65e92",
    "LDIMVElOXO"};

inline constexpr CodeSignature setUiScaleCode{151,
    "d59d5e30e737dea0ce32132016bda29ece5cd9082b61355509e4ebcef97cb9ab",
    "PJXMKOHBP"};

inline constexpr CodeSignature finalizeUiCode{4629,
    "411bdfcd0c3dd22b68f39c2f7b80fb2b307f71f7058b019489f6baf130ea849a",
    "eJ/vi///vEG//XIwED//cFD/dD/////x/Y/4GL//YF/DOEG//QF/c/d///amJXlbXow/ko///d/QVESVErErE/G4HG//"
    "JDaXnhwG/G/P3R//Ks2D/PlIlN"};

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

inline constexpr CodeSignature demoPlayUiCode{51554,
    "114c5275c531a1b5d75edbbe913288aa3a79987652e0ec62c678a0d2e3ee007e",
    "S//KJBXju4RdvU/cT9aJEyVNNNNNNN////94Er///iM/////////YEUE///////////////////////////////a////"
    "//////////////Y//////////////////////////Tc//I/3/////YZN/QETDBBaEVikSZMqa////3/Cc///PM/////K"
    "IP////PcSPWJn//eVMN//F//rM/R1ymOZ///StGDNLDF///////////////sSX//H/fBx+ELat2//mlkMZdEQaNOOH/Y"
    "/A///////haS/62Nb//U/IcS//wVW/sn7aNq///OoJsJv7g/B/2/S/Evh/faKbPHXHXH/Z/GHSHl2ZEi////euEyUETa"
    "eUEOaSEdLEE//////G//raS/QZ4BELEQBS/JX/BEKWEe1EKWEo/////v/////MaWJMBE2EK/N4ExfVmfI0//fh/z/hqJ"
    "BjBZZBkBtm//Y/ZciHrULcSNp/ahC/i/ZcPsU////dh4H/AnE/cJUBPnE3K8/G/WJBNBHBUo///g/O/QoKDNBqBMB/q/"
    "/ewRIYHK4//JYM/////YxPKcR//K/JDc//npEDEHaE//G9Z/ls///6/////////oKTa/PaN/pEKr/9NDG////LgNT7/b"
    "h/iVi/RVNMN4EEd/L/T///BSVhrE/YGlUELELEEan/H7EEMEPN/uaI3ooloo/kxb/6jjgjj/fjj2jj///qN/cGNB/eBp"
    "vEME/2DS6MMEEt/bbQDBR/QDBR0HjuvOUMH//WS//KMPMEHEL/r0NcSNx/EdLEMEcJ//wEJ/nSLX/NHl//LeQavj/DuY"
    "jLJk+pHHdDGIEMel///gELBPa2vT//dVDaULUU/dliVUhUEEZYdn52bbbUYERO/k0n/EXOUBXLDBHSnnE1/XnTTJV/4Q"
    "XPFHOP/DJMcRwJJEQJZqlzlZRJSRRJRJZZJJJJJJJJJphJerJIJJJJZJJE/1/YQ/RWJsaEO/JEIEt/zjjpjj/V///uE/"
    "ApxpjohSB7bJ////GJ3WDXHDEHMEEJ/pJIEEMEbga//N/BZU1y1YYfREME//AkEIGIhV//+OM/DlsnM////Qo/JM2/zM"
    "//bM//m//2yaOQM2jjYg/R/LDXHDEHHEEJLJRPJ/4/tp/BJ/IueKB/exv9/HoM/PX/NeJv//Ph/N//lmXJ/aJJEDEHED"
    "BOkJTTTQDNBJuJkTInEOJ//TRL/CEM/cJ///feTXiQ0N1///WUBSMOhBSLJIJqDGHMEERZSMEyEMez///NSychV/////"
    "///4M/U/Ekb/Gb/WBKBcZBZ/MS9ZQjYT/7HHm//uXbJiBYJ////tr/LE///////////fBGi/+/tMJJJJaJJJJJJJJJJJ"
    "JJJIJJaJEE1MMyDR0N5JwZQaMEnPPJv/r//n/K"};

inline constexpr CodeSignature demoSelectToolCode{359,
    "10aaf5af5a8bf2ced4abed5cf84883c3233b40ca87c00172403ede8c08ce71ac",
    "/o//eTG"};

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

inline constexpr CodeSignature fullPlayUiCode{84809,
    "6ea97a62150ca05d421632acefb64055f4b0f0437518c246f4cd858d000b1661",
    "S//KJJBXRQJg/PTJD/PTYI//8a/Ou/EYTM0i/EYmPI//8JWLdRevT/hM+bJ/TffYYVNNNN/////j/ZEt///E/////8/u"
    "l////////////////////////////////////////////////////////////////vEFE//////////////////C////"
    "////////////////////////////////////0///6//yD//5/6TJ/////wE///FMQgv68RYBUTDBBSUaEVi/OVBHEMEB"
    "///xG/oo/xhZ/f/z9PyZLGMjBeio3Zl/qNnU////YhmiRRi/Gg//t/C/Qhij///////////GJ//C////4cqU//o/////"
    "/T/iGDOLDF/nMPWJn/H/AQJ/j/IJ//BJSY/3Vh////JRNDGQPtZLGMjBfamayRcbai/b/xB//nB/U/DEJaMENZ//KxQ3"
    "/SjB//I/1/5rlcRZZEQaSOOHJU3///1M//j//1yu/0//ms2jNla//5oJtJ/h6h/G/T/c//MxIO/QEm461w/obKkQHTHY"
    "H/WwoVWW//bHTHYHu/MREdMrXI/////CrWE8UBHLEmUBHLEJEdLE//////5///ZXN/H/////////////////////////"
    "XdBg/8H/////jOi9ZE/j//kHJ0L///K/uMBdIBdIBiMBdIBdIBiMBdIBdIBiMB/O1MB/B3JUI/hJEETBqZ/3ZE1E/HfE"
    "bLIw3hX/fmKMQ/LB/PJBlB/IaBghHB/lpEMEJMc+nM/BKMNJMN2u1Vhze6v//9P/N/T//GKMBu7W/VJEMEJBPnE9iCbI"
    "Hb///nEk/oi1RfJBNBIB/J/ucT/T/Li0O/XKDOB/SElw/CWm/mPa/lDvBlB//Z/G/Oc//0m/IYJZ/Z5//c2dR//Pe944"
    "1/nG/KMK/dV////122i22/q3c/zxx3xx/pxx8xx////VNyEQEJ9/B///6afm//DRBO/aEKkNShNu6//y///s////B///"
    "//////saWJMBrN//I/////////o/bf////bLI/AxeRJ/caJ/b/Df//0J//dWZ//XtHZfUHL/nLEME/R//HSINKVqVxt/"
    "/kRFduMN3EEBrnn//J///M/VbLhQtmLI/MZE//I77BHEMEopEevSBHLEJ/lehi//J2KMxkQIxZ/6wMUJwkdIBOD/xMHb"
    "KksoCaX/M/G//u/IE/o/N////QMBx9z///u2LHhi/KBMLB////hLJ0VK5///////3h3qXY4/q/yWPb/LB/cWkffXB/TB"
    "MbTJDJKGEZUGMP//////y/G27///dbXB2jEMEB1Bf3E///3DN/GZcSNieBdVQHIDEBGETWhJsK/G/NDaxMMEEJdQBMDE"
    "KR/IBMDEKLJW/JCgSDhIB/a/G/M35J/tJEMEJM///a/XQ/PYELBPi31T/H//PVDaULULULU//HurVPmUJEdBSN//NdEM"
    "EBMJJMVDhRJRBhJJEgZJZJJJJJjaJ1wZJZRJiwJJOOJJJJJJJJRZZye2iJgrJIJJJJZJJJJxeen/K3hjWaeELSG///rf"
    "T/jBM/YO/7IB//////rJKTGnE///o///MM/SgBDBMBqSKDOBdnEnlB3RiBxEMEf61B//ViXW/pEnTIdEMEB+EMENTGLR"
    "DVmJERJB/mz6qM////nu0/P/a/re//HscOTM/Fx2jl2/d/W/OXDRMEf/AK3aLKEoEJYEG/KM//pvbU/JIEZEc//t/lBD"
    "EDEKLJf510RBIEZEagBSMiSBiJJ/////uEZEIEZEIEZEMaQBMPUEJ/REUEqWBMEJIEZE/OWmJYw89NJBRT2N5ZdO/Jmr"
    "4xx3xx3xxuxx//Rx2/h/62njzx23x2/qEZERmIOyEUEhpLL/flFU+BIE//QLIJ///YZgOV9ZTE/JT//t///YrE/jMMJJ"
    "JEcJOXJEDBHHEDBQDOBJyOhTPgBMBXi/+/7XUrEZ/FN/X///JaJndzaJrvNJ////E4EZEL//M/ZMaU///MBHbO/CxOLO"
    "88ROVGE/OEUE4HBMHUEJ1gEJKkFsNSfUI0////eRYJldJ/KjViRR/CJXHfEN/nz2J7dJRJ9E0M/dn2iUXg/jlJJ0OM/c"
    "ynb/k//Lq////vJ/9TDLF/SjBy/SUTVh//W/KBXaBTEHEJJEOJmHIDBHEME/Ja//HfQu/DXI6/s//oXJ////7//XJ///"
    "DpfBpUDn1//kJ///////cJZTUZZJZJJJJJJZJaJJJJJJJJJJJJJJJJJIJJaJJJRJJEEMRU/GJvPJJiPbZkBGZIB6ZzOT"
    "JUGdJBPIBHIBDBWVBq/Z/IEo/IBVwJPO/EEfkZXtBPjXKBN//B9EPaBKR"};

inline constexpr CodeSignature fullTaskWidgetCode{2936,
    "90fe19f615c041cb2aa00dddffbad119c346437e981613814ed6ea2e99688332",
    "///BBEFE/BnKLBMRLBGdOF/hBPJLJB/IHEb///CKMWUJK/DY/L0YfgFEJKHUBGGBMGJBaBJbZZZZZZBdQWJJ/wTJDLMZ"
    "JJJLJVTJDLMZJJJVTJDLMZJJJUJJJJJEsWJJp/0"};

inline constexpr CodeSignature fullSelectToolCode{1411,
    "31a992548640e0e7f2f590222c61506720b9b094ead341adc5a279c7d15ea054",
    "QqcNBe5/ZE+/ISEJBZ/Sj5cESDIPE6/aEzBbEGOBQnEjDBWIE/IEdB"};

inline constexpr CodeSignature build27184849RenderCode{62140,
    "76216514648177604ed1c46e9ee73c52697fd5e6babb74a622f7e6efa9bf6c1c",
    "S////////bb///S/////////G///C//S/Y//tEFWoEV//fqi//pZsEN//RFa7EME///wMUUUUMMU//El/r//t/j/7///"
    "///F///G///6///////K///////+6s/////////Uln//Y/w/wnVWZ/////////c/5//3/6///Z/zz////lkEHE/I///I"
    "5/VGEN//o/pFa/adn////Udf/n///////eJ/nE//tnSRUv////gJ/bE///vnSRUv///////lJ/nE/g//EnSRU/La/U//"
    "//t//lJ/rE/2nSRU///l/F/AJ//PU/4nSRU//QnSRU//f/YWS/PUfxVSJ/oE/Kfc/M/BoVSJ//fk7h////UQ//1/Z//W"
    "PMb/YF//qZC//C/G/jW/lYIEkE//m/W///wOOOOOOh//1V/////E//K/w///L/pk/p/o///FIJ/V/L//G/////W//T//"
    "///G9h5bfQM/4///j/N//K//RnVOU/OOSJ/VEv//XnVOU/OOSJ/VE/eZE/QML4Z32LE/0/pJ//SMLZaU///hSr/2//tc"
    "a/Nq//////62LE/0//CVs/cWB/Pu/P/X8///QZXX/r////FZXX/////T/6JLJNEMI/GVkL///d////7qENNNNN///c/V"
    "///z/Rt//wxNNNNNN//s//L///s/Ht//4xNNNNNN////L///s/Pt/2Km/jP7MQz/a/WJJ///2dc//uX/3dn/slMBX///"
    "////D//h/E/i//IRd/nf///Hs//////vEPSd7//////b///VJ//IHSyUUtu/Fb/J/K/P9d/oZX6MMkXYx/r/L//d//r/"
    "R///c/E/t/HvMXZ2qTZ/aOc/J/Ml///////////////////////////////////////y//E1//fMM//A/P/Jj/Fj/QuE"
    "ggcs/6Zn/Rg//IcUv/Fk3/Pc/dTZXc8/G///T/V6jc/FZc/s2/Ql3l6gqZba0MM/8W/iMSyUUtL/q/FZXnMMkXb/q/S1"
    "+W/w//K/o//////////G//l////t//0/Ph/PmiMMXZjt//qX6//P4/YVG///P////N///K/N////y//////uZXa4M/UE"
    "MEE/Dop/3/D/aS//////Y/I1T///////////AgE/////////////UlvcUkbu/bsO/8/VM//t/dg/UZ//cJ/////////q"
    "Z//Cg/U//0dc7d/Ci/////////Nl/5cU/D/FLncgcU/ub/Fab/g////ErS/T/0///e//Gj//7/dgcU//SwU/ykt/MXX/"
    "/////////f/hE///YerE/////////////////fdVVhJWy///////////3SkEJJEDEDETEXPIBDMsf+"};

inline constexpr CodeSignature build27184849AnalogCode{1596,
    "c2e1fe0d82fe5b9f50ca258e3edb81aee3bec39ef2e7e68a91836cdb7b8ccbca",
    "//i/rUD//vlDDI////AjhjDDkcLL//ikDDI//viihDD"};

inline constexpr CodeSignature build27184849OnFootCode{89,
    "6d551c9734b982e4fee64e268f893ae9fba44bafdc83ad501b8bbcc4b52ee06d",
    "/O"};

inline constexpr CodeSignature build27184849FindLoaderCode{61,
    "9578977d3c9b028796b2aebfd9aff2244fcf45dcfdaac838a6e5f0c99ad99d6e",
    "Uh"};

inline constexpr CodeSignature build27184849FindDozerCode{12,
    "6ffdda6a6e217f547a19a0237cc974175420cbbb05e4b2a25207a48fb62068dd",
    "I"};

inline constexpr CodeSignature build27184849Play1Code{837,
    "898a8ea0fe570899c6a28544c8052e98c9de57a28b1bdbcdc75a8d269c2ef3e6",
    "cdO3/e/hm//OE0L/MkMVLtE"};

inline constexpr CodeSignature build27184849Play2Code{733,
    "57cbd577bbb2f3c9e43908f76ab5fd9a3b4285721e4f8608687b6c18231bda8c",
    "/O///V/Fn/Y/CZOfH"};

inline constexpr CodeSignature build27184849TargetsCode{643,
    "426e1b157cb93e411685d9135a4cce01b8c53b3073c419aa4558b60ecb040d89",
    "/32Y/DXfX/k+pqDE"};

inline constexpr CodeSignature build27184849ViewCode{6559,
    "4d8a7cbca08a87840384108b84f67e4360df17b634f29b5d2bdb7dff66ff67c1",
    "//T//////X/j/CrEO///////O/c/N//eZEV/EKRB/////////////Pf//NE////////lJ////GO/2J/9///////K///N"
    "///////HL////////7Ec"};

inline constexpr CodeSignature build27184849WalkerLookupCode{86,
    "c7421a0a6c9181b183d3b238e8ddac7eebc83beec27fb997ad958e437adfd034",
    {}};

inline constexpr CodeSignature build27184849SyncUiScaleCode{187,
    "16f74ea876104fc7f0844b88c860d3fc9fd19550e2dc65cc5c4f2077833a8b50",
    "LDIMVElOXO"};

inline constexpr CodeSignature build27184849PlayUiCode{81828,
    "12149ff2b89fda6249dcf8466f0a08cd16f3fd20c9e39b4df4b4d8028b9b4213",
    "S//HJJBXQQJf/ORDQB/PTXI//5Z/Nt/AYTM0f/AYlPI//5JWLdRdvT/hM9aJ/TffYYVNNNN/////Q/eEr//4/////8/u"
    "q/////////////////////////////////////////////////////////////////gEFE/////////////////0////"
    "///////////////////////////////////////R///6//yD//4/7TJbE///////8MQbv68RYBMTDBBSUaEVi4p9BMEU"
    "JEB///vG/op/zZSrZ/f/x/kPuZLGMoETEJIrZl/0DVxEcXYRqXQOPUi00XN//Zl/y/H/Lcde///////////aJ/5Y////"
    "+dyTOuTJaJPUJX//n////aMPWJw6I//LGDNLDF//o//A/JJV/qMaVd//CRNDG///oYRXY/b/xB//lB//h//hlcUdbfTa"
    "aROOHJX/I///4M//fkVW////M//8nxjNjV///EoJtJw7i/G/Y/Q/9bIO/REm0/Hvw/jaKePHSHXH/W/OHSHXH1/ThEdM"
    "rXI/////QtWE4UBHLEmUBHLEJEfLEx///YWNE/C/////////////////////////WdBg/8H/////nQi8XE/g//x/DEJa"
    "MENw4/H/G/L/L/B8////////aHJ6L///M//RV1MB/B2JUI/wVPZ///6wR6PtZLGPoETEE//jXE+0/GE/HfEPbLIv3hV/"
    "8SINKVqVxt//gRFbWmJMR/LB/PBNJBlB/IcBeiIB/QWZ//Y/q/TEUJEJMdMG1///PUfLEME9d1/r/SoEEPEJRxZM//K/"
    "8///D/NG//AV////pSTMjty/E/////xN/5//spaEQEHUjM/gTUMNwu2Vh9e6/V//kP/B/T//GKMBx/Jb/LOEMEJBPHnE"
    "8iCbIC/D/BPLDEKHJ///fEk/mn+ZJBNBHB/J/ucT/T/Mi0O/bKDNB/UElw/CWm/mPa/ADwBqB//Z/O/Gc//zm/IYJZ/6"
    "EMEB/dBMQjBDJKGJaUGMRBMDEKLJRBMDEKR/fO/AX/aEKwhNw6//x///r////B//////////fJMBrN//I///////////"
    "A/Af2i/oKI+4PHQDdMEUJEWQJ/cw/va/cQMN3EEBoXs//OLHhi//H00/uXgm//fBaeoEeySBHLEJTdNa/r8/EdHEPEE/"
    "////S/G2/jx2JMzmZYNErIZ//S//P/gbW///RZ/SqMBdIBdIBiMB/KB2kEMEB1Bf2E///uDN/GZvqRNS2BaDgN3HFBQH"
    "BGETW6EqJ/E/JDaxMMEEJdZMHSWD/6IBcdIBdIBdIBdIBdIBiMBNCea/6LLNPBmDhk/C/MGMN2JEETB/Y6OJW/L/E//r"
    "/IE/n/M////RMBx9//NOEMEJIBMLBp//+/XQ/PYELBPa2qT//cVDaULULULU/6heVTmUJE5l//////HJTIBRwLnE/dTI"
    "lEMEB///i///3M/STwn/CuWYWXTEMTG////SNbBDBMBORKDNBdhBDSQ//J/HEUJEBMJJMVDhQJRBhJJEgZJZJJJJJZja"
    "J1wZJZRJiwJJJJJJJJJJRZZveJJjrJIJJJJZJJJJJE//ooKj5sYBmLnEcEMEs50/piXW/pE/2ERB/MCht/7q/0LOBIBJ"
    "DRMEYEJbZ5ISJSEG/RbLgDBbtmLI/N/mq//ZwbJM/K/HN//9//y/CREZEREZEZ/WIEZEIEZEIEZEIEZEeZGoZG/gEJqa"
    "TBHHkEE/8LIZE/ZEcEJ//////0ioEZEGDEDEKLJ/tXTGLRDVmJERJ9VLOBIEfFPRpLIJ5LRG2U///3BHcB///K//YWvJ"
    "ZgOV9ZTE/JT/gM/bl2iTLgBMBmJJYn4/uXfzEZnPEN0DFVmEUJJ/L9GNTdMPJEMOG/pZdWJWWJOQJqLT/VbEZEfEZEfE"
    "ZEcEZE//JMd/6wfT/jBLEM/////htROL5WfSEZEXIEZEzHBHHZEEpGEWRiB/rN/UZMOfJO////YX/M/GEJbInXJagBKJ"
    "fJSBiR/VIn/j/IZaQKEUMK/HJMDdMPJEDBOccWJJ/s0jTDLFkQDNBJy//R///asE/TMRJJJJTcJOWkkRg/NJ/BJ///tB"
    "GM/gwmb/sJ//J//tJRJRjViRR/biXHwm//gJ//lUSTVhkhIJ///iB/o//fJ///EU9a/ZBPaBTlPJEEJJc//CJ/Yd//CJ"
    "///LQw/CXI5/uz///////2JJZZZJZJJJJJZJZJaJJJJJJJJJJJJJJJJJIJJaJJJJEEkZEPtRPJJIBIBPEmUJ1RBmfEcU"
    "dBVEPaBPMql/aXPJgOTREbBtYsJBPMRvlue4MP/YEYZTJlYM/me/KEPWPPFBd/3JUP/j"};

inline constexpr CodeSignature build27184849SelectToolCode{1411,
    "c0e31450d3c3e814fe2a2935d50f313e7876d09107fb66c2f0f524d8e67db476",
    "QqcNBe5/ZE+/ISEJBZ/Sj5cESDIPE6/aEzBbEGOBQnEjDBWIE/IEdB"};

inline constexpr CodeSignature build27290801RenderCode{50853,
    "88e8cefe3aa8c92b09d9b5d585f60a5bead944454d34245ae6f206152b4b5c8a",
    "S////////IT///a///////w//4//P/V//fEFewEp//Kfq//pZkEN//ZFazEME///3HPPPPMMP/8g/r//d/b/z/////5/"
    "/y///r//////z///////7uj////////rfh//N/v/lXRIU////////f/d//3/1///g/wz///6eEHE/J//75/9OEN//g/p"
    "Fa/edn////Udf/v///////AJ/nE//gXKJUe////kJ/bE//8XKJUe///////JJ/hE/Y/vXKJU5S/J////o//HJ/rE/tXK"
    "JU///W6wJ/xJ/oXKJU//AXKJU//N/FOS/MEPPpVSJ/oE5cP7wYVSJ/+Rom////JE//0/U//SPLU/YF//yZC//C9/bW/l"
    "YIEkE//t/H///oOOOOOOh//1V////3/2/g///C/hn/h/Y//8IJ////K//G/////W//T/////NuSnucQM/N///R8//C/+"
    "XSBU8OSJ/SEn//DXSBU8OSJ/SE/Oi/RMLwW//AO//FMLWaE///Omn/e//dZb/Gp////////zNZ/JWB/Ee/E/R0///QWZ"
    "X/i///9WZX///////BJLJNEMI/BNRE//////Tdc/xdn/HdEBW////+/s//h/E/aXa/gr//js//////YEPSa/F//////e"
    "//A///KO/3MUyUZtm/CL/G7WmgMMkZY/b//F//z8///f/E/pkQZWuaTW/UOc5L/m////////////////////////////"
    "/////////g//Cq//JL/mQ/Kq3lypQQ/wsQQ/x2Wc/t/gTWZcQsWTa/gMPyUUtL/txuOYYca/0Wq/Jl/2TWWj/Fkn/Pcv"
    "/Dj/Hjb/9/VyTMY/G//XUcfMMkZa/mJS//8K//////////C//i////m//j/ER/EWXQQZWb//Oc1/3NG///B//z9////0"
    "/////yWZa+V/VEMEE1/e0//Fe///////Q/Gb/R////////8o/NYE////////4N//pE/PclvZUmb7//t/RgsJ/U/bZ/Yg"
    "/Sr///Jdc4a+f////////ilT/zZU68LqcQZU/gT8ae///HiS/O/26///WTWW//M3Z/bg//2/s/F8UX/////////ZI//i"
    "//F/////////////XE/QtVVJvVe//QKnBDE"};

inline constexpr CodeSignature build27290801SubmitCode{1048,
    "35fde71b2167172774a2bb5b1cc3b369bfe3da57e586a0bc273e9e39d938c374",
    "s////Xz//3/zG/nLIjrGiIEYIEM"};

inline constexpr CodeSignature build27290801AnalogCode{844,
    "1f1176430ad95cb02d2f75697383a01f77ac567dfe953e9b56eca26cabf55a88",
    "/4/H7V///fpTK/q/Jq"};

inline constexpr CodeSignature build27290801OnFootCode{89,
    "f2d0e0071b20bdea5f344c53eb0771dc3e89372068b563c18a1103ec9d475de5",
    "/O"};

inline constexpr CodeSignature build27290801FindLoaderCode{61,
    "ab9a26e8d42cb8935b4513160fb1e0ae6117afd12b95bc2901172552db7746a0",
    "Uh"};

inline constexpr CodeSignature build27290801FindDozerCode{12,
    "24ff606f3c6c86cba442ce9737f86d0c108bb89fb157f9b48829426934a3724c",
    "I"};

inline constexpr CodeSignature build27290801Play1Code{981,
    "515b1df0cf50c6a19c55d2e9ea18fe7b1ce7d1a2975efe048b40ef9e37cc1de7",
    "cdO3/e/hm//OCuV/OjL/TkMVLtE"};

inline constexpr CodeSignature build27290801Play2Code{845,
    "ce1ec2a90c5371ff085869d724d7a44409427dbb0720e9976a3d58dcbaae9877",
    "/X//eZOfH//05x/Yq"};

inline constexpr CodeSignature build27290801TargetsCode{643,
    "e22e26b36bd17db51c62fcac3f44cf57e8bc1939807e92f66ace0d91030e79b1",
    "/32Y/DXfX/k+pqDE"};

inline constexpr CodeSignature build27290801ViewCode{6559,
    "9c3da72404ee20cf4a7bb832f76efb3b57bf380f94c1cece6cf5c7dd06f4a92c",
    "//T//////X/j/CrEO///////O/c/N//eZEV/EKRB/////////////Pf//NE////////lJ////GO/2J/9///////K///N"
    "///////HL////////7Ec"};

inline constexpr CodeSignature build27290801WalkerLookupCode{86,
    "ca2e45fdba0c3895ecff080e95100b1a1d93be81c4c719b72251c876376f445b",
    {}};

inline constexpr CodeSignature build27290801SyncUiScaleCode{187,
    "16f74ea876104fc7f0844b88c860d3fc9fd19550e2dc65cc5c4f2077833a8b50",
    "LDIMVElOXO"};

inline constexpr CodeSignature build27290801PlayUiCode{92339,
    "e05f510818a14764c26ffd2e2d8c4053e002d45f15d932960c41b88641c9aa7f",
    "S//aJBXSRJh/mJVDQB/fTQJ///Fc/EbR/CXTN2f/A2BGcUJ///FJXMdR+U/hM/DcJ/cffYYYVNNN//////G/uEv///g/"
    "////8/zq///////////cEcEJM/iEUEJ//////////////////////////////////////////////////8////yE//M7"
    "////////////////2////////////////////////////////////////////H////E//yD//w/7TJ/////wE////7MQ"
    "rv6/NSYBRYDBBSUaENO4q9BPEUEJB///9G/nm/o///4/////YZ/f/4/ds5uoEni9tZl/nmDVmicUurXZois0XO//Zl/X"
    "////u/////rhij/////////////sd/////dcdcTMqUUfZqc3muwmu//o//L//////bDgtMPWJn/t/fGDPLDF///Z/KJf"
    "/lMZd/GJ////ydRcO0/LbBa//CB//R//rcUdsfYaaROOHBMX/F///1M//jVWl//u//H/bZ//9MkNqZ//uoJtJr/Am/G/"
    "X/d//HjIO/QEm8/Hvw/tcKewKUHZH/P/S/A/QIVMvXI//tsWEjtE/a5wSBHMEJE/NUBHMEmUBHMEJEnMEEs////////d"
    "aEE/E/////////////////////////FdBJcVi/yV/////bMi/AbE/j/bv/A9441/G/h/DEGiRJ///5N0L///1/8H/IuU"
    "YPMBi6ScUIa/bJEETBScZZ///5zQ1s4qoEucWM//hbE/Gz7E/HfEPbLIx3hZ//HSIObsVuk//fRFfdmLMRuByBNBYBlB"
    "naBghHB/G/eEPEEJMcMGo///LhYlMpV/ZTxDcLtize6/H//3P/K/V//GSTMVBl/Fb/HOEMEJX//5/bs4qoEucWMZ2UR/"
    "/K//I//z8G/xdJ/////ILTlvybJ/H//yZ2N0E//////tg//WEH/ChO/Vavh/dEK4sWf///N//N////////h///8/////"
    "m//////////7+3/E/t////y/////R////////yMBTZE/1///Zro/Sa/pH/1b/AUQEgy/Ha///Q/tLHhi///kXKMNvNEg"
    "E/JTyRnn/k//gm//fBGS/VwSYh8/EdPEUEJ/////a7s/V2LM0oYYaa5IaO/uIBPXEgD/jakUMHdIBeDBdIBeDBdIBeDB"
    "dIBeDBdIBeDBdIBaVChOWBRVd//u/////kPHQDdXEPEEXTJ/QELBPV13L6j//yDacLULULU//JliVTeUJEJV/XQ/P6/m"
    "+RrTfZ/QtWTYWTEP///4EMEB/eOEMEJdBejCbSCZ9/BQMDEK//I///jEo/s/FXONBqiBn/b/AT/T/Ji/AlKDPB+Elw/C"
    "Wm/mPa/uDvnpUYEBp/0/n/LT//1m/AgZZ///+BMQjBDJKGJZUGMRBMDEKLJRBMDEKR///////f/FZ////A////4B2jEM"
    "EB1Bf4E///xDN/GZvqRNS2BaDwN3HFBQHBGETW9EuL/J/RDR5MMEEJpDh/C/MRl/Md//+LPIB/6///3M/KC/GLBDBMBc"
    "KlrsGYBDUQ//NQMJJMRuBhJJEgZJZJJJJJZjaJ/EwZJZRJiwZJJJJJJJJJJJ8eZ9eJJjrZZJJJJJJZxiJJJE///RWY/H"
    "/I//x/IE/tW///yMBx/I/ZPTVhN/RcLnEqLnE/NbeEMEBPHnE77//mEMEB//RXW//eJNOZChJB/L/r/i/YmmLZJTDWRJ"
    "G/k9IhLB/EDYBIEK/WrqxbQ/NLDWu////////DDYBJVKL/HEUEJQOTJ6nrZGcZG/oDY/uWDEDEKLJ///TB5LL/fMbOGY"
    "s/Z//eTNTdMPJEVEZ//e/1RR//cuWs/CEJqIWN//8/vM/J/O/EtEZEREZEQEZEIEZEIEZEMabBHHkEE/8LIZEIEZE/OI"
    "EMEgEN0DFVmEUJJIEZE1JGi/et0qLL/hZJfiaJOrNXZpeZd/EX/8WJ/H/Wp4nfT/eBLEM//JIEZEfEZEfEZEcEZE////"
    "JQar///sEpNNNNN//UdMDJHZEJER/C1LEZEIENTGLRDVmJERJJbKN//JRUS//////Nw1J/uIMN/0F//TJEIJIEO1bJbZ"
    "Wt//MqLb/VN/X///JaJndzaJrQQWEZE6HBHHZEE/EGJiIJ/nU///3BHqdhQyid/rcJmJ///N0NO0M/f/I1W/j3/kzOV9"
    "ZTE/JT////NjVihRR/biXHwmQ/i/nyJM/c2Teiv/4WWyJ//T///crE/TMRJJJJOlDPBJyOcXJMDdMPJEDBTO/hmJLdHP"
    "EJGBkeoBOOJJ2JGTDLF/////sB///E1//////MJ/m/QyU5J////+W/KDY//9JlJ////89a/ZBPaBTlPJEEJJ4/9/s/oU"
    "PJeBDBdBDBSBO///OEJZZZZJZJJJJJZJZJaJaJJJJJJJJJJJJJJJJJJJJaJJJEEVJJZRRiUIBPcfRJPMhUEUPPJaJYjS"
    "cEXJEJnRl/AUEUrZ/AEcGeJJknXIBfuOTJZOXq//I/UJXJEXJGYBjq/ZU/EOJJIBXv/tEHVBSlMJBSaUNBVP/aR/F"};

inline constexpr CodeSignature build27290801TaskWidgetCode{7721,
    "5a57949f8b16a9c5e2fbec66b60ee2bb7f6ae49b74b89b643cd2808a5e3066bb",
    "///BBEFE/BnKLBMROBGdOF/eBPJLiB/LHEb//1KMWUJK/byo4YfjFEJKKUBGGBKGJBaBJbZZ////SSjhvii/wTJ/Q2//"
    "/f+aiLmRBQc1cmcdTJ/Y8///b0amVTJ/Y8///a0am/W/U7s/uvp////Ag1/eep/dep////////////////////////+B"
    "DBkWJJJJEcJJJFBDBym3lBDBOBtNBDBm"};

inline constexpr CodeSignature build27290801SelectToolCode{1547,
    "cd94719e5df035c21d931ad099ce38f728fe4e436ec7a6cdea5f1debf4a77aca",
    "QqcNBe5/ZE///MSEJBZ/Sj/CcESDIXE/FEGOB/K/aEzBYnEdDBcIE/AEdB"};

inline constexpr CodeSignature build27290801BindingDefaultsCode{624,
    "24b05fb769ba4f770d0309c4ca30e78946f171272c70095536b0470dd47488de",
    "MHQBQIEEEDIIHRPDDDDDDBMBKDDGYIDDDBDBOBDIEGGGPJDIEMBHEDDJFDBJ"};

inline constexpr CodeSignature build27366926RenderCode{50853,
    "778a8dd9da08bc3fc72c4312eb16a673a728f59cdd3d4c74cff44789ee871be6",
    "S////////IT///a///////w//4//P/V//fEFewEp//Kfq//pZkEN//ZFazEME///3HPPPPMMP/8g/r//d/b/z/////5/"
    "/y///r//////z///////7uj////////rfh//N/v/lXRIU////////f/d//3/1///g/wz///6eEHE/J//75/9OEN//g/p"
    "Fa/edn////Udf/v///////AJ/nE//gXKJUe////kJ/bE//8XKJUe///////JJ/hE/Y/vXKJU5S/J////o//HJ/rE/tXK"
    "JU///W6wJ/xJ/oXKJU//AXKJU//N/FOS/MEPPpVSJ/oE5cP7wYVSJ/+Rom////JE//0/U//SPLU/YF//yZC//C9/bW/l"
    "YIEkE//t/H///oOOOOOOh//1V////3/2/g///C/hn/h/Y//8IJ////K//G/////W//T/////NuSnucQM/N///R8//C/+"
    "XSBU8OSJ/SEn//DXSBU8OSJ/SE/Oi/RMLwW//AO//FMLWaE///Omn/e//dZb/Gp////////zNZ/JWB/Ee/E/R0///QWZ"
    "X/i///9WZX///////BJLJNEMI/BNRE//////Tdc/xdn/HdEBW////+/s//h/E/aXa/gr//js//////YEPSa/F//////e"
    "//A///KO/3MUyUZtm/CL/G7WmgMMkZY/b//F//z8///f/E/pkQZWuaTW/UOc5L/m////////////////////////////"
    "/////////g//Cq//JL/mQ/Kq3lypQQ/wsQQ/x2Wc/t/gTWZcQsWTa/gMPyUUtL/txuOYYca/0Wq/Jl/2TWWj/Fkn/Pcv"
    "/Dj/Hjb/9/VyTMY/G//XUcfMMkZa/mJS//8K//////////C//i////m//j/ER/EWXQQZWb//Oc1/3NG///B//z9////0"
    "/////yWZa+V/VEMEE1/e0//Fe///////Q/Gb/R////////8o/NYE////////4N//pE/PclvZUmb7//t/RgsJ/U/bZ/Yg"
    "/Sr///Jdc4a+f////////ilT/zZU68LqcQZU/gT8ae///HiS/O/26///WTWW//M3Z/bg//2/s/F8UX/////////ZI//i"
    "//F/////////////XE/QtVVJvVe//QKnBDE"};

inline constexpr CodeSignature build27366926OnFootCode{89,
    "7314ad8755a249ec37017acd72523456410c1a55ac5b1929b73aad17979986ab",
    "/O"};

inline constexpr CodeSignature build27366926FindLoaderCode{61,
    "5c479f971d28b9abb72b88163c6442233cc9b94f6794063dbd184320a0520215",
    "Uh"};

inline constexpr CodeSignature build27366926FindDozerCode{12,
    "7ea3c6201b505d0ba6bc134112e6e88321110e44f73c2069e4cec740f004cc6b",
    "I"};

inline constexpr CodeSignature build27366926Play1Code{981,
    "74d8bc1e396437e60495df9e2d166ad685e4b215b409097017edccb0ab60cc80",
    "cdO3/e/hm//OCuV/OjL/TkMVLtE"};

inline constexpr CodeSignature build27366926Play2Code{845,
    "594e68a5ad730d82cc4e3734848ede1d0c28cae77e4815c2393a2c50ade03dd5",
    "/X//eZOfH//05x/Yq"};

inline constexpr CodeSignature build27366926ViewCode{6591,
    "57a3bda0eaf5036a50502c0c233e92d6e8a5c3214e9ced6dfd491cc340a30fe1",
    "//T//////X/j/CrEO///////O/c/N//eZEV/EKRB/////////////Pf//NE////////lJ////GO/2J/9///////K///N"
    "///////nL////////7Ec"};

inline constexpr CodeSignature build27366926WalkerLookupCode{86,
    "e647070a813a51c198a8a9b7aa14b520290cda534d1cc4bf782c2623948229eb",
    {}};

inline constexpr CodeSignature build27366926PlayUiCode{92165,
    "774348f537a3b60c295d83feaa3347dcdce04debadb7a9e8fe0d86f16bcdd6bc",
    "S//aJBXSRJh/lJVDQB/fTQJ///Fc/EbR/CXTN2f/A2BGcUJ///FJXMdR+U/hM/DcJ/cffYYYVNNN//////G/uEv///g/"
    "////8/kq///////////cEcEJM/iEUEJJ////////////////////////////////////////////////////////bE//"
    "Y7////////////////2////////////////////////////////////////////T////E//yD//w//ATJ/////wE////"
    "7MQrv6/NSYBRYDBBSUaENO+////E////49BPEUEJB///5G/nm/4dXEUEJq9Z/f/4/vs5uoEni9rZl/nmDVmicUurXZoi"
    "s0XO//Zl/X////u/////rhij//////////////Nd/////ecccTMqUUfZqc7rmvmu/6//Q//////TDgtMPWJn/E///I/f"
    "GDPLDF//I/KJf/lMZdg////0dRcO0/LbBa//cDYB///V//xLPm5UdtfYaaROOHBMX/Q///9M//MkVWh//u//H/bZ//9M"
    "kNqZ//uoJtJr/Am/G/X/d//HjIO/QEm8/Hvw/tcKewKUHZH/P/S/A/QIVMvXI//tsWEjtE/a5wSBHMEJE/NUBHMEmUBH"
    "MEJEnMEEs////////daEE/E/////////////////////////RdBJcVi/yV/////fMi/AbE/j/c22/A9441////lN0L//"
    "/1/YB9/LdPEUEJf/RH/IuUYPMBi6ScUIa/fVGFEETBScZZ///2yQ2s4qoEucWM/t/gbE//F/DEGiRJOz7E/HfEPbLIx3"
    "hZ//HSIOKVsVuk//fRFfcmLMRuByBNBYBlBnaBghHB/G/eEPEEJMcMGx/SUlMpV/ZTxDcLtize6/H//3P/K/V//GSTMV"
    "Bl/Fb/HOEMEJBPHnE4jCb/Cx/BQMDEK/L/T//6Eo/sn9/sXHNBqiBn/b/AT/T/Ji0OlKDPB+Elw/CWm/mPa/nDvn/DYE"
    "B9//E+/Ea//1m/AgZZ//////72Js4qoEvcWMkR//K/3//6/IBMQjBDJKGJZUGMRBMDEKLJRBMDEKR/ZG/6d////QPTov"
    "ybJ/H//yZ2N////////Bg//WEQEJp///////m/VX/dEK4d/NPIC/LsWf///B//N////////h///8/////m//////////"
    "7+3/E/t////y/////R////////yMBTZE/1///Zro/Sa//BH/1b/AUQEJy/Ja//7/TLHhi//CMNvNEgE/JT//ehX4hTnn"
    "/l//Ym//fBeYhRgSOS//////k7sxX2LM0wYYaa5Ia//////L///EBPXEgD/5WOYMH///0////dRZ/cB2jEMEB/DIBeDB"
    "dIBeDBdIBeDBeDBdIBeDBiMBiMBQBf4E//YEZ/mDN/GZvqRNS2BaDwN3HFBQHBGETW5EuL/K/RDR4MMEEJxVCh/mLDWz"
    "QSDh3B/K/MRJfVd//u/////kPHQDdXEPEEXTJ/0OEMEJx/XQ/PU///GELBPV13TbU/J/1DacLULULU//JliVTeUJEJpB"
    "JLTR//vUhLEMEU+/6///3MXkuLnE/1EMEBpTfi/HtWTZWTELSG//pB/h/RZpKYBDUQ//N/KEUEJBMJJMVDiTJRBhJJEg"
    "ZJZJJJJJZjaJ/EwZJZRJiwZJJJJJJJJJJJ5eZ9eJJjrZZJJJJJJZxiJJJE//cBDBMBcKltsJY/H/I//x/IE/A/E///yM"
    "Bx/I/ZPTVhNLnE/QEMEB6bLEMEZ76B/JZC9//YXW//eJNO/k/Z/FmmLZao/L/ADYBIBJDWRJIEKJjLBJM/M/R///A//G"
    "EZEREZE/O/E/PEJLtabBHHkEE/8LIZEREZEREZEREZE4ZGcZGIEZE/ObEZEIJGiGDEDEKLJRWENPDvPJE///fNTdMPGs"
    "/Z//euMmfT/eBLEM/et/+/8/H/Wp4ZqLL/hROG0aJOO0NXZpeZdyJWWJ5EZEfEZEfEZEZEZE/i////aQaJ/BJQR//3/R"
    "/BWs41+1MENTGLRDVmJERJJTp//J//EML/cDYUUS////y/OE///3bcIMN/wXbZWt//MqLbVGJ/KMOMDJHZEJJ/NN/X//"
    "/JaJndzaJrIEZEqQIEZE1HBHHZEE//iKN/mJLU///3BHgTdTEUOJdgQyidqSJg/1M/b/I1FOGF//TJkJZJ/L0NZ/j/2z"
    "OV9ZTE/Ac0gR/biXHwmW/EjVi+fM/c2Te/k/AlyqWkxJ//T///ZTO/hmJLdHPEJGBQDPBJyJJMDdMPJEDBOccmZJJ80J"
    "zTDLF7B////nJ//dB///JJ//dDYIB/////GJ////nU/s/s///QJ//2///TJ///mBGBaBDB/////R/Oa/4rE/TMRJJJJU"
    "QBPaBTlPJEEJJ/NGW/KUPJOgJJJJZVjP1ZZJZJJJJJZJZJaJZJJJJJJJJJJRJJJJJJJJJJJJWJJJEEXFByPfEXJJJkYW"
    "EXJblGKPJbUoPREe0TJUETRdeeR//wBTjErlIBPQ/oOJJS1PpJER/HP4vPk/OyJBdffJJ/hEHVBPPTUPJUN/EYBNBqx"};

inline constexpr CodeSignature build27366926SelectToolCode{1547,
    "464a51296b0f1b62b52f771002b6e0e1d60f1c7db30a6a962bb61b86403e7ccb",
    "QqcNBe5/ZE///MSEJBZ/Sj/CcESDIXE/FEGOB/K/aEzBYnEdDBcIE/AEdB"};

inline constexpr CodeSignature build27489676RenderCode{50776,
    "3c658ac93d7c0252672e51e24de9a8cb51d3b289da6e013759575fe984496f09",
    "S////////IENsNBEES///L///////x//4//P/V//fEFewE/JETK/ApZ//hFa4EME///kHPPPPMMP//Vg/r//m/b/i///"
    "///T//+///5//////2///////r0m/////////jih///6/lXRIU////////s////UQ/s///i/wz////EmEE/G///C//lO"
    "EN//g/pFb/Vdn////Udf/v//////5J/nE//WXKJUe////kJ/bE//sXKJUe///////KJ/hE/Y/uXKJU5S/J////n//IJ/"
    "rE/tXKJU///W6wJ/xJ/oXKJU//AXKJU//N/FOS/MEPPpVSJ/oE5cP+wbVSJ//JRom////Z//fMI/Q//SPb/YF//yZC//"
    "C9/bW/lYIEkE//q/H///xOOOOOOi//1V////3/2/g///C/hn/h/Y//8II////R//G/////W//T/////NuSnucQM/N///"
    "R8//C/+XSBU8OSJ/SEn//DXSBU8OSJ/SE/Oi/RMLwW//AO//FMLWaE///Omn/e//dZb/Gp////////zNZ/JWB/Ee/E/R"
    "Q///0WZX/i///9WZX//////+JLJNEMI/BNRE//////Vdc/xdn/HdEBW////+/s//h/E/aXJ//0a/j///Ns//////mENU"
    "F7//////v///KO/3MUyUZtm/CL/G7WmgMMkZY/b//F//48///b/E/pkQZWuaTW/UOc5L/m//////////////////////"
    "////////////////M/2q9/Kq3lyL/my/Ow/wTM2Wc/t/pTWWj/Fkn/Pc/WMPyUUtL/t2/Dj/Hj/FuOYYca/0Wq/JlfYg"
    "//nsWTa/NTWZcyQQ/xpQQ/wvUcfMMkZaiJ/g//8K//////////K//l////W//r/ER/EWXQQZWb//Oc1/3sG//j/a//i/"
    "///m//////BWZae/mEMEE1q/Y/QP/i////////9e////////3o/GYE/////////4/C/FE/MclvZUmb7//t/RgsJ/B/uZ"
    "/xg4r///Edc/mV////////gdolT/zZU68LqcSVZU/gT8a////TiS/O46///mg//2/sQTWW//M3Z/s/QXX/////////MI"
    "E////QO/////////////tE/QxVJWtVV//NKLBDE"};

inline constexpr CodeSignature build27489676AnalogCode{1364,
    "f1f8175435861bbbd2ae98c696390a6e896e214e3fe897ab5dbadb7260c98a6c",
    "//X/Jcpy/HmTK/xc6y/HmTK//Q/sq/En"};

inline constexpr CodeSignature build27489676OnFootCode{89,
    "cd95ad1bfed68b0313095b5de31710c7b0028634b4724c3899ab8b027bbb517a",
    "/O"};

inline constexpr CodeSignature build27489676FindLoaderCode{61,
    "1d943c04720a0e00a2b3d3c82d96d9e4ba8a991938b7ace2968df6d82f55bef7",
    "Uh"};

inline constexpr CodeSignature build27489676FindDozerCode{12,
    "1f8878a5ee0ff15bec003f586437d4f21f8c53738518873a66cc62d6dfec8656",
    "I"};

inline constexpr CodeSignature build27489676Play1Code{981,
    "64fb6047b6df2efcfd97dcf48bd8193592de1a04d50bb59717e4ce04690909fe",
    "cdO3/e/hm//OCuV/OjL/TkMVLtE"};

inline constexpr CodeSignature build27489676Play2Code{845,
    "e5eb1ba68d6c28853a1e75b2427e6ff4c67715d10be3d9a2e8d94109f7cf7c95",
    "/X//eZOfH//05x/Yq"};

inline constexpr CodeSignature build27489676TargetsCode{643,
    "fb8f92d330ab5a08930a7555d116cdbf39f8fc17df494f729a68eaae10f5327b",
    "/32Y/DXfX/k+pqDE"};

inline constexpr CodeSignature build27489676ViewCode{6599,
    "c56b4babe227f87f6607d6276f5b9eeab95cff92f57bd9b48d52054c550ce3bb",
    "//T//////X/j/CrEO///////O/c/N//eZEV/EKRB/////////////Xf//NE////////lJ////GO/2J/9///////K///N"
    "///////nL////////7Ec"};

inline constexpr CodeSignature build27489676WalkerLookupCode{86,
    "98e0de522cf3b9a6064f61ff80a489579fb4e1eb0fcd7c556ffcc4a7acdfffa4",
    {}};

inline constexpr CodeSignature build27489676PlayUiCode{95225,
    "a4ca58a6acac346c7a2f56f0c5db9916e9a1f9c4ad9b38fe0d0438ad02fbb80b",
    "S//aJBXRQJg/OUI//8JJ/UZWcJTDQB/dXQI//8a//1nZBJ/AYTM0f/ALvRevT/hM+bJ/cffYYYVNNN/////j/kEt///x"
    "///////C/kt//////////1dXEUEJM/lEUEJJ////////////////////////////////////////////////////////"
    "/bE/0////////////////3////////////////////////////////////////////////T////D//yD//x//CTJ////"
    "/zE////4MQbv68RYBRYDBBSUaEMO8////E////49BMMUJEB///XG/oo//HZ/f/q/t/SbOqi9lZg/j/YPQRfis//WSbOu"
    "UUUJPJvl/jiDVmicUuzfppix0XN//Zl/X////q/////vhij/U//////////////Wd/acshcJPUJX/2//Ol//////FDgr"
    "MPWJn/E/A/XGDOLDF////L/JJY/PMdaT//////Ac///vdRcO0/LbBa//bLOB///Y//xLPm5UddkdaaROOHBMX/N///1R"
    "//OkVWW//y//G/ja//9MkNea//0oJtJw/Bn/G/X/b//GjIO/QEm4/Hvw/obKevKTHYH/Z/a+/QIVTrXI//jrWEisE/Z4"
    "1SBHLEJE/SUBHLEmUBHLEJEnLEEs////////bZEE/D//////////////////////////////YdBJkVg//BH/////eMi9"
    "ZE/g/c22/A6331/jN/DL///s////7B9/LdMMUJEf/LH/HvUYPMBi3ScUIa/hVGFEETBScZZ///yxQ0/SbO/5/AZE/I0/"
    "j/DPDdMErE/HfEPbLIw3hX//CSINKVsVuk//bRFdbmKMQuByBNBXBlBmaBehHB/G/eEPEEJMcMGn/SUlMpV//MTyDcKt"
    "hye6v///+P/N/T//GSTMVBl/Fb/HOEMEJBPHnE9iCb/Bx/BPLDEK/K/T//5En/oi9/vXPNBqiBn/b/AT/T/Ji0OfKDOB"
    "+Elw/CWm/mPa/uDvk9TEB9//E+/Ea//0m/AgZZ//////+2J/SbOmR//K/+///C/IBMQjBDJKGJZUGMRBMDEKLJRBMDEK"
    "R/ZG/5agy/////////////DPTnuybJ/H//yZ1NyEQE////////fJY/VX/dEK4d/JPIC/IsWf///H//N////////g///7"
    "/////m//////////q/S1/C/r////4/////R/////////JMBXYE///2/LrsW/Oa/oH/6b/AUQEbx/Ha///CQMNvNEgE/J"
    "T///yLHhi//K0gNXVmm/l//gm//YBNOS/VSbzn/////Z736x2KMxpYYaapIZ/////ghBPXE///KOYMHcOD/mW///8///"
    "/0IBeDBdIBeDBdIBeDBeDBeDBdIBeDBdIBeDBQBf3E//YEZ/kDN/GZvqRNS2BaDwN3HFBQHBGETW8EsK/I/NDR4MMEEJ"
    "5B2jEMEBu/RCf/mLLNteaDhO3B/K/ORJfUd//s/////jPHQDdXEPEEWRQ//WOEMEJJ/XQ/PU///GELBPd23TbU/J/1Da"
    "ULULULU//HliVTmUJEJyIBJKTMGMG/HUgLEME/1+/6///3M0LnE/1EMEBfoTen/U7WTWXTELSG//y/TBTBDBMBJ/RZpK"
    "YBDTQ//Q/HEUJEBMJJMVDhRQRBhJJEgZJZJJJJJZJZJZRJiwZJJJJJJJJJJ5eZ9eJJjrZZJIJJJJZyiJJJE//sKk0sJX"
    "/G/G//u/IE/oa///xMBx/I/ZOTVh/AEMEBGLnE/MEMEJb/L6pQJJqChYQB///CXWe//CJLOeW/9/ZlmLZarjLBG/JS3L"
    "OBIBJLRMEIE/R///A/7vBJM//SEcEJ/T/DKEZEREZE/cGbEUEJwj/KURJEJBW/K///Ij////THfQDaPqiaDKJoEJmtZG"
    "/gMabBHHkEE/6LIZEREZEREZEREZEcZGfEZEGMbJR///NEZEJENPDvPJEcDoEUEJGDEDEKLJO/ml/FMVs/R//N0NTZZZ"
    "ZZZpeZdiNTdMPfWf/ZBLEMlOGy/7ipLL/f/D/S4/F////AXw/Hs/lJ/V/DRJIEZEfEZEfEZEaEZE/tfFUQEJTXTGLRDV"
    "mJERJrLLY//S////1DY/KxOVv03v0006TBW0B//sOWE///eM//VbJb5uel/uvLbVOEME/FN//////QtB/SZBMDJHZEJJ"
    "QEZEYL/YHBHHZEEfEZE//8C/LKNLU///3BHgTdfQxid/eJndQdXEUIJJXjB0M/b/F1aJmIJg/a/jh5NGF/8Jm/A//JOV"
    "9ZTE/Dc/B4jViRR/3iXHwmR///XaJnkzaJrQ//NM/cuYe4+/izOkokQDOBJyJJMDdMPJEDBOcWW/hmJLdHPEJGBcJ//J"
    "///As///eJ//OJ////YJtOJJ/PKE/G//////PJ/////wJ//vJ///+//la/4rE/TMMJJJEUQBPaBTlPJEEJE/K//8/s//"
    "K/WDY4kIBGBGBJBDB//sZZJZJJJJJZJZJaJaJJJJJJJJJJJJJJJJIDPJaJJJEEnRRcEJZdIBKMJeJaiYOOJJSRJYbOR6"
    "JJPJUJPlfkEeh/ZEwJefkPJEoIBXYjXJc0RJcJpWBPP/YrJuEUyUEhfUU32fEXJXq/vhW/OJBB2BS/oU/GIBVUj/OaEH"
    "VBMUU"};

inline constexpr CodeSignature build27489676SelectToolCode{1411,
    "be39b737997340fa26bc69c93c42aae2318c8c4f610cf2c796c6335b04bc9a37",
    "QqcNBe5/ZE+/ISEJBZ/Sj5cESDIPE6/aEzBbEGOBQnEjDBWIE/IEdB"};

inline constexpr CodeSignature build27489676BindingDefaultsCode{624,
    "2fa0e18cfb593455db4fe6967d9e1be503a88945d209c24da1b53ece6346e6da",
    "MHQBQIEEEDIIHRPDDDDDDBMBKDDGYIDDDBDBOBDIEGGGPJDIEMBHEDDJFDBJ"};

inline constexpr CodeSignature build27535554RenderCode{50368,
    "8205fc1ee839d7ae7b8aff06401bcdfbfdd2578bbe5aa36c041a82673ecc812d",
    "S//////TENlNBEE///5/r////////4///F//LsJ//xEFXpE/DEiK4pZ//aFa6EME///HHPPPPMMP//OV/k//b6M/////"
    "//////////2////////Z///////ooR//9rM////////FoRz/B7n/frM/Z////Xj///r/XXSJZ/////////K/////UQ/r"
    "////Yo////bmEE/F///fJ/sE////////uXKJUf//////xJ/eE/R/eXKJU//BXKJU///K+lJ//OJ/fXKJU/vXKJU/54WS"
    "/REPP/CcPwlYaSJ//jcch////////////orM//eo/clJ//KE////////sXKJUf////QJ/YE/5HEN//d/iFbr+hzXV3p/"
    "//////q///////////g////////////////////ki//XII/Q//FPZ/XF//nYC/6x/bW/lYIEkE//i/M///qOOOOOOi//"
    "0U////5/1/i///B/gg/a/X//zII////K//G/////U//T/////gkOntcQM/W///X6/i/ZXKJU+/dXKJU/sZE/SMLvW/6P"
    "//GMLWaE///CSm/e//bZU9b9b////////JNZ/fWB/vR/dR///0WZX/h///9WZX//////sJLJNEMI/BNRE/////QdEBW/"
    "//////////hV5/3n/Z3/Dj/Hj/FuOYXca/yWq/Jl/2TWWf3kn/Ccua/x///Ds//////mEFLL/F////////a///JJJP/3"
    "MRyUWtZ/LL/I/////Huc//c/cXp//3r/r/v/9ikQZWtaTW/TOc5L/f/EjesWTaZWmgMMkZY/mMPyUUtL/mnOSJ/XEoQQ"
    "/2pQQ/vqL/fQ/Iq3lygOSJ/XEYd//rZcfMMkZa6jj/hTWZc2Wc/ltR/Ry////W//24vjaM1j//AhaSJ/gEj///7/pZ//"
    "////d//7J/eE/H///OYXQQZWbRG//o/um//n////c/D/O/iEMEE//yWZa////J/KVgcXXs/CQQlvZUmbo/htIE//BxUM"
    "//bg/Hg0/P9R9w/tlT/wZU68LqkQZU/hT0b///X7/f7/f///iTWW//K3Z/wj//0/oroS/V/I////5//c/RZ/Y///Mc//"
    "M/Bo/TE/Z7//FOpE/////A////r////t//QKsDDGI"};

inline constexpr CodeSignature build27535554AnalogCode{1210,
    "9e45325f19527e72ae7620bc9f9f095effe3058777dbc0993242d9c4470ed7ae",
    "//PgLks/HmTK/UV1s/HmTKS/s/in+n"};

inline constexpr CodeSignature build27535554OnFootCode{79,
    "c97e7767999db4deb243e97ecd3cb2200213cb8d1be82fa2bff8a8e56cd480ae",
    "/E"};

inline constexpr CodeSignature build27535554FindLoaderCode{2157,
    "3e084ebb6473d6a2e1a7f7d49f06bba78db801aaebc2d12c6cf2980dd9939347",
    "WF//V//////z"};

inline constexpr CodeSignature build27535554FindDozerCode{1077,
    "f4ec47a99fa375e7ec814df237c2c66ad4b044c30b5665a354f5b1f2a35590d8",
    "//XH////////////N"};

inline constexpr CodeSignature build27535554Play1Code{965,
    "8bc56fa97aee40707f1d3ad94d352227b10bca87ee408049bb340583328d6d16",
    "edO3/Y/bm//OC/AYiL/rUGKfKTJoE"};

inline constexpr CodeSignature build27535554Play2Code{845,
    "4b16ef7641f7d05998528d617a0462d6afe0fbe56e11e2fc29e966f5168e0e54",
    "/X//eZOfH//05x/Yq"};

inline constexpr CodeSignature build27535554WalkerLookupCode{86,
    "46d3876ba703202f8bffe11a2f1d542deafd13bf74752c5c28167a3624b95723",
    {}};

inline constexpr CodeSignature build27535554PlayUiCode{101166,
    "564fd7598f39e13ca0a25d0726af7846a2e5aa4ba506e19197bd7613f6e90db5",
    "S//aJBXRQJg/PUI//8JJI9WcJTDQB/dTQI//8a//n0B/GZ/GYTM0i/ALvR/c//DYVYYY/RYYWjoVNNNNNNNNNNNYVNNN"
    "NNNNNNNNNNeeeeeYVUYYagdoeVVYYYYNELXeUYYVVY///////////////a0//////////3W///////////////JL////"
    "//////W////mM+bJ/cffYYYVNNN/////j/kEt////H///////C/v////////////DdXEUEJM/iEUEJJ/////////////"
    "///////////////////////////////////////////1E/x//////////////////a//////////////////////////"
    "//////////////////////g////D//yD//w//VTJz/////IVY////fMQrv/J/JZYBRYDBBTBaEMO8////G////v9BMMU"
    "JEB///+G////J//ilMf/cEcEJpSB/AUJJO//o/eX/8/SbOhRi/DvWR/He/hPQRPRix//aSbOTSSQJPJnR/GepDVxicUu"
    "+UpdMix+XN/u4R/g////q/////vhij/U//////////////Wd/ah+cqSJRXJ/2//OV//////FDgrMPWJn/E/A/XGDOLDF"
    "////T/JJg/QMeaT/////lc////AdRcW///ULOB///Y//xLP0dkckdaaROOHBMf/S///8R//lOaVWj/t//9/g1a//9MkN"
    "qa//roJsJq+l/F/X/b//GjIO/Q/k9vw/obKevKTHYH/R/a+/QIVL3XI//zrWEjp35SBHLEJE/SUBHLEkUBHLEJEpLEEs"
    "///////9ZEE/C//////////////////////////////BdBJkV/9T/////tMFZEdB/K/LdMMUJEin//nxQv/SbO/C9ZE/"
    "///sdYPMBi3ScUIa/hVGFEETBScJJ///I/l0/b/DPDdMEd/LbBa6E/HfEPbLIw3hX//CJIElVsVs3//nRFdVmKMQuByB"
    "NBXBlBmaBehHB/G/eEPEEJMcMG3/OUZMpV//MOyDcKohrONpQ////PP/K/W//GSTMVBl/Eb/HOEMEJBPHnE9iCb7u/BP"
    "LDEK//O///pEn/nn1RINB+ZBi/3jT/T/Jb+kKDOB+Elw/CWm/mPa/iDgUxwYEBp/d//E/GT//0m/AgJJ//////m///Q/"
    "I/m/t2K/SbO8R//K7BMQjBDJKGJZUGMRBMDEKLJRBMDEKR/eG//Ga//////7i///XEyQ/D///////sm////////////W"
    "LTku7bJ/H/j+1N0EO/R/mEK+d/JPTC/DcZx///G//M////////W///9/////l//////////y/Zv/E/l0Z/AJ/K//////"
    "//tMBTYN//F//Ieo/Oa//7aRx/S////U/ZiZMN4EEg/c/cLHhi///7NS7g/NBVrVSeg//S0ss/OXJj5Kybssn///TpM/"
    "/L2KM7nZYNEtEd/////b///+///3Mab//d/K//+BPXEYbB2jEMEB1Bf3E//kEZE/RDN/GZvpRNS2BaDvN7HBBQHBGELE"
    "/BEsEM/vDZxMMEEJdRZ///7////uD/5UMHX/jDBeDBeDBeDBeDBdIBeDBdIBeDBdIBeDBdIBNCf/mLLNtnDSUO/ABJfU"
    "d//s/////aPHQDdXEPEEWRQ/dOEMEJ/H//+/WQ/PYELBPV23TbUq//YDaULULULU//LliVPmUJEJJKTIBWEZU9/wGUG/"
    "IUgLEMEuLnE/2EMEBkcTen/CtWTWXTELRG///WBsLBDBMBJaWX/K/G//t/IE/o////dEUM3EBnp/V//avLbbKkuT/DEM"
    "EBGLnEbBDTQ//R/HEUJEBMJJMVDhRQRBhJJEQJJJJJJJJJJJJJRJiwJJJiJJrJiGJwsOJgrdrJJJJRJJJJJJJJJrOJrO"
    "1WWJmrJJJIJJJJJ/HZJJJE/3EMEoh6///UXWe//NJLOWYgCUB/QW//V/O2lmLa7ZLBIEKG/JLRMEIR/CLOBIBJM/MIEZ"
    "EREZEN//2//9/D/iGbEUEJ3j/KURJEJBW/K///IX////cHfQDaPqusEJLfZGGuFU/PZGJENPDvPJEIEZEIEZEIEZEIEZ"
    "EMabBHHkEE/6LIZEv//Hg/YVOGb///auMGDEDEKLJIJGNTdMP+/Oo3sDoEUEJhMVr//N5NOqR/OcpLL/fuNXJJJJJJpO"
    "JJ/L//sLIEZEfEZEfEZEaEZE4s///pQdJ//LNnTHE//////wxBIE3ZBMDJHZEJJf5Wf/ZBLEMJ4TGLRDVmJERJSEZEJS"
    "EZEzHBHHZEE/exOVv0/Xmr00/9TBW0B//mLL/wDY//zDYIE///dtc/bPk/KoM/1O/gUW//8zxoYU///3BHqLVOEMEhKN"
    "IJ//nC/IQdXEUOJdgQ1sVvOV9ZTE/MT////UF//IJOeJnbn+JebRR/c/jpJs///XaJnkzaJrGjB//ZjViQ//4M/b81LZ"
    "jqJh//E//g///YrE/TMMJJJETkQDOBJyJJMDdMPJEDBOccWWkj8/8JXLdHPEJLBcJJ/hP///DJM/cyZe//IJJ/IzTVhY"
    "J///V/XPX8/RKE/wJ//tJ/////EJ//9P/2W/IBPaBTlPJEEJE/lBDBwa//Z/IJqdaDK//////VJ/qq/ryB/////UBDBg"
    "MJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJJIJJJJJJJEEPEGKJePUEEbDDGIPUUJG6E/GDDGIPUJ0UUErBVb6U"
    "HLDDGIZUUJXUPPJJkiTTJiOfMb3UTDDGIU/0lpIIIIIIIIIIIIIIIIIIIIMJBgjExTJJUZaf/zOJJUrDDGIJD9P/n/qf"
    "EJpc5/D/UvEU70JU"};

inline constexpr CodeSignature build27535554TaskWidgetCode{4613,
    "7e85d6de9a3cf4ef9893c43a8314899a5dff71130e327bc5d7cb12a7a11b1729",
    "//jBEFE/BoKLBMRLBGdOF/TBPJLiB/IHEb//SKMWUJK2YyZYfgFEJKHUBGGBTGJBaBJbZZ////SSdhvii/wTJMO///F0"
    "iaLmRBNcXc/FcdTJMOM/5jJJVTJMOM/5jJJbwo/////////IWJJRJJJJJENBvWBOBRB/MSB"};

inline constexpr CodeSignature build27535554SelectToolCode{1363,
    "fcccb663b18abe2a808bca01a4e727ff6301ad7bdc20a72db0ebc7c44fb0a8cb",
    "QqcNBe5/ZE+/ISEJBZ1pvcESDIPE6/TEzBaEGOBInEjDBWIE/IEdB"};

inline constexpr CodeSignature build27535554BindingDefaultsCode{2149,
    "7f9a72c654ee3508273fc49498860107c9fdd12781ac24b5405e0fe245b204a7",
    "RHTBHREIEDHHIIEbDDDDDDDDIBDLQIJDQFILEFMDDFDBIKZDDaRIHLGDBIGGDHDDDDHD/1GHYWDJDYe/5/J/J/QVbVTB"
    "DBPBHEDDJFDBtssadbx/P2zi"};

inline constexpr CodeSignature build27700264RenderCode{50354,
    "3665324335ecffd470a59fe9d9819c020c4a88dbf2e9e9d3025c5b2742a2de5e",
    "S//////vENUVGEE///6/i////////+///H//LvM//vIFXpEZtEiK4pZE//VFa/AEME///HHPPPPMMP//GV/c//g6M///"
    "////////////h////////i///////frX///FrM///////0rX9/G7n/frM/k////Uj///r/XXSJZ//////////j/////P"
    "/3////bo////ZpEE/G///wJ/iE//////////ZXKJUf//////xJ/iE/R/aXKJU//BXKJU//n6rJ//DJ/qXKJU//AXKJU/"
    "/E+XS/PEd/CcPwlYaSJ//GRch/////////////qrM//rw/xlJ/6E///5Y////UXKJUf////gJ/WE/5HEN//d/iFbr+fz"
    "XV3j///ZY////I//bY////kY///3/////////////////////7fe/9/U/8PZ/XF//nQK/wx/bNE/pYIEkE//k/M///eO"
    "OOOOOOXI//nU////5/1/qc///I/Yg/a/X//6IJ///9//G/////O//T////2zkOT/EcQM/V///S6/i/YXKJU+/dXKJU/s"
    "WE/QMLvW/8P//EMLWaE///ESm/e//bZU7b7b////////QNW/fWB/vR/i////AWXX/////ZWXX//////LJLJNEMI/BNRE"
    "/////////Rt//mV5/3///ISdEBW//nZ/s//UJP/3MPyUUtZ/DL/AmJRd/x///Os//////jNFLL/E////////W////Zw/"
    "/p/cU0//rr/UkQXWtaTW/ROc5L/f/JjvaSJ/eE0WZ/lsWmgMMkXFUpHXE/X////K///MJ/cErZcfMMkXIU/jTWWh3kp/"
    "Ccwj/3ljaMQ/Gq3lyL/fy/NTWXcQqWTav/Bj/Fj/FuEgXcc/wWq/Jll/SMPyUUtL/m/FQQ/qyQQ/3+wnOSJ/SEgOSJ/S"
    "EYd//e/C///lYXQQXWbaG///guc//SrM/c/////Lm//j////c/Dz/iEMEE//yWXa////Er/CVfafXXqVR/6qIE/6clvZ"
    "Ukbd//XlT/uZb65LqpX9R9WZU/eT0IU///t7/f7/B///tj//v/oQTWW//G3KU//ErtS/T/////////Qo/SE/9//Xc/r/"
    "//VY//+E///YY//////drX/4rX//HtrM/HrM/HrX/PrX/6DETHoEEEEEEEEEEEEEEEEEEEEEEEE"};

inline constexpr CodeSignature build27700264AnalogCode{2082,
    "961e444fda81e0b41bd47e7707659e59f1b7f738778dd05c520c4e2b538806ae",
    "//V/w/g/VkSKhLBJYS/K/VkSK//viaBJ/I/E/B/C/T/U/E/B/E//eig"};

inline constexpr CodeSignature build27700264OnFootCode{150,
    "7c1ba84ba9e4a0f2cceb3b94903a37f5b74bc32c9cd3c06fbe6938c624b8580a",
    {}};

inline constexpr CodeSignature build27700264FindLoaderCode{2141,
    "5cbc76d2e3499b96f47316564cc1a0c6a2475001381df56693de43e5bee9958f",
    "WF//V//////j"};

inline constexpr CodeSignature build27700264FindDozerCode{1077,
    "9511de855d5e8b4bb8770e3495d8ded1f319ac55ef70c707c6c8a005fa0c6785",
    "//XH////////////N"};

inline constexpr CodeSignature build27700264Play1Code{928,
    "7a03c5fdcb55d6717235957012d1729d661a35e28da97af5e2c69c9c88cb7da5",
    "edO3/W/bm//OC/AYiL/dUGKfKTJ"};

inline constexpr CodeSignature build27700264Play2Code{901,
    "6841bbf59d13ff085f9d7be8b2fce197edff02159f34fad1fdbc4da3456bff19",
    "/g//fZOfH//Z/ou/Veg"};

inline constexpr CodeSignature build27700264ViewCode{6599,
    "d40fa49099bbe60bd327d8d9f954a753049bf389462284aae585f8d40eea1454",
    "//T//////Z/j/CrEO///////O/c/N//eZEV/EKRB/////////////Xf//NE////////lJ////GO/2J/9///////K///N"
    "///////nL////////5Ec"};

inline constexpr CodeSignature build27700264PlayUiCode{99443,
    "ac4829555aac61ebfd1cf8f15dde7c4a1a21130d429a7e6d1ab35d03ce476fd3",
    "S//iJBXUQJi/MUM//mJJb/DPXJTDJI//wTQI//ra//KPJMXgBR/IWOJ2l6/SBl/OQJJO//vyR/FMdz//////////////"
    "//////////////////////////////////////////////9WcJ/cffVYYYNNN/////t/dEt///x///////EP/0V/////"
    "///5EZJJa/XEZJJJ/////QEFM//////me/c/////////W///////////////////////////////////////////////"
    "//fIg///I//xd/icJ////////////////A/////A///HMQqvx/JZk5DBBTBaELT/F9BMEZJJB///1K/////R//0ElXn/"
    "K3X/ws0uLjNZi/DzWR6Q//O/H2Pq/koxmcJZfs/IR/MdWNgDVmfcUq/c/po5hZwUi/c/k/FWmZaUi0+///7TDBV4///J"
    "///KhdV0////////lT////2cdcWM0ssakWM/s//X/Q/B2Pq/loxmclkWMb/ra6///3G/xaZ/////8HcDggMPSEs//G/O"
    "JsZZDdhZ/URZDdmZ/HmqmJ/XgJm/QMnJDDMRXo//Nmuwmue///4//////6/YgJWTMXSara7/Ra/bBb//FE/hH5LP0anc"
    "kdaa/MVOOHBMXf/kR4//J///P/jy/N//9MkNia//gkEtEyHLq/Bl/a//RjESp6i//bXoVWZtaba//Ktadaf0cabra//G"
    "paSf///AsN//96/g/fN//ham3GBsabEZJJhdMEZJJbG/Y/J/eUw/jaKeuKSHXH/M//C9/SIVL/JbI////UtSM/QUBMfa"
    "kUBMXaiEuQai/RdBB/////////KUEE/B/////////////////////////////yZBJqV//KH/////T7reE////UX/hMBS"
    "y2JUIa/ZE/HeEPbLIv3hN//NSINbrVy7//iEOb//WR//Pgo/T/7//z/V//pIB/LEK/D/Z/JfWMN9MkVJULdEZJJZ/V8/"
    "LdMEZJJW//K5gv//H/DEGiRJbv7BLEM//R+KRRMZE/+///wDOBfb/t///T/cJ/p/+/L/BlW/SUFRJOB/FRmJMEJuByBN"
    "BaBlBmaBhhHB/G/PEZJJqMcNK///SUgPBRJUUdMVV//KTxDcJ/IisONpj//Pm/X//GSTMVBv/BOGJRJJPHnE/LuCb/Hx"
    "/BPLDEKHJxpX////LEn++uBMQ//GoxmZYBKLJZeBRXbJ6hBU/i/mtbwREweKDNB/d4Elw/CWm/mPa/F///ZJTITEBs//"
    "y/O//Y/e5JJ/////cJQJTeE/JN/D///////u/TPICuZ/LMP///vLHhi/4XS/CQFeE/vnYdaa/PVhx2JM/Kuuuup/61rE"
    "/W9vSBMXJE/euupZ8//Z///1MS///wD/mmB2jJRJB1B/A////F/S/J///V////////BEmE/N/////////////////2/6"
    "s/B/i0X/CJ/////////////rT/I/////8MBe/HQ//////r//c/////I/Ho/MaGW///O//9BMDEKR/JYBMDEKTDIJfEO/"
    "KRMR/A//VBRdeElR/BBJVDDOV//UQMJJMRhBhJJERJJJJJJJJJJ/1dEW0OJ/zYF9cFFaXzXJJJJ/MVJ/HVJJRJJXJJJJ"
    "JJ/USFEWJ2OJJJJJJJJJRJdJJJJJJJ2OJrOsEOJJJJJJIJJJJJzOJJJ/yTDN/YmpM/GJ/EiXU///lOXjt7bJ/M/h+4TL"
    "jidM/TR3IBPXJ/hMEETBScJJ/EB/tJRJBXbXJLBUi/Ers/cNLQ+E/I/fDXcLULULU//PheLatUEEEO//TMBiMBbEDYiM"
    "BdIBiMBiMBiMBiMBiMBiMBiMBiMBJaZ/dQ/XR///X39ZdcTdQ/h4WTRfYEGQM///coPo/AaJW/L/I//k/IE9///v/LMB"
    "xz/vQEpm+JRJBULnEXLnE/LEDmJTi2E//XWZJS5DN/GZvtNWivBHZvN7HBBQHBDHLE/EBvEL/6DbtRMJEJ//HXO//b7Z"
    "ShChJKLW//z////TeENNT/9yiKQBRB8BDBMBQn/R/////care9GMGRb/o/G/cj/JRRJJJBbiEJNENNTWWWJWJWJOYJbJ"
    "MM/mEZJJ/MDOBN//TW/RJWJaZmnE//F8ZBMBqg0UKNPhUJDNVJKaKDEDEKLJIB///TVKQ/NEv/DkWfGQRDVmJJRJLU//"
    "/1BHzM/hJ0//bC/CBZ/dIdIJGxi//O+N/cBfJENPFlUJJGNLdMM//Gc/DZuJoE3LBMjO/OOJRJJ5OJebJib6aYBMMUJJ"
    "//BDNUJIEUSJ+/Ov9eRJaMLT/ZQDQJpBZJQBZJQBZJQBZJQBZJQBZJROSyz0DXHDEMUJEJY/L4LF//G/EWKaZj/FN///"
    "//+5J////E/OO1///faQRR/A//gdTBW//fhJLUOxT/URnXRVDMJbWJUJbJUJaJUJaJUJaJUJ0HBMMUJJ/QYQBZJfQXB/"
    "vQn/b///oP//cJ/F///uZdJ////GJ/DR/3iXMweQhIE/fhB/SPJW///GJpnJWjanUM/b/d6WZ8J/ahBJb/gQ/mDYl/jm"
    "///LBEM/c/Jaj//R/KB/gQi/X/////QJ/////yQ/MBEEgJJaQi4/8JfDlMUJJLBWrekkJJDdMUJJDBWs4E/JJLBGBb/O"
    "//zV////SYLbQnJjDKmBMMNDdMEZJJ/ADNBJuO/Bb/Q/E/0q9oJ/LRRJJEJOxTaSJybJJJlR//QJJ/AoK4n//G/7QBMa"
    "BbdUJJJEJLM/IZZ"};

inline constexpr CodeSignature build27700264TaskWidgetCode{8564,
    "44e08ff2646a8293a6dbcfa6206272cb5aaa122bed5b4af104eb8d49aa6f9fe6",
    "//oBEQHE/BnKLBPOOBGlFP/VBPJLiB/LHEW//MKMWUJK/Jei6P/HdYVjFEJKKUBGGBgGJBaBJbZZ//H/Vyajavii/oTJ"
    "jpSr//d+/CaiLgPPc1cmcdTJe4Of//t/K8ii4bGg4Of//x/I8ii/yp5s/N/Gf/Ry9c//fr/O/Knv/O/Cf/WXu/YXu/Jy"
    "/Xqqanh/H///X//Xa////fa/2a"};

inline constexpr CodeSignature build27700264SelectToolCode{1529,
    "2696058d544925269948ad4781558b51e5197b864d948a7ae3be3b486cac2cef",
    "/f/1/gXDBE/+//f4eDBE/pNBEN/fGOBmRwB//l9MEvBDBGBCBB"};

inline constexpr CodeSignature build27700264BindingDefaultsCode{497,
    "3ceb0a4b7bb99f44e97defaad9e1ed5ad7da58113fea358280932e1840b4ba95",
    "YIEDHFLBMgQEEDLLDJDDRDEDJMDDFKHQDDRDDQIQ"};

inline constexpr CodeSignature build27700264LoadControlsCode{10070,
    "9985db6c80455e9f910b22e361abc544cdf74f83ca1277e5ec7f99820a6623ab",
    "//Q8vJaiiG6DIJVRPWSPWSPWSPWSPWSPVQPWSPWSPWSPWifNHYXcZeSPWSPWSPWSPWSPWSPWSPWSPZVPZVPZVPZVPZVP"
    "ZVPZVPZVPZVPZDZ/bS//////BTMMVVeTJMVWfTJMVWfTJMVWfTJMVWfTJMVWfTJMVWfTJMVWfTJMVWfTJMVWfawGZVPZ"
    "VPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVPZVP"
    "ZREBEKiTEBEKEILMsBYBYBYBYBYBYBYBYBYBYBYBYBJJ7Ukta///i//////Qe/////cU////EM/////////////+"};

inline constexpr CodeSignature build27700264ReadFloatCode{159,
    "f0783a2a9eff7e5ae27394b43b16479f58a19227c962e244188ebedd07c46276",
    "/hK"};

inline constexpr CodeSignature sdlAttachVirtualJoystickWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlAttachVirtualJoystickImpl{200,
    "e0672a54b6b8a3b233cdcce028d903073c8603e2837f290f2e4c2beb69e680f8",
    "RBDBIBFCEFDJBTBHEDBGFE"};

inline constexpr CodeSignature sdlBeginGPURenderPassWrapper{94,
    "8ac84dae9e05d3c0df1b7846e5b30288b2358beeb7fe557c65db0cf55c47990b",
    "OKCGBXBC"};

inline constexpr CodeSignature sdlBeginGPURenderPassImpl{1407,
    "9e0d2f82143c6b192f6998ed8d9cda66d921843e8b446171e2443b32c8ba45e0",
    "////tDDB////NDDBTDBmDDBTBVDDBZDDBZDDBZDIBkDDBTDDBTDDBTDDBNDB/uDDBTDDBTDDBTDDB"};

inline constexpr CodeSignature sdlCreateGPUTextureWrapper{78,
    "e77f47ce9164d7ccc872af0174d9e01aa44ad851ed70b013c0cf3df1cf4b3c42",
    "MECGBPBC"};

inline constexpr CodeSignature sdlCreateGPUTextureImpl{2253,
    "edc18355cc6b8018dcebec171bb4f5be59dc169052fe24c729b960ff6b852685",
    "/UDDBfDDBmDDB0DDB1DDByDDB/GJGBYRGBc//JDDBhDDBpDDBrDDBeDDBfJGBeRGBdDDBmDDBoDDBfJGBbfL1DDBeDDB"
    "dJGBbRGBcLVGB///6BPDBZDDBuLI"};

inline constexpr CodeSignature sdlDetachVirtualJoystickWrapper{78,
    "ad9485c999a8239d9f8fde9a47e30545411fdce6892d37d5708014076e9479e8",
    "KBCGBKLC"};

inline constexpr CodeSignature sdlDetachVirtualJoystickImpl{200,
    "32e4a68c9d200f4d6df70505d57b43d6fa9f01b5c27583368d334fda225a4728",
    "QBDBIBECEFDJBVBHEDBGFE"};

inline constexpr CodeSignature sdlEndGPURenderPassWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlEndGPURenderPassImpl{233,
    "66ca4be2ae7288d4601e349fcf2624c431ca3a5c12c50847453a1ed888049d66",
    "//rDDBTDH"};

inline constexpr CodeSignature sdlGetErrorWrapper{70,
    "4623603f20206ea0778b31c36ccc0ae58c2f85b224c002d1cd5647a833764b02",
    "HBCGBIIC"};

inline constexpr CodeSignature sdlGetErrorImpl{92,
    "6d509eaa1dcb9186d287c5853acb53dfa10068d3238cd02fee4d5a16d10fdf93",
    "HeDf"};

inline constexpr CodeSignature sdlGetGPUDeviceDriverWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlGetGPUDeviceDriverImpl{40,
    "1c7aff63b0b79330614a15f2b74a255a70130a3c106cfcecc690341353d1ae07",
    "bB"};

inline constexpr CodeSignature sdlGetGPUSwapchainTextureFormatWrapper{78,
    "e77f47ce9164d7ccc872af0174d9e01aa44ad851ed70b013c0cf3df1cf4b3c42",
    "MECGBPBC"};

inline constexpr CodeSignature sdlGetGPUSwapchainTextureFormatImpl{93,
    "169ab6b84e3a50f3f2d8494a47f1b07d1adfe78d6128f7caa9634de948f3e17a",
    "zBPDB"};

inline constexpr CodeSignature sdlGetKeyboardStateWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlGetKeyboardStateImpl{19,
    "25ef12765310bcefe2c61ad477725922186ff1b299c61fd9985646bb54b36a15",
    "O"};

inline constexpr CodeSignature sdlGetWindowIDWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlGetWindowIDImpl{112,
    "6282c9da4aee9db3527475aaa774270ecfc95220bbf8e4cef21ccaaf3d018951",
    "HLhMBPB"};

inline constexpr CodeSignature sdlGetWindowSizeWrapper{94,
    "624fa9399da356844c60f15c9fc84f07d389cb2b6045f876fa730c609a0a93cb",
    "NHCGBTJC"};

inline constexpr CodeSignature sdlGetWindowSizeImpl{160,
    "71d6d5f7b495d1b6bad4b14b28480c1d4f14fc0c579bdfb5d61160fe69032e59",
    "HO/BWBTB"};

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

inline constexpr CodeSignature sdlPushEventWrapper{78,
    "ee0c543ded2b4a0018143d8f5c37f65b689ff0d4ec894d0a9c6135bf20e3b1cd",
    "LBCGBLJC"};

inline constexpr CodeSignature sdlPushEventImpl{239,
    "1a8bda3f0bd4dcff38773c2a2e20b19fbb763d8cae8db3ae98569449300a95f7",
    "eBNBDNDDWMckMB"};

inline constexpr CodeSignature sdlReleaseGPUTextureWrapper{78,
    "e77f47ce9164d7ccc872af0174d9e01aa44ad851ed70b013c0cf3df1cf4b3c42",
    "MECGBPBC"};

inline constexpr CodeSignature sdlReleaseGPUTextureImpl{52,
    "da72bd9bc3c00aa86bce0ba85653c1d919ba762b3b3012b4e75b3f55d06cc973",
    "rB"};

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

inline constexpr CodeSignature sdlWaitAndAcquireGPUSwapchainTextureWrapper{110,
    "44f7f081552bc41101e82890ada3ebf3b975b845753746b8e303a9df91380073",
    "VKCGBeDC"};

inline constexpr CodeSignature sdlWaitAndAcquireGPUSwapchainTextureImpl{345,
    "3fd333ad60768c26eeaabff5ca0cdd45211d9620d8051a774199900ce8a6a4c2",
    "//rDIBkDDBjDGLM"};

inline constexpr SdlApiSignature sdlApis[]{
    {"SDL_AttachVirtualJoystick", SdlSlot::AttachVirtualJoystick, 0x34, 0x41, 0x21f, 0x236, true,
     sdlAttachVirtualJoystickWrapper, sdlAttachVirtualJoystickImpl},
    {"SDL_BeginGPURenderPass", SdlSlot::BeginGPURenderPass, 0x4c, 0x51, 0x25d, 0x274, true,
     sdlBeginGPURenderPassWrapper, sdlBeginGPURenderPassImpl},
    {"SDL_CreateGPUTexture", SdlSlot::CreateGPUTexture, 0x3c, 0x41, 0x69a, 0x6b1, true,
     sdlCreateGPUTextureWrapper, sdlCreateGPUTextureImpl},
    {"SDL_DetachVirtualJoystick", SdlSlot::DetachVirtualJoystick, 0x32, 0x41, 0x8d8, 0x999, false,
     sdlDetachVirtualJoystickWrapper, sdlDetachVirtualJoystickImpl},
    {"SDL_EndGPURenderPass", SdlSlot::EndGPURenderPass, 0x34, 0x41, 0xab8, 0xacf, true,
     sdlEndGPURenderPassWrapper, sdlEndGPURenderPassImpl},
    {"SDL_GetError", SdlSlot::GetError, 0x2d, 0x39, 0x123a, 0x1251, true,
     sdlGetErrorWrapper, sdlGetErrorImpl},
    {"SDL_GetGPUDeviceDriver", SdlSlot::GetGPUDeviceDriver, 0x34, 0x41, 0x1297, 0x12ae, true,
     sdlGetGPUDeviceDriverWrapper, sdlGetGPUDeviceDriverImpl},
    {"SDL_GetGPUSwapchainTextureFormat", SdlSlot::GetGPUSwapchainTextureFormat, 0x3c, 0x41, 0x120c, 0x12cd, false,
     sdlGetGPUSwapchainTextureFormatWrapper, sdlGetGPUSwapchainTextureFormatImpl},
    {"SDL_GetKeyboardState", SdlSlot::GetKeyboardState, 0x34, 0x41, 0x17fb, 0x18bc, false,
     sdlGetKeyboardStateWrapper, sdlGetKeyboardStateImpl},
    {"SDL_GetWindowID", SdlSlot::GetWindowID, 0x34, 0x41, 0x215d, 0x2174, true,
     sdlGetWindowIDWrapper, sdlGetWindowIDImpl},
    {"SDL_GetWindowSize", SdlSlot::GetWindowSize, 0x44, 0x51, 0x2236, 0x224d, true,
     sdlGetWindowSizeWrapper, sdlGetWindowSizeImpl},
    {"SDL_IsGamepad", SdlSlot::IsGamepad, 0x32, 0x41, 0x253d, 0x2554, true,
     sdlIsGamepadWrapper, sdlIsGamepadImpl},
    {"SDL_OpenJoystick", SdlSlot::OpenJoystick, 0x32, 0x41, 0x27f7, 0x28b8, false,
     sdlOpenJoystickWrapper, sdlOpenJoystickImpl},
    {"SDL_PushEvent", SdlSlot::PushEvent, 0x34, 0x41, 0x29b8, 0x29cf, true,
     sdlPushEventWrapper, sdlPushEventImpl},
    {"SDL_ReleaseGPUTexture", SdlSlot::ReleaseGPUTexture, 0x3c, 0x41, 0x2c05, 0x2c1c, true,
     sdlReleaseGPUTextureWrapper, sdlReleaseGPUTextureImpl},
    {"SDL_SetJoystickVirtualAxis", SdlSlot::SetJoystickVirtualAxis, 0x43, 0x51, 0x31a7, 0x3268, false,
     sdlSetJoystickVirtualAxisWrapper, sdlSetJoystickVirtualAxisImpl},
    {"SDL_SetJoystickVirtualButton", SdlSlot::SetJoystickVirtualButton, 0x43, 0x51, 0x31c6, 0x3287, false,
     sdlSetJoystickVirtualButtonWrapper, sdlSetJoystickVirtualButtonImpl},
    {"SDL_WaitAndAcquireGPUSwapchainTexture", SdlSlot::WaitAndAcquireGPUSwapchainTexture, 0x5a, 0x61, 0x4953, 0x496a, true,
     sdlWaitAndAcquireGPUSwapchainTextureWrapper, sdlWaitAndAcquireGPUSwapchainTextureImpl}};

} // namespace dtvr
