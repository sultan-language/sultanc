/* A program whose entry is WinMain; it exits with 9 when its arguments are
   `"a b" c`. */
#include <string.h>
#include <windows.h>

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show) {
    return instance == GetModuleHandleA(0) && previous == 0 && strcmp(command, "\"a b\" c") == 0 ? 9 : 1;
}
