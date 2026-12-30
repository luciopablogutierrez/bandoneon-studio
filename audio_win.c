/* Sound and the few Windows services Bandoneón Studio needs, for Blood through ffi:
 *   - a reed synthesizer: each note is two reeds an octave apart (like a bandoneon voice),
 *     made of a harmonic wavetable, with a soft bellows attack and release, 16 voices;
 *   - a metronome click;
 *   - a microsecond clock;
 *   - the Open file dialog, for MusicXML scores;
 *   - the microphone (waveIn), so a practice exercise can listen to the instrument;
 *   - the window icon, and scores dropped onto the window.
 * Output is mono 16-bit at 44.1 kHz through waveOut, mixed on its own thread. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <commdlg.h>
#include <shellapi.h>

/* TinySoundFont (MIT, Bernhard Schelling) plays the recorded bandoneon SoundFont. */
#define TSF_IMPLEMENTATION
#include "vendor/tsf.h"

#define RATE 44100
#define CHUNK 441          /* 10 ms per device buffer */
#define CHUNKS 4           /* about 40 ms of latency */
#define VOICES 16
#define TABLE 2048
#define CLICK_MAX (RATE / 5)

typedef struct {
    int active;
    int midi;
    double phase, step;    /* low reed; the high reed runs at twice the step */
    double detune;         /* the high reed is tuned a hair sharp, like a real voice */
    long age, len;         /* samples played and samples to hold before releasing */
    float level, target;   /* envelope */
    float gain;
    float low;             /* one-pole low-pass state: low notes sound darker */
    float bright;
    int releasing;
    double phase2;         /* a second low reed a few cents sharp: the slow beating of real reeds */
    uint32_t rng;          /* noise for the air through the reed and the button's clack */
    float n_lp, n_hp;      /* band-pass state for that noise */
} Voice;

static Voice voices[VOICES];
static float table_low[TABLE], table_high[TABLE];
static int16_t click_buf[CLICK_MAX];
static int click_n = 0, click_pos = 0;
static float master = 0.8f;
static double a4_hz = 440.0;   /* the tuning: 440 or 442 */

static HWAVEOUT out_dev = NULL;
static HANDLE out_event = NULL;
static WAVEHDR out_hdr[CHUNKS];
static int16_t out_chunk[CHUNKS][CHUNK];
static CRITICAL_SECTION lock;
static int ready = 0;

/* The recorded sound: "Bandoneon version 2" by Jorg Bleymehl (2016, a 1930 ELA bandoneon),
 * sound\bandoneon_v2.sf2 next to the exe. When it is missing, or the user picks the synth,
 * the reed synth below plays instead. */
static tsf *sf = NULL;
static int sf_on = 1;
static long sf_off[128];   /* samples left until each key is released; -1 when not held */
static float sf_buf[CHUNK];

/* The samples were recorded about 11 cents above A = 440 (measured with YIN on all 12 of
 * them, +8 to +15 cents): pull them back to the chosen A. */
static void sf_tune(void) {
    if (sf) tsf_channel_set_tuning(sf, 0, (float)(12.0 * log2(a4_hz / 440.0)) - 0.11f);
}

static void sf_load(void) {
    char path[MAX_PATH + 32];
    DWORD n = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;
    char *slash = strrchr(path, '\\');
    if (!slash) return;
    strcpy(slash + 1, "sound\\bandoneon_v2.sf2");
    sf = tsf_load_filename(path);
    if (!sf) return;
    tsf_set_output(sf, TSF_MONO, RATE, 0.0f);
    tsf_set_max_voices(sf, 24);
    tsf_channel_set_presetindex(sf, 0, 0);
    sf_tune();
    for (int k = 0; k < 128; k++) sf_off[k] = -1;
}

static void make_tables(void) {
    /* A free reed is rich in harmonics with a gentle slope; the low reed is a little
     * rounder, the high reed thinner. Odd and even partials both sound. */
    for (int i = 0; i < TABLE; i++) {
        double t = 2.0 * 3.14159265358979 * i / TABLE;
        double a = 0, b = 0;
        for (int k = 1; k <= 14; k++) {
            double amp = 1.0 / pow((double)k, 1.15);
            if (k == 2) amp *= 0.8;
            if (k == 3) amp *= 1.1;
            a += amp * sin(k * t + 0.3 * k);
            if (k <= 8) b += amp * (k % 2 ? 1.0 : 0.6) * sin(k * t + 0.7 * k);
        }
        table_low[i] = (float)(a * 0.42);
        table_high[i] = (float)(b * 0.40);
    }
}

static float lerp_table(const float *tb, double ph) {
    double p = ph * TABLE;
    int i = (int)p;
    float f = (float)(p - i);
    int i0 = i & (TABLE - 1), i1 = (i + 1) & (TABLE - 1);
    return tb[i0] + (tb[i1] - tb[i0]) * f;
}

static void mix_chunk(int16_t *out) {
    EnterCriticalSection(&lock);
    int use_sf = sf != NULL;
    if (use_sf) {
        for (int k = 0; k < 128; k++) {
            if (sf_off[k] < 0) continue;
            sf_off[k] -= CHUNK;
            if (sf_off[k] <= 0) { tsf_channel_note_off(sf, 0, k); sf_off[k] = -1; }
        }
        tsf_render_float(sf, sf_buf, CHUNK, 0);
    }
    for (int n = 0; n < CHUNK; n++) {
        float acc = 0;
        for (int v = 0; v < VOICES; v++) {
            Voice *vo = &voices[v];
            if (!vo->active) continue;
            if (!vo->releasing && vo->age >= vo->len) { vo->releasing = 1; vo->target = 0; }
            /* Attack about 25 ms, release about 90 ms: the bellows pushing air. */
            float k = vo->releasing ? 0.00055f : (vo->level < vo->target ? 0.0011f : 0.0002f);
            vo->level += (vo->target - vo->level) * k * 2.0f;
            if (vo->releasing && vo->level < 0.0005f) { vo->active = 0; continue; }
            /* A free reed starts a little flat and settles in about 40 ms. */
            double bend = vo->age < 1800 ? 1.0 - 0.006 * (1.0 - vo->age / 1800.0) : 1.0;
            float x = lerp_table(table_low, vo->phase) + 0.55f * lerp_table(table_high, fmod(vo->phase * 2.0 * vo->detune, 1.0));
            x += 0.18f * lerp_table(table_low, vo->phase2);
            /* Louder means brighter: the reed swings wider and buzzes more. */
            float br = vo->bright * (0.55f + 0.6f * vo->level);
            vo->low += (x - vo->low) * (br > 0.9f ? 0.9f : br);
            /* Air: band-passed noise that follows the envelope, stronger as the note starts,
             * plus a short clack of the button's pad in the first 6 ms. */
            vo->rng = vo->rng * 1664525u + 1013904223u;
            float wn = (float)((int32_t)vo->rng) / 2147483648.0f;
            vo->n_lp += (wn - vo->n_lp) * 0.35f;
            vo->n_hp += (vo->n_lp - vo->n_hp) * 0.04f;
            float air = (vo->n_lp - vo->n_hp);
            float breath = 0.035f + (vo->age < 3000 ? 0.09f * (1.0f - vo->age / 3000.0f) : 0.0f);
            float clack = vo->age < 260 ? wn * 0.22f * (1.0f - vo->age / 260.0f) : 0.0f;
            acc += (vo->low * vo->level + air * breath * vo->level) * vo->gain + clack * vo->gain;
            vo->phase += vo->step * bend;
            if (vo->phase >= 1.0) vo->phase -= 1.0;
            vo->phase2 += vo->step * bend * 1.0023;
            if (vo->phase2 >= 1.0) vo->phase2 -= 1.0;
            vo->age++;
        }
        if (use_sf) acc += sf_buf[n] * 0.7f;
        acc *= master;
        /* Soft clip, so chords never crackle. */
        float y = acc / (1.0f + fabsf(acc) * 0.6f);
        int32_t s = (int32_t)(y * 26000.0f);
        if (click_pos < click_n) s += click_buf[click_pos++];
        if (s > 32767) s = 32767;
        if (s < -32768) s = -32768;
        out[n] = (int16_t)s;
    }
    LeaveCriticalSection(&lock);
}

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
    make_tables();
    sf_load();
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

/* Sounds MIDI note `midi` for `ms` milliseconds at `gain` percent. A note already sounding
 * on the same pitch is retriggered. 0 on success, -1 without an audio device. */
int bando_note(int32_t midi, int32_t ms, int32_t gain) {
    if (open_out() != 0) return -1;
    if (midi < 12 || midi > 120) return 0;
    EnterCriticalSection(&lock);
    if (sf && sf_on) {
        if (sf_off[midi] >= 0) tsf_channel_note_off(sf, 0, midi);
        float vel = (float)gain / 100.0f * 0.85f;
        tsf_channel_note_on(sf, 0, midi, vel > 1.0f ? 1.0f : vel);
        sf_off[midi] = (long)ms * RATE / 1000;
        LeaveCriticalSection(&lock);
        return 0;
    }
    int pick = -1;
    for (int v = 0; v < VOICES; v++) if (voices[v].active && voices[v].midi == midi) { pick = v; break; }
    if (pick < 0) for (int v = 0; v < VOICES; v++) if (!voices[v].active) { pick = v; break; }
    if (pick < 0) {
        long oldest = -1;
        for (int v = 0; v < VOICES; v++) if (voices[v].age > oldest) { oldest = voices[v].age; pick = v; }
    }
    Voice *vo = &voices[pick];
    double hz = a4_hz * pow(2.0, (midi - 69) / 12.0);
    if (!vo->active || vo->midi != midi) { vo->phase = 0; vo->phase2 = 0.37; vo->level = 0; vo->low = 0; vo->n_lp = 0; vo->n_hp = 0; }
    vo->rng = 2463534242u ^ (uint32_t)(midi * 2654435761u);
    vo->active = 1;
    vo->midi = midi;
    vo->step = hz / RATE;
    vo->detune = 1.0012;
    vo->age = 0;
    vo->len = (long)ms * RATE / 1000;
    vo->target = 1.0f;
    vo->releasing = 0;
    vo->gain = (float)gain / 100.0f * 0.32f;
    /* Darker low notes, brighter high ones. */
    float b = 0.06f + (float)(midi - 30) * 0.006f;
    vo->bright = b < 0.05f ? 0.05f : (b > 0.5f ? 0.5f : b);
    LeaveCriticalSection(&lock);
    return 0;
}

/* Releases every note and silences the click. */
int bando_stop(void) {
    if (!ready) return 0;
    EnterCriticalSection(&lock);
    for (int v = 0; v < VOICES; v++) if (voices[v].active) { voices[v].releasing = 1; voices[v].target = 0; }
    if (sf) { tsf_channel_note_off_all(sf, 0); for (int k = 0; k < 128; k++) sf_off[k] = -1; }
    click_n = 0;
    click_pos = 0;
    LeaveCriticalSection(&lock);
    return 0;
}

/* A short wooden tick; `accent` (1) marks the first beat of the bar. */
int bando_click(int32_t accent) {
    if (open_out() != 0) return -1;
    EnterCriticalSection(&lock);
    int n = RATE / 30;
    /* 2: the bellows turns here, a higher and brighter click. */
    double hz = accent == 2 ? 2600.0 : (accent ? 1800.0 : 1250.0);
    for (int i = 0; i < n; i++) {
        double t = (double)i / RATE;
        double env = exp(-t * 90.0);
        click_buf[i] = (int16_t)(sin(2 * 3.14159265358979 * hz * t) * env * (accent == 2 ? 11000 : (accent ? 9000 : 6500)));
    }
    click_n = n;
    click_pos = 0;
    LeaveCriticalSection(&lock);
    return 0;
}

/* The pitch of A4 in tenths of a hertz (4400 or 4420). */
int bando_tuning(int32_t hz10) {
    if (hz10 < 4000 || hz10 > 4600) return -1;
    a4_hz = hz10 / 10.0;
    if (ready) { EnterCriticalSection(&lock); sf_tune(); LeaveCriticalSection(&lock); }
    return 0;
}

/* 1: the recorded bandoneon, 0: the reed synth. Returns 1 when the recording is available. */
int32_t bando_sound(int32_t recorded) {
    if (open_out() != 0) return 0;
    EnterCriticalSection(&lock);
    if (sf && !recorded) { tsf_channel_note_off_all(sf, 0); for (int k = 0; k < 128; k++) sf_off[k] = -1; }
    sf_on = recorded != 0;
    LeaveCriticalSection(&lock);
    return sf != NULL;
}

/* Master volume in percent (0..100). */
int bando_volume(int32_t pct) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    master = (float)pct / 100.0f;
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

/* ---- Score engraving ----------------------------------------------------------------------
 * Verovio (LGPL-3.0) engraves the score and lunasvg (MIT) turns it into pixels, both inside
 * bandoscore.dll and verovio.dll next to the exe (see score_engine/). They are loaded on first
 * use, so the app still runs, with its own simple staff, when they are missing. */

typedef int (*bs_open_t)(const char *, const char *);
typedef int (*bs_load_t)(const unsigned char *, int, int, const char *);
typedef int (*bs_int_t)(int);
typedef int (*bs_render_t)(int, int);
typedef int (*bs_pixels_t)(uint8_t *, int);
typedef int (*bs_boxes_t)(float *, int);

static int eng_state = 0; /* 0 not tried, 1 ready, -1 unavailable */
static bs_load_t eng_load;
static bs_int_t eng_first;
static bs_render_t eng_render;
static bs_pixels_t eng_pixels;
static bs_boxes_t eng_boxes;

static int eng_ready(void) {
    if (eng_state != 0) return eng_state == 1;
    eng_state = -1;
    char dir[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return 0;
    char *slash = strrchr(dir, '\\');
    if (!slash) return 0;
    slash[1] = 0;
    char dll[MAX_PATH + 32], data[MAX_PATH + 32], font[MAX_PATH + 32];
    snprintf(dll, sizeof dll, "%sbandoscore.dll", dir);
    snprintf(data, sizeof data, "%sscore\\data", dir);
    snprintf(font, sizeof font, "%sscore\\Leipzig.ttf", dir);
    /* verovio.dll sits beside bandoscore.dll: search that folder for its dependencies. */
    HMODULE m = LoadLibraryExA(dll, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!m) return 0;
    bs_open_t open = (bs_open_t)GetProcAddress(m, "bs_open");
    eng_load = (bs_load_t)GetProcAddress(m, "bs_load");
    eng_first = (bs_int_t)GetProcAddress(m, "bs_page_first");
    eng_render = (bs_render_t)GetProcAddress(m, "bs_render");
    eng_pixels = (bs_pixels_t)GetProcAddress(m, "bs_pixels");
    eng_boxes = (bs_boxes_t)GetProcAddress(m, "bs_boxes");
    if (!open || !eng_load || !eng_first || !eng_render || !eng_pixels || !eng_boxes) return 0;
    if (!open(data, font)) return 0;
    eng_state = 1;
    return 1;
}

/* Lays out a score (MusicXML text or .mxl bytes) in pages. Returns the page count, 0 if not. */
int32_t bando_eng_load(const uint8_t *d, size_t n, int32_t zip) {
    if (!eng_ready() || n == 0 || n > 0x7fffffff) return 0;
    static const char *opts =
        "{\"pageWidth\":2100,\"pageHeight\":1000,\"adjustPageHeight\":true,\"scale\":40,"
        "\"header\":\"none\",\"footer\":\"none\",\"breaks\":\"auto\","
        "\"pageMarginTop\":60,\"pageMarginBottom\":40,\"pageMarginLeft\":60,\"pageMarginRight\":60}";
    return eng_load(d, (int)n, zip, opts);
}

/* The first measure (document order) on page `page`; page count + 1 gives the total. */
int32_t bando_eng_first(int32_t page) { return eng_state == 1 ? eng_first(page) : -1; }

/* Renders a page `width` pixels wide; returns its height (0 on failure). */
int32_t bando_eng_render(int32_t page, int32_t width) { return eng_state == 1 ? eng_render(page, width) : 0; }

int32_t bando_eng_pixels(uint8_t *out, size_t n) {
    return eng_state == 1 && n <= 0x7fffffff ? eng_pixels(out, (int)n) : 0;
}

int32_t bando_eng_boxes(float *out, size_t n) {
    return eng_state == 1 && n <= 0x7fffffff ? eng_boxes(out, (int)n) : 0;
}
