#pragma once

#include <windows.h>

#include <string>

namespace PetBridge {

enum class Character {
    Yier, // 一二 — cream keyboard
    Bubu, // 布布 — grey keyboard
};

bool EnsurePetVisible();
bool GetPetRect(RECT* out);
Character GetActiveCharacter(); // reads pet desktop.json; defaults to Yier
// Microsoft-style: place candidate under the caret (pet no longer used for layout).
POINT AnchorBesidePetOrCaret(POINT caret, int candidateWidth, int candidateHeight);

} // namespace PetBridge
