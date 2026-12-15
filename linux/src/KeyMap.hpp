#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <linux/input-event-codes.h>

struct Pt {
    float x = 0.0f;
    float y = 0.0f;
};

enum class PhysicalKey {
    Escape, K1, K2, K3, K4, K5, K6, K7, K8, K9, K0, Minus, Equal, Backspace,
    Tab, Q, W, E, R, T, Y, U, I, O, P, LeftBracket, RightBracket, Backslash,
    CapsLock, A, S, D, F, G, H, J, K, L, Semicolon, Quote, Enter,
    LeftShift, Z, X, C, V, B, N, M, Comma, Period, Slash, RightShift, ArrowUp,
    LeftControl, LeftOption, LeftCommand, Space, RightCommand, RightOption, Fn, ArrowLeft, ArrowDown, ArrowRight,
    Grave, RightControl, ForwardDelete,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    Home, End, Insert, PageUp, PageDown, PrintScreen, ScrollLock, Pause, F13, F14, F15, F16, F17, F18, F19, F20, F21, F22, F23, F24, Keypad0, Keypad1, Keypad2, Keypad3, Keypad4, Keypad5, Keypad6, Keypad7, Keypad8, Keypad9, KeypadDecimal, KeypadDivide, KeypadMultiply, KeypadMinus, KeypadPlus, KeypadEnter, KeypadEqual, NumLock, VolumeUp, VolumeDown, Mute, PlayPause, NextTrack, PreviousTrack, StopMedia, IsoExtra, Compose,
    BrightnessDown, BrightnessUp, MicMute, KeypadComma, Ro, Katakana, Hiragana, Henkan, KatakanaHiragana, Muhenkan, Hangeul, Hanja, Yen, Calculator, Browser, Mail, Eject, Record, BrowserHome, Refresh, Search, BrowserBack, BrowserForward, Power, Sleep, Wake,
    None
};

static_assert(static_cast<size_t>(PhysicalKey::None) <= 256, "input broker key bitmap is too small");

inline std::string keyBadgeLabel(PhysicalKey k) {
    switch (k) {
        case PhysicalKey::Escape: return "ESC";
        case PhysicalKey::Grave: return "~";
        case PhysicalKey::K1: return "1"; case PhysicalKey::K2: return "2";
        case PhysicalKey::K3: return "3"; case PhysicalKey::K4: return "4";
        case PhysicalKey::K5: return "5"; case PhysicalKey::K6: return "6";
        case PhysicalKey::K7: return "7"; case PhysicalKey::K8: return "8";
        case PhysicalKey::K9: return "9"; case PhysicalKey::K0: return "0";
        case PhysicalKey::Minus: return "-"; case PhysicalKey::Equal: return "=";
        case PhysicalKey::Backspace: return "⌫";
        case PhysicalKey::ForwardDelete: return "DEL";
        case PhysicalKey::Tab: return "⇥";
        case PhysicalKey::Q: return "Q"; case PhysicalKey::W: return "W";
        case PhysicalKey::E: return "E"; case PhysicalKey::R: return "R";
        case PhysicalKey::T: return "T"; case PhysicalKey::Y: return "Y";
        case PhysicalKey::U: return "U"; case PhysicalKey::I: return "I";
        case PhysicalKey::O: return "O"; case PhysicalKey::P: return "P";
        case PhysicalKey::LeftBracket: return "["; case PhysicalKey::RightBracket: return "]";
        case PhysicalKey::Backslash: return "\\";
        case PhysicalKey::CapsLock: return "⇪";
        case PhysicalKey::A: return "A"; case PhysicalKey::S: return "S";
        case PhysicalKey::D: return "D"; case PhysicalKey::F: return "F";
        case PhysicalKey::G: return "G"; case PhysicalKey::H: return "H";
        case PhysicalKey::J: return "J"; case PhysicalKey::K: return "K";
        case PhysicalKey::L: return "L";
        case PhysicalKey::Semicolon: return ";"; case PhysicalKey::Quote: return "'";
        case PhysicalKey::Enter: return "↵";
        case PhysicalKey::LeftShift:
        case PhysicalKey::RightShift: return "⇧";
        case PhysicalKey::Z: return "Z"; case PhysicalKey::X: return "X";
        case PhysicalKey::C: return "C"; case PhysicalKey::V: return "V";
        case PhysicalKey::B: return "B"; case PhysicalKey::N: return "N";
        case PhysicalKey::M: return "M";
        case PhysicalKey::Comma: return ","; case PhysicalKey::Period: return ".";
        case PhysicalKey::Slash: return "/";
        case PhysicalKey::LeftControl:
        case PhysicalKey::RightControl: return "CTL";
        case PhysicalKey::LeftOption:
        case PhysicalKey::RightOption: return "ALT";
        case PhysicalKey::LeftCommand:
        case PhysicalKey::RightCommand: return "SUP";
        case PhysicalKey::Space: return "␣";
        case PhysicalKey::Fn: return "Fn";
        case PhysicalKey::ArrowUp: return "↑";
        case PhysicalKey::ArrowDown: return "↓";
        case PhysicalKey::ArrowLeft: return "←";
        case PhysicalKey::ArrowRight: return "→";
        case PhysicalKey::F1: return "F1"; case PhysicalKey::F2: return "F2";
        case PhysicalKey::F3: return "F3"; case PhysicalKey::F4: return "F4";
        case PhysicalKey::F5: return "F5"; case PhysicalKey::F6: return "F6";
        case PhysicalKey::F7: return "F7"; case PhysicalKey::F8: return "F8";
        case PhysicalKey::F9: return "F9"; case PhysicalKey::F10: return "F10";
        case PhysicalKey::F11: return "F11"; case PhysicalKey::F12: return "F12";
        case PhysicalKey::Home: return "HOME";
        case PhysicalKey::End: return "END";
        case PhysicalKey::Insert: return "INS";
        case PhysicalKey::PageUp: return "PGUP";
        case PhysicalKey::PageDown: return "PGDN";
        case PhysicalKey::PrintScreen: return "PRTSC";
        case PhysicalKey::ScrollLock: return "SCRLK";
        case PhysicalKey::Pause: return "PAUSE";
        case PhysicalKey::F13: return "F13";
        case PhysicalKey::F14: return "F14";
        case PhysicalKey::F15: return "F15";
        case PhysicalKey::F16: return "F16";
        case PhysicalKey::F17: return "F17";
        case PhysicalKey::F18: return "F18";
        case PhysicalKey::F19: return "F19";
        case PhysicalKey::F20: return "F20";
        case PhysicalKey::F21: return "F21";
        case PhysicalKey::F22: return "F22";
        case PhysicalKey::F23: return "F23";
        case PhysicalKey::F24: return "F24";
        case PhysicalKey::Keypad0: return "KP0";
        case PhysicalKey::Keypad1: return "KP1";
        case PhysicalKey::Keypad2: return "KP2";
        case PhysicalKey::Keypad3: return "KP3";
        case PhysicalKey::Keypad4: return "KP4";
        case PhysicalKey::Keypad5: return "KP5";
        case PhysicalKey::Keypad6: return "KP6";
        case PhysicalKey::Keypad7: return "KP7";
        case PhysicalKey::Keypad8: return "KP8";
        case PhysicalKey::Keypad9: return "KP9";
        case PhysicalKey::KeypadDecimal: return "KP.";
        case PhysicalKey::KeypadDivide: return "KP/";
        case PhysicalKey::KeypadMultiply: return "KP*";
        case PhysicalKey::KeypadMinus: return "KP-";
        case PhysicalKey::KeypadPlus: return "KP+";
        case PhysicalKey::KeypadEnter: return "KP↵";
        case PhysicalKey::KeypadEqual: return "KP=";
        case PhysicalKey::NumLock: return "NUM";
        case PhysicalKey::VolumeUp: return "VOL+";
        case PhysicalKey::VolumeDown: return "VOL-";
        case PhysicalKey::Mute: return "MUTE";
        case PhysicalKey::PlayPause: return "PLAY";
        case PhysicalKey::NextTrack: return "NEXT";
        case PhysicalKey::PreviousTrack: return "PREV";
        case PhysicalKey::StopMedia: return "STOP";
        case PhysicalKey::IsoExtra: return "ISO";
        case PhysicalKey::Compose: return "MENU";
        case PhysicalKey::BrightnessDown: return "BR-";
        case PhysicalKey::BrightnessUp: return "BR+";
        case PhysicalKey::MicMute: return "MIC";
        case PhysicalKey::KeypadComma: return "KP,";
        case PhysicalKey::Ro: return "RO";
        case PhysicalKey::Katakana: return "KATA";
        case PhysicalKey::Hiragana: return "HIRA";
        case PhysicalKey::Henkan: return "HENKAN";
        case PhysicalKey::KatakanaHiragana: return "KANA";
        case PhysicalKey::Muhenkan: return "MUHENKAN";
        case PhysicalKey::Hangeul: return "한";
        case PhysicalKey::Hanja: return "漢";
        case PhysicalKey::Yen: return "¥";
        case PhysicalKey::Calculator: return "CALC";
        case PhysicalKey::Browser: return "WEB";
        case PhysicalKey::Mail: return "MAIL";
        case PhysicalKey::Eject: return "EJECT";
        case PhysicalKey::Record: return "REC";
        case PhysicalKey::BrowserHome: return "WEB HOME";
        case PhysicalKey::Refresh: return "REFRESH";
        case PhysicalKey::Search: return "SEARCH";
        case PhysicalKey::BrowserBack: return "BACK";
        case PhysicalKey::BrowserForward: return "FORWARD";
        case PhysicalKey::Power: return "POWER";
        case PhysicalKey::Sleep: return "SLEEP";
        case PhysicalKey::Wake: return "WAKE";
        default: return "";
    }
}

inline PhysicalKey visualKeyOf(PhysicalKey k) {
    switch (k) {
        case PhysicalKey::Grave: return PhysicalKey::Escape;
        case PhysicalKey::ForwardDelete: return PhysicalKey::Backspace;
        case PhysicalKey::RightControl: return PhysicalKey::RightOption;
        case PhysicalKey::F1: return PhysicalKey::K1;
        case PhysicalKey::F2: return PhysicalKey::K2;
        case PhysicalKey::F3: return PhysicalKey::K3;
        case PhysicalKey::F4: return PhysicalKey::K4;
        case PhysicalKey::F5: return PhysicalKey::K5;
        case PhysicalKey::F6: return PhysicalKey::K6;
        case PhysicalKey::F7: return PhysicalKey::K7;
        case PhysicalKey::F8: return PhysicalKey::K8;
        case PhysicalKey::F9: return PhysicalKey::K9;
        case PhysicalKey::F10: return PhysicalKey::K0;
        case PhysicalKey::F11: return PhysicalKey::Minus;
        case PhysicalKey::F12: return PhysicalKey::Equal;
        case PhysicalKey::Keypad0: return PhysicalKey::K0;
        case PhysicalKey::Keypad1: return PhysicalKey::K1;
        case PhysicalKey::Keypad2: return PhysicalKey::K2;
        case PhysicalKey::Keypad3: return PhysicalKey::K3;
        case PhysicalKey::Keypad4: return PhysicalKey::K4;
        case PhysicalKey::Keypad5: return PhysicalKey::K5;
        case PhysicalKey::Keypad6: return PhysicalKey::K6;
        case PhysicalKey::Keypad7: return PhysicalKey::K7;
        case PhysicalKey::Keypad8: return PhysicalKey::K8;
        case PhysicalKey::Keypad9: return PhysicalKey::K9;
        case PhysicalKey::KeypadDecimal: return PhysicalKey::Period;
        case PhysicalKey::KeypadComma: return PhysicalKey::Comma;
        case PhysicalKey::KeypadDivide: return PhysicalKey::Slash;
        case PhysicalKey::KeypadMinus: return PhysicalKey::Minus;
        case PhysicalKey::KeypadPlus: return PhysicalKey::Equal;
        case PhysicalKey::KeypadEnter: return PhysicalKey::Enter;
        case PhysicalKey::KeypadEqual: return PhysicalKey::Equal;
        case PhysicalKey::PageUp: return PhysicalKey::ArrowUp;
        case PhysicalKey::PageDown: return PhysicalKey::ArrowDown;
        case PhysicalKey::Home: return PhysicalKey::ArrowLeft;
        case PhysicalKey::End: return PhysicalKey::ArrowRight;
        case PhysicalKey::Insert: return PhysicalKey::Backspace;
        default: return k;
    }
}

/// Viewer-left paw = cat's RIGHT hand (mouse + right side of keyboard).
/// Viewer-right paw = cat's LEFT hand (WASD, Q-T, A-G, Z-B, Space, Esc, Shift).
inline bool prefersViewerLeftPaw(PhysicalKey k) {
    switch (visualKeyOf(k)) {
        case PhysicalKey::Escape: case PhysicalKey::K1: case PhysicalKey::K2:
        case PhysicalKey::K3: case PhysicalKey::K4: case PhysicalKey::K5: case PhysicalKey::K6:
        case PhysicalKey::Tab: case PhysicalKey::Q: case PhysicalKey::W:
        case PhysicalKey::E: case PhysicalKey::R: case PhysicalKey::T:
        case PhysicalKey::CapsLock: case PhysicalKey::A: case PhysicalKey::S:
        case PhysicalKey::D: case PhysicalKey::F: case PhysicalKey::G:
        case PhysicalKey::LeftShift: case PhysicalKey::Z: case PhysicalKey::X:
        case PhysicalKey::C: case PhysicalKey::V: case PhysicalKey::B:
        case PhysicalKey::LeftControl: case PhysicalKey::LeftOption: case PhysicalKey::LeftCommand:
        case PhysicalKey::Space:
            return false;
        default:
            return true;
    }
}

/// Pure modifier / lock keys excluded from typing-combo rhythm & KPM counters.
inline bool isModifierKey(PhysicalKey k) {
    switch (k) {
        case PhysicalKey::LeftShift: case PhysicalKey::RightShift:
        case PhysicalKey::LeftControl: case PhysicalKey::RightControl:
        case PhysicalKey::LeftOption: case PhysicalKey::RightOption:
        case PhysicalKey::LeftCommand: case PhysicalKey::RightCommand:
        case PhysicalKey::CapsLock: case PhysicalKey::Fn:
            return true;
        default:
            return false;
    }
}

/// Map Linux kernel evdev keycode (also X11 evdev keycode - 8) -> PhysicalKey.
inline PhysicalKey mapLinuxEvdevKey(uint16_t code) {
    switch (code) {
        case KEY_ESC: return PhysicalKey::Escape;
        case KEY_1: return PhysicalKey::K1;
        case KEY_2: return PhysicalKey::K2;
        case KEY_3: return PhysicalKey::K3;
        case KEY_4: return PhysicalKey::K4;
        case KEY_5: return PhysicalKey::K5;
        case KEY_6: return PhysicalKey::K6;
        case KEY_7: return PhysicalKey::K7;
        case KEY_8: return PhysicalKey::K8;
        case KEY_9: return PhysicalKey::K9;
        case KEY_0: return PhysicalKey::K0;
        case KEY_MINUS: return PhysicalKey::Minus;
        case KEY_EQUAL: return PhysicalKey::Equal;
        case KEY_BACKSPACE: return PhysicalKey::Backspace;
        case KEY_DELETE: return PhysicalKey::ForwardDelete;
        case KEY_TAB: return PhysicalKey::Tab;
        case KEY_Q: return PhysicalKey::Q;
        case KEY_W: return PhysicalKey::W;
        case KEY_E: return PhysicalKey::E;
        case KEY_R: return PhysicalKey::R;
        case KEY_T: return PhysicalKey::T;
        case KEY_Y: return PhysicalKey::Y;
        case KEY_U: return PhysicalKey::U;
        case KEY_I: return PhysicalKey::I;
        case KEY_O: return PhysicalKey::O;
        case KEY_P: return PhysicalKey::P;
        case KEY_LEFTBRACE: return PhysicalKey::LeftBracket;
        case KEY_RIGHTBRACE: return PhysicalKey::RightBracket;
        case KEY_BACKSLASH: return PhysicalKey::Backslash;
        case KEY_CAPSLOCK: return PhysicalKey::CapsLock;
        case KEY_A: return PhysicalKey::A;
        case KEY_S: return PhysicalKey::S;
        case KEY_D: return PhysicalKey::D;
        case KEY_F: return PhysicalKey::F;
        case KEY_G: return PhysicalKey::G;
        case KEY_H: return PhysicalKey::H;
        case KEY_J: return PhysicalKey::J;
        case KEY_K: return PhysicalKey::K;
        case KEY_L: return PhysicalKey::L;
        case KEY_SEMICOLON: return PhysicalKey::Semicolon;
        case KEY_APOSTROPHE: return PhysicalKey::Quote;
        case KEY_GRAVE: return PhysicalKey::Grave;
        case KEY_ENTER: return PhysicalKey::Enter;
        case KEY_LEFTSHIFT: return PhysicalKey::LeftShift;
        case KEY_RIGHTSHIFT: return PhysicalKey::RightShift;
        case KEY_Z: return PhysicalKey::Z;
        case KEY_X: return PhysicalKey::X;
        case KEY_C: return PhysicalKey::C;
        case KEY_V: return PhysicalKey::V;
        case KEY_B: return PhysicalKey::B;
        case KEY_N: return PhysicalKey::N;
        case KEY_M: return PhysicalKey::M;
        case KEY_COMMA: return PhysicalKey::Comma;
        case KEY_DOT: return PhysicalKey::Period;
        case KEY_SLASH: return PhysicalKey::Slash;
        case KEY_LEFTCTRL: return PhysicalKey::LeftControl;
        case KEY_RIGHTCTRL: return PhysicalKey::RightControl;
        case KEY_LEFTALT: return PhysicalKey::LeftOption;
        case KEY_RIGHTALT: return PhysicalKey::RightOption;
        case KEY_LEFTMETA: return PhysicalKey::LeftCommand;
        case KEY_RIGHTMETA: return PhysicalKey::RightCommand;
        case KEY_SPACE: return PhysicalKey::Space;
        case KEY_UP: return PhysicalKey::ArrowUp;
        case KEY_DOWN: return PhysicalKey::ArrowDown;
        case KEY_LEFT: return PhysicalKey::ArrowLeft;
        case KEY_RIGHT: return PhysicalKey::ArrowRight;
        case KEY_FN: return PhysicalKey::Fn;
        case KEY_F1: return PhysicalKey::F1;
        case KEY_F2: return PhysicalKey::F2;
        case KEY_F3: return PhysicalKey::F3;
        case KEY_F4: return PhysicalKey::F4;
        case KEY_F5: return PhysicalKey::F5;
        case KEY_F6: return PhysicalKey::F6;
        case KEY_F7: return PhysicalKey::F7;
        case KEY_F8: return PhysicalKey::F8;
        case KEY_F9: return PhysicalKey::F9;
        case KEY_F10: return PhysicalKey::F10;
        case KEY_F11: return PhysicalKey::F11;
        case KEY_F12: return PhysicalKey::F12;
        case KEY_HOME: return PhysicalKey::Home;
        case KEY_END: return PhysicalKey::End;
        case KEY_INSERT: return PhysicalKey::Insert;
        case KEY_PAGEUP: return PhysicalKey::PageUp;
        case KEY_PAGEDOWN: return PhysicalKey::PageDown;
        case KEY_SYSRQ: return PhysicalKey::PrintScreen;
        case KEY_SCROLLLOCK: return PhysicalKey::ScrollLock;
        case KEY_PAUSE: return PhysicalKey::Pause;
        case KEY_F13: return PhysicalKey::F13;
        case KEY_F14: return PhysicalKey::F14;
        case KEY_F15: return PhysicalKey::F15;
        case KEY_F16: return PhysicalKey::F16;
        case KEY_F17: return PhysicalKey::F17;
        case KEY_F18: return PhysicalKey::F18;
        case KEY_F19: return PhysicalKey::F19;
        case KEY_F20: return PhysicalKey::F20;
        case KEY_F21: return PhysicalKey::F21;
        case KEY_F22: return PhysicalKey::F22;
        case KEY_F23: return PhysicalKey::F23;
        case KEY_F24: return PhysicalKey::F24;
        case KEY_KP0: return PhysicalKey::Keypad0;
        case KEY_KP1: return PhysicalKey::Keypad1;
        case KEY_KP2: return PhysicalKey::Keypad2;
        case KEY_KP3: return PhysicalKey::Keypad3;
        case KEY_KP4: return PhysicalKey::Keypad4;
        case KEY_KP5: return PhysicalKey::Keypad5;
        case KEY_KP6: return PhysicalKey::Keypad6;
        case KEY_KP7: return PhysicalKey::Keypad7;
        case KEY_KP8: return PhysicalKey::Keypad8;
        case KEY_KP9: return PhysicalKey::Keypad9;
        case KEY_KPDOT: return PhysicalKey::KeypadDecimal;
        case KEY_KPSLASH: return PhysicalKey::KeypadDivide;
        case KEY_KPASTERISK: return PhysicalKey::KeypadMultiply;
        case KEY_KPMINUS: return PhysicalKey::KeypadMinus;
        case KEY_KPPLUS: return PhysicalKey::KeypadPlus;
        case KEY_KPENTER: return PhysicalKey::KeypadEnter;
        case KEY_KPEQUAL: return PhysicalKey::KeypadEqual;
        case KEY_NUMLOCK: return PhysicalKey::NumLock;
        case KEY_VOLUMEUP: return PhysicalKey::VolumeUp;
        case KEY_VOLUMEDOWN: return PhysicalKey::VolumeDown;
        case KEY_MUTE: return PhysicalKey::Mute;
        case KEY_PLAYPAUSE: return PhysicalKey::PlayPause;
        case KEY_NEXTSONG: return PhysicalKey::NextTrack;
        case KEY_PREVIOUSSONG: return PhysicalKey::PreviousTrack;
        case KEY_STOPCD: return PhysicalKey::StopMedia;
        case KEY_102ND: return PhysicalKey::IsoExtra;
        case KEY_COMPOSE: return PhysicalKey::Compose;
        case KEY_BRIGHTNESSDOWN: return PhysicalKey::BrightnessDown;
        case KEY_BRIGHTNESSUP: return PhysicalKey::BrightnessUp;
        case KEY_MICMUTE: return PhysicalKey::MicMute;
        case KEY_KPCOMMA: return PhysicalKey::KeypadComma;
        case KEY_RO: return PhysicalKey::Ro;
        case KEY_KATAKANA: return PhysicalKey::Katakana;
        case KEY_HIRAGANA: return PhysicalKey::Hiragana;
        case KEY_HENKAN: return PhysicalKey::Henkan;
        case KEY_KATAKANAHIRAGANA: return PhysicalKey::KatakanaHiragana;
        case KEY_MUHENKAN: return PhysicalKey::Muhenkan;
        case KEY_HANGEUL: return PhysicalKey::Hangeul;
        case KEY_HANJA: return PhysicalKey::Hanja;
        case KEY_YEN: return PhysicalKey::Yen;
        case KEY_CALC: return PhysicalKey::Calculator;
        case KEY_WWW: return PhysicalKey::Browser;
        case KEY_MAIL: return PhysicalKey::Mail;
        case KEY_EJECTCD: return PhysicalKey::Eject;
        case KEY_RECORD: return PhysicalKey::Record;
        case KEY_HOMEPAGE: return PhysicalKey::BrowserHome;
        case KEY_REFRESH: return PhysicalKey::Refresh;
        case KEY_SEARCH: return PhysicalKey::Search;
        case KEY_BACK: return PhysicalKey::BrowserBack;
        case KEY_FORWARD: return PhysicalKey::BrowserForward;
        case KEY_POWER: return PhysicalKey::Power;
        case KEY_SLEEP: return PhysicalKey::Sleep;
        case KEY_WAKEUP: return PhysicalKey::Wake;
        default: return PhysicalKey::None;
    }
}

/// Return the X11 keycode for a representative evdev code for a physical key.
/// The broker protocol intentionally sends PhysicalKey values instead of raw
/// evdev codes; this inverse mapping preserves layout-aware key badges.
inline uint16_t x11KeycodeForPhysicalKey(PhysicalKey key) {
    switch (key) {
        case PhysicalKey::Escape: return KEY_ESC + 8;
        case PhysicalKey::K1: return KEY_1 + 8;
        case PhysicalKey::K2: return KEY_2 + 8;
        case PhysicalKey::K3: return KEY_3 + 8;
        case PhysicalKey::K4: return KEY_4 + 8;
        case PhysicalKey::K5: return KEY_5 + 8;
        case PhysicalKey::K6: return KEY_6 + 8;
        case PhysicalKey::K7: return KEY_7 + 8;
        case PhysicalKey::K8: return KEY_8 + 8;
        case PhysicalKey::K9: return KEY_9 + 8;
        case PhysicalKey::K0: return KEY_0 + 8;
        case PhysicalKey::Minus: return KEY_MINUS + 8;
        case PhysicalKey::Equal: return KEY_EQUAL + 8;
        case PhysicalKey::Backspace: return KEY_BACKSPACE + 8;
        case PhysicalKey::ForwardDelete: return KEY_DELETE + 8;
        case PhysicalKey::Tab: return KEY_TAB + 8;
        case PhysicalKey::Q: return KEY_Q + 8;
        case PhysicalKey::W: return KEY_W + 8;
        case PhysicalKey::E: return KEY_E + 8;
        case PhysicalKey::R: return KEY_R + 8;
        case PhysicalKey::T: return KEY_T + 8;
        case PhysicalKey::Y: return KEY_Y + 8;
        case PhysicalKey::U: return KEY_U + 8;
        case PhysicalKey::I: return KEY_I + 8;
        case PhysicalKey::O: return KEY_O + 8;
        case PhysicalKey::P: return KEY_P + 8;
        case PhysicalKey::LeftBracket: return KEY_LEFTBRACE + 8;
        case PhysicalKey::RightBracket: return KEY_RIGHTBRACE + 8;
        case PhysicalKey::Backslash: return KEY_BACKSLASH + 8;
        case PhysicalKey::CapsLock: return KEY_CAPSLOCK + 8;
        case PhysicalKey::A: return KEY_A + 8;
        case PhysicalKey::S: return KEY_S + 8;
        case PhysicalKey::D: return KEY_D + 8;
        case PhysicalKey::F: return KEY_F + 8;
        case PhysicalKey::G: return KEY_G + 8;
        case PhysicalKey::H: return KEY_H + 8;
        case PhysicalKey::J: return KEY_J + 8;
        case PhysicalKey::K: return KEY_K + 8;
        case PhysicalKey::L: return KEY_L + 8;
        case PhysicalKey::Semicolon: return KEY_SEMICOLON + 8;
        case PhysicalKey::Quote: return KEY_APOSTROPHE + 8;
        case PhysicalKey::Enter: return KEY_ENTER + 8;
        case PhysicalKey::LeftShift: return KEY_LEFTSHIFT + 8;
        case PhysicalKey::RightShift: return KEY_RIGHTSHIFT + 8;
        case PhysicalKey::Z: return KEY_Z + 8;
        case PhysicalKey::X: return KEY_X + 8;
        case PhysicalKey::C: return KEY_C + 8;
        case PhysicalKey::V: return KEY_V + 8;
        case PhysicalKey::B: return KEY_B + 8;
        case PhysicalKey::N: return KEY_N + 8;
        case PhysicalKey::M: return KEY_M + 8;
        case PhysicalKey::Comma: return KEY_COMMA + 8;
        case PhysicalKey::Period: return KEY_DOT + 8;
        case PhysicalKey::Slash: return KEY_SLASH + 8;
        case PhysicalKey::LeftControl: return KEY_LEFTCTRL + 8;
        case PhysicalKey::RightControl: return KEY_RIGHTCTRL + 8;
        case PhysicalKey::LeftOption: return KEY_LEFTALT + 8;
        case PhysicalKey::RightOption: return KEY_RIGHTALT + 8;
        case PhysicalKey::LeftCommand: return KEY_LEFTMETA + 8;
        case PhysicalKey::RightCommand: return KEY_RIGHTMETA + 8;
        case PhysicalKey::Space: return KEY_SPACE + 8;
        case PhysicalKey::ArrowUp: return KEY_UP + 8;
        case PhysicalKey::ArrowDown: return KEY_DOWN + 8;
        case PhysicalKey::ArrowLeft: return KEY_LEFT + 8;
        case PhysicalKey::ArrowRight: return KEY_RIGHT + 8;
        case PhysicalKey::Fn: return KEY_FN + 8;
        case PhysicalKey::Grave: return KEY_GRAVE + 8;
        case PhysicalKey::F1: return KEY_F1 + 8;
        case PhysicalKey::F2: return KEY_F2 + 8;
        case PhysicalKey::F3: return KEY_F3 + 8;
        case PhysicalKey::F4: return KEY_F4 + 8;
        case PhysicalKey::F5: return KEY_F5 + 8;
        case PhysicalKey::F6: return KEY_F6 + 8;
        case PhysicalKey::F7: return KEY_F7 + 8;
        case PhysicalKey::F8: return KEY_F8 + 8;
        case PhysicalKey::F9: return KEY_F9 + 8;
        case PhysicalKey::F10: return KEY_F10 + 8;
        case PhysicalKey::F11: return KEY_F11 + 8;
        case PhysicalKey::F12: return KEY_F12 + 8;
        case PhysicalKey::Home: return KEY_HOME + 8;
        case PhysicalKey::End: return KEY_END + 8;
        case PhysicalKey::Insert: return KEY_INSERT + 8;
        case PhysicalKey::PageUp: return KEY_PAGEUP + 8;
        case PhysicalKey::PageDown: return KEY_PAGEDOWN + 8;
        case PhysicalKey::PrintScreen: return KEY_SYSRQ + 8;
        case PhysicalKey::ScrollLock: return KEY_SCROLLLOCK + 8;
        case PhysicalKey::Pause: return KEY_PAUSE + 8;
        case PhysicalKey::F13: return KEY_F13 + 8;
        case PhysicalKey::F14: return KEY_F14 + 8;
        case PhysicalKey::F15: return KEY_F15 + 8;
        case PhysicalKey::F16: return KEY_F16 + 8;
        case PhysicalKey::F17: return KEY_F17 + 8;
        case PhysicalKey::F18: return KEY_F18 + 8;
        case PhysicalKey::F19: return KEY_F19 + 8;
        case PhysicalKey::F20: return KEY_F20 + 8;
        case PhysicalKey::F21: return KEY_F21 + 8;
        case PhysicalKey::F22: return KEY_F22 + 8;
        case PhysicalKey::F23: return KEY_F23 + 8;
        case PhysicalKey::F24: return KEY_F24 + 8;
        case PhysicalKey::Keypad0: return KEY_KP0 + 8;
        case PhysicalKey::Keypad1: return KEY_KP1 + 8;
        case PhysicalKey::Keypad2: return KEY_KP2 + 8;
        case PhysicalKey::Keypad3: return KEY_KP3 + 8;
        case PhysicalKey::Keypad4: return KEY_KP4 + 8;
        case PhysicalKey::Keypad5: return KEY_KP5 + 8;
        case PhysicalKey::Keypad6: return KEY_KP6 + 8;
        case PhysicalKey::Keypad7: return KEY_KP7 + 8;
        case PhysicalKey::Keypad8: return KEY_KP8 + 8;
        case PhysicalKey::Keypad9: return KEY_KP9 + 8;
        case PhysicalKey::KeypadDecimal: return KEY_KPDOT + 8;
        case PhysicalKey::KeypadDivide: return KEY_KPSLASH + 8;
        case PhysicalKey::KeypadMultiply: return KEY_KPASTERISK + 8;
        case PhysicalKey::KeypadMinus: return KEY_KPMINUS + 8;
        case PhysicalKey::KeypadPlus: return KEY_KPPLUS + 8;
        case PhysicalKey::KeypadEnter: return KEY_KPENTER + 8;
        case PhysicalKey::KeypadEqual: return KEY_KPEQUAL + 8;
        case PhysicalKey::NumLock: return KEY_NUMLOCK + 8;
        case PhysicalKey::VolumeUp: return KEY_VOLUMEUP + 8;
        case PhysicalKey::VolumeDown: return KEY_VOLUMEDOWN + 8;
        case PhysicalKey::Mute: return KEY_MUTE + 8;
        case PhysicalKey::PlayPause: return KEY_PLAYPAUSE + 8;
        case PhysicalKey::NextTrack: return KEY_NEXTSONG + 8;
        case PhysicalKey::PreviousTrack: return KEY_PREVIOUSSONG + 8;
        case PhysicalKey::StopMedia: return KEY_STOPCD + 8;
        case PhysicalKey::IsoExtra: return KEY_102ND + 8;
        case PhysicalKey::Compose: return KEY_COMPOSE + 8;
        case PhysicalKey::BrightnessDown: return KEY_BRIGHTNESSDOWN + 8;
        case PhysicalKey::BrightnessUp: return KEY_BRIGHTNESSUP + 8;
        case PhysicalKey::MicMute: return KEY_MICMUTE + 8;
        case PhysicalKey::KeypadComma: return KEY_KPCOMMA + 8;
        case PhysicalKey::Ro: return KEY_RO + 8;
        case PhysicalKey::Katakana: return KEY_KATAKANA + 8;
        case PhysicalKey::Hiragana: return KEY_HIRAGANA + 8;
        case PhysicalKey::Henkan: return KEY_HENKAN + 8;
        case PhysicalKey::KatakanaHiragana: return KEY_KATAKANAHIRAGANA + 8;
        case PhysicalKey::Muhenkan: return KEY_MUHENKAN + 8;
        case PhysicalKey::Hangeul: return KEY_HANGEUL + 8;
        case PhysicalKey::Hanja: return KEY_HANJA + 8;
        case PhysicalKey::Yen: return KEY_YEN + 8;
        case PhysicalKey::Calculator: return KEY_CALC + 8;
        case PhysicalKey::Browser: return KEY_WWW + 8;
        case PhysicalKey::Mail: return KEY_MAIL + 8;
        case PhysicalKey::Eject: return KEY_EJECTCD + 8;
        case PhysicalKey::Record: return KEY_RECORD + 8;
        case PhysicalKey::BrowserHome: return KEY_HOMEPAGE + 8;
        case PhysicalKey::Refresh: return KEY_REFRESH + 8;
        case PhysicalKey::Search: return KEY_SEARCH + 8;
        case PhysicalKey::BrowserBack: return KEY_BACK + 8;
        case PhysicalKey::BrowserForward: return KEY_FORWARD + 8;
        case PhysicalKey::Power: return KEY_POWER + 8;
        case PhysicalKey::Sleep: return KEY_SLEEP + 8;
        case PhysicalKey::Wake: return KEY_WAKEUP + 8;
        default: return 0;
    }
}

struct VisualKeycap {
    PhysicalKey key;
    int row;
    float xUnits;
    float widthUnits;
    bool isAmberAccent;

    Pt normalizedCenter() const {
        return { xUnits + widthUnits * 0.5f, (row + 0.5f) / 5.0f };
    }
};

class KeyboardLayout {
public:
    static bool& levelKeyboard() {
        static bool v = true;
        return v;
    }

    static const std::vector<VisualKeycap>& keycaps() {
        static const std::vector<VisualKeycap> caps = build();
        return caps;
    }

    static Pt screenQuadPoint(float su, float sv) {
        const bool level = levelKeyboard();
        const Pt topLeft     = level ? Pt{ 109.0f, 242.0f } : Pt{ 109.0f, 238.0f };
        const Pt topRight    = level ? Pt{ 281.0f, 242.0f } : Pt{ 281.0f, 247.0f };
        const Pt bottomLeft  = level ? Pt{ 103.0f, 287.0f } : Pt{ 103.0f, 282.0f };
        const Pt bottomRight = level ? Pt{ 287.0f, 287.0f } : Pt{ 286.0f, 292.0f };

        float topX = topLeft.x + (topRight.x - topLeft.x) * su;
        float topY = topLeft.y + (topRight.y - topLeft.y) * su;
        float botX = bottomLeft.x + (bottomRight.x - bottomLeft.x) * su;
        float botY = bottomLeft.y + (bottomRight.y - bottomLeft.y) * su;
        return { topX + (botX - topX) * sv, topY + (botY - topY) * sv };
    }

    /// 180° rotated to face the cat: Spacebar closest to cat (top), amber Enter left, amber Esc bottom-right!
    static Pt canvasPoint(float u, float v) {
        return screenQuadPoint(1.0f - u, 1.0f - v);
    }

    static Pt canvasPointForKey(PhysicalKey key) {
        PhysicalKey vk = visualKeyOf(key);
        const auto& map = lookup();
        auto it = map.find(vk);
        if (it != map.end()) {
            Pt c = it->second.normalizedCenter();
            return canvasPoint(c.x, c.y);
        }
        return canvasPoint(0.5f, 0.5f);
    }

    struct V2KeyCellInfo {
        int row;
        int col;
        Pt center;
    };

    /// Bilinear interpolation on Xiao Douni Video 2's angled hand-drawn keyboard surface (`u` left->right, `v` top->bottom in 832x720 V2Space).
    static Pt v2KbPoint(float u, float v) {
        constexpr Pt tl = { 242.0f, 336.0f };
        constexpr Pt tr = { 782.0f, 446.0f };
        constexpr Pt br = { 584.0f, 586.0f };
        constexpr Pt bl = {  28.0f, 440.0f };
        float topX = tl.x + (tr.x - tl.x) * u;
        float topY = tl.y + (tr.y - tl.y) * u;
        float botX = bl.x + (br.x - bl.x) * u;
        float botY = bl.y + (br.y - bl.y) * u;
        return { topX + (botX - topX) * v, topY + (botY - topY) * v };
    }

    /// Single source of truth mapping any PhysicalKey -> exact Video 2 keyboard cell (row, col) and V2Space center point.
    static V2KeyCellInfo v2KeyCellInfo(PhysicalKey key) {
        constexpr float wellU0 = 0.31f, wellU1 = 0.95f;
        constexpr float wellV0 = 0.11f, wellV1 = 0.87f;
        PhysicalKey vk = visualKeyOf(key);
        if (vk == PhysicalKey::Space) {
            float su = wellU0 + (wellU1 - wellU0) * (4.0f / 8.0f);
            float sv = wellV0 + (wellV1 - wellV0) * (3.5f / 4.0f);
            return { 3, 2, v2KbPoint(su, sv) };
        }
        const auto& map = lookup();
        auto it = map.find(vk);
        if (it == map.end()) {
            float su = wellU0 + (wellU1 - wellU0) * (3.5f / 8.0f);
            float sv = wellV0 + (wellV1 - wellV0) * (1.5f / 4.0f);
            return { 1, 3, v2KbPoint(su, sv) };
        }
        const VisualKeycap& cap = it->second;
        float normU = std::clamp(1.0f - (cap.xUnits + cap.widthUnits * 0.5f), 0.0f, 1.0f);
        int col = std::clamp((int)(normU * 7.99f), 0, 7);
        int row = std::clamp(cap.row >= 3 ? 3 : cap.row, 0, 3);
        if (row == 3 && col >= 2 && col <= 5) {
            row = 2;
        }
        float su = wellU0 + (wellU1 - wellU0) * (((float)col + 0.5f) / 8.0f);
        float sv = wellV0 + (wellV1 - wellV0) * (((float)row + 0.5f) / 4.0f);
        return { row, col, v2KbPoint(su, sv) };
    }

    static Pt v2KeyCellCenter(PhysicalKey key) {
        return v2KeyCellInfo(key).center;
    }

private:
    static std::vector<VisualKeycap> build() {
        struct Entry { PhysicalKey k; float w; bool amber; };
        const std::vector<std::vector<Entry>> rows = {
            {
                {PhysicalKey::Escape, 1.0f, true}, {PhysicalKey::K1, 1.0f, false}, {PhysicalKey::K2, 1.0f, false},
                {PhysicalKey::K3, 1.0f, false}, {PhysicalKey::K4, 1.0f, false}, {PhysicalKey::K5, 1.0f, false},
                {PhysicalKey::K6, 1.0f, false}, {PhysicalKey::K7, 1.0f, false}, {PhysicalKey::K8, 1.0f, false},
                {PhysicalKey::K9, 1.0f, false}, {PhysicalKey::K0, 1.0f, false}, {PhysicalKey::Minus, 1.0f, false},
                {PhysicalKey::Equal, 1.0f, false}, {PhysicalKey::Backspace, 2.0f, false}
            },
            {
                {PhysicalKey::Tab, 1.5f, false}, {PhysicalKey::Q, 1.0f, false}, {PhysicalKey::W, 1.0f, false},
                {PhysicalKey::E, 1.0f, false}, {PhysicalKey::R, 1.0f, false}, {PhysicalKey::T, 1.0f, false},
                {PhysicalKey::Y, 1.0f, false}, {PhysicalKey::U, 1.0f, false}, {PhysicalKey::I, 1.0f, false},
                {PhysicalKey::O, 1.0f, false}, {PhysicalKey::P, 1.0f, false}, {PhysicalKey::LeftBracket, 1.0f, false},
                {PhysicalKey::RightBracket, 1.0f, false}, {PhysicalKey::Backslash, 1.5f, false}
            },
            {
                {PhysicalKey::CapsLock, 1.75f, false}, {PhysicalKey::A, 1.0f, false}, {PhysicalKey::S, 1.0f, false},
                {PhysicalKey::D, 1.0f, false}, {PhysicalKey::F, 1.0f, false}, {PhysicalKey::G, 1.0f, false},
                {PhysicalKey::H, 1.0f, false}, {PhysicalKey::J, 1.0f, false}, {PhysicalKey::K, 1.0f, false},
                {PhysicalKey::L, 1.0f, false}, {PhysicalKey::Semicolon, 1.0f, false}, {PhysicalKey::Quote, 1.0f, false},
                {PhysicalKey::Enter, 2.25f, true}
            },
            {
                {PhysicalKey::LeftShift, 2.25f, false}, {PhysicalKey::Z, 1.0f, false}, {PhysicalKey::X, 1.0f, false},
                {PhysicalKey::C, 1.0f, false}, {PhysicalKey::V, 1.0f, false}, {PhysicalKey::B, 1.0f, false},
                {PhysicalKey::N, 1.0f, false}, {PhysicalKey::M, 1.0f, false}, {PhysicalKey::Comma, 1.0f, false},
                {PhysicalKey::Period, 1.0f, false}, {PhysicalKey::Slash, 1.0f, false},
                {PhysicalKey::RightShift, 1.75f, false}, {PhysicalKey::ArrowUp, 1.0f, false}
            },
            {
                {PhysicalKey::LeftControl, 1.25f, false}, {PhysicalKey::LeftOption, 1.25f, false},
                {PhysicalKey::LeftCommand, 1.25f, false}, {PhysicalKey::Space, 6.25f, false},
                {PhysicalKey::RightCommand, 1.0f, false}, {PhysicalKey::RightOption, 1.0f, false},
                {PhysicalKey::ArrowLeft, 1.0f, false}, {PhysicalKey::ArrowDown, 1.0f, false},
                {PhysicalKey::ArrowRight, 1.0f, false}
            }
        };

        std::vector<VisualKeycap> out;
        constexpr float totalUnits = 15.0f;
        for (int r = 0; r < (int)rows.size(); ++r) {
            float cursor = 0.0f;
            for (const auto& e : rows[r]) {
                out.push_back({ e.k, r, cursor / totalUnits, e.w / totalUnits, e.amber });
                cursor += e.w;
            }
        }
        return out;
    }

    static const std::unordered_map<PhysicalKey, VisualKeycap>& lookup() {
        static const auto map = [] {
            std::unordered_map<PhysicalKey, VisualKeycap> m;
            for (const auto& c : keycaps()) m[c.key] = c;
            return m;
        }();
        return map;
    }
};
