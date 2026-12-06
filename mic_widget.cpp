// MicWidget — индикатор состояния микрофона для Windows 10/11.
// Чистый WinAPI + Core Audio, без внешних зависимостей.
#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <math.h>

// ---------------------------------------------------------------- GUIDs
static const GUID kCLSID_MMDeviceEnumerator = {0xBCDE0395,0xE52F,0x467C,{0x8E,0x3D,0xC4,0x57,0x92,0x91,0x69,0x2E}};
static const GUID kIID_IMMDeviceEnumerator  = {0xA95664D2,0x9614,0x4F35,{0xA7,0x46,0xDE,0x8D,0xB6,0x36,0x17,0xE6}};
static const GUID kIID_IAudioEndpointVolume = {0x5CDF2C82,0x841E,0x4546,{0x97,0x22,0x0C,0xF7,0x40,0x78,0x22,0x9A}};
static const GUID kIID_IAudioEndpointVolumeCallback = {0x657804FA,0xD6AD,0x4496,{0x8A,0x60,0x35,0x27,0x52,0xAF,0x4F,0x89}};
static const GUID kIID_IMMNotificationClient = {0x7991EEC9,0x7E89,0x4D85,{0x83,0x90,0x6C,0x70,0x3C,0xEC,0x60,0xC0}};
static const GUID kIID_IUnknown = {0x00000000,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};

// ---------------------------------------------------------------- constants
#define WM_APP_MUTE    (WM_APP + 1)
#define WM_APP_REBIND  (WM_APP + 2)

enum { TMR_REBIND = 1, TMR_POLL = 2, TMR_GUARD = 3 };
enum {
    IDM_TOGGLE = 100, IDM_LOCK, IDM_CLICK, IDM_AUTOSTART, IDM_EXIT,
    IDM_SIZE0 = 200, IDM_SIZE1, IDM_SIZE2, IDM_SIZE3,
    IDM_STYLE0 = 300, IDM_STYLE1,
    IDM_OPAC0 = 400,   // + индекс в kOpacity
    IDM_LANG_AUTO = 500, IDM_LANG0 = 501   // + индекс языка
};

static const wchar_t* kRegKey  = L"Software\\MicWidget";
static const wchar_t* kRunKey  = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t* kRunName = L"MicWidget";
static const int kSizes[4] = {28, 36, 48, 64};   // диаметр в логических px

// ---------------------------------------------------------------- локализация
enum {
    S_NOMIC, S_STAT_ON, S_STAT_OFF, S_TURN_ON, S_TURN_OFF, S_LOCK, S_CLICK, S_STYLE, S_SIZE,
    S_OPACITY, S_AUTOSTART, S_EXIT, S_LANGUAGE, S_LANG_AUTO,
    S_SIZE0, S_SIZE1, S_SIZE2, S_SIZE3, S_STYLE0, S_STYLE1, S_COUNT
};
enum { L_EN, L_ZH, L_ES, L_DE, L_FR, L_PT, L_RU, L_JA, L_COUNT };
static const wchar_t* kLangNames[L_COUNT] = {
    L"English", L"简体中文", L"Español", L"Deutsch", L"Français", L"Português (Brasil)", L"Русский", L"日本語"
};
static const wchar_t* const kStr[L_COUNT][S_COUNT] = {
  { L"Microphone not found", L"Microphone: on", L"Microphone: off", L"Turn microphone on", L"Turn microphone off",
    L"Lock position", L"Left-click toggles microphone", L"Icon style", L"Size", L"Opacity", L"Start with Windows",
    L"Exit", L"Language", L"System default", L"Small", L"Medium", L"Large", L"Extra large",
    L"Style 1: microphone icon", L"Style 2: circle / ring" },
  { L"未找到麦克风", L"麦克风：已开启", L"麦克风：已关闭", L"开启麦克风", L"关闭麦克风",
    L"锁定位置", L"左键单击切换麦克风", L"图标样式", L"大小", L"不透明度", L"开机时启动",
    L"退出", L"语言", L"跟随系统", L"小", L"中", L"大", L"特大",
    L"样式 1：麦克风图标", L"样式 2：圆形 / 圆环" },
  { L"Micrófono no encontrado", L"Micrófono: activado", L"Micrófono: desactivado", L"Activar micrófono", L"Desactivar micrófono",
    L"Bloquear posición", L"Clic izquierdo activa/desactiva el micrófono", L"Estilo del icono", L"Tamaño", L"Opacidad", L"Iniciar con Windows",
    L"Salir", L"Idioma", L"Predeterminado del sistema", L"Pequeño", L"Mediano", L"Grande", L"Muy grande",
    L"Estilo 1: icono de micrófono", L"Estilo 2: círculo / anillo" },
  { L"Kein Mikrofon gefunden", L"Mikrofon: ein", L"Mikrofon: aus", L"Mikrofon einschalten", L"Mikrofon ausschalten",
    L"Position fixieren", L"Mikrofon per Linksklick umschalten", L"Symbolstil", L"Größe", L"Deckkraft", L"Mit Windows starten",
    L"Beenden", L"Sprache", L"Systemstandard", L"Klein", L"Mittel", L"Groß", L"Sehr groß",
    L"Stil 1: Mikrofonsymbol", L"Stil 2: Kreis / Ring" },
  { L"Aucun microphone trouvé", L"Microphone : activé", L"Microphone : désactivé", L"Activer le microphone", L"Désactiver le microphone",
    L"Verrouiller la position", L"Clic gauche pour activer/désactiver le micro", L"Style de l’icône", L"Taille", L"Opacité", L"Lancer au démarrage de Windows",
    L"Quitter", L"Langue", L"Langue du système", L"Petite", L"Moyenne", L"Grande", L"Très grande",
    L"Style 1 : icône de microphone", L"Style 2 : cercle / anneau" },
  { L"Microfone não encontrado", L"Microfone: ligado", L"Microfone: desligado", L"Ligar microfone", L"Desligar microfone",
    L"Travar posição", L"Clique esquerdo liga/desliga o microfone", L"Estilo do ícone", L"Tamanho", L"Opacidade", L"Iniciar com o Windows",
    L"Sair", L"Idioma", L"Padrão do sistema", L"Pequeno", L"Médio", L"Grande", L"Muito grande",
    L"Estilo 1: ícone de microfone", L"Estilo 2: círculo / anel" },
  { L"Микрофон не найден", L"Микрофон: включён", L"Микрофон: выключен", L"Включить микрофон", L"Выключить микрофон",
    L"Закрепить положение", L"Вкл/выкл микрофон левым кликом", L"Вид иконки", L"Размер", L"Прозрачность", L"Запускать при старте Windows",
    L"Выход", L"Язык", L"Как в системе", L"Маленький", L"Средний", L"Большой", L"Очень большой",
    L"Вариант 1: значок микрофона", L"Вариант 2: круг / кольцо" },
  { L"マイクが見つかりません", L"マイク：オン", L"マイク：オフ", L"マイクをオンにする", L"マイクをオフにする",
    L"位置をロック", L"左クリックでマイクを切り替え", L"アイコンのスタイル", L"サイズ", L"不透明度", L"Windows の起動時に開始",
    L"終了", L"言語", L"システムの既定", L"小", L"中", L"大", L"特大",
    L"スタイル 1：マイクアイコン", L"スタイル 2：円 / リング" },
};
static const int kOpacity[8] = {100, 90, 80, 70, 60, 50, 40, 30};   // %

// ---------------------------------------------------------------- state
struct Settings {
    int x, y, hasPos;
    int locked, size, clickToggle;
    int style, opacity;   // style: 0/1, opacity: 30..100 %
    int lang;             // -1 = как в системе
};
static Settings g_set = {0, 0, 0, 0, 1, 1, 0, 100, -1};

static int SystemLang() {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_CHINESE:    return L_ZH;
    case LANG_SPANISH:    return L_ES;
    case LANG_GERMAN:     return L_DE;
    case LANG_FRENCH:     return L_FR;
    case LANG_PORTUGUESE: return L_PT;
    case LANG_RUSSIAN: case LANG_BELARUSIAN: case LANG_KAZAK: return L_RU;
    case LANG_JAPANESE:   return L_JA;
    default:              return L_EN;
    }
}
static inline const wchar_t* T(int id) {
    int l = g_set.lang >= 0 && g_set.lang < L_COUNT ? g_set.lang : SystemLang();
    return kStr[l][id];
}

static HWND  g_hwnd;
static UINT  g_dpi = 96;
static bool  g_muted = true;
static bool  g_hasDev = false;
static int   g_winSize = 0;
static HWINEVENTHOOK g_fgHook;

static IMMDeviceEnumerator* g_enum;
static IAudioEndpointVolume* g_vol;

// ---------------------------------------------------------------- registry
static DWORD RegGetDw(HKEY k, const wchar_t* name, DWORD def) {
    DWORD v, sz = sizeof(v), type;
    if (RegQueryValueExW(k, name, NULL, &type, (BYTE*)&v, &sz) == ERROR_SUCCESS && type == REG_DWORD) return v;
    return def;
}
static void RegSetDw(HKEY k, const wchar_t* name, DWORD v) {
    RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&v, sizeof(v));
}

static bool LoadSettings() {   // false = первый запуск
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRegKey, 0, KEY_READ, &k) != ERROR_SUCCESS) return false;
    g_set.x           = (int)RegGetDw(k, L"X", 0);
    g_set.y           = (int)RegGetDw(k, L"Y", 0);
    g_set.hasPos      = (int)RegGetDw(k, L"HasPos", 0);
    g_set.locked      = (int)RegGetDw(k, L"Locked", 0);
    g_set.size        = (int)RegGetDw(k, L"Size", 1);
    g_set.clickToggle = (int)RegGetDw(k, L"ClickToggle", 1);
    g_set.style       = (int)RegGetDw(k, L"Style", 0);
    g_set.opacity     = (int)RegGetDw(k, L"Opacity", 100);
    g_set.lang        = (int)RegGetDw(k, L"Lang", (DWORD)-1);
    if (g_set.lang < -1 || g_set.lang >= L_COUNT) g_set.lang = -1;
    if (g_set.size < 0 || g_set.size > 3) g_set.size = 1;
    if (g_set.style < 0 || g_set.style > 1) g_set.style = 0;
    if (g_set.opacity < 30 || g_set.opacity > 100) g_set.opacity = 100;
    RegCloseKey(k);
    return true;
}
static void SaveSettings() {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRegKey, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) != ERROR_SUCCESS) return;
    RegSetDw(k, L"X", (DWORD)g_set.x);
    RegSetDw(k, L"Y", (DWORD)g_set.y);
    RegSetDw(k, L"HasPos", g_set.hasPos);
    RegSetDw(k, L"Locked", g_set.locked);
    RegSetDw(k, L"Size", g_set.size);
    RegSetDw(k, L"ClickToggle", g_set.clickToggle);
    RegSetDw(k, L"Style", g_set.style);
    RegSetDw(k, L"Opacity", g_set.opacity);
    RegSetDw(k, L"Lang", (DWORD)g_set.lang);
    RegCloseKey(k);
}

static void ExeRunCommand(wchar_t* buf, DWORD cch) {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    wsprintfW(buf, L"\"%s\"", path);
    (void)cch;
}
static bool AutostartEnabled(wchar_t* current = NULL, DWORD cb = 0) {
    HKEY k; bool ok = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        wchar_t tmp[MAX_PATH + 8]; DWORD sz = sizeof(tmp);
        if (!current) { current = tmp; cb = sz; }
        ok = RegQueryValueExW(k, kRunName, NULL, NULL, (BYTE*)current, &cb) == ERROR_SUCCESS;
        RegCloseKey(k);
    }
    return ok;
}
static void SetAutostart(bool on) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
    if (on) {
        wchar_t cmd[MAX_PATH + 8];
        ExeRunCommand(cmd, MAX_PATH + 8);
        RegSetValueExW(k, kRunName, 0, REG_SZ, (const BYTE*)cmd, (lstrlenW(cmd) + 1) * sizeof(wchar_t));
    } else {
        RegDeleteValueW(k, kRunName);
    }
    RegCloseKey(k);
}
// если exe перенесли — обновить путь в автозагрузке
static void FixAutostartPath() {
    wchar_t cur[MAX_PATH + 8] = {0}, want[MAX_PATH + 8];
    if (!AutostartEnabled(cur, sizeof(cur))) return;
    ExeRunCommand(want, MAX_PATH + 8);
    if (lstrcmpiW(cur, want) != 0) SetAutostart(true);
}

// ---------------------------------------------------------------- Core Audio callbacks
// Вызываются в потоках аудиослужбы — только PostMessage, никакой другой работы.
class VolumeCallback : public IAudioEndpointVolumeCallback {
public:
    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (IsEqualIID(riid, kIID_IUnknown) || IsEqualIID(riid, kIID_IAudioEndpointVolumeCallback)) { *ppv = this; return S_OK; }
        *ppv = NULL; return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() { return 1; }
    STDMETHODIMP_(ULONG) Release() { return 1; }
    STDMETHODIMP OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA d) {
        if (d && g_hwnd) PostMessageW(g_hwnd, WM_APP_MUTE, d->bMuted ? 1 : 0, 0);
        return S_OK;
    }
};

class DeviceCallback : public IMMNotificationClient {
public:
    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (IsEqualIID(riid, kIID_IUnknown) || IsEqualIID(riid, kIID_IMMNotificationClient)) { *ppv = this; return S_OK; }
        *ppv = NULL; return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() { return 1; }
    STDMETHODIMP_(ULONG) Release() { return 1; }
    STDMETHODIMP OnDeviceStateChanged(LPCWSTR, DWORD) { Post(); return S_OK; }
    STDMETHODIMP OnDeviceAdded(LPCWSTR) { Post(); return S_OK; }
    STDMETHODIMP OnDeviceRemoved(LPCWSTR) { Post(); return S_OK; }
    STDMETHODIMP OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR) {
        if (flow == eCapture && role == eConsole) Post();
        return S_OK;
    }
    STDMETHODIMP OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) { return S_OK; }
private:
    void Post() { if (g_hwnd) PostMessageW(g_hwnd, WM_APP_REBIND, 0, 0); }
};

static VolumeCallback g_volCb;
static DeviceCallback g_devCb;

// ---------------------------------------------------------------- rendering
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }

static float sdSeg(float px, float py, float ax, float ay, float bx, float by, float r) {
    float pax = px - ax, pay = py - ay, bax = bx - ax, bay = by - ay;
    float h = clampf((pax * bax + pay * bay) / (bax * bax + bay * bay), 0.f, 1.f);
    float dx = pax - bax * h, dy = pay - bay * h;
    return sqrtf(dx * dx + dy * dy) - r;
}

// SDF значка микрофона (единицы: радиус круга = 1)
static float sdMic(float x, float y, bool off, float hw) {
    const float k = 0.95f;
    float gx = x / k, gy = y / k + 0.03f;
    float d;
    float cap = sdSeg(gx, gy, 0, -0.30f, 0, 0.0f, 0.17f);
    if (off) cap = fabsf(cap + hw) - hw;
    d = cap;
    // дуга-держатель (нижняя половина окружности)
    const float cy = -0.03f, rr = 0.31f;
    float hd;
    if (gy >= cy) hd = fabsf(sqrtf(gx * gx + (gy - cy) * (gy - cy)) - rr) - hw;
    else {
        float d1 = sqrtf((gx - rr) * (gx - rr) + (gy - cy) * (gy - cy));
        float d2 = sqrtf((gx + rr) * (gx + rr) + (gy - cy) * (gy - cy));
        hd = minf(d1, d2) - hw;
    }
    d = minf(d, hd);
    d = minf(d, sdSeg(gx, gy, 0, 0.28f, 0, 0.47f, hw));
    d = minf(d, sdSeg(gx, gy, -0.18f, 0.47f, 0.18f, 0.47f, hw));
    if (off) {
        float sl = sdSeg(gx, gy, -0.52f, -0.55f, 0.52f, 0.49f, hw);
        d = maxf(d, -(sl - hw * 1.8f));   // зазор вокруг черты
        d = minf(d, sl);
    }
    return d * k;
}

struct PxF { float r, g, b, a; };
static inline void over(PxF& p, float r, float g, float b, float a) {
    if (a <= 0.f) return;
    float ia = 1.f - a;
    p.r = r * a + p.r * ia; p.g = g * a + p.g * ia; p.b = b * a + p.b * ia; p.a = a + p.a * ia;
}
static inline float fall(float t) { if (t <= 0.f) return 1.f; if (t >= 1.f) return 0.f; t = 1.f - t; return t * t; }

static void Render(POINT* newPos = NULL) {
    int diam = MulDiv(kSizes[g_set.size], (int)g_dpi, 96);
    float R = diam * 0.5f;
    int margin = (int)ceilf(R * 0.32f) + 2;
    int W = diam + 2 * margin;

    BITMAPINFO bi; ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -W;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;

    HDC sdc = GetDC(NULL);
    HDC mdc = CreateCompatibleDC(sdc);
    void* bits = NULL;
    HBITMAP bmp = CreateDIBSection(mdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp) { DeleteDC(mdc); ReleaseDC(NULL, sdc); return; }
    HGDIOBJ old = SelectObject(mdc, bmp);
    DWORD* px = (DWORD*)bits;

    const bool on = g_hasDev && !g_muted;
    const float inv = 1.f / R, c = W * 0.5f;
    const float blur = 0.22f, offY = 0.07f;
    const float rw = maxf(1.6f * inv, 0.085f);         // толщина контура
    const float hw = maxf(0.85f * inv / 0.95f, 0.055f); // полутолщина линий значка
    const float rw2 = maxf(3.0f * inv, 0.17f);          // средняя окантовка (вариант 2)
    const bool glyph = g_set.style == 0;
    const float op = g_set.opacity / 100.f;

    for (int j = 0; j < W; ++j) {
        for (int i = 0; i < W; ++i) {
            float x = (i + 0.5f - c) * inv, y = (j + 0.5f - c) * inv;
            PxF p = {0, 0, 0, 0};
            if (on) {
                float dC  = sqrtf(x * x + y * y) - 1.f;
                float dCs = sqrtf(x * x + (y - offY) * (y - offY)) - 1.f;
                over(p, 0, 0, 0, 0.38f * fall(dCs / blur));                       // тень
                over(p, 0.86f, 0.86f, 0.86f, clampf(0.5f - dC * R, 0, 1));          // заливка
                float dB = fabsf(dC + 0.5f * inv) - 0.5f * inv;                     // тонкая кромка
                over(p, 0.60f, 0.60f, 0.60f, 0.55f * clampf(0.5f - dB * R, 0, 1));
                if (glyph) over(p, 0.33f, 0.33f, 0.33f, clampf(0.5f - sdMic(x, y, false, hw) * R, 0, 1));
            } else if (!glyph) {
                float dC  = sqrtf(x * x + y * y) - 1.f;
                float dCs = sqrtf(x * x + (y - offY) * (y - offY)) - 1.f;
                float dR  = fabsf(dC + rw2 * 0.5f) - rw2 * 0.5f;
                float dRs = fabsf(dCs + rw2 * 0.5f) - rw2 * 0.5f;
                over(p, 0, 0, 0, 0.45f * fall(dRs / (blur * 0.7f)));               // тень кольца
                over(p, 0.86f, 0.86f, 0.86f, clampf(0.5f - dR * R, 0, 1));          // кольцо
            } else {
                float dC  = sqrtf(x * x + y * y) - 1.f;
                float ys = y - offY;
                float dCs = sqrtf(x * x + ys * ys) - 1.f;
                float dU  = minf(fabsf(dC + rw * 0.5f) - rw * 0.5f, sdMic(x, y, true, hw));
                float dUs = minf(fabsf(dCs + rw * 0.5f) - rw * 0.5f, sdMic(x, ys, true, hw));
                over(p, 0, 0, 0, 0.50f * fall(dUs / (blur * 0.6f)));               // тень контура
                over(p, 0.84f, 0.84f, 0.84f, clampf(0.5f - dU * R, 0, 1));          // контур
            }
            p.r *= op; p.g *= op; p.b *= op; p.a *= op;   // прозрачность (premultiplied)
            // альфа >= 1, чтобы вся площадь виджета ловила клики (в т.ч. прозрачная)
            int A = (int)(p.a * 255.f + 0.5f);
            int Rc = (int)(p.r * 255.f + 0.5f), G = (int)(p.g * 255.f + 0.5f), B = (int)(p.b * 255.f + 0.5f);
            if (A < 1) { A = 1; Rc = G = B = 0; }
            if (Rc > A) Rc = A;
            if (G > A) G = A;
            if (B > A) B = A;
            px[j * W + i] = ((DWORD)A << 24) | ((DWORD)Rc << 16) | ((DWORD)G << 8) | (DWORD)B;
        }
    }

    RECT wr; GetWindowRect(g_hwnd, &wr);
    POINT pos = newPos ? *newPos : POINT{wr.left, wr.top};
    // при смене размера сохраняем центр виджета
    if (!newPos && g_winSize && g_winSize != W) {
        pos.x += (g_winSize - W) / 2; pos.y += (g_winSize - W) / 2;
    }
    SIZE sz = {W, W};
    POINT src = {0, 0};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_hwnd, sdc, &pos, &sz, mdc, &src, 0, &bf, ULW_ALPHA);
    g_winSize = W;

    SelectObject(mdc, old);
    DeleteObject(bmp);
    DeleteDC(mdc);
    ReleaseDC(NULL, sdc);
}

// ---------------------------------------------------------------- audio binding
static void SetMuteState(bool muted, bool hasDev) {
    if (muted == g_muted && hasDev == g_hasDev) return;
    g_muted = muted; g_hasDev = hasDev;
    Render();
}

static void ReleaseAudio() {
    if (g_vol) {
        g_vol->UnregisterControlChangeNotify(&g_volCb);
        g_vol->Release();
        g_vol = NULL;
    }
}

static bool BindAudio() {
    ReleaseAudio();
    if (!g_enum) {
        if (FAILED(CoCreateInstance(kCLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL,
                                    kIID_IMMDeviceEnumerator, (void**)&g_enum))) {
            g_enum = NULL;
            return false;      // аудиослужба ещё не готова (типично при старте Windows)
        }
        g_enum->RegisterEndpointNotificationCallback(&g_devCb);
    }
    IMMDevice* dev = NULL;
    if (FAILED(g_enum->GetDefaultAudioEndpoint(eCapture, eConsole, &dev)) || !dev) {
        SetMuteState(true, false);
        return false;
    }
    HRESULT hr = dev->Activate(kIID_IAudioEndpointVolume, CLSCTX_ALL, NULL, (void**)&g_vol);
    dev->Release();
    if (FAILED(hr) || !g_vol) { g_vol = NULL; SetMuteState(true, false); return false; }
    g_vol->RegisterControlChangeNotify(&g_volCb);
    BOOL m = TRUE;
    if (FAILED(g_vol->GetMute(&m))) { ReleaseAudio(); SetMuteState(true, false); return false; }
    SetMuteState(m != FALSE, true);
    return true;
}

static void PollAudio() {
    if (!g_vol) { BindAudio(); return; }
    BOOL m = TRUE;
    if (FAILED(g_vol->GetMute(&m))) BindAudio();     // устройство пропало/сменилось
    else SetMuteState(m != FALSE, true);
}

static void ToggleMute() {
    if (!g_vol) return;
    BOOL m = TRUE;
    if (SUCCEEDED(g_vol->GetMute(&m))) g_vol->SetMute(!m, NULL);
}

// ---------------------------------------------------------------- window helpers
static UINT GetWindowDpi(HWND h) {
    typedef UINT (WINAPI *Fn)(HWND);
    static Fn fn = (Fn)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
    if (fn) { UINT d = fn(h); if (d) return d; }
    HDC dc = GetDC(NULL); UINT d = (UINT)GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(NULL, dc);
    return d ? d : 96;
}

static void EnsureOnTop() {
    SetWindowPos(g_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOOWNERZORDER);
}

static void SavePos() {
    RECT r; GetWindowRect(g_hwnd, &r);
    g_set.x = r.left; g_set.y = r.top; g_set.hasPos = 1;
    SaveSettings();
}

// Позиция по умолчанию / проверка, что виджет на видимом мониторе
static POINT ValidPos(int x, int y, int w, bool has) {
    RECT r = {x, y, x + w, y + w};
    HMONITOR mon = has ? MonitorFromRect(&r, MONITOR_DEFAULTTONULL) : NULL;
    MONITORINFO mi; mi.cbSize = sizeof(mi);
    if (!mon) {
        POINT o = {0, 0};
        GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &mi);
        POINT p = {mi.rcWork.right - w - 24, mi.rcWork.top + 24};
        return p;
    }
    GetMonitorInfoW(mon, &mi);
    POINT p = {x, y};
    if (p.x < mi.rcWork.left - w / 2) p.x = mi.rcWork.left;
    if (p.y < mi.rcWork.top - w / 2)  p.y = mi.rcWork.top;
    if (p.x > mi.rcWork.right - w / 2)  p.x = mi.rcWork.right - w;
    if (p.y > mi.rcWork.bottom - w / 2) p.y = mi.rcWork.bottom - w;
    return p;
}

// ---------------------------------------------------------------- тёмная/светлая тема меню
// Системное меню Windows 10 (1809+) / 11 следует теме Windows. Недокументированные функции uxtheme
// загружаются по ординалам; если их нет, меню просто остаётся светлым.
typedef void (WINAPI *FnVoid)();
static FnVoid g_refreshPolicy, g_flushMenus;

static void InitThemeMenus(HWND h) {
    typedef void (WINAPI *FnVer)(DWORD*, DWORD*, DWORD*);
    FnVer ver = (FnVer)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetNtVersionNumbers");
    if (!ver) return;
    DWORD maj = 0, min = 0, build = 0;
    ver(&maj, &min, &build);
    build &= ~0xF0000000;
    if (maj < 10 || build < 17763) return;
    HMODULE ux = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!ux) return;
    typedef int  (WINAPI *FnMode)(int);
    typedef BOOL (WINAPI *FnAllow)(HWND, BOOL);
    FnMode  setMode = (FnMode)GetProcAddress(ux, MAKEINTRESOURCEA(135));   // SetPreferredAppMode / AllowDarkModeForApp
    FnAllow allow   = (FnAllow)GetProcAddress(ux, MAKEINTRESOURCEA(133));  // AllowDarkModeForWindow
    g_refreshPolicy = (FnVoid)GetProcAddress(ux, MAKEINTRESOURCEA(104));   // RefreshImmersiveColorPolicyState
    g_flushMenus    = (FnVoid)GetProcAddress(ux, MAKEINTRESOURCEA(136));   // FlushMenuThemes
    if (setMode) setMode(1);   // 1 = следовать теме системы
    if (allow) allow(h, TRUE);
    if (g_refreshPolicy) g_refreshPolicy();
    if (g_flushMenus) g_flushMenus();
}

static void OnThemeChanged() {
    if (g_refreshPolicy) g_refreshPolicy();
    if (g_flushMenus) g_flushMenus();
}

static void ShowMenu() {
    HMENU m = CreatePopupMenu();
    HMENU sm = CreatePopupMenu();
    for (int i = 0; i < 4; ++i)
        AppendMenuW(sm, MF_STRING | (g_set.size == i ? MF_CHECKED : 0), IDM_SIZE0 + i, T(S_SIZE0 + i));
    HMENU stm = CreatePopupMenu();
    for (int i = 0; i < 2; ++i)
        AppendMenuW(stm, MF_STRING | (g_set.style == i ? MF_CHECKED : 0), IDM_STYLE0 + i, T(S_STYLE0 + i));
    HMENU lm = CreatePopupMenu();
    AppendMenuW(lm, MF_STRING | (g_set.lang < 0 ? MF_CHECKED : 0), IDM_LANG_AUTO, T(S_LANG_AUTO));
    AppendMenuW(lm, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < L_COUNT; ++i)
        AppendMenuW(lm, MF_STRING | (g_set.lang == i ? MF_CHECKED : 0), IDM_LANG0 + i, kLangNames[i]);
    HMENU om = CreatePopupMenu();
    for (int i = 0; i < 8; ++i) {
        wchar_t t[16]; wsprintfW(t, L"%d%%", kOpacity[i]);
        AppendMenuW(om, MF_STRING | (g_set.opacity == kOpacity[i] ? MF_CHECKED : 0), IDM_OPAC0 + i, t);
    }

    const wchar_t* status = !g_hasDev ? T(S_NOMIC) : (g_muted ? T(S_STAT_OFF) : T(S_STAT_ON));
    AppendMenuW(m, MF_STRING | MF_GRAYED, 0, status);
    AppendMenuW(m, MF_STRING | (g_hasDev ? 0 : MF_GRAYED), IDM_TOGGLE,
                g_muted ? T(S_TURN_ON) : T(S_TURN_OFF));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING | (g_set.locked ? MF_CHECKED : 0), IDM_LOCK, T(S_LOCK));
    AppendMenuW(m, MF_STRING | (g_set.clickToggle ? MF_CHECKED : 0), IDM_CLICK, T(S_CLICK));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)stm, T(S_STYLE));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sm, T(S_SIZE));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)om, T(S_OPACITY));
    AppendMenuW(m, MF_STRING | (AutostartEnabled() ? MF_CHECKED : 0), IDM_AUTOSTART, T(S_AUTOSTART));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)lm, T(S_LANGUAGE));
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, IDM_EXIT, T(S_EXIT));

    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(g_hwnd);
    UINT cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, pt.x, pt.y, 0, g_hwnd, NULL);
    PostMessageW(g_hwnd, WM_NULL, 0, 0);
    DestroyMenu(m);   // уничтожает и подменю

    switch (cmd) {
    case IDM_TOGGLE:    ToggleMute(); break;
    case IDM_LOCK:      g_set.locked = !g_set.locked; SaveSettings(); break;
    case IDM_CLICK:     g_set.clickToggle = !g_set.clickToggle; SaveSettings(); break;
    case IDM_AUTOSTART: SetAutostart(!AutostartEnabled()); break;
    case IDM_EXIT:      DestroyWindow(g_hwnd); break;
    default:
        if (cmd >= IDM_SIZE0 && cmd <= IDM_SIZE3) {
            g_set.size = (int)(cmd - IDM_SIZE0);
            Render();
            SavePos();
        } else if (cmd >= IDM_STYLE0 && cmd <= IDM_STYLE1) {
            g_set.style = (int)(cmd - IDM_STYLE0);
            Render(); SaveSettings();
        } else if (cmd >= IDM_LANG_AUTO && cmd < IDM_LANG0 + L_COUNT) {
            g_set.lang = (int)cmd - IDM_LANG0;   // IDM_LANG_AUTO -> -1
            SaveSettings();
        } else if (cmd >= IDM_OPAC0 && cmd < IDM_OPAC0 + 8) {
            g_set.opacity = kOpacity[cmd - IDM_OPAC0];
            Render(); SaveSettings();
        }
    }
    EnsureOnTop();
}

// Любая смена активного окна (в т.ч. WIN+D -> рабочий стол) — возвращаемся наверх
static void CALLBACK FgHook(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) {
    if (g_hwnd) EnsureOnTop();
}

// ---------------------------------------------------------------- window proc
static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_APP_MUTE:
        SetMuteState(wp != 0, true);
        return 0;
    case WM_APP_REBIND:
        SetTimer(h, TMR_REBIND, 300, NULL);   // схлопываем пачку событий
        return 0;
    case WM_TIMER:
        if (wp == TMR_REBIND) { KillTimer(h, TMR_REBIND); BindAudio(); }
        else if (wp == TMR_POLL) PollAudio();
        else if (wp == TMR_GUARD) {
            if (!IsWindowVisible(h) || IsIconic(h)) ShowWindow(h, SW_SHOWNOACTIVATE);
            if (!(GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOPMOST)) EnsureOnTop();
        }
        return 0;

    case WM_LBUTTONDOWN:
        if (!g_set.locked) {
            // Короткий клик переключает микрофон, перетаскивание двигает виджет.
            // DragDetect ждёт, пока мышь сдвинется за порог (тогда — перетаскивание)
            // или кнопку отпустят на месте (тогда — клик).
            POINT sp; GetCursorPos(&sp);
            if (DragDetect(h, sp)) {
                // догнать мышь на пройденный порог, чтобы виджет шёл точно за курсором
                POINT cp; GetCursorPos(&cp);
                RECT wr; GetWindowRect(h, &wr);
                SetWindowPos(h, NULL, wr.left + cp.x - sp.x, wr.top + cp.y - sp.y, 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                ReleaseCapture();
                SendMessageW(h, WM_NCLBUTTONDOWN, HTCAPTION, 0);   // системное перетаскивание
                SavePos();
            } else if (g_set.clickToggle) {
                ToggleMute();
            }
        } else {
            SetCapture(h);
        }
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == h) {
            ReleaseCapture();
            POINT p = {(short)LOWORD(lp), (short)HIWORD(lp)};
            RECT r; GetClientRect(h, &r);
            if (g_set.locked && g_set.clickToggle && PtInRect(&r, p)) ToggleMute();
        }
        return 0;
    case WM_RBUTTONUP:
        ShowMenu();
        return 0;
    case WM_SETCURSOR:
        // Рука — если клик что-то сделает; иначе стрелки (можно двигать) или обычный курсор
        SetCursor(LoadCursorW(NULL, (g_set.clickToggle && g_hasDev) ? IDC_HAND
                                   : (!g_set.locked ? IDC_SIZEALL : IDC_ARROW)));
        return TRUE;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;

    // --- защита от WIN+D / сворачивания / скрытия
    case WM_WINDOWPOSCHANGING: {
        WINDOWPOS* p = (WINDOWPOS*)lp;
        p->flags &= ~SWP_HIDEWINDOW;
        if (!(p->flags & SWP_NOZORDER)) p->hwndInsertAfter = HWND_TOPMOST;
        return 0;
    }
    case WM_SYSCOMMAND:
        if ((wp & 0xFFF0) == SC_MINIMIZE || (wp & 0xFFF0) == SC_CLOSE) return 0;
        break;
    case WM_SIZE:
        if (wp == SIZE_MINIMIZED) ShowWindow(h, SW_RESTORE);
        return 0;
    case WM_SHOWWINDOW:
        if (!wp) PostMessageW(h, WM_TIMER, TMR_GUARD, 0);
        break;

    case WM_DPICHANGED: {
        g_dpi = HIWORD(wp);
        RECT* r = (RECT*)lp;
        int oldW = g_winSize;
        POINT p = {r->left + (r->right - r->left - oldW) / 2, r->top + (r->bottom - r->top - oldW) / 2};
        g_winSize = 0;
        Render(&p);
        return 0;
    }
    case WM_SETTINGCHANGE:
        if (lp && lstrcmpiW((LPCWSTR)lp, L"ImmersiveColorSet") == 0) OnThemeChanged();
        return 0;
    case WM_DISPLAYCHANGE: {
        RECT r; GetWindowRect(h, &r);
        POINT p = ValidPos(r.left, r.top, g_winSize, true);
        if (p.x != r.left || p.y != r.top)
            SetWindowPos(h, HWND_TOPMOST, p.x, p.y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        return 0;
    }
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_ENDSESSION:
        if (wp) SaveSettings();
        return 0;
    case WM_CLOSE:
        return 0;   // закрыть можно только через меню «Выход»
    case WM_DESTROY:
        SavePos();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

// ---------------------------------------------------------------- entry
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR, int) {
    HANDLE mtx = CreateMutexW(NULL, TRUE, L"Local\\MicWidget_SingleInstance_7F3A");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    // DPI (на случай, если манифест не применился)
    {
        typedef BOOL (WINAPI *Fn)(HANDLE);
        Fn fn = (Fn)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
        if (!fn || !fn((HANDLE)-4)) SetProcessDPIAware();
    }

    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) return 1;

    bool firstRun = !LoadSettings();
    // Автозапуск не включаем сами: пользователь включает его в меню
    if (firstRun) SaveSettings();
    else FixAutostartPath();

    WNDCLASSEXW wc; ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"MicWidgetWnd";
    RegisterClassExW(&wc);

    g_hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                             wc.lpszClassName, L"MicWidget", WS_POPUP,
                             g_set.hasPos ? g_set.x : 0, g_set.hasPos ? g_set.y : 0, 1, 1,
                             NULL, NULL, hi, NULL);
    if (!g_hwnd) return 1;

    g_dpi = GetWindowDpi(g_hwnd);
    InitThemeMenus(g_hwnd);
    BindAudio();   // при неудаче таймер повторит попытку

    // первый рендер, затем корректная позиция
    {
        int diam = MulDiv(kSizes[g_set.size], (int)g_dpi, 96);
        int W = diam + 2 * ((int)ceilf(diam * 0.5f * 0.32f) + 2);
        POINT p = ValidPos(g_set.x, g_set.y, W, g_set.hasPos != 0);
        Render(&p);
        UINT d2 = GetWindowDpi(g_hwnd);          // позиция могла попасть на монитор с другим DPI
        if (d2 != g_dpi) { g_dpi = d2; g_winSize = 0; Render(&p); }
    }
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    EnsureOnTop();

    SetTimer(g_hwnd, TMR_POLL, 3000, NULL);   // страховка: аудиослужба/устройство
    SetTimer(g_hwnd, TMR_GUARD, 1500, NULL);  // страховка: видимость и topmost
    g_fgHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, FgHook,
                               0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_fgHook) UnhookWinEvent(g_fgHook);
    ReleaseAudio();
    if (g_enum) { g_enum->UnregisterEndpointNotificationCallback(&g_devCb); g_enum->Release(); }
    CoUninitialize();
    if (mtx) { ReleaseMutex(mtx); CloseHandle(mtx); }
    return 0;
}
