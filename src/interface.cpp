#include "interface.h"
#include "lightmanager.h"
#include "lightning.h"
#include "scene.h"
#include <commctrl.h>
#include <string>
#include <thread>
#include <sstream>
#include <iomanip>
#include <windows.h>

static WNDPROC originalWndProc = nullptr;
static HWND hwndMain = nullptr;
static HWND hwndProgressBar = nullptr;
static HWND hwndProgressLabel = nullptr;

static HWND hEditCamX = nullptr;
static HWND hEditCamY = nullptr;
static HWND hEditCamZ = nullptr;
static HWND hEditSourceX = nullptr;
static HWND hEditSourceY = nullptr;
static HWND hEditSourceZ = nullptr;
static HWND hEditDuration = nullptr;
static HWND hEditFrameCount = nullptr;
static HWND hCheckboxBlur = nullptr;
static HWND hCheckboxInterpolation = nullptr;

const UINT WM_RENDER_DONE = WM_USER + 1;
const UINT WM_ANIMATION_DONE = WM_USER + 2;
const UINT WM_LIGHTNING_GENERATED = WM_USER + 3;

static LARGE_INTEGER g_frequency = { 0 };

double GetTimeMs(LARGE_INTEGER counter) {
    return (double)(counter.QuadPart) * 1000.0 / g_frequency.QuadPart;
}

std::wstring DoubleToWString(double value) {
    std::wstringstream ss;
    ss << std::fixed << std::setprecision(2) << value;
    return ss.str();
}

std::wstring IntToWString(int value) {
    std::wstringstream ss;
    ss << value;
    return ss.str();
}

std::wstring GetTextFromEdit(HWND hEdit) {
    int length = GetWindowTextLength(hEdit);
    std::wstring buffer(length + 1, L'\0');
    GetWindowText(hEdit, &buffer[0], length + 1);
    buffer.resize(length);
    return buffer;
}

bool GetBlurEnabled() {
    if (hCheckboxBlur) {
        return SendMessage(hCheckboxBlur, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }
    return false;
}

bool GetInterpolationEnabled() {
    if (hCheckboxInterpolation) {
        return SendMessage(hCheckboxInterpolation, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }
    return false;
}

HWND AddProgressBar(HWND hwndParent, int x, int y, int width, int height) {
    HWND hwndPB = CreateWindowEx(
        0,
        PROGRESS_CLASS,
        NULL,
        WS_CHILD | WS_VISIBLE,
        x, y,
        width, height,
        hwndParent,
        (HMENU)0,
        GetModuleHandle(NULL),
        NULL
    );
    SendMessage(hwndPB, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
    SendMessage(hwndPB, PBM_SETPOS, 0, 0);
    return hwndPB;
}

void ShowModalMessage(const std::wstring& message, const std::wstring& title = L"Сообщение") {
    MessageBox(NULL, message.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION);
}

void ShowProgressBar() {
    if (hwndProgressBar) ShowWindow(hwndProgressBar, SW_SHOW);
    if (hwndProgressLabel) ShowWindow(hwndProgressLabel, SW_SHOW);
}

void HideProgressBar() {
    if (hwndProgressBar) ShowWindow(hwndProgressBar, SW_HIDE);
    if (hwndProgressLabel) ShowWindow(hwndProgressLabel, SW_HIDE);
}

void SetProgressBarText(const std::wstring& text) {
    if (hwndProgressLabel) SetWindowText(hwndProgressLabel, text.c_str());
}

void SetProgressBarPos(double percent) {
    if (hwndProgressBar) {
        int pos = static_cast<int>(percent);
        if (pos < 0) pos = 0;
        if (pos > 100) pos = 100;
        SendMessage(hwndProgressBar, PBM_SETPOS, pos, 0);
    }
}

void RenderInThread()
{
    LARGE_INTEGER start_count, end_count;

    QueryPerformanceFrequency(&g_frequency);
    QueryPerformanceCounter(&start_count);

    unsigned char* pixels = RenderFrameAsync(SetProgressBarPos);

    QueryPerformanceCounter(&end_count);
    double time_spent = (double)(end_count.QuadPart - start_count.QuadPart) * 1000.0 / g_frequency.QuadPart;

    std::cout << std::fixed << std::setprecision(3)
        << "RenderFrameAsync time: " << time_spent << " ms" << std::endl;
    PostMessage(hwndMain, WM_RENDER_DONE, (WPARAM)pixels, 0);
}

void RenderAnimationInThread()
{
    RenderAnimationAsync(SetProgressBarPos);
    //RenderAnimationFrameCountMeasurement(SetProgressBarPos);
    //RenderAnimationAsyncMeasurement(SetProgressBarPos);
    PostMessage(hwndMain, WM_ANIMATION_DONE, 0, 0);
}

void GenerateLightningInThread()
{
    LightningController* lightningController = LightningController::instance();
    lightningController->generate();
    PostMessage(hwndMain, WM_LIGHTNING_GENERATED, 0, 0);
}

bool ExtractSettings() {
    SceneSettings& settings = SceneSettings::instance();
    settings.setUseInterpolate(GetInterpolationEnabled());
    settings.setUseSmoothing(GetBlurEnabled());

    try {
        std::wstring camX = GetTextFromEdit(hEditCamX);
        std::wstring camY = GetTextFromEdit(hEditCamY);
        std::wstring camZ = GetTextFromEdit(hEditCamZ);
        if (!camX.empty() && !camY.empty() && !camZ.empty()) {
            double x = std::stod(camX);
            double y = std::stod(camY);
            double z = std::stod(camZ);
            settings.setEye(vec3(x, y, z));
        }
    }
    catch (const std::exception&) {
        MessageBox(hwndMain, L"Некорректное значение позиции камеры", L"Ошибка", MB_OK | MB_ICONERROR);
        return false;
    }
    try {
        std::wstring srcX = GetTextFromEdit(hEditSourceX);
        std::wstring srcY = GetTextFromEdit(hEditSourceY);
        std::wstring srcZ = GetTextFromEdit(hEditSourceZ);
        if (!srcX.empty() && !srcY.empty() && !srcZ.empty()) {
            double x = std::stod(srcX);
            double y = std::stod(srcY);
            double z = std::stod(srcZ);

            if (abs(settings.getLightPosition()[0] - x) + abs(settings.getLightPosition()[1] - y) + abs(settings.getLightPosition()[2] - z) > 1e-3)
                settings.setLightPosition(vec3(x, y, z));
        }
    }
    catch (const std::exception&) {
        MessageBox(hwndMain, L"Некорректное значение позиции источника", L"Ошибка", MB_OK | MB_ICONERROR);
        return false;
    }
    try {
        std::wstring duration = GetTextFromEdit(hEditDuration);
        if (!duration.empty()) {
            double dur = std::stod(duration);
            settings.setLightningDuration(dur);
        }
    }
    catch (const std::exception&) {
        MessageBox(hwndMain, L"Некорректное значение длительности анимации", L"Ошибка", MB_OK | MB_ICONERROR);
        return false;
    }
    try {
        std::wstring frameCount = GetTextFromEdit(hEditFrameCount);
        if (!frameCount.empty()) {
            int frames = std::stoi(frameCount);
            settings.setFrames(frames);
        }
    }
    catch (const std::exception&) {
        MessageBox(hwndMain, L"Некорректное значение количества кадров анимации", L"Ошибка", MB_OK | MB_ICONERROR);
        return false;
    }
    return true;
}

void HandleRenderButton() {
    if (!ExtractSettings()) return;
    ShowProgressBar();
    SetProgressBarText(L"Выполняется создание кадра");
    InvalidateRect(hwndMain, nullptr, FALSE);
    UpdateWindow(hwndMain);
    std::thread renderThread(RenderInThread);
    renderThread.detach();
}

void HandlePlayFramesButton() {
    try {
        std::wstring duration = GetTextFromEdit(hEditDuration);
        if (!duration.empty()) {
            double dur = std::stod(duration);
            SceneSettings::instance().setLightningDuration(dur);
        }
    }
    catch (const std::exception&) {
        MessageBox(hwndMain, L"Некорректное значение длительности анимации", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    PlayAnimation();
}

void HandleLightningStrike() {
    if (!ExtractSettings()) return;

    try {
        std::wstring frameCount = GetTextFromEdit(hEditFrameCount);
        if (!frameCount.empty()) {
            int frames = std::stoi(frameCount);
            if (frames < 3) {
                MessageBox(hwndMain, L"Укажите количество кадров больше или равно 3", L"Ошибка", MB_OK | MB_ICONWARNING);
                return;
            }
        }
    }
    catch (const std::exception&) {
        MessageBox(hwndMain, L"Некорректное значение количества кадров анимации", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }

    LightningController* lightningController = LightningController::instance();
    if (!lightningController->getLightningGenerated())
        lightningController->generate();
    lightningController->resetStage();
    ShowProgressBar();
    SetProgressBarText(L"Выполняется создание кадров анимации");
    InvalidateRect(hwndMain, nullptr, FALSE);
    UpdateWindow(hwndMain);
    std::thread renderThread(RenderAnimationInThread);
    renderThread.detach();
}

void HandleGenerateLightning() {
    std::thread generateThread(GenerateLightningInThread);
    generateThread.detach();
}

std::wstring GetCameraX() { return GetTextFromEdit(hEditCamX); }
std::wstring GetCameraY() { return GetTextFromEdit(hEditCamY); }
std::wstring GetCameraZ() { return GetTextFromEdit(hEditCamZ); }
std::wstring GetSourceX() { return GetTextFromEdit(hEditSourceX); }
std::wstring GetSourceY() { return GetTextFromEdit(hEditSourceY); }
std::wstring GetSourceZ() { return GetTextFromEdit(hEditSourceZ); }

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COMMAND: {
        auto id = LOWORD(wParam);
        if (id == 1) {
            HandleLightningStrike();
            return 0;
        }
        else if (id == 2) {
            HandleRenderButton();
            return 0;
        }
        else if (id == 3) {
            HandlePlayFramesButton();
            return 0;
        }
        else if (id == 4) {
            HandleGenerateLightning();
            return 0;
        }
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_RENDER_DONE:
    {
        HideProgressBar();
        InvalidateRect(hwndMain, nullptr, FALSE);
        UpdateWindow(hwndMain);
        unsigned char* pixels = (unsigned char*)wParam;
        RenderFrameSync(pixels);
        return 0;
    }
    case WM_ANIMATION_DONE:
    {
        HideProgressBar();
        InvalidateRect(hwndMain, nullptr, FALSE);
        UpdateWindow(hwndMain);
        RenderAnimationSync();
        return 0;
    }
    case WM_LIGHTNING_GENERATED:
    {
        MessageBox(hwndMain, L"Молния обновлена", L"Готово", MB_OK | MB_ICONINFORMATION);
        return 0;
    }
    default:
        return CallWindowProc(originalWndProc, hwnd, msg, wParam, lParam);
    }
    return 0;
}

void SetupUserInterface(HWND hwnd) {
    hwndMain = hwnd;
    originalWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);

    SceneSettings& settings = SceneSettings::instance();
    vec3 eye = settings.getEye();
    vec3 lightPos = settings.getLightPosition();

    RECT rect;
    GetClientRect(hwnd, &rect);
    int centerX = (rect.right - rect.left) / 2;
    int centerY = (rect.bottom - rect.top) / 2;
    int yPos = 10;
    CreateWindow(L"STATIC", L"Позиция камеры", WS_VISIBLE | WS_CHILD,
        10, yPos, 200, 20, hwnd, (HMENU)100, GetModuleHandle(NULL), NULL);
    yPos += 22;
    hEditCamX = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        10, yPos, 80, 20, hwnd, (HMENU)101, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditCamX, DoubleToWString(eye[0]).c_str());
    hEditCamY = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        95, yPos, 80, 20, hwnd, (HMENU)103, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditCamY, DoubleToWString(eye[1]).c_str());
    hEditCamZ = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        180, yPos, 80, 20, hwnd, (HMENU)105, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditCamZ, DoubleToWString(eye[2]).c_str());
    yPos += 30;
    CreateWindow(L"STATIC", L"Позиция источника", WS_VISIBLE | WS_CHILD,
        10, yPos, 200, 20, hwnd, (HMENU)106, GetModuleHandle(NULL), NULL);
    yPos += 22;
    hEditSourceX = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        10, yPos, 80, 20, hwnd, (HMENU)107, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditSourceX, DoubleToWString(lightPos[0]).c_str());
    hEditSourceY = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        95, yPos, 80, 20, hwnd, (HMENU)109, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditSourceY, DoubleToWString(lightPos[1]).c_str());
    hEditSourceZ = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        180, yPos, 80, 20, hwnd, (HMENU)111, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditSourceZ, DoubleToWString(lightPos[2]).c_str());
    yPos += 30;
    CreateWindow(L"STATIC", L"Длительность анимации (с)", WS_VISIBLE | WS_CHILD,
        10, yPos, 250, 20, hwnd, (HMENU)300, GetModuleHandle(NULL), NULL);
    yPos += 22;
    hEditDuration = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        10, yPos, 250, 20, hwnd, (HMENU)301, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditDuration, DoubleToWString(settings.getLightningDuration()).c_str());
    yPos += 30;
    CreateWindow(L"STATIC", L"Количество кадров анимации", WS_VISIBLE | WS_CHILD,
        10, yPos, 250, 20, hwnd, (HMENU)302, GetModuleHandle(NULL), NULL);
    yPos += 22;
    hEditFrameCount = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        10, yPos, 250, 20, hwnd, (HMENU)303, GetModuleHandle(NULL), NULL);
    SetWindowText(hEditFrameCount, IntToWString(settings.getFrames()).c_str());
    yPos += 30;
    hCheckboxInterpolation = CreateWindow(L"BUTTON", L"Интерполяция",
        WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
        10, yPos, 250, 20, hwnd, (HMENU)305, GetModuleHandle(NULL), NULL);
    yPos += 30;
    CreateWindow(L"BUTTON", L"Создать кадр",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
        10, yPos, 250, 30, hwnd, (HMENU)2, GetModuleHandle(NULL), NULL);
    yPos += 40;
    hCheckboxBlur = CreateWindow(L"BUTTON", L"Размытие",
        WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
        10, yPos, 250, 20, hwnd, (HMENU)304, GetModuleHandle(NULL), NULL);
    yPos += 30;
    CreateWindow(L"BUTTON", L"Генерировать молнию",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
        10, yPos, 250, 30, hwnd, (HMENU)4, GetModuleHandle(NULL), NULL);
    yPos += 40;
    CreateWindow(L"BUTTON", L"Создать анимацию",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
        10, yPos, 250, 30, hwnd, (HMENU)1, GetModuleHandle(NULL), NULL);
    yPos += 40;
    CreateWindow(L"BUTTON", L"Запустить анимацию",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
        10, yPos, 250, 30, hwnd, (HMENU)3, GetModuleHandle(NULL), NULL);

    hwndProgressLabel = CreateWindow(L"STATIC", L"Обработка данных...", WS_CHILD,
        centerX - 150, centerY - 40, 300, 20, hwnd, (HMENU)200, GetModuleHandle(NULL), NULL);
    hwndProgressBar = AddProgressBar(hwnd, centerX - 150, centerY - 10, 300, 20);
    LONG style = GetWindowLong(hwnd, GWL_STYLE);
    style |= WS_CLIPCHILDREN;
    SetWindowLong(hwnd, GWL_STYLE, style);
    HideProgressBar();
}
