#include "TextService.h"

#include <windows.h>

BOOL APIENTRY DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(module);
        SetModuleInstance(module);
        break;
    default:
        break;
    }
    return TRUE;
}
