#pragma once

#include <windows.h>

// Locate the system language chip 「简体」 on the taskbar (Win11 via UI Automation).
bool FindSystemJiantiziRect(RECT* out);

// True if `rect` overlaps a tray notify / app icon (Feishu etc.).
bool TrayAnchorHitsNotifyIcon(const RECT& rect);
