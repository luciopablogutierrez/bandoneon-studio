/* The macOS side of Bandoneón Studio's native code, for Blood through ffi. The synth, the
 * recorded sound, the click and the engraver are in bando_core.h; this file adds
 *   - the sound device (an AudioQueue, mono 16-bit at 44.1 kHz);
 *   - a microsecond clock and today's date;
 *   - the Open file dialog (the system's own, through osascript);
 *   - the microphone (an input AudioQueue), so a practice exercise can listen to the instrument.
 * Files shipped with the app are looked up next to the program and in the bundle's
 * Contents/Resources and Contents/Frameworks folders. */
#include <pthread.h>
#include <dlfcn.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreMIDI/CoreMIDI.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
#define BANDO_LOCK() pthread_mutex_lock(&lock)
#define BANDO_UNLOCK() pthread_mutex_unlock(&lock)
#define BANDO_ENGINE_LIB "libbandoscore.dylib"
#include "bando_core.h"

#define CHUNKS 4           /* about 40 ms of latency */

static AudioQueueRef out_q = NULL;
static int out_failed = 0;

static AudioStreamBasicDescription pcm16(void) {
    AudioStreamBasicDescription f;
    memset(&f, 0, sizeof f);
    f.mSampleRate = RATE;
    f.mFormatID = kAudioFormatLinearPCM;
    f.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked;
    f.mBytesPerPacket = 2;
    f.mFramesPerPacket = 1;
    f.mBytesPerFrame = 2;
    f.mChannelsPerFrame = 1;
    f.mBitsPerChannel = 16;
    return f;
}

/* The queue hands back each played buffer: fill it again and put it back. */
static void out_cb(void *user, AudioQueueRef q, AudioQueueBufferRef b) {
    (void)user;
    mix_chunk((int16_t *)b->mAudioData);
    b->mAudioDataByteSize = CHUNK * sizeof(int16_t);
    AudioQueueEnqueueBuffer(q, b, 0, NULL);
}

static int open_out(void) {
    if (ready) return 0;
    if (out_failed) return -1;  /* tried before and failed: no device */
    core_init();
    AudioStreamBasicDescription f = pcm16();
    if (AudioQueueNewOutput(&f, out_cb, NULL, NULL, NULL, 0, &out_q) != noErr) { out_q = NULL; out_failed = 1; return -1; }
    for (int k = 0; k < CHUNKS; k++) {
        AudioQueueBufferRef b;
        if (AudioQueueAllocateBuffer(out_q, CHUNK * sizeof(int16_t), &b) != noErr) { out_failed = 1; return -1; }
        memset(b->mAudioData, 0, CHUNK * sizeof(int16_t));
        b->mAudioDataByteSize = CHUNK * sizeof(int16_t);
        AudioQueueEnqueueBuffer(out_q, b, 0, NULL);
    }
    if (AudioQueueStart(out_q, NULL) != noErr) { out_failed = 1; return -1; }
    ready = 1;
    return 0;
}

/* The folder of the program itself, with a trailing slash. */
static int exe_dir(char *out, size_t n) {
    char raw[4096];
    uint32_t size = sizeof raw;
    if (_NSGetExecutablePath(raw, &size) != 0) return 0;
    char real[PATH_MAX];
    if (!realpath(raw, real)) return 0;
    char *slash = strrchr(real, '/');
    if (!slash) return 0;
    slash[1] = 0;
    return (size_t)snprintf(out, n, "%s", real) < n;
}

static int res_path(char *out, size_t n, const char *rel) {
    char dir[PATH_MAX];
    if (!exe_dir(dir, sizeof dir)) return 0;
    static const char *bases[] = { "", "../Resources/", "../Frameworks/" };
    for (int i = 0; i < 3; i++) {
        if ((size_t)snprintf(out, n, "%s%s%s", dir, bases[i], rel) >= n) continue;
        if (access(out, R_OK) == 0) return 1;
    }
    return 0;
}

/* libbandoscore.dylib finds libverovio.dylib beside it through its @loader_path rpath. */
static void *lib_open(const char *path) { return dlopen(path, RTLD_NOW | RTLD_LOCAL); }
static void *lib_sym(void *lib, const char *name) { return dlsym(lib, name); }

/* The app's clock in microseconds. */
int64_t bando_clock_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}

/* The system's appearance, for the automatic theme: 1 when macOS is in Dark mode
 * (AppleInterfaceStyle = Dark in the global domain), 0 otherwise. */
int32_t bando_os_dark(void) {
    CFPreferencesAppSynchronize(kCFPreferencesAnyApplication);
    CFPropertyListRef v = CFPreferencesCopyAppValue(CFSTR("AppleInterfaceStyle"), kCFPreferencesAnyApplication);
    if (!v) return 0;
    int dark = CFGetTypeID(v) == CFStringGetTypeID() &&
               CFStringCompare((CFStringRef)v, CFSTR("Dark"), kCFCompareCaseInsensitive) == kCFCompareEqualTo;
    CFRelease(v);
    return dark ? 1 : 0;
}

/* 1 when macOS asks for fewer animations (Accessibility > Display > Reduce motion). */
int32_t bando_os_reduce_motion(void) {
    CFStringRef dom = CFSTR("com.apple.universalaccess");
    CFPreferencesAppSynchronize(dom);
    Boolean valid = false;
    Boolean on = CFPreferencesGetAppBooleanValue(CFSTR("reduceMotion"), dom, &valid);
    return valid && on ? 1 : 0;
}

/* Today as days since 1970, by the local clock: the practice log counts days with it. */
int32_t bando_today(void) {
    time_t now = time(NULL);
    struct tm lt;
    localtime_r(&now, &lt);
    return (int32_t)((now + lt.tm_gmtoff) / 86400);
}

/* The Open dialog for a MusicXML score. Writes the chosen path as UTF-8 into out and returns
 * its length in bytes, or 0 if the person cancelled. */
int bando_open_dialog(uint8_t *out, size_t n) {
    FILE *p = popen("/usr/bin/osascript -e 'POSIX path of (choose file with prompt \"Abrir partitura\" "
                    "of type {\"musicxml\", \"xml\", \"mxl\"})' 2>/dev/null", "r");
    if (!p) return 0;
    char buf[4096];
    size_t len = fread(buf, 1, sizeof buf - 1, p);
    pclose(p);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) len--;
    if (len == 0 || len > n) return 0;
    memcpy(out, buf, len);
    return (int)len;
}

/* Dropping files on the window is a Windows-only extra for now. */
int bando_take_drop(uint8_t *out, size_t n) {
    (void)out;
    (void)n;
    return 0;
}

/* ---- Microphone -------------------------------------------------------------------------
 * An input AudioQueue at 44.1 kHz mono 16-bit into a ring of the last MIC_RING samples.
 * macOS asks the person for permission the first time (Info.plist explains why). */
#define MIC_RING 16384
#define MIC_CHUNKS 8

static AudioQueueRef mic_q = NULL;
static int16_t mic_ring[MIC_RING];
static size_t mic_total = 0;
static volatile int mic_running = 0;
static pthread_mutex_t mic_lock = PTHREAD_MUTEX_INITIALIZER;
static int mic_peak = 0;

static void mic_cb(void *user, AudioQueueRef q, AudioQueueBufferRef b, const AudioTimeStamp *t,
                   UInt32 packets, const AudioStreamPacketDescription *desc) {
    (void)user; (void)t; (void)packets; (void)desc;
    size_t n = b->mAudioDataByteSize / sizeof(int16_t);
    const int16_t *x = (const int16_t *)b->mAudioData;
    pthread_mutex_lock(&mic_lock);
    int peak = 0;
    for (size_t i = 0; i < n; i++) {
        int a = x[i] < 0 ? -x[i] : x[i];
        if (a > peak) peak = a;
        mic_ring[(mic_total + i) % MIC_RING] = x[i];
    }
    mic_peak = peak * 1000 / 32768;
    mic_total += n;
    pthread_mutex_unlock(&mic_lock);
    if (mic_running) AudioQueueEnqueueBuffer(q, b, 0, NULL);
}

/* Opens the default microphone. 0 on success, -1 without a device. */
int bando_mic_start(void) {
    if (mic_running) return 0;
    AudioStreamBasicDescription f = pcm16();
    if (AudioQueueNewInput(&f, mic_cb, NULL, NULL, NULL, 0, &mic_q) != noErr) { mic_q = NULL; return -1; }
    pthread_mutex_lock(&mic_lock);
    memset(mic_ring, 0, sizeof mic_ring);
    mic_total = 0;
    mic_peak = 0;
    pthread_mutex_unlock(&mic_lock);
    for (int k = 0; k < MIC_CHUNKS; k++) {
        AudioQueueBufferRef b;
        if (AudioQueueAllocateBuffer(mic_q, CHUNK * sizeof(int16_t), &b) != noErr) break;
        AudioQueueEnqueueBuffer(mic_q, b, 0, NULL);
    }
    mic_running = 1;
    if (AudioQueueStart(mic_q, NULL) != noErr) {
        mic_running = 0;
        AudioQueueDispose(mic_q, true);
        mic_q = NULL;
        return -1;
    }
    return 0;
}

int bando_mic_stop(void) {
    if (!mic_running) return 0;
    mic_running = 0;
    AudioQueueStop(mic_q, true);
    AudioQueueDispose(mic_q, true);
    mic_q = NULL;
    return 0;
}

/* Copies the newest n samples (oldest first) into out; -1 with the microphone off. */
int bando_mic_read(int16_t *out, size_t n) {
    if (!mic_running) return -1;
    if (n > MIC_RING) n = MIC_RING;
    pthread_mutex_lock(&mic_lock);
    size_t total = mic_total;
    for (size_t i = 0; i < n; i++) out[i] = total + i >= n ? mic_ring[(total + i - n) % MIC_RING] : 0;
    pthread_mutex_unlock(&mic_lock);
    return total > 0x7FFFFFFF ? 0x7FFFFFFF : (int)total;
}

/* Peak input level of the last buffer, 0..1000. */
int bando_mic_level(void) {
    return mic_running ? mic_peak : 0;
}

/* ---- MIDI input ------------------------------------------------------------------------
 * CoreMIDI calls midi_read_proc on its own thread; it stores note events in a
 * single-producer ring that bando_midi_read empties. Each event is packed as
 * note | velocity << 8 | on << 16. */
#define MIDI_RING 256
static MIDIClientRef midi_client = 0;
static MIDIPortRef midi_port = 0;
static MIDIEndpointRef midi_src = 0;
static volatile int midi_head = 0, midi_tail = 0;
static uint32_t midi_buf[MIDI_RING];

static void midi_push(uint32_t ev) {
    int head = __atomic_load_n(&midi_head, __ATOMIC_RELAXED);
    int next = (head + 1) % MIDI_RING;
    if (next == __atomic_load_n(&midi_tail, __ATOMIC_ACQUIRE)) return; /* full */
    midi_buf[head] = ev;
    __atomic_store_n(&midi_head, next, __ATOMIC_RELEASE);
}

static void midi_read_proc(const MIDIPacketList *list, void *ref, void *src_ref) {
    (void)ref; (void)src_ref;
    const MIDIPacket *p = &list->packet[0];
    for (UInt32 k = 0; k < list->numPackets; k++) {
        for (UInt16 j = 0; j < p->length;) {
            uint8_t st = p->data[j] & 0xF0;
            if ((st == 0x90 || st == 0x80) && j + 2 < p->length) {
                uint8_t note = p->data[j + 1] & 0x7F, vel = p->data[j + 2] & 0x7F;
                uint32_t on = (st == 0x90 && vel > 0) ? 1 : 0;
                midi_push((uint32_t)note | ((uint32_t)vel << 8) | (on << 16));
                j += 3;
            } else {
                j++;
            }
        }
        p = MIDIPacketNext(p);
    }
}

int32_t bando_midi_count(void) {
    return (int32_t)MIDIGetNumberOfSources();
}

int bando_midi_name(int32_t i, uint8_t *out, size_t n) {
    if (n == 0 || i < 0 || (ItemCount)i >= MIDIGetNumberOfSources()) return 0;
    CFStringRef name = NULL;
    if (MIDIObjectGetStringProperty(MIDIGetSource((ItemCount)i), kMIDIPropertyDisplayName, &name) != noErr || !name) return 0;
    Boolean ok = CFStringGetCString(name, (char *)out, (CFIndex)n, kCFStringEncodingUTF8);
    CFRelease(name);
    return ok ? (int)strlen((char *)out) : 0;
}

int32_t bando_midi_close(void) {
    if (midi_port && midi_src) MIDIPortDisconnectSource(midi_port, midi_src);
    midi_src = 0;
    return 1;
}

int32_t bando_midi_open(int32_t i) {
    bando_midi_close();
    midi_head = midi_tail = 0;
    if (i < 0 || (ItemCount)i >= MIDIGetNumberOfSources()) return 0;
    if (!midi_client && MIDIClientCreate(CFSTR("Bandoneon Studio"), NULL, NULL, &midi_client) != noErr) return 0;
    if (!midi_port && MIDIInputPortCreate(midi_client, CFSTR("in"), midi_read_proc, NULL, &midi_port) != noErr) return 0;
    MIDIEndpointRef src = MIDIGetSource((ItemCount)i);
    if (!src || MIDIPortConnectSource(midi_port, src, NULL) != noErr) return 0;
    midi_src = src;
    return 1;
}

int bando_midi_read(int32_t *out, size_t n) {
    int k = 0;
    while ((size_t)k < n) {
        int tail = __atomic_load_n(&midi_tail, __ATOMIC_RELAXED);
        if (tail == __atomic_load_n(&midi_head, __ATOMIC_ACQUIRE)) break;
        out[k++] = (int32_t)midi_buf[tail];
        __atomic_store_n(&midi_tail, (tail + 1) % MIDI_RING, __ATOMIC_RELEASE);
    }
    return k;
}
