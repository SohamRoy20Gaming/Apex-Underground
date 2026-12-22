#pragma once
#include <windows.h>
#include <string>
#include <cstdio>

namespace au {

struct KeyBindings {
    int accel      = 'W';
    int brake      = 'S';
    int steerLeft  = 'A';
    int steerRight = 'D';
    int handbrake  = VK_SPACE;
    int nos        = VK_SHIFT;
    int shiftUp    = 'E';
    int shiftDown  = 'Q';
    int camera     = 'C';
    int resetCar   = 'R';
    int music      = 'M';
    int rain       = 'V';

    static constexpr int COUNT = 12;

    int& at(int idx) {
        switch (idx) {
            case 0:  return accel;
            case 1:  return brake;
            case 2:  return steerLeft;
            case 3:  return steerRight;
            case 4:  return handbrake;
            case 5:  return nos;
            case 6:  return shiftUp;
            case 7:  return shiftDown;
            case 8:  return camera;
            case 9:  return resetCar;
            case 10: return music;
            case 11: return rain;
        }
        return accel;
    }

    int at(int idx) const {
        return const_cast<KeyBindings*>(this)->at(idx);
    }

    static const char* actionLabel(int idx) {
        static const char* names[COUNT] = {
            "ACCELERATE",
            "BRAKE / REVERSE",
            "STEER LEFT",
            "STEER RIGHT",
            "HANDBRAKE / DRIFT",
            "NITROUS (N2O)",
            "DRAG SHIFT UP",
            "DRAG SHIFT DOWN",
            "CYCLE CAMERA",
            "RESET TO TRACK",
            "TOGGLE MUSIC",
            "TOGGLE RAIN"
        };
        if (idx < 0 || idx >= COUNT) return "";
        return names[idx];
    }

    void resetDefaults() {
        *this = KeyBindings{};
    }

    // Assign newVk to action idx; if another action already uses newVk, swap them cleanly!
    void assignWithSwap(int idx, int newVk) {
        if (idx < 0 || idx >= COUNT) return;
        int oldVk = at(idx);
        for (int i = 0; i < COUNT; ++i) {
            if (i != idx && at(i) == newVk) {
                at(i) = oldVk;
                break;
            }
        }
        at(idx) = newVk;
    }
};

inline bool vkMatches(int boundVk, WPARAM wp) {
    if (boundVk == VK_SHIFT && (wp == VK_SHIFT || wp == VK_LSHIFT || wp == VK_RSHIFT)) return true;
    if (boundVk == VK_CONTROL && (wp == VK_CONTROL || wp == VK_LCONTROL || wp == VK_RCONTROL)) return true;
    if (boundVk == VK_MENU && (wp == VK_MENU || wp == VK_LMENU || wp == VK_RMENU)) return true;
    return boundVk == (int)wp;
}

inline int normalizeVK(WPARAM wp) {
    if (wp == VK_LSHIFT || wp == VK_RSHIFT) return VK_SHIFT;
    if (wp == VK_LCONTROL || wp == VK_RCONTROL) return VK_CONTROL;
    if (wp == VK_LMENU || wp == VK_RMENU) return VK_MENU;
    return (int)wp;
}

inline std::string keyCodeName(int vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        return std::string(1, char(vk));
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        return "NUM " + std::to_string(vk - VK_NUMPAD0);
    }
    if (vk >= VK_F1 && vk <= VK_F12) {
        return "F" + std::to_string(vk - VK_F1 + 1);
    }
    switch (vk) {
        case VK_SPACE:     return "SPACE";
        case VK_SHIFT:
        case VK_LSHIFT:    return "SHIFT";
        case VK_RSHIFT:    return "RSHIFT";
        case VK_CONTROL:
        case VK_LCONTROL:  return "CTRL";
        case VK_RCONTROL:  return "RCTRL";
        case VK_MENU:
        case VK_LMENU:     return "ALT";
        case VK_RMENU:     return "RALT";
        case VK_TAB:       return "TAB";
        case VK_CAPITAL:   return "CAPS";
        case VK_RETURN:    return "ENTER";
        case VK_BACK:      return "BACKSP";
        case VK_UP:        return "UP";
        case VK_DOWN:      return "DOWN";
        case VK_LEFT:      return "LEFT";
        case VK_RIGHT:     return "RIGHT";
        case VK_INSERT:    return "INS";
        case VK_DELETE:    return "DEL";
        case VK_HOME:      return "HOME";
        case VK_END:       return "END";
        case VK_PRIOR:     return "PGUP";
        case VK_NEXT:      return "PGDN";
        case VK_OEM_COMMA: return ",";
        case VK_OEM_PERIOD:return ".";
        case VK_OEM_MINUS: return "-";
        case VK_OEM_PLUS:  return "=";
        case VK_OEM_1:     return ";";
        case VK_OEM_2:     return "/";
        case VK_OEM_3:     return "`";
        case VK_OEM_4:     return "[";
        case VK_OEM_5:     return "\\";
        case VK_OEM_6:     return "]";
        case VK_OEM_7:     return "'";
        case VK_ADD:       return "NUM +";
        case VK_SUBTRACT:  return "NUM -";
        case VK_MULTIPLY:  return "NUM *";
        case VK_DIVIDE:    return "NUM /";
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "KEY %d", vk);
    return buf;
}

} // namespace au
