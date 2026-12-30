#pragma once
#include "ModulationTargets.h"
namespace anks {
inline ParameterTarget advancedTarget0(RackParameters& p, int index) {
    switch (index) {
        case 1:
            return {&p.mix, nullptr, &rackFields[1]};
        case 2:
            return {&p.level, nullptr, &rackFields[2]};
        case 3:
            return {&p.balance, nullptr, &rackFields[3]};
        case 5:
            return {&p.body[0].decay, nullptr, &rackFields[5]};
        case 6:
            return {&p.body[0].brightness, nullptr, &rackFields[6]};
        case 7:
            return {&p.body[0].position, nullptr, &rackFields[7]};
        case 8:
            return {&p.body[0].detune, nullptr, &rackFields[8]};
        case 9:
            return {&p.body[0].level, nullptr, &rackFields[9]};
        case 12:
            return {&p.body[1].decay, nullptr, &rackFields[12]};
        case 13:
            return {&p.body[1].brightness, nullptr, &rackFields[13]};
        case 14:
            return {&p.body[1].position, nullptr, &rackFields[14]};
        case 15:
            return {&p.body[1].detune, nullptr, &rackFields[15]};
        case 16:
            return {&p.body[1].level, nullptr, &rackFields[16]};
        case 19:
            return {nullptr, &p.filterMode, &rackFields[19]};
        case 20:
            return {&p.cutoff, nullptr, &rackFields[20]};
        case 21:
            return {&p.q, nullptr, &rackFields[21]};
    }
    return {};
}
inline ParameterTarget advancedTarget1(RackParameters& p, int index) {
    switch (index) {
        case 22:
            return {&p.lfoRate, nullptr, &rackFields[22]};
        case 23:
            return {&p.lfoDepth, nullptr, &rackFields[23]};
        case 24:
            return {nullptr, &p.lfoShape, &rackFields[24]};
        case 26:
            return {&p.lfoBeats, nullptr, &rackFields[26]};
        case 27:
            return {&p.eqFrequency[0], nullptr, &rackFields[27]};
        case 28:
            return {&p.eqGain[0], nullptr, &rackFields[28]};
        case 29:
            return {&p.eqQ[0], nullptr, &rackFields[29]};
        case 30:
            return {&p.eqFrequency[1], nullptr, &rackFields[30]};
        case 31:
            return {&p.eqGain[1], nullptr, &rackFields[31]};
        case 32:
            return {&p.eqQ[1], nullptr, &rackFields[32]};
        case 33:
            return {&p.eqFrequency[2], nullptr, &rackFields[33]};
        case 34:
            return {&p.eqGain[2], nullptr, &rackFields[34]};
        case 35:
            return {&p.eqQ[2], nullptr, &rackFields[35]};
        case 36:
            return {&p.eqFrequency[3], nullptr, &rackFields[36]};
        case 37:
            return {&p.eqGain[3], nullptr, &rackFields[37]};
        case 38:
            return {&p.eqQ[3], nullptr, &rackFields[38]};
    }
    return {};
}
inline ParameterTarget advancedTarget2(RackParameters& p, int index) {
    switch (index) {
        case 39:
            return {&p.drive, nullptr, &rackFields[39]};
        case 40:
            return {&p.tone, nullptr, &rackFields[40]};
        case 41:
            return {&p.grainSize, nullptr, &rackFields[41]};
        case 42:
            return {&p.density, nullptr, &rackFields[42]};
        case 43:
            return {&p.position, nullptr, &rackFields[43]};
        case 44:
            return {&p.scatter, nullptr, &rackFields[44]};
        case 45:
            return {&p.pitch, nullptr, &rackFields[45]};
        case 46:
            return {&p.time, nullptr, &rackFields[46]};
        case 47:
            return {&p.feedback, nullptr, &rackFields[47]};
        case 48:
            return {&p.rate, nullptr, &rackFields[48]};
        case 49:
            return {&p.depth, nullptr, &rackFields[49]};
        case 50:
            return {nullptr, &p.distoMode, &rackFields[50]};
        case 51:
            return {&p.shiftHz, nullptr, &rackFields[51]};
        case 53:
            return {&p.smCutoff, nullptr, &rackFields[53]};
        case 54:
            return {&p.smResonance, nullptr, &rackFields[54]};
        case 55:
            return {&p.smDrive, nullptr, &rackFields[55]};
    }
    return {};
}
inline ParameterTarget advancedTarget3(RackParameters& p, int index) {
    switch (index) {
        case 57:
            return {&p.smAttack, nullptr, &rackFields[57]};
        case 58:
            return {&p.smDecay, nullptr, &rackFields[58]};
        case 59:
            return {&p.smSustain, nullptr, &rackFields[59]};
        case 60:
            return {&p.smRelease, nullptr, &rackFields[60]};
        case 62:
            return {&p.smLfoRate, nullptr, &rackFields[62]};
        case 64:
            return {nullptr, &p.smSource[0], &rackFields[64]};
        case 65:
            return {nullptr, &p.smDestination[0], &rackFields[65]};
        case 66:
            return {&p.smAmount[0], nullptr, &rackFields[66]};
        case 67:
            return {nullptr, &p.smSource[1], &rackFields[67]};
        case 68:
            return {nullptr, &p.smDestination[1], &rackFields[68]};
        case 69:
            return {&p.smAmount[1], nullptr, &rackFields[69]};
        case 70:
            return {&p.fxFrequency, nullptr, &rackFields[70]};
        case 71:
            return {&p.fxFeedback, nullptr, &rackFields[71]};
        case 72:
            return {&p.fxBits, nullptr, &rackFields[72]};
        case 73:
            return {&p.fxHold, nullptr, &rackFields[73]};
        case 74:
            return {&p.fineHz, nullptr, &rackFields[74]};
    }
    return {};
}
inline ParameterTarget advancedTarget4(RackParameters& p, int index) {
    switch (index) {
        case 75:
            return {&p.color, nullptr, &rackFields[75]};
        case 76:
            return {&p.motionRate, nullptr, &rackFields[76]};
        case 77:
            return {&p.motionDepth, nullptr, &rackFields[77]};
        case 78:
            return {nullptr, &p.ringShape, &rackFields[78]};
        case 79:
            return {&p.ringOffset, nullptr, &rackFields[79]};
        case 80:
            return {&p.crushJitter, nullptr, &rackFields[80]};
        case 81:
            return {&p.crushDither, nullptr, &rackFields[81]};
        case 82:
            return {&p.crushDrive, nullptr, &rackFields[82]};
        case 83:
            return {&p.filterMorph, nullptr, &rackFields[83]};
        case 84:
            return {&p.filterFollow, nullptr, &rackFields[84]};
        case 85:
            return {&p.eqShift, nullptr, &rackFields[85]};
        case 86:
            return {&p.eqWidth, nullptr, &rackFields[86]};
        case 87:
            return {&p.distoBias, nullptr, &rackFields[87]};
        case 88:
            return {&p.distoAsym, nullptr, &rackFields[88]};
        case 89:
            return {&p.inputHighpass, nullptr, &rackFields[89]};
        case 90:
            return {&p.grainSoftness, nullptr, &rackFields[90]};
    }
    return {};
}
inline ParameterTarget advancedTarget5(RackParameters& p, int index) {
    switch (index) {
        case 91:
            return {&p.delaySpread, nullptr, &rackFields[91]};
        case 92:
            return {&p.delaySaturation, nullptr, &rackFields[92]};
        case 93:
            return {&p.chorusDelay, nullptr, &rackFields[93]};
        case 94:
            return {&p.chorusWidth, nullptr, &rackFields[94]};
        case 95:
            return {&p.chorusBalance, nullptr, &rackFields[95]};
        case 96:
            return {&p.chorusFeedback, nullptr, &rackFields[96]};
        case 97:
            return {&p.phaserSpread, nullptr, &rackFields[97]};
        case 98:
            return {&p.phaserStereo, nullptr, &rackFields[98]};
        case 99:
            return {&p.freezeAttack, nullptr, &rackFields[99]};
        case 100:
            return {&p.freezeRelease, nullptr, &rackFields[100]};
        case 101:
            return {&p.freezeHighpass, nullptr, &rackFields[101]};
        case 102:
            return {&p.shiftFeedback, nullptr, &rackFields[102]};
        case 103:
            return {&p.genTune, nullptr, &rackFields[103]};
        case 104:
            return {&p.genRatio, nullptr, &rackFields[104]};
        case 105:
            return {&p.genIndex, nullptr, &rackFields[105]};
        case 106:
            return {&p.genFeedback, nullptr, &rackFields[106]};
    }
    return {};
}
inline ParameterTarget advancedTarget6(RackParameters& p, int index) {
    switch (index) {
        case 107:
            return {&p.genDecay, nullptr, &rackFields[107]};
        case 108:
            return {&p.genSustain, nullptr, &rackFields[108]};
        case 109:
            return {&p.wtPosition, nullptr, &rackFields[109]};
        case 110:
            return {&p.wtRate, nullptr, &rackFields[110]};
        case 111:
            return {&p.wtDepth, nullptr, &rackFields[111]};
        case 112:
            return {&p.wtColor, nullptr, &rackFields[112]};
        case 113:
            return {&p.sgThreshold, nullptr, &rackFields[113]};
        case 114:
            return {&p.sgSpeed, nullptr, &rackFields[114]};
        case 115:
            return {&p.sgPitch, nullptr, &rackFields[115]};
        case 116:
            return {&p.sgRing, nullptr, &rackFields[116]};
        case 117:
            return {&p.sgLow, nullptr, &rackFields[117]};
        case 118:
            return {&p.sgHigh, nullptr, &rackFields[118]};
        case 119:
            return {&p.sgDrive, nullptr, &rackFields[119]};
        case 120:
            return {nullptr, &p.sgShape, &rackFields[120]};
        case 121:
            return {&p.sgBias, nullptr, &rackFields[121]};
        case 122:
            return {&p.sgAsym, nullptr, &rackFields[122]};
    }
    return {};
}
inline ParameterTarget advancedTarget7(RackParameters& p, int index) {
    switch (index) {
        case 123:
            return {&p.sgRate, nullptr, &rackFields[123]};
        case 124:
            return {&p.sgRotor, nullptr, &rackFields[124]};
        case 125:
            return {&p.sgDoppler, nullptr, &rackFields[125]};
        case 126:
            return {&p.sgTremolo, nullptr, &rackFields[126]};
        case 127:
            return {&p.sgWidth, nullptr, &rackFields[127]};
        case 128:
            return {&p.sgFrequency, nullptr, &rackFields[128]};
        case 129:
            return {&p.sgOffset2, nullptr, &rackFields[129]};
        case 130:
            return {&p.sgOffset3, nullptr, &rackFields[130]};
        case 131:
            return {&p.sgFeedback, nullptr, &rackFields[131]};
        case 132:
            return {&p.sgNoise, nullptr, &rackFields[132]};
        case 133:
            return {&p.sgSpread, nullptr, &rackFields[133]};
        case 135:
            return {nullptr, &p.grainMode, &rackFields[135]};
        case 136:
            return {&p.grainWidth, nullptr, &rackFields[136]};
        case 137:
            return {&p.grainScan, nullptr, &rackFields[137]};
        case 140:
            return {nullptr, &p.grainWindow, &rackFields[140]};
        case 141:
            return {&p.fmInputGain, nullptr, &rackFields[141]};
    }
    return {};
}
inline ParameterTarget advancedTarget8(RackParameters& p, int index) {
    switch (index) {
        case 142:
            return {&p.fmInputTone, nullptr, &rackFields[142]};
    }
    return {};
}
inline ParameterTarget advancedTarget(RackParameters& p, int index) {
    if (auto target = advancedTarget0(p, index); target.field)
        return target;
    if (auto target = advancedTarget1(p, index); target.field)
        return target;
    if (auto target = advancedTarget2(p, index); target.field)
        return target;
    if (auto target = advancedTarget3(p, index); target.field)
        return target;
    if (auto target = advancedTarget4(p, index); target.field)
        return target;
    if (auto target = advancedTarget5(p, index); target.field)
        return target;
    if (auto target = advancedTarget6(p, index); target.field)
        return target;
    if (auto target = advancedTarget7(p, index); target.field)
        return target;
    if (auto target = advancedTarget8(p, index); target.field)
        return target;
    return {};
}
} // namespace anks
