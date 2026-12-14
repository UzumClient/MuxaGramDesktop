# MuxaGram Desktop — iOS 27 Liquid Glass Edition

**MuxaGram Desktop** is a fully rebranded, iOS 27 **Liquid Glass** Telegram desktop client built on top of Telegram Desktop & AyuGram Desktop — combining Apple's luminous iOS 27 Liquid Glass design language with full Ghost Mode, Anti-Delete (Deleted & Edited Message History), Streamer Mode, and Local Filters.

## Highlights

- **iOS 27 Liquid Glass Design System** (`ayu/ui/muxa_liquid_glass.h/.cpp`):
  - **Figma iOS 27 Pill-Knob Switches** (`64×28` ratio wide capsule track, elongated `61%` white pill thumb, `#34C759` Apple Green tint, interactive liquid refraction press/glide physics, optional iOS Accessibility `I / O` labels) wired across Settings, Main Menu Drawer, MuxaGram Preferences, Ghost Mode, Profile Panels, Permissions, and Dialogs.
  - **Refractive Liquid Glass Surfaces**: Regular & Clear glass materials with curved top/bottom specular rim highlights, optical top sheen, and ambient shadows.
  - **Floating Pill Chat Composer & Rounded Sidebar Pills**: Modern iOS/macOS 27 floating pill composer bar, translucent glass top bar with a live **Ghost Mode** status pill, subtle glass bubble specular rims, and rounded floating sidebar selection pills.
  - **Windows 11 DWM Integration**: Automatic rounded window corners (`DWMWCP_ROUND`) and Mica backdrop (`DWMWA_SYSTEMBACKDROP_TYPE`) synced to dark/light mode.
  - **Live Liquid Glass Controls & Preview**: Dedicated **iOS 27 Liquid Glass** controls & interactive live preview card inside **MuxaGram Preferences → Appearance** (master toggle, switch style, Apple Green vs theme accent tint, `I / O` switch labels, floating bars toggle, and live `20%–100%` glass refraction intensity slider).
  - **iOS 27 Liquid Glass Themes & App Icons**: Harmonized Dark & Light Liquid Glass themes (`Telegram/Resources/muxa-liquid-glass-dark.tdesktop-theme`, `muxa-liquid-glass-light.tdesktop-theme`) + custom MuxaGram Liquid Glass squircle app icons.
- **Full Privacy & Anti-Delete Suite (Enabled by Default)**:
  - **Ghost Mode** (global & per-account): Don't Read Messages, Don't Read Stories, Don't Send Online, Don't Send Typing/Upload, Send Offline After Online, instant drawer & system tray toggles, plus a live emerald **Ghost** glass pill in the chat top bar.
  - **Deleted & Edited Messages History**: Automatically saves deleted messages (rendered cleanly with semi-transparent ghost styling & deleted badge) and full edit history in a local SQLite database.
  - **Streamer Mode, Message Filters, Custom Translator, Local Premium, Message Shots** and more.

## Building

Follow standard Telegram Desktop CMake instructions (Debug recommended):

```bash
cmake --build out --config Debug --target Telegram
```

## Credits

Built on **Telegram Desktop** (GPL v3) and **AyuGram Desktop**.
