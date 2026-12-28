#pragma once

#include <windows.h>
#include <cstdint>
#include <string>

namespace cat {

// Pause hotkey representation shared by main.cpp (registration/persistence) and tray_menu.h (UI/recording).
// Modifier bits intentionally match Win32 MOD_ALT / MOD_CONTROL / MOD_SHIFT.
constexpr UINT kHotkeyModAlt   = 1u;
constexpr UINT kHotkeyModCtrl  = 2u;
constexpr UINT kHotkeyModShift = 4u;
constexpr UINT kHotkeyModMask  = kHotkeyModAlt | kHotkeyModCtrl | kHotkeyModShift;

struct HotkeySpec {
    UINT mods = 0; // Alt=1, Ctrl=2, Shift=4
    UINT vk = 0;   // virtual-key code

    bool operator==(const HotkeySpec& other) const {
        return mods == other.mods && vk == other.vk;
    }
    bool operator!=(const HotkeySpec& other) const {
        return !(*this == other);
    }
};

// Default: Alt+Q -> packed (Alt<<16)|'Q' = 0x00010051 (65617)
constexpr HotkeySpec kDefaultPauseHotkey{kHotkeyModAlt, 'Q'};

constexpr uint32_t packHotkey(const HotkeySpec& hk) {
    return ((hk.mods & kHotkeyModMask) << 16) | (hk.vk & 0xFFFFu);
}

constexpr HotkeySpec unpackHotkey(uint32_t packed) {
    HotkeySpec hk;
    hk.mods = (packed >> 16) & 0xFFFFu;
    hk.vk = packed & 0xFFFFu;
    return hk;
}

inline bool isModifierVk(UINT vk) {
    switch (vk) {
        case VK_SHIFT:
        case VK_LSHIFT:
        case VK_RSHIFT:
        case VK_CONTROL:
        case VK_LCONTROL:
        case VK_RCONTROL:
        case VK_MENU:
        case VK_LMENU:
        case VK_RMENU:
        case VK_LWIN:
        case VK_RWIN:
            return true;
        default:
            return false;
    }
}

inline bool isFunctionKeyVk(UINT vk) {
    return vk >= VK_F1 && vk <= VK_F24;
}

// A regular key must carry at least one of Ctrl/Alt/Shift; F1-F24 may be used alone.
// Modifier-only keys, Esc, Win combos and out-of-range values are never accepted.
inline bool isValidHotkey(const HotkeySpec& hk) {
    if (hk.vk == 0 || hk.vk > 0xFEu) return false;
    if (isModifierVk(hk.vk)) return false;
    if (hk.vk == VK_ESCAPE) return false;
    if ((hk.mods & ~kHotkeyModMask) != 0) return false;
    if (!isFunctionKeyVk(hk.vk) && hk.mods == 0) return false;
    return true;
}

// Decode a persisted packed value; returns false for negative/out-of-range/invalid combos.
inline bool parsePackedHotkey(long long packed, HotkeySpec& out) {
    if (packed < 0 || packed > 0x7FFFFLL) return false;
    HotkeySpec hk = unpackHotkey(static_cast<uint32_t>(packed));
    if (!isValidHotkey(hk)) return false;
    out = hk;
    return true;
}

inline bool isExtendedKeyVk(UINT vk) {
    switch (vk) {
        case VK_INSERT:
        case VK_DELETE:
        case VK_HOME:
        case VK_END:
        case VK_PRIOR:
        case VK_NEXT:
        case VK_LEFT:
        case VK_RIGHT:
        case VK_UP:
        case VK_DOWN:
        case VK_DIVIDE:
        case VK_NUMLOCK:
        case VK_RCONTROL:
        case VK_RMENU:
        case VK_LWIN:
        case VK_RWIN:
        case VK_APPS:
        case VK_SNAPSHOT:
            return true;
        default:
            return false;
    }
}

inline std::wstring keyNameForVk(UINT vk) {
    if (vk == 0) return L"?";
    UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    LONG lParam = static_cast<LONG>((sc & 0xFFu) << 16);
    if (isExtendedKeyVk(vk)) lParam |= (1L << 24);
    wchar_t buf[64]{};
    int n = GetKeyNameTextW(lParam, buf, static_cast<int>(sizeof(buf) / sizeof(buf[0])));
    if (n > 0) return std::wstring(buf, static_cast<size_t>(n));
    // Fallback for layouts/drivers where GetKeyNameTextW returns nothing.
    if (vk >= 'A' && vk <= 'Z') return std::wstring(1, static_cast<wchar_t>(vk));
    if (vk >= '0' && vk <= '9') return std::wstring(1, static_cast<wchar_t>(vk));
    if (isFunctionKeyVk(vk)) return L"F" + std::to_wstring(vk - VK_F1 + 1);
    return std::wstring(L"VK") + std::to_wstring(vk);
}

// Display order: Ctrl+Alt+Shift+<key>, e.g. "Alt+Q" / "Ctrl+Alt+F8".
inline std::wstring formatHotkey(const HotkeySpec& hk) {
    std::wstring out;
    if (hk.mods & kHotkeyModCtrl)  out += L"Ctrl+";
    if (hk.mods & kHotkeyModAlt)   out += L"Alt+";
    if (hk.mods & kHotkeyModShift) out += L"Shift+";
    out += keyNameForVk(hk.vk);
    return out;
}

} // namespace cat
