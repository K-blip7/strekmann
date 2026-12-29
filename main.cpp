#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <winhttp.h>
#include <string>
#include "sim.h"
#include "version.h"
using namespace Gdiplus;

enum { M_TRAY = WM_APP + 1, M_VERSION, M_FETCHED, HK = 1, HK_ACT, HK_PAUSE,
       C_QUIT = 100, C_PAUSE, C_AUTO, C_CATCH, C_CUSTOM, C_UPDATE, C_CHECK, C_TEXTS, C_AUTOUPD, C_WELCOME, C_SET, C_COL = 200, C_FALL = 400, C_KEY = 500, C_ACT = 600, C_ANY = 700, C_AKEY = 800, C_LEVEL = 900, C_PKEY = 1000, C_CAP = 1100, C_LANG = 1150, C_MODE = 1160, C_TIME = 1170, C_TAB = 1200, C_SIZE, C_KEYS, C_AKEYS, C_PKEYS, C_VER, C_NOTE, C_LANGS, C_TIMES, C_SHOCK = 1190, C_ABOUT, C_WHY = 1220, M_REBUILD = WM_APP + 20 };
struct ColorItem { const wchar_t* n; COLORREF c; };
static const ColorItem cols[] = {{L"Svart",RGB(25,25,28)},{L"Hvit",RGB(250,250,250)},{L"Rød",RGB(214,45,45)},{L"Oransje",RGB(240,130,20)},
    {L"Gul",RGB(250,205,30)},{L"Grønn",RGB(40,160,75)},{L"Blå",RGB(35,105,215)},{L"Lilla",RGB(130,70,200)},{L"Rosa",RGB(235,95,160)}};
struct IntItem { const wchar_t* n; int v; };
static const IntItem limits[] = {{L"Lett",700},{L"Normalt",1200},{L"Holder seg godt fast",2200}};
static const IntItem levels[] = {{L"Stille",0},{L"Rolig",1},{L"Middels",2},{L"Aktiv",3},{L"Svært aktiv",4}};
static const IntItem caps[] = {{L"I desember",1},{L"Alltid",2},{L"Aldri",0}};      // the Santa hat
static const IntItem modes[] = {{L"Alltid her",Sim::HERE},{L"På besøk",Sim::VISITS},{L"Pomodoro",Sim::POMODORO}};
struct TimeItem { const wchar_t* n; const wchar_t* key; int v[5], now; };     // minutes to choose between: visits, work, break, long break
static TimeItem times[] = {{L"Kommer innom",L"BesokMinutter",{10,20,30,60,120},30},{L"Jobb",L"PomodoroJobb",{15,20,25,45,60},25},{L"Kort pause",L"PomodoroPause",{3,5,10,15,20},5},{L"Lang pause",L"PomodoroLangPause",{10,15,20,30,45},15}};
static const IntItem keys[] = {{L"Ctrl+Alt+Q",'Q'},{L"Ctrl+Alt+X",'X'},{L"Ctrl+Alt+F12",VK_F12},{L"Ingen",0}};

static const IntItem akeys[] = {{L"Ctrl+Alt+S",'S'},{L"Ctrl+Alt+D",'D'},{L"Ctrl+Alt+F11",VK_F11},{L"Ingen",0}};   // makes him do something
static const IntItem pkeys[] = {{L"Ctrl+Alt+P",'P'},{L"Ctrl+Alt+H",'H'},{L"Ctrl+Alt+F10",VK_F10},{L"Ingen",0}};   // hides him and brings him back
struct ActItem { const wchar_t* n; St s; int v; };
static const ActItem acts[] = {{L"Jag musa",CHASE,-1},{L"Sprett med ball",BALL,-1},{L"Løp",RUN,-1},{L"Hopp",HOP,-1},{L"Hopp tau",ROPE,-1},{L"Syng",SING,-1},{L"Stek pannekaker",COOK,-1},{L"Bak brød",BREAD,-1},{L"Lag en festkake",CAKE,-1},{L"Jobb på datamaskinen",WORK,-1},{L"Les en bok",READ,-1},{L"Fly med ballonger",BALLOONS,-1},{L"Kjør bil",CAR,-1},{L"Gå på ski",SKI,-1},{L"Kjør snowboard",BOARD,-1},{L"Tryll",MAGIC,-1},{L"Gris",DRAW,PIG},{L"Elefant",DRAW,ELEPHANT},{L"Hund",DRAW,DOG},{L"Høne",DRAW,HEN},{L"Katt",DRAW,CAT},{L"Edderkopp",DRAW,SPIDER},{L"Slange",DRAW,SNAKE},{L"Frosk",DRAW,FROG},{L"Dør",DRAW,DOOR},{L"Romskip",DRAW,UFO},{L"Regnsky",DRAW,CLOUD},{L"Fotball",DRAW,BALLGAME},{L"Seg selv",DRAW,TWIN},{L"Noe som blir feil",DRAW,OOPS},{L"Virvel",DRAW,SWIRL},{L"Kast papirfly",PLANE,-1},{L"Ta en lur",SLEEP,-1},
    {L"Dans disco",DANCE,0},{L"Dans twist",DANCE,1},{L"Dans cancan",DANCE,2},{L"Dans robot",DANCE,3},{L"Dans halling",DANCE,4},{L"Dans macarena",DANCE,5},{L"Klatre på et vindu",CLIMB,-1},{L"Få støt",SHOCK,-1},
    {L"Spill fiolin",MUSIC,VIOLIN},{L"Spill gitar",MUSIC,GUITAR},{L"Spill trommer",MUSIC,DRUMS},{L"Spill cello",MUSIC,CELLO},{L"Spill kontrabass",MUSIC,BASS},{L"Spill flygel",MUSIC,PIANO},{L"Spill trompet",MUSIC,TRUMPET},{L"Spill trekkspill",MUSIC,ACCORDION},{L"Hold konsert",MUSIC,CONCERT}};
static const int ACTS = sizeof acts / sizeof *acts;

static HINSTANCE hi; static HWND hwnd, owner, bub, dlg, setw; static Sim sim; static World world;
static COLORREF color = RGB(25,25,28); static int size_ = 72, limit_ = 1200, key_ = 'Q', akey = 'S', pkey = 'P', level = 1, cap_ = 1, wantLang = 0; static bool quitting, paused, shown = true, hotkeyOk = true, akeyOk = true, pkeyOk = true, autoUpd, firstTime, shocks = true;
static std::wstring ini; static UINT taskbarMsg; static HICON icon;
static HDC mem; static HBITMAP dib; static void* bits; static int cw, ch;
static LARGE_INTEGER freq, prevT; static double enumAge = 9, topAge = 0;

static void pickLang() {                        // 0: the language Windows is shown in
    int w = PRIMARYLANGID(GetUserDefaultUILanguage()); lang = wantLang ? wantLang - 1 : w == LANG_NORWEGIAN ? NO : w == LANG_GERMAN ? DE : EN;
}
static void saveBags() { std::string s = sim.packBags(); WritePrivateProfileStringW(L"Strekmann", L"Bunke", std::wstring(s.begin(), s.end()).c_str(), ini.c_str()); }      // what he has left to do before anything is repeated
// takes the chosen times into use; what is left of the one that is running now is changed as much
static double minute() {
#ifdef STREK_TEST
    if (auto e = _wgetenv(L"STREK_MINUTT")) return _wtof(e);
#endif
    return 60;
}
static void setTimes() {
    double old = sim.mode == Sim::VISITS ? sim.visitEvery : !sim.onBreak ? sim.workFor : sim.longBreak() ? sim.longFor : sim.breakFor, m = minute();
    sim.visitEvery = times[0].now * m; sim.workFor = times[1].now * m; sim.breakFor = times[2].now * m; sim.longFor = times[3].now * m;
    double now = sim.mode == Sim::VISITS ? sim.visitEvery : !sim.onBreak ? sim.workFor : sim.longBreak() ? sim.longFor : sim.breakFor;
    if (sim.mode == Sim::VISITS) sim.left *= now / old; else sim.left = std::max(1.0, sim.left + now - old);
}
static void save() {
    saveBags();
    auto w = [](const wchar_t* k, int v) { WritePrivateProfileStringW(L"Strekmann", k, std::to_wstring(v).c_str(), ini.c_str()); };
    w(L"Farge", (int)color); w(L"Storrelse", size_); w(L"Fallgrense", limit_); w(L"Hurtigtast", key_); w(L"HurtigtastFinnPaa", akey); w(L"HurtigtastPause", pkey); w(L"Aktivitetsnivaa", level); w(L"FangMusa", sim.catchMouse); w(L"StotFraLader", shocks); w(L"OppdaterAutomatisk", autoUpd); w(L"Nisselue", cap_); w(L"Spraak", wantLang); w(L"Modus", sim.mode); for (auto& k : times) w(k.key, k.now);
}
static bool writes(int vk);
static void load() {
    wchar_t p[MAX_PATH]; SHGetFolderPathW(0, CSIDL_APPDATA, 0, 0, p);
    ini = std::wstring(p) + L"\\Strekmann"; firstTime = CreateDirectoryW(ini.c_str(), 0) != 0; ini += L"\\innstillinger.ini";
    auto r = [](const wchar_t* k, int d) { return (int)GetPrivateProfileIntW(L"Strekmann", k, d, ini.c_str()); };
    color = r(L"Farge", color) & 0xFFFFFF; size_ = std::clamp(r(L"Storrelse", 72), 30, 300);
    limit_ = std::clamp(r(L"Fallgrense", 1200), 200, 9000); key_ = r(L"Hurtigtast", 'Q'); akey = r(L"HurtigtastFinnPaa", 'S'); pkey = r(L"HurtigtastPause", 'P'); level = std::clamp(r(L"Aktivitetsnivaa", r(L"Aktivitet", 1) >= 2 ? 4 : 1), 0, 4);      // before 1.13 the levels were others
    wchar_t bags[512]; GetPrivateProfileStringW(L"Strekmann", L"Bunke", L"", bags, 512, ini.c_str()); std::string bs; for (wchar_t* q = bags; *q; q++) bs += (char)*q; sim.unpackBags(bs);
    sim.setLevel(level); sim.catchMouse = r(L"FangMusa", 1) != 0; shocks = r(L"StotFraLader", 1) != 0; autoUpd = r(L"OppdaterAutomatisk", 0) != 0; cap_ = std::clamp(r(L"Nisselue", 1), 0, 2); wantLang = std::clamp(r(L"Spraak", 0), 0, 3); pickLang();
    if (writes(key_)) key_ = VK_F12; if (writes(akey)) akey = VK_F11; if (writes(pkey)) pkey = VK_F10;      // must never stand in the way of what the user writes, or quit by mistake
    for (auto& k : times) k.now = std::clamp(r(k.key, k.now), 1, 600);
    setTimes(); if (int mo = std::clamp(r(L"Modus", 0), 0, 2)) sim.setMode(mo);
}
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static bool autoOn() { return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, L"Strekmann", RRF_RT_REG_SZ, 0, 0, 0) == ERROR_SUCCESS; }
static void setAuto(bool on) {
    if (!on) { RegDeleteKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"Strekmann"); return; }
    wchar_t p[MAX_PATH]; GetModuleFileNameW(0, p, MAX_PATH); std::wstring q = L"\"" + std::wstring(p) + L"\"";
    RegSetKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"Strekmann", REG_SZ, q.c_str(), DWORD((q.size() + 1) * 2));
}
// logg.txt beside the settings: when he started and why he stopped. It never leaves the PC
static const wchar_t* bye = L"avsluttet av Windows eller et annet program";
static void note(const std::wstring& what) {
    if (ini.empty()) return; std::wstring f = ini.substr(0, ini.rfind(L'\\')) + L"\\logg.txt"; SYSTEMTIME t; GetLocalTime(&t); char b[400], u[300] = "";
    WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow > 40000) MoveFileExW(f.c_str(), (f + L".gammel").c_str(), MOVEFILE_REPLACE_EXISTING);
    WideCharToMultiByte(CP_UTF8, 0, what.c_str(), -1, u, sizeof u - 1, 0, 0); int n = snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d  %s  %s\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, VER_TEXT, u);
    HANDLE h = CreateFileW(f.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, 0, 0); DWORD k; if (h != INVALID_HANDLE_VALUE) { WriteFile(h, b, (DWORD)std::min(n, (int)sizeof b - 1), &k, 0); CloseHandle(h); }
}
static LONG WINAPI crashed(EXCEPTION_POINTERS* e) {
    static bool once = false; if (once) return EXCEPTION_CONTINUE_SEARCH; once = true; wchar_t b[120];
    swprintf(b, 120, L"KRASJET: kode %08lX ved %llX, tilstand %d", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleW(0)), (int)sim.st); note(b); return EXCEPTION_CONTINUE_SEARCH;
}
// Ctrl+Alt is the same as AltGr. Does that key write something on one of the user's keyboards, like @ on a German Q?
static bool writes(int vk) {
#ifdef STREK_TEST
    if (auto e = _wgetenv(L"STREK_ALTGR")) return vk == e[0];
#endif
    HKL l[32]; int n = vk ? GetKeyboardLayoutList(32, l) : 0; BYTE down[256]{}; down[VK_CONTROL] = down[VK_LCONTROL] = down[VK_MENU] = down[VK_RMENU] = 0x80;
    for (int i = 0; i < n; i++) { wchar_t c[8] = L""; int k = ToUnicodeEx(vk, MapVirtualKeyExW(vk, MAPVK_VK_TO_VSC, l[i]), down, c, 8, 4, l[i]); if (k < 0 || (k > 0 && c[0] > 32)) return true; }
    return false;
}
static void dropKeys() { for (int k : {HK, HK_ACT, HK_PAUSE}) UnregisterHotKey(hwnd, k); }
static void setKey() {
    UnregisterHotKey(hwnd, HK);
    hotkeyOk = !key_ || (!writes(key_) && RegisterHotKey(hwnd, HK, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, key_));
    UnregisterHotKey(hwnd, HK_ACT);
    akeyOk = !akey || (!writes(akey) && RegisterHotKey(hwnd, HK_ACT, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, akey));
    UnregisterHotKey(hwnd, HK_PAUSE);
    pkeyOk = !pkey || (!writes(pkey) && RegisterHotKey(hwnd, HK_PAUSE, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, pkey));
}

// ---- newer version? version.h is read from GitHub once a day; the program itself is fetched when the user asks,
// or right after he has started if "Oppdater automatisk" is on ----
static const wchar_t* PAGE[LANGS] = {L"https://github.com/K-blip7/strekmann/blob/main/README.no.md#last-ned", L"https://github.com/K-blip7/strekmann#download", L"https://github.com/K-blip7/strekmann/blob/main/README.de.md#herunterladen"};
static const wchar_t *MUTEX = L"Local\\StrekmannEnkel", *ALIVE = L"Local\\StrekmannErOppe";
static int newest; static ULONGLONG checked;    // major * 1000 + minor; time of the last answer
static bool fetching, asking, silent; static HANDLE mutex;     // silent: an automatic update, which never shows a message
static ULONGLONG born, STARTUP = 10 * 60 * 1000;       // counts as "at startup": the network may come late
static int verNum(const char* s) {              // the first "major.minor" in quotes, 0 if there is none
    int a, b; for (; (s = strchr(s, '"')); s++) if (sscanf(s, "\"%3d.%3d\"", &a, &b) == 2 && a >= 0 && b >= 0) return a * 1000 + b;
    return 0;
}
static std::wstring verText(int v) { return std::to_wstring(v / 1000) + L"." + std::to_wstring(v % 1000); }
static std::wstring self(const wchar_t* add = L"") { wchar_t p[MAX_PATH]; GetModuleFileNameW(0, p, MAX_PATH); return std::wstring(p) + add; }

// a whole file from the repository; empty if anything went wrong or it is larger than max
static std::string fetch(const wchar_t* path, size_t max, DWORD* why = 0) {
    const wchar_t* host = L"raw.githubusercontent.com"; INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT; DWORD flags = WINHTTP_FLAG_SECURE;
#ifdef STREK_TEST
    if (_wgetenv(L"STREK_PORT")) { host = L"127.0.0.1"; port = (INTERNET_PORT)_wtoi(_wgetenv(L"STREK_PORT")); flags = 0; }
#endif
    std::string out; bool ok = false; DWORD code = 0, size = 0, n = sizeof(DWORD);
    HINTERNET s = WinHttpOpen(L"Strekmann", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) s = WinHttpOpen(L"Strekmann", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (s) WinHttpSetTimeouts(s, 10000, 10000, 10000, 15000);
    HINTERNET c = s ? WinHttpConnect(s, host, port, 0) : 0;
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path, 0, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags) : 0;
    if (r && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(r, 0)
        && WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &n, WINHTTP_NO_HEADER_INDEX) && code == 200) {
        n = sizeof size; if (!WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &size, &n, WINHTTP_NO_HEADER_INDEX)) size = 0;
        char buf[16384]; DWORD got = 0;
        while ((ok = WinHttpReadData(r, buf, sizeof buf, &got)) && got && out.size() + got <= max) out.append(buf, got);
        if (!ok) n = GetLastError(); else n = ERROR_HANDLE_EOF;
        ok = ok && !got && (!size || size == out.size());      // all of it, not a broken connection
    } else n = code && code != 200 ? code : GetLastError();
    if (why) *why = ok ? 0 : n;
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    if (s) WinHttpCloseHandle(s);
    return ok ? out : std::string();
}
static DWORD WINAPI versionThread(LPVOID asked) {  // asked: the user wants an answer, also when there is nothing new
    for (int i = 0; i < 20 && !DeleteFileW(self(L".gammel").c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND; i++) Sleep(250);   // left by an update
    DeleteFileW(self(L".gammel2").c_str());
    int v = verNum(fetch(L"/K-blip7/strekmann/main/version.h", 4096).c_str()); if (v || asked) PostMessageW(owner, M_VERSION, v, (LPARAM)asked);
    return 0;
}
static void checkVersion() {                    // called every hour, asks once a day (sooner if there was no answer)
    if (checked && GetTickCount64() - checked < 24ull * 3600 * 1000) return;
    if (HANDLE t = CreateThread(0, 0, versionThread, 0, 0, 0)) CloseHandle(t);
}
static void askVersion() {
    if (asking || fetching) return;
    HANDLE t = CreateThread(0, 0, versionThread, (LPVOID)1, 0, 0); if (t) { asking = true; CloseHandle(t); }
}
static int fileVersion(const std::wstring& f) {
    DWORD z = 0, n = GetFileVersionInfoSizeW(f.c_str(), &z); if (!n) return 0;
    std::vector<char> b(n); VS_FIXEDFILEINFO* i = 0; UINT l = 0;
    if (!GetFileVersionInfoW(f.c_str(), 0, n, b.data()) || !VerQueryValueW(b.data(), L"\\", (void**)&i, &l) || !i) return 0;
    return HIWORD(i->dwFileVersionMS) * 1000 + LOWORD(i->dwFileVersionMS);
}
// why the last update did not work, shown to the user together with the number Windows or the server gave
enum { FINE, NO_FILE, NOT_YET, NO_SAVE, NO_SWAP, STOPPED };
static const wchar_t* whyName[] = {L"", L"Nedlastingen ble stoppet", L"Den nye versjonen er ikke klar på nettet ennå", L"Får ikke lagre den nye fila i mappa", L"Får ikke byttet ut fila", L"Windows stoppet den nye versjonen"};
static int why, whyCode; static ULONGLONG nextTry;
static std::wstring whyText() { return !why ? std::wstring() : tr(whyName[why]) + (whyCode ? L" (" + tr(L"feil %1", std::to_wstring(whyCode)) + L")" : std::wstring()); }
// tries for some seconds: an antivirus program often holds on to a new file while it looks at it. Returns the last error, 0 when it went well
template <class F> static DWORD patiently(int tries, F f) { DWORD e = 0; for (int i = 0; i < tries; i++) { if (i) Sleep(250); SetLastError(0); if (f()) return 0; e = GetLastError(); if (!e) e = ERROR_GEN_FAILURE; } return e; }
// puts the new program beside this one, and accepts it only if it is a program with at least the promised version
static DWORD WINAPI programThread(LPVOID want) {
    std::wstring f = self(L".ny"); int bad = NO_FILE; DWORD e = 0; std::string d;
    for (int i = 0; i < 3 && d.empty(); i++) { if (i) Sleep(2000); d = fetch(L"/K-blip7/strekmann/main/Strekmann.exe", 30u << 20, &e); }
    if (d.size() > 1024 && d[0] == 'M' && d[1] == 'Z') {
        bad = NO_SAVE; HANDLE h = INVALID_HANDLE_VALUE; DWORD n = 0;
        e = patiently(20, [&] { h = CreateFileW(f.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0); return h != INVALID_HANDLE_VALUE; });
        if (!e) {
            if (!WriteFile(h, d.data(), (DWORD)d.size(), &n, 0) || n != d.size()) e = GetLastError(); CloseHandle(h);
            if (!e) {
                bad = STOPPED; int v = 0;
                e = patiently(40, [&] { HANDLE q = CreateFileW(f.c_str(), GENERIC_READ | DELETE, 0, 0, OPEN_EXISTING, 0, 0); if (q == INVALID_HANDLE_VALUE) return false; CloseHandle(q); return (v = fileVersion(f)) != 0; });      // nobody else holds it any more
                if (!e) bad = v >= (int)(INT_PTR)want ? FINE : NOT_YET;
                if (!bad) {                        // the one in use must be free to be renamed too; waited for here, where nothing stands still meanwhile
                    e = patiently(40, [&] { HANDLE q = CreateFileW(self().c_str(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); if (q == INVALID_HANDLE_VALUE) return false; CloseHandle(q); return true; });
                    if (e) bad = NO_SWAP;
                }
            }
            if (bad) DeleteFileW(f.c_str());
        }
    }
    PostMessageW(owner, M_FETCHED, bad, e); return 0;
}
static void startUpdate(bool byItself = false) {
    if (fetching) { if (!byItself) silent = false; return; }
    silent = byItself;
    HANDLE t = CreateThread(0, 0, programThread, (LPVOID)(INT_PTR)newest, 0, 0); if (t) { fetching = true; CloseHandle(t); }
}
static double idleTime() {
    LASTINPUTINFO li{sizeof li}; GetLastInputInfo(&li); double s = (GetTickCount() - li.dwTime) / 1000.0;
#ifdef STREK_TEST
    if (auto e = _wgetenv(L"STREK_IDLE")) s = _wtof(e);
#endif
    return s;
}
// a good time to start again by himself: never while he is hidden, a film is on or the user is in his windows;
// right after he has started, and later only when he is away or nobody is at the PC
static bool goodTime() {
    if (paused || dlg || setw || sim.hold || sim.greet) return false;
    return GetTickCount64() - born < STARTUP || sim.st == GONE || idleTime() > 60;
}
static void updateByItself() {
    if (autoUpd && !fetching && newest > verNum("\"" VER_TEXT "\"") && GetTickCount64() >= nextTry && goodTime()) startUpdate(true);
}
// the time that is left and the rest of the mode go on in the new program
static void carryOver() {
    std::wstring v = std::to_wstring(GetTickCount64() / 1000) + L" " + std::to_wstring(sim.mode) + L" " + std::to_wstring(sim.round) + L" " + std::to_wstring(sim.onBreak) + L" " + std::to_wstring((int)sim.left) + L" " + std::to_wstring(sim.st == GONE);
    WritePrivateProfileStringW(L"Strekmann", L"Fortsett", v.c_str(), ini.c_str());
}
static void goOn() {
    wchar_t b[128]; GetPrivateProfileStringW(L"Strekmann", L"Fortsett", L"", b, 128, ini.c_str()); if (!*b) return;
    WritePrivateProfileStringW(L"Strekmann", L"Fortsett", 0, ini.c_str());
    int at, mode, round, brk, left, gone, now = int(GetTickCount64() / 1000);
    if (swscanf(b, L"%d %d %d %d %d %d", &at, &mode, &round, &brk, &left, &gone) != 6 || mode != sim.mode || mode == Sim::HERE || now < at || now - at > 120 || round < 1 || round > Sim::ROUNDS || left < 0 || left > 100000) return;
    sim.round = round; sim.onBreak = mode == Sim::POMODORO && brk; sim.left = std::max(1, left - (now - at)); sim.line.clear(); sim.away = !sim.onBreak;
    if (gone) sim.go(GONE);
}
// swaps the files and starts the new one; everything is put back if a step fails
static void finishUpdate(int bad, DWORD e) {
    std::wstring me = self(), old = me + L".gammel", fresh = me + L".ny"; fetching = false;
    if (silent && (!autoUpd || !goodTime())) { DeleteFileW(fresh.c_str()); return; }           // he tries again at a better time
    if (!bad) {
        if (!DeleteFileW(old.c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND) old += L"2";          // the last one is still held by somebody
        bad = NO_SWAP;
        if (!(e = patiently(12, [&] { return MoveFileExW(me.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING); }))) {   // a running program may be renamed, not overwritten
            if (!(e = patiently(12, [&] { return MoveFileExW(fresh.c_str(), me.c_str(), 0); }))) {
                bad = STOPPED; note(L"oppdaterer til " + verText(newest)); save(); carryOver(); dropKeys(); HANDLE alive = CreateEventW(0, TRUE, FALSE, ALIVE); if (alive) ResetEvent(alive); CloseHandle(mutex); mutex = 0;                                         // lets the new one in
                STARTUPINFOW si{}; si.cb = sizeof si; PROCESS_INFORMATION pi{}; std::wstring cmd = L"\"" + me + L"\"";
                e = patiently(8, [&] { return CreateProcessW(me.c_str(), &cmd[0], 0, 0, FALSE, 0, 0, 0, &si, &pi); });
                if (!e) {                      // stays until the new one says that it is up and running
                    HANDLE both[2] = {pi.hProcess, alive}; DWORD x = 0; if (WaitForMultipleObjects(alive ? 2 : 1, both, FALSE, 20000) == WAIT_OBJECT_0) { GetExitCodeProcess(pi.hProcess, &x); e = x ? x : ERROR_PROCESS_ABORTED; }
                    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); if (!e) { if (alive) CloseHandle(alive); bye = L"oppdatert, den nye har tatt over"; DestroyWindow(hwnd); return; }
                }
                if (alive) CloseHandle(alive); setKey(); QueryPerformanceCounter(&prevT);
                mutex = CreateMutexW(0, FALSE, MUTEX); WritePrivateProfileStringW(L"Strekmann", L"Fortsett", 0, ini.c_str()); patiently(12, [&] { return MoveFileExW(me.c_str(), fresh.c_str(), MOVEFILE_REPLACE_EXISTING); });
            }
            patiently(12, [&] { return MoveFileExW(old.c_str(), me.c_str(), 0); });
        }
        DeleteFileW(fresh.c_str());
    }
    why = bad; whyCode = (int)e; note(std::wstring(L"oppdatering gikk ikke: ") + whyName[bad] + L", feil " + std::to_wstring(e)); nextTry = GetTickCount64() + (bad == NOT_YET ? 10 : 180) * 60000ull;
    if (silent) return;                         // the menu still offers it, and the settings tell why
    std::wstring text = tr(L"Strekmann fikk ikke oppdatert seg selv. Den gamle versjonen virker som før."); text += L"\n\n" + whyText() + L".\n" + tr(bad == NOT_YET ? L"Prøv igjen om noen minutter." : L"Kanskje et antivirusprogram eller nettverket stopper den.");
    if (MessageBoxW(0, (text + L"\n\n" + tr(L"Vil du åpne nedlastingssiden i stedet?")).c_str(), L"Strekmann", MB_YESNO | MB_ICONINFORMATION) == IDYES)
        ShellExecuteW(0, L"open", PAGE[lang], 0, 0, SW_SHOWNORMAL);
}

static void gotVersion(int v, bool asked) {
    if (v) { newest = v; checked = GetTickCount64(); }
    if (!asked) { updateByItself(); return; }
    const wchar_t* T = L"Strekmann"; int mine = verNum("\"" VER_TEXT "\"");
    if (!v) MessageBoxW(0, tr(L"Fikk ikke sjekket om det finnes en ny versjon. Er du på nett?"), T, MB_ICONINFORMATION);
    else if (v <= mine) MessageBoxW(0, tr(L"Du har den nyeste versjonen (%1).", verText(mine)).c_str(), T, MB_ICONINFORMATION);
    else if (MessageBoxW(0, tr(L"Versjon %1 er klar. Du har %2.\n\nVil du oppdatere og starte Strekmann på nytt?", verText(v), verText(mine)).c_str(), T, MB_YESNO | MB_ICONQUESTION) == IDYES) startUpdate();
    asking = false;
}

static bool bounds(HWND h, Rc& o) {
    RECT r; if (FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r)) && !GetWindowRect(h, &r)) return false;
    o = {(double)r.left, (double)r.top, (double)r.right, (double)r.bottom}; return true;
}
static BOOL CALLBACK onWin(HWND h, LPARAM lp) {
    if (h == hwnd || !IsWindowVisible(h) || IsIconic(h)) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if (ex & (WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE)) return TRUE;
    DWORD cl = 0; if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cl, sizeof cl)) && cl) return TRUE;
    wchar_t c[64] = L""; GetClassNameW(h, c, 64);
    for (auto n : {L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Windows.UI.Core.CoreWindow", L"#32768"}) if (!lstrcmpW(c, n)) return TRUE;
    Rc r; if (!bounds(h, r) || r.r - r.l < 120 || r.b - r.t < 50) return TRUE;
    ((World*)lp)->wins.push_back({(intptr_t)h, r}); return TRUE;
}
static BOOL CALLBACK onMon(HMONITOR m, HDC, LPRECT, LPARAM lp) {
    MONITORINFO i{sizeof i}; GetMonitorInfoW(m, &i); auto f = [](RECT r) { return Rc{(double)r.left, (double)r.top, (double)r.right, (double)r.bottom}; };
    ((World*)lp)->mons.push_back({f(i.rcMonitor), f(i.rcWork)}); return TRUE;
}
static void scan() { World w; EnumDisplayMonitors(0, 0, onMon, (LPARAM)&w); EnumWindows(onWin, (LPARAM)&w); world = std::move(w); }

static bool fullscreenHere() {
    HWND f = GetForegroundWindow(); if (!f || f == hwnd) return false;
    wchar_t c[64] = L""; GetClassNameW(f, c, 64); if (!lstrcmpW(c, L"Progman") || !lstrcmpW(c, L"WorkerW")) return false;
    LONG_PTR s = GetWindowLongPtrW(f, GWL_STYLE); if ((s & WS_CAPTION) == WS_CAPTION) return false;
    RECT r; GetWindowRect(f, &r); MONITORINFO i{sizeof i}; HMONITOR m = MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST); GetMonitorInfoW(m, &i);
    if (r.left > i.rcMonitor.left || r.top > i.rcMonitor.top || r.right < i.rcMonitor.right || r.bottom < i.rcMonitor.bottom) return false;
    return MonitorFromPoint({(LONG)sim.x, (LONG)sim.y - 5}, MONITOR_DEFAULTTONEAREST) == m;
}
static double dpiScale() {
    typedef HRESULT (WINAPI *F)(HMONITOR, int, UINT*, UINT*); static F f = (F)(void*)GetProcAddress(LoadLibraryW(L"shcore.dll"), "GetDpiForMonitor");
    UINT x = 96, y = 96; if (f) f(MonitorFromPoint({(LONG)sim.x, (LONG)sim.y - 5}, MONITOR_DEFAULTTONEAREST), 0, &x, &y); return x / 96.0;
}

static void drawProps(Graphics& g, const Figure& f, bool front, int ax, int ay, Color fg, Color halo, float e) {
    for (auto& q : f.props) if (q.front == front) {
        BYTE al = BYTE(255 * std::clamp(q.a, 0.0, 1.0)); Color c = q.rgb == FIG ? Color(al, fg.GetR(), fg.GetG(), fg.GetB()) : Color((ARGB(al) << 24) | q.rgb), hc(al, halo.GetR(), halo.GetG(), halo.GetB());
        if (q.kind == Prop::OVAL) {
            float x = float(q.p[0].x + ax), y = float(q.p[0].y + ay), rx = float(q.p[1].x), ry = float(q.p[1].y);
            if (q.halo) { SolidBrush b(hc); g.FillEllipse(&b, x - rx - e, y - ry - e, 2 * (rx + e), 2 * (ry + e)); }
            SolidBrush b(c); g.FillEllipse(&b, x - rx, y - ry, 2 * rx, 2 * ry); continue;
        }
        std::vector<PointF> p; for (auto& k : q.p) p.push_back({float(k.x + ax), float(k.y + ay)});
        auto line = [&](Color col, float w) { Pen n(col, w); n.SetLineJoin(LineJoinRound); n.SetStartCap(LineCapRound); n.SetEndCap(LineCapRound); g.DrawLines(&n, p.data(), (INT)p.size()); };
        if (q.kind == Prop::LINE) { float w = float(std::max(1.0, q.w)); if (q.halo) line(hc, w + 2 * e); line(c, w); }
        else { if (q.halo) { Pen n(hc, 2 * e); n.SetLineJoin(LineJoinRound); g.DrawPolygon(&n, p.data(), (INT)p.size()); } SolidBrush b(c); g.FillPolygon(&b, p.data(), (INT)p.size()); }
    }
}
static void draw() {
    double H = sim.H; int nw = int(H * 2 * sim.canvasHalf()), nh = (int)std::lround(sim.canvasHeight()), ax = nw / 2, ay = (int)std::lround(sim.canvasUp());
    HDC scr = GetDC(0);
    if (nw != cw || nh != ch) {
        if (!mem) mem = CreateCompatibleDC(scr);
        BITMAPINFO b{}; b.bmiHeader = {sizeof(BITMAPINFOHEADER), nw, -nh, 1, 32, BI_RGB};
        HBITMAP n = CreateDIBSection(scr, &b, DIB_RGB_COLORS, &bits, 0, 0); if (!n) { ReleaseDC(0, scr); return; } SelectObject(mem, n); if (dib) DeleteObject(dib); dib = n; cw = nw; ch = nh;
    }
    {
        Bitmap bm(cw, ch, cw * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&bm); g.Clear(Color(0, 0, 0, 0)); g.SetSmoothingMode(SmoothingModeAntiAlias);
        int R = GetRValue(color), G = GetGValue(color), B = GetBValue(color); bool light = .3 * R + .59 * G + .11 * B > 150;
        Color fg(255, R, G, B), halo = light ? Color(255, 30, 30, 34) : Color(255, 255, 255, 255);
        Figure f = sim.figure(); float w = float(std::max(2.0, H * .062)), e = float(std::max(1.2, H * .022));
        auto X = [&](double v) { return float(v + ax); }; auto Y = [&](double v) { return float(v + ay); };
        drawProps(g, f, false, ax, ay, fg, halo, e);
        w *= float(f.scale); for (int pass = 0; pass < 2 && f.scale > 0; pass++) {
            Pen p(pass ? fg : halo, pass ? w : w + 2 * e); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
            for (auto& l : f.lines) g.DrawLine(&p, X(l.x0), Y(l.y0), X(l.x1), Y(l.y1));
            float r = float(f.hr); 
            if (!pass) { SolidBrush b(halo); float q = r + w / 2 + e; g.FillEllipse(&b, X(f.hx) - q, Y(f.hy) - q, 2 * q, 2 * q); }
            else { float q = r; g.DrawEllipse(&p, X(f.hx) - q, Y(f.hy) - q, 2 * q, 2 * q); }
        }
        drawProps(g, f, true, ax, ay, fg, halo, e);
        if (sim.st == SLEEP && sim.t > 1.5) for (int i = 0; i < 3; i++) {          // Zzz
            double u = std::fmod(sim.t * .35 + i / 3., 1), s = H * (.07 + .09 * u); BYTE a = BYTE(255 * std::sin(PI * u));
            float x = X(f.hx + H * (.05 + .3 * u + .04 * std::sin(u * 9))), y = Y(f.hy - H * (.25 + .75 * u));
            PointF z[4] = {{x, y}, {float(x + s), y}, {x, float(y + s)}, {float(x + s), float(y + s)}};
            Pen h(Color(a, halo.GetR(), halo.GetG(), halo.GetB()), w * .55f + 2 * e), p(Color(a, R, G, B), w * .55f);
            for (Pen* q : {&h, &p}) { q->SetLineJoin(LineJoinRound); q->SetStartCap(LineCapRound); q->SetEndCap(LineCapRound); g.DrawLines(q, z, 4); }
        }
        if (sim.st == SPLAT) for (int i = 0; i < 3; i++) {                          // dizzy
            double a = sim.t * 7 + i * 2.094; float q = float(H * .035), x = X(f.hx + H * .22 * std::cos(a)), y = Y(f.hy - H * .2 + H * .06 * std::sin(a));
            SolidBrush h(halo), p(Color(255, 245, 180, 20)); g.FillEllipse(&h, x - q - e, y - q - e, 2 * (q + e), 2 * (q + e)); g.FillEllipse(&p, x - q, y - q, 2 * q, 2 * q);
        }
    }
    GdiFlush();
    POINT pos{(LONG)std::lround(sim.x) - ax, (LONG)std::lround(sim.y) - ay}, src{0, 0}; SIZE sz{cw, ch}; BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd, scr, &pos, &sz, mem, &src, 0, &bf, ULW_ALPHA); ReleaseDC(0, scr);
}

// ---- speech bubble: a window of its own, so it can be any size and stay on the screen ----
static void drawBubble() {
    static bool up = false; if (sim.bubble.empty() || !shown) { if (up) ShowWindow(bub, SW_HIDE); up = false; return; }
    double H = sim.H, dpi = dpiScale(); Figure f = sim.figure(); double manX = sim.x + f.hx, manY = sim.y + f.hy, manR = f.hr + H * .06; { Pt v = sim.voice(f); f.hx = v.x; f.hy = v.y; } const Mon* m = sim.monAt(world, sim.x, sim.y - H / 2); if (!m) return;
    float em = float(std::max(14 * dpi, H * .19)), pad = em * .65f, e = float(std::max(1.5, H * .022)), maxW = float(std::min(em * 15., (m->full.r - m->full.l) * .6));
    static FontFamily segoe(L"Segoe UI"); const FontFamily* ff = segoe.IsAvailable() ? &segoe : FontFamily::GenericSansSerif();
    Font font(ff, em, FontStyleRegular, UnitPixel); StringFormat sf; sf.SetAlignment(StringAlignmentCenter);
    RectF box; { Bitmap b1(1, 1, PixelFormat32bppPARGB); Graphics g(&b1); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.MeasureString(sim.bubble.c_str(), -1, &font, RectF(0, 0, maxW, em * 12), &sf, &box); }
    double w = std::ceil(box.Width) + 2 * pad, h = std::ceil(box.Height) + 1.4 * pad, hx = sim.x + f.hx, hy = sim.y + f.hy, r = f.hr + H * (sim.capOn() && !sim.beastSays ? .19 : .1);      // clear of the hat
    // above his head, beside it when there is no room; for balloons always beside
    double L = m->full.l + 4, R = m->full.r - 4 - w, top = m->full.t + 4, bx = hx - w / 2 + sim.face * w * .25, by = hy - r - H * .22 - h; int sd = 0;
    if (sim.st == DRAW && !sim.beastSays && !sim.moved) by = std::min(by, sim.y - 1.48 * H - h);      // clear of the board
    if (sim.st == BALLOONS || by < top) { sd = (sim.face > 0) == (sim.st == BALLOONS) ? -1 : 1; if (sd > 0 ? hx + r + H * .5 > R : hx - r - H * .5 - w < L) sd = -sd; bx = sd > 0 ? hx + r + H * .5 : hx - r - H * .5 - w; by = hy - h * .7; }
    if (sim.beastSays && f.scale > .5 && bx < manX + manR && bx + w > manX - manR && by < manY + manR && by + h > manY - manR) bx = hx > manX ? manX + manR : manX - manR - w;      // not in front of his face
    bx = std::clamp(bx, L, std::max(L, R)); by = std::max(by, top);
    double cx = std::clamp(hx, bx + h * .5, bx + w - h * .5), cy = by + h / 2, tx = sd ? hx + sd * (r + H * .06) : hx + (bx + w / 2 > hx ? 1 : -1) * f.hr * .5, ty = sd ? hy : hy - r;    // the tail points at his mouth
    if (sd) cx = sd > 0 ? bx + h * .4 : bx + w - h * .4;
    double M = e + 2, x0 = std::floor(std::min(bx, tx) - M), y0 = std::floor(std::min(by, ty) - M); int W = int(std::max(bx + w, tx) + M - x0) + 1, HH = int(std::max(by + h, ty) + M - y0) + 1;
    HDC scr = GetDC(0), dc = CreateCompatibleDC(scr); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -HH, 1, 32, BI_RGB}; void* px = 0;
    HBITMAP bmp = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &px, 0, 0); if (!bmp) { DeleteDC(dc); ReleaseDC(0, scr); return; }
    HGDIOBJ old = SelectObject(dc, bmp);
    {
        Bitmap bm(W, HH, W * 4, PixelFormat32bppPARGB, (BYTE*)px); Graphics g(&bm); g.Clear(Color(0, 0, 0, 0)); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias);
        float X = float(bx - x0), Y = float(by - y0), rw = float(w), rh = float(h), q = std::min(rh, em * 1.6f); GraphicsPath p;
        p.AddArc(X, Y, q, q, 180, 90); p.AddArc(X + rw - q, Y, q, q, 270, 90); p.AddArc(X + rw - q, Y + rh - q, q, q, 0, 90); p.AddArc(X, Y + rh - q, q, q, 90, 90); p.CloseFigure();
        float tw = em * .42f, ax = float(cx - x0), ay = float(cy - y0); PointF t[3]; if (sd) t[0] = {ax, ay - tw}, t[1] = {ax, ay + tw}; else t[0] = {ax - tw, ay}, t[1] = {ax + tw, ay}; t[2] = {float(tx - x0), float(ty - y0)};
        Pen line(Color(255, 40, 44, 50), 2 * e); line.SetLineJoin(LineJoinRound); SolidBrush white(Color(255, 255, 255, 255)), ink(Color(255, 30, 32, 38));
        g.DrawPath(&line, &p); g.DrawPolygon(&line, t, 3); g.FillPath(&white, &p); g.FillPolygon(&white, t, 3);
        g.DrawString(sim.bubble.c_str(), -1, &font, RectF(X + pad * .5f, Y + pad * .7f, rw - pad, rh), &sf, &ink);
    }
    if (double k = sim.eaten()) { Pt m = sim.beastHead(); double z = 1 - .9 * k, mx = sim.x + m.x, my = sim.y + m.y, bcx = bx + w / 2, bcy = by + h / 2, qx = bcx + (mx - bcx) * k, qy = bcy + (my - bcy) * k;        // on its way into the frog
        std::vector<BYTE> was((BYTE*)px, (BYTE*)px + W * HH * 4); { Bitmap a(W, HH, W * 4, PixelFormat32bppPARGB, was.data()), b(W, HH, W * 4, PixelFormat32bppPARGB, (BYTE*)px); Graphics g(&b); g.Clear(Color(0, 0, 0, 0)); g.DrawImage(&a, RectF(0, 0, REAL(W * z), REAL(HH * z)), 0, 0, REAL(W), REAL(HH), UnitPixel); }
        x0 = std::floor(qx - (bcx - x0) * z); y0 = std::floor(qy - (bcy - y0) * z); }
    GdiFlush(); double fade = std::clamp(std::min(sim.bubbleT / .18, (sim.bubbleDur - sim.bubbleT) / .25), 0.0, 1.0);
    POINT pos{(LONG)x0, (LONG)y0}, src{0, 0}; SIZE sz{W, HH}; BLENDFUNCTION bf{AC_SRC_OVER, 0, BYTE(255 * fade), AC_SRC_ALPHA};
    UpdateLayeredWindow(bub, scr, &pos, &sz, dc, &src, 0, &bf, ULW_ALPHA); if (!up) { up = true; SetWindowPos(bub, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); }
    SelectObject(dc, old); DeleteObject(bmp); DeleteDC(dc); ReleaseDC(0, scr);
}

// ---- his lines: snakkebobler.txt beside the settings, UTF-8, "[Ballonger]" and then one line for each text ----
static std::wstring textFile() { return ini.substr(0, ini.rfind(L'\\')) + L"\\snakkebobler.txt"; }
static std::wstring trim(const std::wstring& s) { size_t a = s.find_first_not_of(L" \t\r\xFEFF"), b = s.find_last_not_of(L" \t\r"); return a == std::wstring::npos ? L"" : s.substr(a, b - a + 1); }
static const size_t MAXLEN = 90, MAXTEXTS = 40;
static Texts split(const std::wstring& s) {
    Texts o; size_t i = 0; while (i <= s.size() && o.size() < MAXTEXTS) { size_t j = std::min(s.find(L'\n', i), s.size()); std::wstring t = trim(s.substr(i, j - i)); if (!t.empty()) o.push_back(t.substr(0, MAXLEN)); i = j + 1; }
    return o;
}
static std::wstring join(const Texts& t) { std::wstring s; for (auto& k : t) s += k + L"\r\n"; return s; }
static void loadTexts() {
    Texts got[TALKS]; std::string raw; if (FILE* f = _wfopen(textFile().c_str(), L"rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) && raw.size() < 200000) raw.append(b, n); fclose(f); }
    int n = MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), 0, 0); std::wstring s(n, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), &s[0], n);
    int k = -1; size_t i = 0; while (i < s.size()) { size_t j = std::min(s.find(L'\n', i), s.size()); std::wstring t = trim(s.substr(i, j - i)); i = j + 1; if (t.empty()) continue;
        int head = -1; for (int q = 0; q < TALKS; q++) if (t == std::wstring(L"[") + talkName[q] + L"]") head = q;
        if (head >= 0) k = head; else if (k >= 0 && got[k].size() < MAXTEXTS) got[k].push_back(t.substr(0, MAXLEN)); }
    for (int q = 0; q < TALKS; q++) { sim.texts[q] = got[q].empty() ? standardTexts(q) : got[q]; sim.lastText[q] = -1; }
}
static bool saveTexts() {                       // only the lists the user has changed
    std::wstring s; for (int k = 0; k < TALKS; k++) if (sim.texts[k] != standardTexts(k)) s += std::wstring(L"[") + talkName[k] + L"]\r\n" + join(sim.texts[k]) + L"\r\n";
    if (s.empty()) return DeleteFileW(textFile().c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND;
    s = L"\xFEFF" + s; int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0, 0, 0); std::string o(n, 0); WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &o[0], n, 0, 0);
    FILE* f = _wfopen(textFile().c_str(), L"wb"); if (!f) return false; bool ok = fwrite(o.data(), 1, o.size(), f) == o.size(); return fclose(f) == 0 && ok;
}

// ---- the window where they are edited ----
enum { D_LIST = 10, D_EDIT, D_TRY, D_RESET, D_ASK, D_HOW };
static int dlgK; static HFONT dlgFont;
static void dlgStore() { HWND e = GetDlgItem(dlg, D_EDIT); int n = GetWindowTextLengthW(e); std::wstring s(n + 1, 0); GetWindowTextW(e, &s[0], n + 1); s.resize(n); Texts t = split(s); sim.texts[dlgK] = t.empty() ? standardTexts(dlgK) : t; sim.lastText[dlgK] = -1; }
static void dlgWords() {                        // what stands in the window, in the language that is chosen
    SetWindowTextW(dlg, tr(L"Rediger snakkebobler")); struct { int id; const wchar_t* t; } k[] = {{D_ASK, L"Hva sier han når han gjør dette?"}, {D_HOW, L"Skriv én tekst per linje. Han velger en tilfeldig hver gang. Er feltet tomt, brukes standardtekstene."}, {D_TRY, L"Prøv nå"}, {D_RESET, L"Tilbakestill til standard"}, {IDOK, L"Lagre"}, {IDCANCEL, L"Avbryt"}};
    for (auto& q : k) SetDlgItemTextW(dlg, q.id, tr(q.t));
    SendDlgItemMessageW(dlg, D_LIST, CB_RESETCONTENT, 0, 0); for (auto n : talkName) SendDlgItemMessageW(dlg, D_LIST, CB_ADDSTRING, 0, (LPARAM)tr(n)); SendDlgItemMessageW(dlg, D_LIST, CB_SETCURSEL, dlgK, 0);
}
static void dlgShow() { SetDlgItemTextW(dlg, D_EDIT, join(sim.texts[dlgK]).c_str()); }
static void pause(bool on);
static LRESULT CALLBACK dlgProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_CTLCOLORSTATIC) { SetBkMode((HDC)w, TRANSPARENT); return (LRESULT)GetSysColorBrush(COLOR_WINDOW); }
    if (m == WM_CLOSE) { loadTexts(); DestroyWindow(h); return 0; }                                           // cancelled: back to what was saved
    if (m == WM_DESTROY) { dlg = 0; if (dlgFont) DeleteObject(dlgFont); dlgFont = 0; return 0; }
    if (m == WM_COMMAND) switch (LOWORD(w)) {
        case D_LIST: if (HIWORD(w) == CBN_SELCHANGE) { dlgStore(); dlgK = (int)SendDlgItemMessageW(h, D_LIST, CB_GETCURSEL, 0, 0); dlgShow(); } return 0;
        case D_TRY: dlgStore(); if (paused) pause(false); sim.ask(dlgK == TALKS - 1 ? DRAW : (St)(BALLOONS + dlgK)); return 0;
        case D_RESET: SetDlgItemTextW(h, D_EDIT, join(standardTexts(dlgK)).c_str()); return 0;
        case IDOK: dlgStore(); if (saveTexts()) DestroyWindow(h); else MessageBoxW(h, tr(L"Fikk ikke lagret tekstene."), L"Strekmann", MB_ICONWARNING); return 0;
        case IDCANCEL: SendMessageW(h, WM_CLOSE, 0, 0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static void editTexts() {
    if (dlg) { SetForegroundWindow(dlg); return; }
    POINT c; GetCursorPos(&c); HMONITOR mo = MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST); MONITORINFO mi{sizeof mi}; GetMonitorInfoW(mo, &mi);
    typedef HRESULT (WINAPI *F)(HMONITOR, int, UINT*, UINT*); F gd = (F)(void*)GetProcAddress(LoadLibraryW(L"shcore.dll"), "GetDpiForMonitor"); UINT dx = 96, dy = 96; if (gd) gd(mo, 0, &dx, &dy);
    auto z = [&](int v) { return MulDiv(v, dx, 96); }; RECT r{0, 0, z(440), z(376)}; DWORD st = WS_POPUP | WS_CAPTION | WS_SYSMENU; AdjustWindowRectEx(&r, st, FALSE, 0); int W = r.right - r.left, HH = r.bottom - r.top;
    dlg = CreateWindowExW(0, L"StrekmannTekster", L"", st, (mi.rcWork.left + mi.rcWork.right - W) / 2, (mi.rcWork.top + mi.rcWork.bottom - HH) / 2, W, HH, 0, 0, hi, 0); if (!dlg) return;
    dlgFont = CreateFontW(-z(15), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); dlgK = 0;
    auto add = [&](const wchar_t* cl, const wchar_t* t, DWORD s, int x, int y, int w, int h, int id, DWORD ex = 0) { HWND k = CreateWindowExW(ex, cl, t, WS_CHILD | WS_VISIBLE | s, z(x), z(y), z(w), z(h), dlg, (HMENU)(INT_PTR)id, hi, 0); SendMessageW(k, WM_SETFONT, (WPARAM)dlgFont, 0); return k; };
    add(L"STATIC", L"", 0, 16, 14, 408, 22, D_ASK);
    add(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 16, 40, 408, 240, D_LIST);
    add(L"STATIC", L"", 0, 16, 78, 408, 42, D_HOW);
    HWND ed = add(L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN | WS_VSCROLL | WS_TABSTOP, 16, 124, 408, 160, D_EDIT, WS_EX_CLIENTEDGE); SendMessageW(ed, EM_SETLIMITTEXT, 5000, 0);
    add(L"BUTTON", L"", WS_TABSTOP, 16, 294, 100, 30, D_TRY); add(L"BUTTON", L"", WS_TABSTOP, 124, 294, 210, 30, D_RESET);
    add(L"BUTTON", L"", WS_TABSTOP | BS_DEFPUSHBUTTON, 216, 334, 100, 30, IDOK); add(L"BUTTON", L"", WS_TABSTOP, 324, 334, 100, 30, IDCANCEL);
    dlgWords(); dlgShow(); ShowWindow(dlg, SW_SHOW); SetForegroundWindow(dlg); SetFocus(ed);
}

static void tip();
static void tick() {
    LARGE_INTEGER n; QueryPerformanceCounter(&n); double dt = double(n.QuadPart - prevT.QuadPart) / freq.QuadPart; prevT = n;
    if (dt > .5) { if (dt < 30 && sim.mode != Sim::HERE) sim.left -= dt - .016; dt = .016; }      // back from sleep mode, or the PC was very busy
    enumAge += dt; topAge += dt;
    bool busy = sim.gr == AIR || sim.st == WALK || sim.st == CLIMB || sim.st == LADDER || sim.st == CHASE || sim.rides(sim.st);
    if (enumAge > (busy ? .03 : .1)) { scan(); enumAge = 0; }
    else if (sim.win) {                            // the window he is on is followed every frame
        HWND h = (HWND)sim.win; for (size_t i = 0; i < world.wins.size(); i++) if (world.wins[i].id == sim.win) {
            if (!IsWindowVisible(h) || IsIconic(h) || !bounds(h, world.wins[i].r)) world.wins.erase(world.wins.begin() + i);
            break;
        }
    }
    sim.H = size_ * dpiScale(); sim.fallSpeedLimit = limit_ * 72. / size_;
    POINT c; if (!GetCursorPos(&c)) c = {-99999, -99999};
    LASTINPUTINFO li{sizeof li}; GetLastInputInfo(&li); double idle = (GetTickCount() - li.dwTime) / 1000.0;
#ifdef STREK_TEST
    if (auto e = _wgetenv(L"STREK_IDLE")) idle = _wtof(e);
#endif
    SYSTEMTIME now; GetLocalTime(&now);
#ifdef STREK_TEST
    if (auto e = _wgetenv(L"STREK_MND")) now.wMonth = (WORD)_wtoi(e);
#endif
    sim.cap = cap_ == 2 || (cap_ == 1 && now.wMonth == 12);
    sim.step(dt, world, c.x, c.y, idle); static int things = 0; if (sim.things != things) { things = sim.things; saveBags(); }
#ifdef STREK_TEST
    static St ls = SPLAT; static FILE* lf = _wfopen(L"strek.log", L"w");
    if (sim.st != ls) { ls = sim.st; fprintf(lf, "%.2f %s gr=%d win=%p x=%.0f y=%.0f %s\n", sim.clock, stName[sim.st], sim.gr, (void*)sim.win, sim.x, sim.y, sim.reason.c_str()); fflush(lf); }
#endif
    sim.hold = fullscreenHere(); bool show = !sim.hold && sim.st != GONE; tip();
    if (show != shown) { shown = show; if (show) draw(); ShowWindow(hwnd, show ? SW_SHOWNOACTIVATE : SW_HIDE); }
    drawBubble();
    if (shown) { draw(); if (topAge > 1) { topAge = 0; bool talks = IsWindowVisible(bub); if (talks) SetWindowPos(bub, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); SetWindowPos(hwnd, talks ? bub : HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } }      // what is said stays in front
    bool calm = (sim.st == SIT || sim.st == STAND) && sim.t > 1 && sim.wv < 5;
    SetTimer(hwnd, 1, sim.st == GONE ? 200 : sim.st == SLEEP && sim.wv < 5 ? 60 : calm ? 30 : 15, 0);
}

static std::wstring tipNow;
static std::wstring tipText() {                  // what the icon by the clock says: in pomodoro how long there is left
    if (paused) return tr(L"Strekmann (pause)");
    std::wstring left = std::to_wstring(std::max(1, (int)std::ceil(sim.left / minute())));
    if (sim.mode == Sim::POMODORO) return sim.onBreak ? tr(L"Pause: %1 min igjen", left) : tr(L"Jobb: %1 min igjen (runde %2 av 4)", left, std::to_wstring(sim.round));
    return sim.st == GONE ? tr(L"Strekmann er ute på tur") : L"Strekmann";
}
static void tray(DWORD op) {
    NOTIFYICONDATAW d{}; d.cbSize = sizeof d; d.hWnd = owner; d.uID = 1; d.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; d.uCallbackMessage = M_TRAY; d.hIcon = icon;
    tipNow = tipText(); lstrcpynW(d.szTip, tipNow.c_str(), 128); if (!Shell_NotifyIconW(op, &d) && op == NIM_MODIFY) Shell_NotifyIconW(NIM_ADD, &d);      // the icon was gone, or Windows was too busy when he started
}
static void tip() { if (tipText() != tipNow) tray(NIM_MODIFY); }
static void pause(bool on) {
    paused = on; tray(NIM_MODIFY);
    if (on) { KillTimer(hwnd, 1); ShowWindow(hwnd, SW_HIDE); shown = false; drawBubble(); }
    else { QueryPerformanceCounter(&prevT); enumAge = 9; sim.haveMouse = false; SetTimer(hwnd, 1, 15, 0); }
}
// the line about a new version is drawn here, because Windows has no coloured menu text
static std::wstring news;
static HFONT menuFont() {
    POINT p; GetCursorPos(&p); HMODULE u = GetModuleHandleW(L"user32.dll"), sh = LoadLibraryW(L"shcore.dll"); NONCLIENTMETRICSW n{}; n.cbSize = sizeof n;
    typedef BOOL (WINAPI *P)(UINT, UINT, PVOID, UINT, UINT); typedef HRESULT (WINAPI *G)(HMONITOR, int, UINT*, UINT*);
    P sp = (P)(void*)GetProcAddress(u, "SystemParametersInfoForDpi"); G gd = sh ? (G)(void*)GetProcAddress(sh, "GetDpiForMonitor") : 0; UINT x = 96, y = 96;
    if (!sp || !gd || FAILED(gd(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), 0, &x, &y)) || !sp(SPI_GETNONCLIENTMETRICS, sizeof n, &n, 0, x)) SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof n, &n, 0);
    n.lfMenuFont.lfWeight = FW_BOLD; return CreateFontIndirectW(&n.lfMenuFont);
}
static void newsSize(MEASUREITEMSTRUCT* i) {
    HDC dc = GetDC(0); HFONT f = menuFont(); HGDIOBJ o = SelectObject(dc, f); SIZE s{}; GetTextExtentPoint32W(dc, news.c_str(), (int)news.size(), &s);
    SelectObject(dc, o); DeleteObject(f); ReleaseDC(0, dc); i->itemWidth = s.cx + s.cy; i->itemHeight = s.cy * 3 / 2;
}
static void newsDraw(DRAWITEMSTRUCT* i) {
    HIGHCONTRASTW hc{}; hc.cbSize = sizeof hc; SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0); bool sel = i->itemState & ODS_SELECTED;
    FillRect(i->hDC, &i->rcItem, GetSysColorBrush(sel ? COLOR_HIGHLIGHT : COLOR_MENU)); SetBkMode(i->hDC, TRANSPARENT);
    SetTextColor(i->hDC, sel ? GetSysColor(COLOR_HIGHLIGHTTEXT) : hc.dwFlags & HCF_HIGHCONTRASTON ? GetSysColor(COLOR_MENUTEXT) : RGB(200, 20, 20));
    HFONT f = menuFont(); HGDIOBJ o = SelectObject(i->hDC, f); SIZE s{}; GetTextExtentPoint32W(i->hDC, L"x", 1, &s); RECT r = i->rcItem; r.left += s.cy * 5 / 4;
    DrawTextW(i->hDC, news.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX); SelectObject(i->hDC, o); DeleteObject(f);
}
// where each thing he can do is found in the menu
static const wchar_t* groupName[] = {L"Lek og sport", L"Lag mat", L"På tur", L"Dans og show", L"Musikk", L"Rolige ting", L"Tegn på tavla"}; static const int GROUPS = 7;
static int groupOf(St s) {
    switch (s) { case COOK: case BREAD: case CAKE: return 1; case BALLOONS: case CAR: case SKI: case BOARD: return 2; case SING: case MAGIC: case DANCE: case SHOCK: return 3; case MUSIC: return 4; case WORK: case READ: case SLEEP: return 5; case DRAW: return 6; default: return 0; }
}
static void menu() {
    HMENU m = CreatePopupMenu(), ma = CreatePopupMenu(), ml = CreatePopupMenu(), mm = CreatePopupMenu(), g[GROUPS]; for (auto& k : g) k = CreatePopupMenu();
    if (newest > verNum("\"" VER_TEXT "\"")) {
        news = tr(fetching ? L"Laster ned versjon %1…" : L"★ Oppdater til versjon %1 og start på nytt", verText(newest));
        if (fetching) AppendMenuW(m, MF_GRAYED, C_UPDATE, news.c_str()); else AppendMenuW(m, MF_OWNERDRAW, C_UPDATE, 0); SetMenuDefaultItem(m, C_UPDATE, FALSE); AppendMenuW(m, MF_SEPARATOR, 0, 0);
    }
    std::wstring any = tr(L"Finn på noe"); for (auto& k : akeys) if (akey && akeyOk && k.v == akey) any += std::wstring(L"\t") + tr(k.n);
    std::wstring hide = tr(L"Pause (gjem ham)"); for (auto& k : pkeys) if (pkey && pkeyOk && k.v == pkey) hide += std::wstring(L"\t") + tr(k.n);
    AppendMenuW(ma, 0, C_ANY, any.c_str()); AppendMenuW(ma, MF_SEPARATOR, 0, 0);
    for (int i = 0; i < ACTS; i++) AppendMenuW(g[groupOf(acts[i].s)], 0, C_ACT + i, tr(acts[i].n));
    for (int i = 0; i < GROUPS; i++) AppendMenuW(ma, MF_POPUP, (UINT_PTR)g[i], tr(groupName[i]));
    for (int i = 0; i < 5; i++) AppendMenuW(ml, levels[i].v == level ? MF_CHECKED : 0, C_LEVEL + i, tr(levels[i].n));
    for (int i = 0; i < 3; i++) AppendMenuW(mm, modes[i].v == sim.mode ? MF_CHECKED : 0, C_MODE + i, tr(modes[i].n));
    AppendMenuW(m, MF_POPUP, (UINT_PTR)mm, tr(L"Modus")); AppendMenuW(m, MF_POPUP, (UINT_PTR)ma, tr(L"Gjør noe nå")); AppendMenuW(m, paused ? MF_CHECKED : 0, C_PAUSE, hide.c_str()); AppendMenuW(m, MF_POPUP, (UINT_PTR)ml, tr(L"Hvor aktiv han er"));
    AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, C_SET, tr(L"Innstillinger…")); AppendMenuW(m, MF_SEPARATOR, 0, 0); AppendMenuW(m, 0, C_QUIT, tr(L"Avslutt"));
    POINT p; GetCursorPos(&p); SetForegroundWindow(owner); TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, owner, 0); PostMessageW(owner, WM_NULL, 0, 0); DestroyMenu(m);
}
static void settings(); static void setSync();
static void welcome() {
    std::wstring key; for (auto& k : akeys) if (akey && akeyOk && k.v == akey) key = tr(k.n);
    sim.welcome({tr(L"Hei! Jeg bor her nå."), tr(L"Klikk på ikonet mitt ved klokka hvis du vil endre noe."), tr(key.empty() ? L"Velg «Gjør noe nå» i menyen, så finner jeg på noe!" : L"Trykk %1, så finner jeg på noe!", key)});
}
static void setLang(int want) {                 // the lines he has from the start are changed too, but never those the user has written
    if (dlg) dlgStore();
    bool own[TALKS]; for (int k = 0; k < TALKS; k++) own[k] = sim.texts[k] != standardTexts(k);
    wantLang = want; pickLang(); for (int k = 0; k < TALKS; k++) if (!own[k]) { sim.texts[k] = standardTexts(k); sim.lastText[k] = -1; }
    tray(NIM_MODIFY); if (dlg) { dlgWords(); dlgShow(); } if (setw) PostMessageW(setw, M_REBUILD, 0, 0);
}
// about: what he is, where to read more, and how to tell about something that is wrong
static std::wstring webText(const std::wstring& s) {
    char u[1200] = ""; WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, u, sizeof u - 1, 0, 0); std::wstring o; wchar_t h[4];
    for (unsigned char* c = (unsigned char*)u; *c; c++) if (isalnum(*c)) o += (wchar_t)*c; else { swprintf(h, 4, L"%%%02X", *c); o += h; } return o;
}
static void about() {
    static const wchar_t* READ[LANGS] = {L"https://github.com/K-blip7/strekmann/blob/main/README.no.md", L"https://github.com/K-blip7/strekmann#readme", L"https://github.com/K-blip7/strekmann/blob/main/README.de.md"};
    static bool open = false; if (open) return; open = true;
    std::wstring title = tr(L"Om Strekmann"), head = L"Strekmann " VER_TEXT, text = tr(L"En liten strekmann som bor på skjermen din. Han går på vinduene, klatrer, danser og finner på ting. Han er gratis, og han sender ingen opplysninger om deg."),
        a = tr(L"Les mer") + std::wstring(L"\n") + tr(L"Åpner bruksanvisningen på GitHub"), b = tr(L"Meld fra om feil eller gi tilbakemelding") + std::wstring(L"\n") + tr(L"Åpner et skjema på GitHub. Du trenger en gratis konto der, og alle kan lese det du skriver"), c = tr(L"Vis loggen") + std::wstring(L"\n") + tr(L"Viser når han startet og hvorfor han stoppet");
    TASKDIALOG_BUTTON k[] = {{C_ABOUT, a.c_str()}, {C_ABOUT + 1, b.c_str()}, {C_ABOUT + 2, c.c_str()}}; TASKDIALOGCONFIG t{}; t.cbSize = sizeof t; t.hwndParent = setw; t.hInstance = hi; t.dwFlags = TDF_USE_COMMAND_LINKS | TDF_USE_HICON_MAIN | TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW;
    t.hMainIcon = icon; t.pszWindowTitle = title.c_str(); t.pszMainInstruction = head.c_str(); t.pszContent = text.c_str(); t.cButtons = 3; t.pButtons = k; t.dwCommonButtons = TDCBF_CLOSE_BUTTON; t.nDefaultButton = IDCLOSE;
    typedef HRESULT (WINAPI *F)(const TASKDIALOGCONFIG*, int*, int*, BOOL*); F f = (F)(void*)GetProcAddress(GetModuleHandleW(L"comctl32.dll"), "TaskDialogIndirect"); int got = 0;
    if (!f || FAILED(f(&t, &got, 0, 0))) got = MessageBoxW(setw, (head + L"\n\n" + text + L"\n\n" + a + L"?").c_str(), title.c_str(), MB_YESNO | MB_ICONINFORMATION) == IDYES ? C_ABOUT : 0;
    open = false; if (quitting) return; std::wstring go;
    if (got == C_ABOUT) go = READ[lang];
    else if (got == C_ABOUT + 1) go = L"https://github.com/K-blip7/strekmann/issues/new?body=" + webText(tr(L"Hva skjedde, eller hva ønsker du deg?") + std::wstring(L"\n\n\n\nStrekmann " VER_TEXT));
    else if (got == C_ABOUT + 2) go = ini.substr(0, ini.rfind(L'\\')) + L"\\logg.txt";
    if (!go.empty()) ShellExecuteW(0, L"open", go.c_str(), 0, 0, SW_SHOWNORMAL);
}
static void command(int c) {
#ifdef STREK_TEST
    if (c == 9999) *(volatile int*)8 = 1;        // tries the note about a crash
#endif
    if (c == C_QUIT) { bye = L"avsluttet fra menyen"; DestroyWindow(hwnd); return; }
    if (c == C_PAUSE) { pause(!paused); return; }
    if (c == C_UPDATE) { startUpdate(); return; }
    if (c == C_SET) { settings(); return; }
    if (c == C_TEXTS) { editTexts(); return; }
    if (c == C_WELCOME) { if (paused) pause(false); welcome(); return; }
    if (c == C_CHECK) { askVersion(); return; }
    if (c == C_ABOUT) { about(); return; }
    if (c == C_AUTO) { setAuto(!autoOn()); return; }
    if (c == C_ANY) { if (paused) pause(false); sim.askAny(); return; }
    if (c >= C_ACT && c < C_ACT + ACTS) { if (paused) pause(false); sim.ask(acts[c - C_ACT].s, acts[c - C_ACT].v); return; }
    if (c == C_AUTOUPD) autoUpd = !autoUpd;
    else if (c == C_CATCH) sim.setCatch(!sim.catchMouse);
    else if (c == C_SHOCK) shocks = !shocks;
    else if (c == C_CUSTOM) {
        static COLORREF cust[16]; CHOOSECOLORW cc{}; cc.lStructSize = sizeof cc; cc.hwndOwner = setw ? setw : owner; cc.rgbResult = color; cc.lpCustColors = cust; cc.Flags = CC_FULLOPEN | CC_RGBINIT;
        if (ChooseColorW(&cc)) color = cc.rgbResult; if (quitting) return;
    }
    else if ((c >= C_KEY && c < C_KEY + 4) || (c >= C_AKEY && c < C_AKEY + 4) || (c >= C_PKEY && c < C_PKEY + 4)) {
        bool hide = c >= C_PKEY, act = !hide && c >= C_AKEY; if (hide) pkey = pkeys[c - C_PKEY].v; else if (act) akey = akeys[c - C_AKEY].v; else key_ = keys[c - C_KEY].v;
        setKey(); if (!(hide ? pkeyOk : act ? akeyOk : hotkeyOk)) MessageBoxW(setw, tr(writes(hide ? pkey : act ? akey : key_) ? L"Den hurtigtasten skriver et tegn på tastaturet ditt. Velg en annen." : L"Den hurtigtasten er allerede i bruk av et annet program. Velg en annen."), L"Strekmann", MB_ICONINFORMATION);
    }
    else if (c >= C_LEVEL && c < C_LEVEL + 5) { level = levels[c - C_LEVEL].v; sim.setLevel(level); }
    else if (c >= C_MODE && c < C_MODE + 3) { if (paused) pause(false); sim.setMode(modes[c - C_MODE].v); }
    else if (c >= C_TIME && c < C_TIME + 20) { times[(c - C_TIME) / 5].now = times[(c - C_TIME) / 5].v[(c - C_TIME) % 5]; setTimes(); }
    else if (c >= C_LANG && c < C_LANG + 4) setLang(c - C_LANG);
    else if (c >= C_CAP && c < C_CAP + 3) cap_ = caps[c - C_CAP].v;
    else if (c >= C_FALL && c < C_FALL + 3) limit_ = limits[c - C_FALL].v;
    else if (c >= C_COL && c < C_COL + 9) color = cols[c - C_COL].c;
    save();
}

// ---- the settings window: four tabs, and everything takes effect at once. The controls have the same numbers as the commands ----
static std::vector<HWND> setPage[4]; static HFONT setFont, setBold; static int setTab, setDpi = 96;
static bool ownColor() { for (auto& k : cols) if (k.c == color) return false; return true; }
static void setShow() {
    for (int i = 0; i < 4; i++) for (HWND k : setPage[i]) ShowWindow(k, i == setTab && (GetDlgCtrlID(k) != C_COL + 9 || ownColor()) ? SW_SHOWNA : SW_HIDE);
}
static void setSync() {                      // shows how everything is now, wherever it was changed
    if (!setw || quitting) return;
    auto check = [](int id, bool on) { if ((SendDlgItemMessageW(setw, id, BM_GETCHECK, 0, 0) == BST_CHECKED) != on) SendDlgItemMessageW(setw, id, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0); };
    for (int i = 0; i < 5; i++) check(C_LEVEL + i, levels[i].v == level);
    for (int i = 0; i < 3; i++) { check(C_CAP + i, caps[i].v == cap_); check(C_FALL + i, limits[i].v == limit_); }
    check(C_CATCH, sim.catchMouse); check(C_SHOCK, shocks); check(C_AUTO, autoOn()); check(C_AUTOUPD, autoUpd);
    HWND k = GetDlgItem(setw, C_CATCH); if ((IsWindowEnabled(k) != 0) != (level != 0)) { EnableWindow(k, level != 0); SetWindowTextW(k, tr(level ? L"Prøver å fange musa" : L"Prøver å fange musa (ikke på Stille)")); }
    for (int i = 0; i < 4; i++) { if (keys[i].v == key_) SendDlgItemMessageW(setw, C_KEYS, CB_SETCURSEL, i, 0); if (akeys[i].v == akey) SendDlgItemMessageW(setw, C_AKEYS, CB_SETCURSEL, i, 0); if (pkeys[i].v == pkey) SendDlgItemMessageW(setw, C_PKEYS, CB_SETCURSEL, i, 0); }
    SendDlgItemMessageW(setw, C_LANGS, CB_SETCURSEL, wantLang, 0);
    for (int i = 0; i < 3; i++) check(C_MODE + i, modes[i].v == sim.mode);
    for (int i = 0; i < 4; i++) { int at = -1; for (int j = 0; j < 5; j++) if (times[i].v[j] == times[i].now) at = j; SendDlgItemMessageW(setw, C_TIMES + i, CB_SETCURSEL, at, 0); }
    if (SendDlgItemMessageW(setw, C_SIZE, TBM_GETPOS, 0, 0) != std::clamp(size_, 30, 200)) SendDlgItemMessageW(setw, C_SIZE, TBM_SETPOS, TRUE, size_);
    EnableWindow(GetDlgItem(setw, C_CHECK), !asking && !fetching); int mine = verNum("\"" VER_TEXT "\"");
    SetDlgItemTextW(setw, C_VER, newest > mine ? tr(L"Versjon %1 er klar", verText(newest)).c_str() : tr(L"Du har versjon %1", verText(mine)).c_str()); SetDlgItemTextW(setw, C_WHY, newest > mine ? whyText().c_str() : L"");
    for (int i = 0; i < 10; i++) InvalidateRect(GetDlgItem(setw, C_COL + i), 0, FALSE);
    ShowWindow(GetDlgItem(setw, C_COL + 9), setTab == 0 && ownColor() ? SW_SHOWNA : SW_HIDE);
}
static void setBuild(int dpi) {                  // all text goes through tr() in add()
    setDpi = dpi; SetWindowTextW(setw, tr(L"Strekmann – innstillinger"));
    for (auto& p : setPage) p.clear();
    while (HWND k = GetWindow(setw, GW_CHILD)) DestroyWindow(k);
    if (setFont) DeleteObject(setFont); if (setBold) DeleteObject(setBold);
    auto z = [&](int v) { return MulDiv(v, dpi, 96); };
    auto font = [&](int w) { return CreateFontW(-z(15), 0, 0, 0, w, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); }; setFont = font(FW_NORMAL); setBold = font(FW_SEMIBOLD);
    int page = -1;
    auto add = [&](const wchar_t* cl, const wchar_t* t, DWORD s, int x, int y, int w, int h, int id) { HWND k = CreateWindowExW(0, cl, tr(t), WS_CHILD | (page < 0 ? WS_VISIBLE : 0) | s, z(x), z(y), z(w), z(h), setw, (HMENU)(INT_PTR)id, hi, 0); SendMessageW(k, WM_SETFONT, (WPARAM)setFont, 0); if (page >= 0) setPage[page].push_back(k); return k; };
    auto head = [&](const wchar_t* t, int y, int w = 350) { SendMessageW(add(L"STATIC", t, 0, 30, y, w, 22, 0), WM_SETFONT, (WPARAM)setBold, 0); };
    auto radio = [&](const wchar_t* t, bool first, int x, int y, int w, int id) { add(L"BUTTON", t, BS_AUTORADIOBUTTON | (first ? WS_GROUP | WS_TABSTOP : 0), x, y, w, 24, id); };
    auto button = [&](const wchar_t* t, int x, int y, int w, int id) { return add(L"BUTTON", t, WS_TABSTOP | WS_GROUP, x, y, w, 30, id); };
    HWND tab = add(WC_TABCONTROLW, L"", WS_TABSTOP | WS_CLIPSIBLINGS, 12, 12, 396, 408, C_TAB);
    for (int i = 0; i < 4; i++) { std::wstring name = std::wstring(L"  ") + tr(i == 0 ? L"Utseende" : i == 1 ? L"Oppførsel" : i == 2 ? L"Modus" : L"Generelt") + L"  "; TCITEMW it{}; it.mask = TCIF_TEXT; it.pszText = &name[0]; SendMessageW(tab, TCM_INSERTITEMW, i, (LPARAM)&it); } SendMessageW(tab, TCM_SETCURSEL, setTab, 0);
    page = 0;
    head(L"Farge", 56); for (int i = 0; i < 10; i++) add(L"BUTTON", i < 9 ? cols[i].n : L"Egen farge", BS_OWNERDRAW | WS_TABSTOP | WS_GROUP, 28 + i * 35, 80, 34, 34, C_COL + i);
    button(L"Egen farge…", 30, 122, 130, C_CUSTOM);
    head(L"Størrelse", 170); add(L"STATIC", L"Liten", 0, 30, 199, 42, 22, C_NOTE);
    HWND sl = add(TRACKBAR_CLASSW, L"Størrelse", WS_TABSTOP | WS_GROUP | TBS_NOTICKS, 72, 194, 266, 32, C_SIZE); SendMessageW(sl, TBM_SETRANGE, FALSE, MAKELPARAM(30, 200)); SendMessageW(sl, TBM_SETPAGESIZE, 0, 15); SendMessageW(sl, TBM_SETLINESIZE, 0, 3);
    add(L"STATIC", L"Stor", 0, 346, 199, 40, 22, C_NOTE);
    head(L"Nisselue", 246); for (int i = 0; i < 3; i++) radio(caps[i].n, !i, i == 0 ? 30 : i == 1 ? 150 : 236, 270, i ? 80 : 114, C_CAP + i);
    page = 1;
    head(L"Hvor aktiv han er", 56); const wchar_t* note[] = {L"Sitter, leser og sover", L"Finner på noe hvert 10. minutt", L"Hvert 5. minutt", L"Hvert 1,5 minutt", L"Hvert halve minutt"};
    for (int i = 0; i < 5; i++) radio(levels[i].n, !i, 30, 80 + 26 * i, 116, C_LEVEL + i);
    for (int i = 0; i < 5; i++) add(L"STATIC", note[i], WS_GROUP, 150, 82 + 26 * i, 240, 22, C_NOTE);
    head(L"Hvor lett han faller", 224); for (int i = 0; i < 3; i++) radio(limits[i].n, !i, i == 0 ? 30 : i == 1 ? 104 : 204, 248, i == 0 ? 70 : i == 1 ? 96 : 180, C_FALL + i);
    head(L"Annet", 288); add(L"BUTTON", L"Prøver å fange musa", BS_AUTOCHECKBOX | WS_TABSTOP | WS_GROUP, 30, 312, 364, 24, C_CATCH); add(L"BUTTON", L"Får støt når laderen settes inn", BS_AUTOCHECKBOX | WS_TABSTOP | WS_GROUP, 30, 340, 364, 24, C_SHOCK); button(L"Rediger snakkebobler…", 30, 374, 190, C_TEXTS);
    auto list = [&](int y, int id, int w = 150) { return add(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 150, y, w, 200, id); };
    page = 2;
    head(L"Modus", 56); const wchar_t* what[] = {L"På skjermen hele tiden", L"Kommer innom av og til", L"Borte når du jobber"};
    for (int i = 0; i < 3; i++) radio(modes[i].n, !i, 30, 80 + 26 * i, 112, C_MODE + i);
    for (int i = 0; i < 3; i++) add(L"STATIC", what[i], WS_GROUP, 146, 82 + 26 * i, 256, 22, C_NOTE);
    head(L"På besøk", 176); head(L"Pomodoro", 246);
    for (int i = 0; i < 4; i++) { int y = i ? 239 + 31 * i : 200; add(L"STATIC", times[i].n, WS_GROUP, 30, y + 4, 118, 22, 0); HWND c = list(y, C_TIMES + i, 190); for (int v : times[i].v) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)tr(i ? L"%1 min" : L"ca. hvert %1. minutt", std::to_wstring(v)).c_str()); }
    add(L"STATIC", L"Den lange pausen kommer etter fire runder.", WS_GROUP, 30, 370, 350, 22, C_NOTE);
    page = 3;
    head(L"Språk", 58, 100);
    HWND la = list(54, C_LANGS); for (auto n : {tr(L"Automatisk"), L"Norsk", L"English", L"Deutsch"}) SendMessageW(la, CB_ADDSTRING, 0, (LPARAM)n);        // each language by its own name
    head(L"Oppstart", 96); add(L"BUTTON", L"Start med Windows", BS_AUTOCHECKBOX | WS_TABSTOP | WS_GROUP, 30, 118, 300, 24, C_AUTO);
    head(L"Hurtigtaster", 154); struct { const wchar_t* n; const IntItem* k; int id; } hk[] = {{L"Finn på noe", akeys, C_AKEYS}, {L"Pause", pkeys, C_PKEYS}, {L"Avslutt", keys, C_KEYS}};
    for (int i = 0; i < 3; i++) { add(L"STATIC", hk[i].n, WS_GROUP, 30, 181 + 31 * i, 118, 22, 0); HWND c = list(177 + 31 * i, hk[i].id); for (int j = 0; j < 4; j++) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)tr(hk[i].k[j].n)); }
    head(L"Oppdatering", 276); add(L"BUTTON", L"Oppdater automatisk", BS_AUTOCHECKBOX | WS_TABSTOP | WS_GROUP, 30, 297, 300, 24, C_AUTOUPD); button(L"Se etter ny versjon", 30, 323, 170, C_CHECK); add(L"STATIC", L"", 0, 212, 328, 184, 22, C_VER); add(L"STATIC", L"", 0, 30, 356, 368, 20, C_WHY);
    head(L"Hjelp", 387, 100); button(L"Vis velkomsten", 98, 381, 152, C_WELCOME); button(L"Om Strekmann…", 254, 381, 144, C_ABOUT);
    page = -1; add(L"BUTTON", L"Lukk", WS_TABSTOP | WS_GROUP | BS_DEFPUSHBUTTON, 308, 430, 100, 30, IDCANCEL);
    auto last = [](HWND k) { SetWindowPos(k, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); };       // the order for the keyboard; the tab must lie behind the rest
    for (auto& p : setPage) for (HWND k : p) last(k); last(GetDlgItem(setw, IDCANCEL)); last(tab);
    setSync(); setShow();
}
static void setSwatch(DRAWITEMSTRUCT* d) {
    int i = (int)d->CtlID - C_COL; COLORREF c = i < 9 ? cols[i].c : color; RECT r = d->rcItem; FillRect(d->hDC, &r, GetSysColorBrush(COLOR_WINDOW));
    Graphics g(d->hDC); g.SetSmoothingMode(SmoothingModeAntiAlias); float w = float(r.right - r.left), k = w / 34; auto col = [](COLORREF q) { return Color(255, GetRValue(q), GetGValue(q), GetBValue(q)); };
    SolidBrush b(col(c)); Pen edge(Color(255, 150, 158, 168), k); g.FillEllipse(&b, 5 * k, 5 * k, w - 10 * k, w - 10 * k); g.DrawEllipse(&edge, 5 * k, 5 * k, w - 10 * k, w - 10 * k);
    if (c == color) { Pen ring(col(GetSysColor(COLOR_HIGHLIGHT)), 2 * k); g.DrawEllipse(&ring, 2 * k, 2 * k, w - 4 * k, w - 4 * k); }
    if ((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)) DrawFocusRect(d->hDC, &r);
}
static LRESULT CALLBACK setProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN: { int id = GetDlgCtrlID((HWND)l); SetBkMode((HDC)w, TRANSPARENT); COLORREF a = GetSysColor(COLOR_WINDOWTEXT), b = GetSysColor(COLOR_WINDOW); auto mix = [&](int s) { return (((a >> s) & 255) * 5 + ((b >> s) & 255) * 3) / 8; };
        SetTextColor((HDC)w, id == C_NOTE || id == C_VER || id == C_WHY ? RGB(mix(0), mix(8), mix(16)) : a); SetBkColor((HDC)w, GetSysColor(COLOR_WINDOW)); return (LRESULT)GetSysColorBrush(COLOR_WINDOW); }
    case WM_DRAWITEM: if (((DRAWITEMSTRUCT*)l)->CtlType == ODT_BUTTON) { setSwatch((DRAWITEMSTRUCT*)l); return TRUE; } break;
    case WM_NOTIFY: if (((NMHDR*)l)->idFrom == C_TAB && ((NMHDR*)l)->code == (UINT)TCN_SELCHANGE) { setTab = (int)SendDlgItemMessageW(h, C_TAB, TCM_GETCURSEL, 0, 0); setShow(); } return 0;
    case WM_HSCROLL: size_ = (int)SendDlgItemMessageW(h, C_SIZE, TBM_GETPOS, 0, 0); if (LOWORD(w) == TB_ENDTRACK) save(); return 0;
    case WM_COMMAND: { int id = LOWORD(w), n = HIWORD(w);
        if (id == IDCANCEL) { DestroyWindow(h); return 0; }
        if (id >= C_MODE && id < C_MODE + 3 && modes[id - C_MODE].v == sim.mode) return 0;      // Windows also says "clicked" when the keyboard gets there: that must not start the time over
        if (id == C_LANGS) {
            if ((n != CBN_SELCHANGE && n != CBN_CLOSEUP) || SendMessageW((HWND)l, CB_GETDROPPEDSTATE, 0, 0)) return 0;
            int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0); if (i >= 0 && i < 4 && i != wantLang) command(C_LANG + i); return 0;
        }
        if (id == C_KEYS || id == C_AKEYS || id == C_PKEYS) {          // takes the new key when the list has been closed
            if ((n != CBN_SELCHANGE && n != CBN_CLOSEUP) || SendMessageW((HWND)l, CB_GETDROPPEDSTATE, 0, 0)) return 0;
            int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0); if (i < 0 || i > 3) return 0;
            if (id == C_KEYS ? keys[i].v != key_ : id == C_AKEYS ? akeys[i].v != akey : pkeys[i].v != pkey) command((id == C_KEYS ? C_KEY : id == C_AKEYS ? C_AKEY : C_PKEY) + i);
        } else if (id >= C_TIMES && id < C_TIMES + 4) {
            if ((n != CBN_SELCHANGE && n != CBN_CLOSEUP) || SendMessageW((HWND)l, CB_GETDROPPEDSTATE, 0, 0)) return 0;
            int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0); if (i < 0 || i > 4) return 0; TimeItem& k = times[id - C_TIMES]; if (k.v[i] != k.now) command(C_TIME + (id - C_TIMES) * 5 + i);
        } else if (id >= C_QUIT && id < C_TAB && n == BN_CLICKED) command(id); else return 0;
        setSync(); return 0; }
    case M_REBUILD: setBuild(setDpi); InvalidateRect(h, 0, TRUE); if (GetForegroundWindow() == h) SetFocus(GetDlgItem(h, C_LANGS)); return 0;
    case WM_DPICHANGED: { RECT* r = (RECT*)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); setBuild(LOWORD(w)); InvalidateRect(h, 0, TRUE); return 0; }
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY: setw = 0; for (auto& p : setPage) p.clear(); if (setFont) DeleteObject(setFont); if (setBold) DeleteObject(setBold); setFont = setBold = 0; save(); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static void settings() {
    if (setw) { ShowWindow(setw, SW_SHOWNORMAL); SetForegroundWindow(setw); return; }
    POINT c; GetCursorPos(&c); HMONITOR mo = MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST); MONITORINFO mi{sizeof mi}; GetMonitorInfoW(mo, &mi);
    typedef HRESULT (WINAPI *F)(HMONITOR, int, UINT*, UINT*); F gd = (F)(void*)GetProcAddress(LoadLibraryW(L"shcore.dll"), "GetDpiForMonitor"); UINT dx = 96, dy = 96; if (gd) gd(mo, 0, &dx, &dy);
    RECT r{0, 0, MulDiv(420, dx, 96), MulDiv(472, dx, 96)}; DWORD st = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN; AdjustWindowRectEx(&r, st, FALSE, 0); int W = r.right - r.left, HH = r.bottom - r.top;
    setw = CreateWindowExW(0, L"StrekmannInnstillinger", L"", st, (mi.rcWork.left + mi.rcWork.right - W) / 2, std::max(mi.rcWork.top, (mi.rcWork.top + mi.rcWork.bottom - HH) / 2), W, HH, 0, 0, hi, 0); if (!setw) return;
    setBuild(dx); ShowWindow(setw, SW_SHOW); SetForegroundWindow(setw); SetFocus(GetDlgItem(setw, C_TAB));
}
// the charger: 1 plugged in, 0 on battery, -1 unknown. A PC without a battery never changes
static int charger() {
#ifdef STREK_TEST
    if (auto e = _wgetenv(L"STREK_STROM")) { FILE* f = _wfopen(e, L"r"); int c = f ? fgetc(f) : 0; if (f) fclose(f); return c == '1' ? 1 : c == '0' ? 0 : -1; }
#endif
    SYSTEM_POWER_STATUS s; return GetSystemPowerStatus(&s) && s.ACLineStatus < 2 ? s.ACLineStatus : -1;
}
static int hadPower = -1; static ULONGLONG lastShock;
static void powerChanged() {                    // also comes when the battery level changes; a loose plug must not hit him all the time
    int now = charger(); if (now < 0) return; bool in = now == 1 && hadPower == 0; hadPower = now;
    if (!in || !shocks || paused || (lastShock && GetTickCount64() - lastShock < 30000)) return;
    if (sim.zap()) lastShock = GetTickCount64();
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == taskbarMsg && m && h == owner) { tray(NIM_ADD); return 0; }
    switch (m) {
    case M_VERSION: gotVersion((int)w, l != 0); setSync(); return 0;
    case M_FETCHED: finishUpdate((int)w, (DWORD)l); setSync(); return 0;
    case WM_CLOSE: return 0;                    // only the menu and the hotkey end him, not Alt+F4 on a window nobody sees
    case WM_TIMER: if (h == owner && w == 2) { tray(NIM_MODIFY); if (autoUpd && !checked && GetTickCount64() - born < STARTUP) checkVersion(); updateByItself(); } else if (h == owner) checkVersion(); else if (!paused) tick(); return 0;
    case WM_MEASUREITEM: if (((MEASUREITEMSTRUCT*)l)->CtlType == ODT_MENU) { newsSize((MEASUREITEMSTRUCT*)l); return TRUE; } break;
    case WM_DRAWITEM: if (((DRAWITEMSTRUCT*)l)->CtlType == ODT_MENU) { newsDraw((DRAWITEMSTRUCT*)l); return TRUE; } break;
    case M_TRAY: if (LOWORD(l) == WM_RBUTTONUP || LOWORD(l) == WM_LBUTTONUP) menu(); return 0;
    case WM_COMMAND: command(LOWORD(w)); setSync(); return 0;
    case WM_HOTKEY: if (w == HK_ACT) command(C_ANY); else if (w == HK_PAUSE) command(C_PAUSE); else { bye = L"avsluttet med hurtigtasten"; DestroyWindow(h); } return 0;
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_DESTROY: if (h == hwnd) { note(bye); if (bub) DestroyWindow(bub); if (dlg) DestroyWindow(dlg); if (setw) DestroyWindow(setw); quitting = true; KillTimer(h, 1); EndMenu(); tray(NIM_DELETE); PostQuitMessage(0); } return 0;
    case WM_POWERBROADCAST: if (h == owner && w == PBT_APMPOWERSTATUSCHANGE) powerChanged(); return TRUE;
    case WM_ENDSESSION: if (w && h == owner) { note(L"Windows avslutter"); tray(NIM_DELETE); } return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, LPWSTR, int) {
    hi = h; mutex = CreateMutexW(0, FALSE, MUTEX);
    if (GetLastError() == ERROR_ALREADY_EXISTS) { load(); MessageBoxW(0, tr(L"Strekmann kjører allerede. Du finner ikonet ved klokka, kanskje bak den lille pilen (^)."), L"Strekmann", MB_ICONINFORMATION); return 0; }
    GdiplusStartupInput gi; ULONG_PTR gt; GdiplusStartup(&gt, &gi, 0);
    SetUnhandledExceptionFilter(crashed); load(); note(L"startet"); loadTexts(); if (autoOn()) setAuto(true);           // follows along if the file has been moved
    icon = (HICON)LoadImageW(h, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    taskbarMsg = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = h; c.lpszClassName = L"StrekmannVindu"; c.hCursor = LoadCursor(0, IDC_ARROW); c.hIcon = icon; RegisterClassW(&c);
    c.lpszClassName = L"StrekmannMeny"; RegisterClassW(&c);
    c.lpszClassName = L"StrekmannTekster"; c.lpfnWndProc = dlgProc; c.hbrBackground = GetSysColorBrush(COLOR_WINDOW); RegisterClassW(&c);
    c.lpszClassName = L"StrekmannInnstillinger"; c.lpfnWndProc = setProc; RegisterClassW(&c); INITCOMMONCONTROLSEX ic{sizeof ic, ICC_TAB_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES}; InitCommonControlsEx(&ic);
    owner = CreateWindowExW(0, L"StrekmannMeny", L"Strekmann", WS_POPUP, 0, 0, 0, 0, 0, 0, h, 0);
    hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"StrekmannVindu", L"Strekmann", WS_POPUP, 0, 0, 10, 10, 0, 0, h, 0);
    bub = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"StrekmannMeny", L"", WS_POPUP, 0, 0, 10, 10, 0, 0, h, 0);
    QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&prevT);
    scan(); RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    sim.H = size_; sim.x = wa.left + (wa.right - wa.left) * sim.rnd(.2, .8); sim.y = wa.top + 10; sim.fall("start"); goOn();
    tray(NIM_ADD); setKey(); if (firstTime) welcome(); draw(); ShowWindow(hwnd, SW_SHOWNOACTIVATE); SetTimer(hwnd, 1, 15, 0);
    UINT look = 60 * 1000;
#ifdef STREK_TEST
    if (_wgetenv(L"STREK_SENT")) { STARTUP = 0; look = 2000; }           // as if he had been running for a long time
#endif
    hadPower = charger(); born = GetTickCount64(); checkVersion(); SetTimer(owner, 1, 3600 * 1000, 0); SetTimer(owner, 2, look, 0);
    if (HANDLE a = OpenEventW(EVENT_MODIFY_STATE, FALSE, ALIVE)) { SetEvent(a); CloseHandle(a); }          // the old one waits for this after an update
    MSG m; while (!quitting && GetMessageW(&m, 0, 0, 0) > 0) { if ((dlg && IsDialogMessageW(dlg, &m)) || (setw && IsDialogMessageW(setw, &m))) continue; TranslateMessage(&m); DispatchMessageW(&m); }
    GdiplusShutdown(gt); return 0;
}
