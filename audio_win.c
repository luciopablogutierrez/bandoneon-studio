/* The Windows side of Bandoneón Studio's native code, for Blood through ffi. The synth, the
 * recorded sound, the click and the engraver are in bando_core.h; this file adds
 *   - the sound device (waveOut, mono 16-bit at 44.1 kHz, mixed on its own thread);
 *   - a microsecond clock and today's date;
 *   - the Open file dialog, for MusicXML scores;
 *   - the microphone (waveIn), so a practice exercise can listen to the instrument;
 *   - the window icon, and scores dropped onto the window. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <commdlg.h>
#include <shellapi.h>

static CRITICAL_SECTION lock;
#define BANDO_LOCK() EnterCriticalSection(&lock)
#define BANDO_UNLOCK() LeaveCriticalSection(&lock)
#define BANDO_ENGINE_LIB "bandoscore.dll"
#include "bando_core.h"

#define CHUNKS 4           /* about 40 ms of latency */

static HWAVEOUT out_dev = NULL;
static HANDLE out_event = NULL;
static WAVEHDR out_hdr[CHUNKS];
static int16_t out_chunk[CHUNKS][CHUNK];

/* Files shipped with the app sit next to the exe; rel uses '/'. */
static int res_path(char *out, size_t n, const char *rel) {
    char dir[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, dir, MAX_PATH);
    if (k == 0 || k >= MAX_PATH) return 0;
    char *slash = strrchr(dir, '\\');
    if (!slash) return 0;
    slash[1] = 0;
    if ((size_t)snprintf(out, n, "%s%s", dir, rel) >= n) return 0;
    for (char *c = out; *c; c++) if (*c == '/') *c = '\\';
    return GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES;
}

/* The engraver's verovio.dll sits beside bandoscore.dll: search that folder for its dependencies. */
static void *lib_open(const char *path) { return (void *)LoadLibraryExA(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH); }
static void *lib_sym(void *lib, const char *name) { return (void *)GetProcAddress((HMODULE)lib, name); }

static DWORD WINAPI pump(LPVOID unused) {
    (void)unused;
    for (;;) {
        WaitForSingleObject(out_event, 50);
        for (int k = 0; k < CHUNKS; k++) {
            if (out_hdr[k].dwFlags & WHDR_DONE) {
                mix_chunk(out_chunk[k]);
                out_hdr[k].dwFlags &= ~WHDR_DONE;
                waveOutWrite(out_dev, &out_hdr[k], sizeof out_hdr[k]);
            }
        }
    }
    return 0;
}

static int open_out(void) {
    if (ready) return 0;
    InitializeCriticalSection(&lock);
    core_init();
    out_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (out_event == NULL) return -1;
    WAVEFORMATEX fmt;
    memset(&fmt, 0, sizeof fmt);
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 1;
    fmt.nSamplesPerSec = RATE;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 2;
    fmt.nAvgBytesPerSec = RATE * 2;
    if (waveOutOpen(&out_dev, WAVE_MAPPER, &fmt, (DWORD_PTR)out_event, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        out_dev = NULL;
        return -1;
    }
    for (int k = 0; k < CHUNKS; k++) {
        memset(&out_hdr[k], 0, sizeof out_hdr[k]);
        memset(out_chunk[k], 0, sizeof out_chunk[k]);
        out_hdr[k].lpData = (LPSTR)out_chunk[k];
        out_hdr[k].dwBufferLength = CHUNK * sizeof(int16_t);
        waveOutPrepareHeader(out_dev, &out_hdr[k], sizeof out_hdr[k]);
        waveOutWrite(out_dev, &out_hdr[k], sizeof out_hdr[k]);
    }
    HANDLE th = CreateThread(NULL, 0, pump, NULL, 0, NULL);
    if (th == NULL) return -1;
    SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    CloseHandle(th);
    ready = 1;
    return 0;
}

static int64_t now_us(void) {
    static LARGE_INTEGER freq = {0};
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (int64_t)(c.QuadPart / freq.QuadPart) * 1000000 + (int64_t)(c.QuadPart % freq.QuadPart) * 1000000 / freq.QuadPart;
}

/* The app's clock in microseconds. */
int64_t bando_clock_us(void) {
    return now_us();
}

/* The Open dialog for a MusicXML score. Writes the chosen path as UTF-8 into out and returns
 * its length in bytes, or 0 if the person cancelled. */
/* The system's appearance, for the automatic theme: 1 when Windows shows apps in dark mode
 * (HKCU ...\Themes\Personalize, AppsUseLightTheme = 0), 0 otherwise or when the value is missing. */
int32_t bando_os_dark(void) {
    DWORD light = 1, size = sizeof light;
    if (RegGetValueA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     "AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &size) != ERROR_SUCCESS) return 0;
    return light == 0 ? 1 : 0;
}

#ifndef SPI_GETCLIENTAREAANIMATION
#define SPI_GETCLIENTAREAANIMATION 0x1042
#endif
/* 1 when Windows asks for fewer animations (Settings > Accessibility > Visual effects >
 * Animation effects off), 0 otherwise. */
int32_t bando_os_reduce_motion(void) {
    BOOL on = TRUE;
    if (!SystemParametersInfoA(SPI_GETCLIENTAREAANIMATION, 0, &on, 0)) return 0;
    return on ? 0 : 1;
}

/* Today as days since 1970, by the local clock: the practice log counts days with it. */
int32_t bando_today(void) {
    SYSTEMTIME st;
    FILETIME ft;
    ULARGE_INTEGER u;
    GetLocalTime(&st);
    SystemTimeToFileTime(&st, &ft);
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;
    return (int32_t)((u.QuadPart / 10000000ULL - 11644473600ULL) / 86400ULL);
}

int bando_open_dialog(uint8_t *out, size_t n) {
    wchar_t file[1024];
    file[0] = 0;
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFilter = L"Partituras MusicXML (*.musicxml, *.xml)\0*.musicxml;*.xml\0Todos los archivos\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = 1024;
    ofn.lpstrTitle = L"Abrir partitura";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return 0;
    char tmp[4096];
    int len = WideCharToMultiByte(CP_UTF8, 0, file, -1, tmp, (int)sizeof tmp, NULL, NULL);
    if (len <= 1 || (size_t)(len - 1) > n) return 0;
    memcpy(out, tmp, (size_t)(len - 1));
    return len - 1;
}

/* ---- Microphone -------------------------------------------------------------------------
 * waveIn at 44.1 kHz mono 16-bit into a ring of the last MIC_RING samples. */
#define MIC_RING 16384
#define MIC_CHUNKS 8

static HWAVEIN mic_in = NULL;
static HANDLE mic_event = NULL;
static WAVEHDR mic_hdr[MIC_CHUNKS];
static int16_t mic_chunk[MIC_CHUNKS][CHUNK];
static int16_t mic_ring[MIC_RING];
static size_t mic_total = 0;
static volatile LONG mic_running = 0;
static CRITICAL_SECTION mic_lock;
static int mic_lock_ready = 0;
static int mic_peak = 0;

static DWORD WINAPI mic_pump(LPVOID unused) {
    (void)unused;
    while (mic_running) {
        WaitForSingleObject(mic_event, 50);
        for (int k = 0; k < MIC_CHUNKS && mic_running; k++) {
            if (mic_hdr[k].dwFlags & WHDR_DONE) {
                size_t n = mic_hdr[k].dwBytesRecorded / sizeof(int16_t);
                EnterCriticalSection(&mic_lock);
                int peak = 0;
                for (size_t i = 0; i < n; i++) {
                    int16_t x = mic_chunk[k][i];
                    int a = x < 0 ? -x : x;
                    if (a > peak) peak = a;
                    mic_ring[(mic_total + i) % MIC_RING] = x;
                }
                mic_peak = peak * 1000 / 32768;
                mic_total += n;
                LeaveCriticalSection(&mic_lock);
                mic_hdr[k].dwFlags &= ~WHDR_DONE;
                waveInAddBuffer(mic_in, &mic_hdr[k], sizeof mic_hdr[k]);
            }
        }
    }
    return 0;
}

/* Opens the default microphone. 0 on success, -1 without a device. */
int bando_mic_start(void) {
    if (mic_running) return 0;
    if (!mic_lock_ready) {
        InitializeCriticalSection(&mic_lock);
        mic_lock_ready = 1;
    }
    if (mic_event == NULL) mic_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (mic_event == NULL) return -1;
    WAVEFORMATEX fmt;
    memset(&fmt, 0, sizeof fmt);
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 1;
    fmt.nSamplesPerSec = RATE;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 2;
    fmt.nAvgBytesPerSec = RATE * 2;
    if (waveInOpen(&mic_in, WAVE_MAPPER, &fmt, (DWORD_PTR)mic_event, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        mic_in = NULL;
        return -1;
    }
    EnterCriticalSection(&mic_lock);
    memset(mic_ring, 0, sizeof mic_ring);
    mic_total = 0;
    mic_peak = 0;
    LeaveCriticalSection(&mic_lock);
    for (int k = 0; k < MIC_CHUNKS; k++) {
        memset(&mic_hdr[k], 0, sizeof mic_hdr[k]);
        mic_hdr[k].lpData = (LPSTR)mic_chunk[k];
        mic_hdr[k].dwBufferLength = CHUNK * sizeof(int16_t);
        waveInPrepareHeader(mic_in, &mic_hdr[k], sizeof mic_hdr[k]);
        waveInAddBuffer(mic_in, &mic_hdr[k], sizeof mic_hdr[k]);
    }
    mic_running = 1;
    HANDLE th = CreateThread(NULL, 0, mic_pump, NULL, 0, NULL);
    if (th == NULL) {
        mic_running = 0;
        waveInClose(mic_in);
        mic_in = NULL;
        return -1;
    }
    CloseHandle(th);
    waveInStart(mic_in);
    return 0;
}

int bando_mic_stop(void) {
    if (!mic_running) return 0;
    mic_running = 0;
    SetEvent(mic_event);
    Sleep(60);
    waveInReset(mic_in);
    for (int k = 0; k < MIC_CHUNKS; k++) waveInUnprepareHeader(mic_in, &mic_hdr[k], sizeof mic_hdr[k]);
    waveInClose(mic_in);
    mic_in = NULL;
    return 0;
}

/* Copies the newest n samples (oldest first) into out; -1 with the microphone off. */
int bando_mic_read(int16_t *out, size_t n) {
    if (!mic_running) return -1;
    if (n > MIC_RING) n = MIC_RING;
    EnterCriticalSection(&mic_lock);
    size_t total = mic_total;
    for (size_t i = 0; i < n; i++) out[i] = total + i >= n ? mic_ring[(total + i - n) % MIC_RING] : 0;
    LeaveCriticalSection(&mic_lock);
    return total > 0x7FFFFFFF ? 0x7FFFFFFF : (int)total;
}

/* Peak input level of the last buffer, 0..1000. */
int bando_mic_level(void) {
    return mic_running ? mic_peak : 0;
}

/* ---- Window icon ------------------------------------------------------------------------
 * pkg/ui opens the window with the stock icon; this thread finds the app's window and gives
 * it the icon tools\seticon.exe put in the executable, if any. */
static BOOL CALLBACK icon_find(HWND w, LPARAM out) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid != GetCurrentProcessId() || !IsWindowVisible(w)) return TRUE;
    /* Started from a terminal, the process also owns a pseudo-console window: skip it and
     * take the app's own window, by its title. */
    wchar_t title[64];
    if (GetWindowTextW(w, title, 64) <= 0 || wcscmp(title, L"Bandone\u00f3n Studio") != 0) return TRUE;
    *(HWND *)out = w;
    return FALSE;
}

/* ---- Dropping a score on the window -----------------------------------------------------
 * The window accepts files; the first one dropped is kept as UTF-8 and the app is told with an
 * F12 key press, which it binds to "take the dropped file". */
static WNDPROC orig_proc = NULL;
static char dropped[4096];
static volatile LONG dropped_len = 0;

static LRESULT CALLBACK drop_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DROPFILES) {
        HDROP h = (HDROP)wp;
        wchar_t path[MAX_PATH * 4];
        if (DragQueryFileW(h, 0, path, (UINT)(sizeof path / sizeof path[0])) > 0) {
            int n = WideCharToMultiByte(CP_UTF8, 0, path, -1, dropped, (int)sizeof dropped, NULL, NULL);
            InterlockedExchange(&dropped_len, n > 1 ? n - 1 : 0);
            PostMessageW(w, WM_KEYDOWN, VK_F12, 0);
            PostMessageW(w, WM_KEYUP, VK_F12, (LPARAM)0xC0000001);
        }
        DragFinish(h);
        return 0;
    }
    return CallWindowProcW(orig_proc, w, msg, wp, lp);
}

/* Copies the path of the file dropped last into `out` and forgets it; its length in bytes, or
 * 0 when nothing was dropped. */
int bando_take_drop(uint8_t *out, size_t n) {
    LONG len = InterlockedExchange(&dropped_len, 0);
    if (len <= 0 || (size_t)len > n) return 0;
    memcpy(out, dropped, (size_t)len);
    return (int)len;
}

static DWORD WINAPI icon_thread(LPVOID arg) {
    (void)arg;
    for (int tries = 0; tries < 150; tries++) {
        HWND w = NULL;
        EnumWindows(icon_find, (LPARAM)&w);
        if (w) {
            HINSTANCE self = GetModuleHandleW(NULL);
            int cb = GetSystemMetrics(SM_CXICON), cs = GetSystemMetrics(SM_CXSMICON);
            HICON big = (HICON)LoadImageW(self, MAKEINTRESOURCEW(1), IMAGE_ICON, cb, cb, 0);
            HICON small = (HICON)LoadImageW(self, MAKEINTRESOURCEW(1), IMAGE_ICON, cs, cs, 0);
            if (big) SendMessageW(w, WM_SETICON, ICON_BIG, (LPARAM)big);
            if (small) SendMessageW(w, WM_SETICON, ICON_SMALL, (LPARAM)small);
            orig_proc = (WNDPROC)SetWindowLongPtrW(w, GWLP_WNDPROC, (LONG_PTR)drop_proc);
            DragAcceptFiles(w, TRUE);
            return 0;
        }
        Sleep(100);
    }
    return 0;
}

__attribute__((constructor)) static void icon_start(void) {
    HANDLE t = CreateThread(NULL, 0, icon_thread, NULL, 0, NULL);
    if (t) CloseHandle(t);
}

/* ---- MIDI input ------------------------------------------------------------------------
 * A MIDI keyboard or a MIDI bandoneon plays the buttons. winmm calls midi_cb on its own
 * thread; the callback only stores note events in a single-producer ring, and the app reads
 * them with bando_midi_read. Each event is packed as note | velocity << 8 | on << 16. */
#define MIDI_RING 256
static HMIDIIN midi_in = NULL;
static volatile LONG midi_head = 0, midi_tail = 0;
static uint32_t midi_buf[MIDI_RING];

static void CALLBACK midi_cb(HMIDIIN h, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR p2) {
    (void)h; (void)inst; (void)p2;
    if (msg != MIM_DATA) return;
    uint32_t d = (uint32_t)p1;
    uint32_t st = d & 0xF0, note = (d >> 8) & 0x7F, vel = (d >> 16) & 0x7F;
    uint32_t on;
    if (st == 0x90 && vel > 0) on = 1;
    else if (st == 0x80 || st == 0x90) on = 0;
    else return;
    LONG head = midi_head, next = (head + 1) % MIDI_RING;
    if (next == midi_tail) return; /* full: drop the event */
    midi_buf[head] = note | (vel << 8) | (on << 16);
    MemoryBarrier();
    midi_head = next;
}

/* How many MIDI inputs Windows sees. */
int32_t bando_midi_count(void) {
    return (int32_t)midiInGetNumDevs();
}

/* The name of MIDI input i as UTF-8 in out; returns its length, 0 if there is none. */
int bando_midi_name(int32_t i, uint8_t *out, size_t n) {
    MIDIINCAPSW caps;
    if (n == 0 || midiInGetDevCapsW((UINT)i, &caps, sizeof caps) != MMSYSERR_NOERROR) return 0;
    int len = WideCharToMultiByte(CP_UTF8, 0, caps.szPname, -1, (char *)out, (int)n, NULL, NULL);
    return len > 0 ? len - 1 : 0;
}

int32_t bando_midi_close(void) {
    if (midi_in) {
        midiInStop(midi_in);
        midiInReset(midi_in);
        midiInClose(midi_in);
        midi_in = NULL;
    }
    return 1;
}

/* Opens MIDI input i and starts listening; 1 when it worked. */
int32_t bando_midi_open(int32_t i) {
    bando_midi_close();
    midi_head = midi_tail = 0;
    if (midiInOpen(&midi_in, (UINT)i, (DWORD_PTR)midi_cb, 0, CALLBACK_FUNCTION) != MMSYSERR_NOERROR) {
        midi_in = NULL;
        return 0;
    }
    midiInStart(midi_in);
    return 1;
}

/* Moves the waiting note events into out; returns how many. */
int bando_midi_read(int32_t *out, size_t n) {
    int k = 0;
    while ((size_t)k < n && midi_tail != midi_head) {
        MemoryBarrier();
        out[k++] = (int32_t)midi_buf[midi_tail];
        midi_tail = (midi_tail + 1) % MIDI_RING;
    }
    return k;
}
