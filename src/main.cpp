// CursorMotion: janela de ajustes, ícone na bandeja e ciclo de vida do app. O efeito em si está em engine.cpp.

#include "engine.h"
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <stdio.h>
#include <string>

using namespace Gdiplus;

#define APP_NAME       L"CursorMotion"
#define WND_CLASS      L"CursorMotionSettings"
#define HIDDEN_FLAG    L"Local\\CursorMotionCursorHidden"
#define RUN_KEY        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define WM_APP_TRAY    (WM_APP + 10)
#define WM_APP_OPEN    (WM_APP + 11)
#define CMD_TOGGLE     1
#define CMD_OPEN       2
#define CMD_EXIT       3
#define TIMER_STATUS   1

static const int kWidth = 460, kHeight = 660;   // client area at 100% scaling

static HINSTANCE g_inst;
static HWND g_main;
static Settings g_set;
static int g_autostart;
static std::wstring g_exe, g_ini;
static UINT g_taskbarCreated;
static bool g_startFailed;

// ---- settings file (next to the exe) ----

static const struct { PCWSTR key; int Settings::*field; int lo, hi; } kFields[] = {
    {L"ativado", &Settings::enabled, 0, 1},
    {L"intensidade", &Settings::opacity, 1, 100},
    {L"rastroMs", &Settings::trailMs, 10, 150},
    {L"velocidadeMinima", &Settings::drawSpeed, 0, 50},
    {L"esconderCursor", &Settings::hideWhenFast, 0, 1},
    {L"velocidadeEsconder", &Settings::hideSpeed, 20, 300},
    {L"pausarTelaCheia", &Settings::pauseInFullscreen, 0, 1},
};

static void Load() {
    for (const auto& f : kFields) {
        int v = (int)GetPrivateProfileIntW(L"ajustes", f.key, g_set.*f.field, g_ini.c_str());
        g_set.*f.field = v < f.lo ? f.lo : v > f.hi ? f.hi : v;
    }
}

static void Save() {
    for (const auto& f : kFields)
        WritePrivateProfileStringW(L"ajustes", f.key, std::to_wstring(g_set.*f.field).c_str(), g_ini.c_str());
}

static std::wstring RunCommand() { return L"\"" + g_exe + L"\" --tray"; }

static bool ReadAutostart() {
    WCHAR value[1024];
    DWORD len = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, APP_NAME, RRF_RT_REG_SZ, nullptr, value, &len) == ERROR_SUCCESS &&
           !_wcsicmp(value, RunCommand().c_str());
}

static void WriteAutostart(bool on) {
    if (on) {
        std::wstring cmd = RunCommand();
        RegSetKeyValueW(HKEY_CURRENT_USER, RUN_KEY, APP_NAME, REG_SZ, cmd.c_str(), (DWORD)(cmd.size() + 1) * 2);
    } else {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, APP_NAME);
    }
    g_autostart = ReadAutostart();
}

// ---- controls (drawn by hand) ----

struct Item {
    PCWSTR label, hint;
    int* value;
    int lo, hi;          // a switch when hi is 0
    PCWSTR unit;
    int y;               // top, at 100% scaling
};

static Item g_items[] = {
    {L"Efeito ativado", L"Liga e desliga o rastro do cursor", &g_set.enabled, 0, 0, L"", 88},
    {L"Intensidade", nullptr, &g_set.opacity, 1, 100, L" %", 152},
    {L"Duração do rastro", nullptr, &g_set.trailMs, 10, 150, L" ms", 214},
    {L"Velocidade mínima", nullptr, &g_set.drawSpeed, 0, 50, L" cm/s", 276},
    {L"Esconder o cursor em movimentos rápidos", L"Só o rastro aparece enquanto o mouse corre", &g_set.hideWhenFast, 0, 0, L"", 342},
    {L"Esconder a partir de", nullptr, &g_set.hideSpeed, 20, 300, L" cm/s", 402},
    {L"Pausar em tela cheia", L"Não interfere em jogos e apresentações", &g_set.pauseInFullscreen, 0, 0, L"", 468},
    {L"Iniciar com o Windows", L"Abre direto na bandeja, sem mostrar esta janela", &g_autostart, 0, 0, L"", 526},
};
static const int kItems = ARRAYSIZE(g_items), kReset = kItems, kStops = kItems + 1;
static const RectF kResetBox(300, 604, 136, 34);

static int g_focus = 0, g_drag = -1, g_hot = -1;
static bool g_showFocus;

static double Scale() { return GetDpiForWindow(g_main) / 96.0; }
static bool Usable(int i) { return i != 5 || g_set.hideWhenFast; }
static RectF ItemBox(int i) {
    if (i == kReset) return kResetBox;
    return RectF(24, (REAL)g_items[i].y, kWidth - 48, 50);
}

static bool OriginalModRunning() { return FindWindowW(L"PointerAfterimageMotionBlur", nullptr) != nullptr; }

static std::wstring StatusText(Color* color) {
    if (g_startFailed) { *color = Color(255, 255, 120, 110); return L"Não foi possível iniciar o efeito"; }
    if (!EngineRunning()) { *color = Color(255, 150, 154, 168); return L"Efeito desligado"; }
    if (OriginalModRunning()) {
        *color = Color(255, 255, 190, 90);
        return L"O mod do Windhawk também está ativo:\ndesative-o para não duplicar o efeito";
    }
    *color = Color(255, 110, 220, 160);
    return L"Funcionando. Mova o mouse para ver";
}

static void RoundRect(GraphicsPath& p, RectF r, REAL radius) {
    REAL d = radius * 2;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
}

static void Fill(Graphics& g, RectF r, REAL radius, Color c) {
    GraphicsPath p;
    RoundRect(p, r, radius);
    SolidBrush b(c);
    g.FillPath(&b, &p);
}

static void PaintUi(HDC target, int cw, int ch) {
    Bitmap buffer(cw, ch, PixelFormat32bppPARGB);
    Graphics g(&buffer);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.Clear(Color(255, 24, 25, 31));
    REAL s = (REAL)Scale();
    g.ScaleTransform(s, s);

    const Color text(255, 238, 240, 246), dim(255, 150, 154, 168), accent(255, 110, 140, 255), track(255, 58, 61, 74);
    FontFamily family(L"Segoe UI"), semi(L"Segoe UI Semibold");
    Font title(semi.IsAvailable() ? &semi : &family, 22, FontStyleRegular, UnitPixel);
    Font label(&family, 15, FontStyleRegular, UnitPixel), small(&family, 12, FontStyleRegular, UnitPixel);
    StringFormat right, center;
    right.SetAlignment(StringAlignmentFar);
    center.SetAlignment(StringAlignmentCenter);
    center.SetLineAlignment(StringAlignmentCenter);
    SolidBrush white(text), grey(dim), off(Color(255, 92, 95, 108));

    g.DrawString(APP_NAME, -1, &title, PointF(22, 20), &white);
    g.DrawString(L"Desfoque de movimento para o ponteiro do mouse", -1, &small, PointF(24, 50), &grey);

    for (int i = 0; i < kItems; i++) {
        const Item& it = g_items[i];
        REAL y = (REAL)it.y;
        bool on = Usable(i);
        if (it.hi) {
            std::wstring v = std::to_wstring(*it.value) + it.unit;
            if (it.value == &g_set.drawSpeed && !*it.value) v = L"sempre visível";
            g.DrawString(it.label, -1, &label, PointF(22, y), on ? &white : &off);
            g.DrawString(v.c_str(), -1, &label, RectF(200, y, kWidth - 222, 24), &right, on ? &grey : &off);
            REAL x0 = 32, len = kWidth - 64, at = len * (*it.value - it.lo) / (it.hi - it.lo), ty = y + 36;
            Fill(g, RectF(x0 - 2, ty - 2, len + 4, 4), 2, track);
            if (on && at > 2) Fill(g, RectF(x0 - 2, ty - 2, at + 4, 4), 2, accent);
            REAL r = g_drag == i || g_hot == i ? 9.0f : 8.0f;
            SolidBrush knob(on ? text : track);
            g.FillEllipse(&knob, x0 + at - r, ty - r, r * 2, r * 2);
        } else {
            g.DrawString(it.label, -1, &label, PointF(22, y), &white);
            g.DrawString(it.hint, -1, &small, PointF(23, y + 23), &grey);
            RectF sw(kWidth - 68, y + 9, 44, 24);
            Fill(g, sw, 12, *it.value ? accent : track);
            SolidBrush knob(text);
            g.FillEllipse(&knob, *it.value ? sw.GetRight() - 21 : sw.X + 3, sw.Y + 3, 18.0f, 18.0f);
        }
    }

    Pen line(Color(255, 44, 46, 57), 1);
    g.DrawLine(&line, 24.0f, 588.0f, kWidth - 24.0f, 588.0f);
    Color statusColor;
    std::wstring status = StatusText(&statusColor);
    SolidBrush sb(statusColor);
    StringFormat middle;
    middle.SetLineAlignment(StringAlignmentCenter);
    g.DrawString(status.c_str(), -1, &small, RectF(22, 600, 270, 42), &middle, &sb);
    Fill(g, kResetBox, 8, g_hot == kReset ? Color(255, 66, 69, 84) : Color(255, 46, 48, 60));
    g.DrawString(L"Restaurar padrão", -1, &small, kResetBox, &center, &white);

    if (g_showFocus) {
        RectF r = ItemBox(g_focus);
        r.Inflate(g_focus == kReset ? 3.0f : 8.0f, g_focus == kReset ? 3.0f : 4.0f);
        GraphicsPath p;
        RoundRect(p, r, 9);
        Pen ring(accent, 1.5f);
        g.DrawPath(&ring, &p);
    }
    Graphics out(target);
    out.DrawImage(&buffer, 0, 0, cw, ch);
}

static void Repaint() { InvalidateRect(g_main, nullptr, FALSE); }

// Makes the engine match the settings.
static void Sync() {
    EngineApply(g_set);
    if (g_set.enabled) g_startFailed = !EngineStart();
    else { EngineStop(); g_startFailed = false; }
    Repaint();
}

static void Changed(int i, int value, bool save) {
    Item& it = g_items[i];
    int hi = it.hi ? it.hi : 1;
    value = value < it.lo ? it.lo : value > hi ? hi : value;
    if (it.value == &g_autostart) {
        WriteAutostart(value);
        Repaint();
        return;
    }
    if (*it.value != value) {
        *it.value = value;
        Sync();
    }
    if (save) Save();
}

static void Activate(int i) {   // a click or the space bar
    if (i == kReset) {
        g_set = Settings();
        Sync();
        Save();
    } else if (!g_items[i].hi) {
        Changed(i, !*g_items[i].value, true);
    }
}

static int HitTest(double x, double y) {
    for (int i = 0; i < kStops; i++)
        if (Usable(i) && ItemBox(i).Contains((REAL)x, (REAL)y)) return i;
    return -1;
}

static void DragTo(int i, double x) {
    const Item& it = g_items[i];
    double f = (x - 32) / (kWidth - 64);
    f = f < 0 ? 0 : f > 1 ? 1 : f;
    Changed(i, it.lo + (int)(f * (it.hi - it.lo) + 0.5), false);
}

static void OnKey(WPARAM key) {
    if (key == VK_ESCAPE) { ShowWindow(g_main, SW_HIDE); return; }
    bool arrow = key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN;
    if (key != VK_TAB && key != VK_SPACE && key != VK_RETURN && !arrow) return;
    g_showFocus = true;
    if (key == VK_TAB) {
        int dir = GetKeyState(VK_SHIFT) < 0 ? kStops - 1 : 1;
        do g_focus = (g_focus + dir) % kStops; while (!Usable(g_focus));
    } else if (!arrow) {
        Activate(g_focus);
    } else if (g_focus < kItems && g_items[g_focus].hi) {
        int step = g_items[g_focus].hi > 100 ? 5 : 1;
        Changed(g_focus, *g_items[g_focus].value + (key == VK_RIGHT || key == VK_UP ? step : -step), true);
    }
    Repaint();
}

// ---- tray ----

static NOTIFYICONDATAW TrayData() {
    NOTIFYICONDATAW n = {};
    n.cbSize = sizeof(n);
    n.hWnd = g_main;
    n.uID = 1;
    return n;
}

static void AddTray() {
    NOTIFYICONDATAW n = TrayData();
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    n.uCallbackMessage = WM_APP_TRAY;
    n.hIcon = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    wcscpy_s(n.szTip, APP_NAME);
    Shell_NotifyIconW(NIM_ADD, &n);
}

static void OpenWindow() {
    g_autostart = ReadAutostart();
    ShowWindow(g_main, IsIconic(g_main) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(g_main);
    Repaint();
}

static void TrayMenu() {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING | (g_set.enabled ? MF_CHECKED : 0), CMD_TOGGLE, L"Efeito ativado");
    AppendMenuW(m, MF_STRING, CMD_OPEN, L"Abrir ajustes");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, CMD_EXIT, L"Sair");
    SetMenuDefaultItem(m, CMD_OPEN, FALSE);
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(g_main);   // or the menu would stay open after a click elsewhere
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (cmd == CMD_TOGGLE) Changed(0, !g_set.enabled, true);
    if (cmd == CMD_OPEN) OpenWindow();
    if (cmd == CMD_EXIT) DestroyWindow(g_main);
}

// ---- window ----

static LRESULT CALLBACK MainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_taskbarCreated && msg) {   // explorer restarted
        AddTray();
        return 0;
    }
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            RECT r;
            GetClientRect(h, &r);
            if (r.right > 0 && r.bottom > 0) PaintUi(dc, r.right, r.bottom);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            double s = Scale(), x = GET_X_LPARAM(lp) / s, y = GET_Y_LPARAM(lp) / s;
            int i = HitTest(x, y);
            if (i < 0) return 0;
            g_focus = i;
            g_showFocus = false;
            if (i < kItems && g_items[i].hi) {
                g_drag = i;
                SetCapture(h);
                DragTo(i, x);
            } else {
                Activate(i);
            }
            Repaint();
            return 0;
        }
        case WM_MOUSEMOVE: {
            double s = Scale(), x = GET_X_LPARAM(lp) / s, y = GET_Y_LPARAM(lp) / s;
            if (g_drag >= 0) {
                DragTo(g_drag, x);
                return 0;
            }
            int hot = HitTest(x, y);
            if (hot != g_hot) {
                g_hot = hot;
                Repaint();
            }
            TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0};
            TrackMouseEvent(&t);
            return 0;
        }
        case WM_MOUSELEAVE:
            g_hot = -1;
            Repaint();
            return 0;
        case WM_LBUTTONUP:
            if (g_drag >= 0) ReleaseCapture();
            return 0;
        case WM_CAPTURECHANGED:
            if (g_drag >= 0) {
                g_drag = -1;
                Save();
                Repaint();
            }
            return 0;
        case WM_KEYDOWN:
            OnKey(wp);
            return 0;
        case WM_TIMER:   // the original mod may have been switched on or off
            if (IsWindowVisible(h)) Repaint();
            return 0;
        case WM_DPICHANGED: {
            const RECT* r = (const RECT*)lp;
            SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            Repaint();
            return 0;
        }
        case WM_APP_TRAY:
            if (LOWORD(lp) == WM_LBUTTONUP) OpenWindow();
            if (LOWORD(lp) == WM_RBUTTONUP) TrayMenu();
            return 0;
        case WM_APP_OPEN:
            OpenWindow();
            return 0;
        case WM_CLOSE:   // the app goes on in the tray
            ShowWindow(h, SW_HIDE);
            return 0;
        case WM_ENDSESSION:
            if (wp) EngineStop();
            return 0;
        case WM_DESTROY: {
            NOTIFYICONDATAW n = TrayData();
            Shell_NotifyIconW(NIM_DELETE, &n);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(h, msg, wp, lp);
}

// ---- guard process ----
// A second, sleeping copy of the app. If the app is killed while the real cursor is invisible, it puts the cursor back.

static int Guard(DWORD pid) {
    HANDLE app = OpenProcess(SYNCHRONIZE, FALSE, pid), flag = OpenEventW(SYNCHRONIZE, FALSE, HIDDEN_FLAG);
    if (!app || !flag) return 1;
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
    WaitForSingleObject(app, INFINITE);
    if (WaitForSingleObject(flag, 0) == WAIT_OBJECT_0) ReloadCursors();
    return 0;
}

static void StartGuard() {
    std::wstring cmd = L"\"" + g_exe + L"\" --guard " + std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (CreateProcessW(g_exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    g_inst = inst;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WCHAR path[2048];
    GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    g_exe = path;
    g_ini = g_exe.substr(0, g_exe.find_last_of(L'\\') + 1) + L"CursorMotion.ini";

    bool tray = false;
    int argc;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i < argc; i++) {
        if (!wcscmp(argv[i], L"--tray")) tray = true;
        if (!wcscmp(argv[i], L"--guard") && i + 1 < argc) return Guard(wcstoul(argv[i + 1], nullptr, 10));
    }
    LocalFree(argv);

    CreateMutexW(nullptr, TRUE, L"Local\\CursorMotionApp");   // held until the process ends
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND other = FindWindowW(WND_CLASS, nullptr)) {
            DWORD pid;
            GetWindowThreadProcessId(other, &pid);
            AllowSetForegroundWindow(pid);
            PostMessageW(other, WM_APP_OPEN, 0, 0);
        }
        return 0;
    }

    Load();
    g_autostart = ReadAutostart();
    if (!EngineInit(CreateEventW(nullptr, TRUE, FALSE, HIDDEN_FLAG))) {
        MessageBoxW(nullptr, L"Não foi possível iniciar o CursorMotion.", APP_NAME, MB_ICONERROR);
        return 1;
    }
    StartGuard();

    ULONG_PTR gdiplus;
    GdiplusStartupInput gi;
    GdiplusStartup(&gdiplus, &gi, nullptr);

    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = WND_CLASS;
    RegisterClassExW(&wc);

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    POINT zero = {0, 0};
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(zero, MONITOR_DEFAULTTOPRIMARY), &mi);
    g_main = CreateWindowExW(0, WND_CLASS, APP_NAME, style, mi.rcWork.left, mi.rcWork.top, 100, 100, nullptr, nullptr,
                             inst, nullptr);
    if (!g_main) return 1;
    UINT dpi = GetDpiForWindow(g_main);
    RECT r = {0, 0, MulDiv(kWidth, dpi, 96), MulDiv(kHeight, dpi, 96)};
    AdjustWindowRectExForDpi(&r, style, FALSE, 0, dpi);
    int w = r.right - r.left, h = r.bottom - r.top;
    SetWindowPos(g_main, nullptr, (mi.rcWork.left + mi.rcWork.right - w) / 2, (mi.rcWork.top + mi.rcWork.bottom - h) / 2,
                 w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    BOOL dark = TRUE;
    DwmSetWindowAttribute(g_main, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));

    AddTray();
    Sync();
    SetTimer(g_main, TIMER_STATUS, 2000, nullptr);
    if (!tray) OpenWindow();

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    EngineStop();
    GdiplusShutdown(gdiplus);
    return 0;
}
