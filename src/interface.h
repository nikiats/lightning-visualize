#ifndef INTERFACE_H
#define INTERFACE_H

#include <windows.h>
#include <commctrl.h>

HWND AddProgressBar(HWND hwndParent, int x, int y, int width, int height);
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void SetupUserInterface(HWND hwnd);

#endif
