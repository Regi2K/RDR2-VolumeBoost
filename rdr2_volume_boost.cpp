// RDR2 volume boost (ASI plugin). Story Mode only. Untested.
// Build (x64 Native Tools Command Prompt for VS):
//   cl /LD /O2 /MT /EHsc rdr2_volume_boost.cpp ole32.lib /Fe:VolumeBoost.asi
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <mmreg.h>
#include <ksmedia.h>
#include <cmath>
#include <map>
#include <mutex>

static const float GAIN = 0.0f;   // 2.0 = 200%

struct Stream { DWORD channels = 0; BYTE* buffer = nullptr; };
static std::mutex lock_;
static std::map<IAudioClient*, DWORD> clients;       // float streams only
static std::map<IAudioRenderClient*, Stream> streams;

typedef HRESULT (STDMETHODCALLTYPE *InitFn)(IAudioClient*, AUDCLNT_SHAREMODE, DWORD,
    REFERENCE_TIME, REFERENCE_TIME, const WAVEFORMATEX*, LPCGUID);
typedef HRESULT (STDMETHODCALLTYPE *ServiceFn)(IAudioClient*, REFIID, void**);
typedef HRESULT (STDMETHODCALLTYPE *GetBufFn)(IAudioRenderClient*, UINT32, BYTE**);
typedef HRESULT (STDMETHODCALLTYPE *RelBufFn)(IAudioRenderClient*, UINT32, DWORD);
static InitFn oInit; static ServiceFn oService; static GetBufFn oGet; static RelBufFn oRel;

static bool IsFloat(const WAVEFORMATEX* f) {
    if (f->wBitsPerSample != 32) return false;
    if (f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) return true;
    return f->wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
        IsEqualGUID(((const WAVEFORMATEXTENSIBLE*)f)->SubFormat, KSDATAFORMAT_SUBTYPE_IEEE_FLOAT);
}

// Soft limiter: untouched up to 0.8, then eases toward 1.0 instead of hard clipping
static inline float Limit(float x) {
    float a = std::fabs(x);
    if (a <= 0.8f) return x;
    float y = 0.8f + 0.2f * std::tanh((a - 0.8f) / 0.2f);
    return x < 0 ? -y : y;
}

static HRESULT STDMETHODCALLTYPE hInit(IAudioClient* c, AUDCLNT_SHAREMODE m, DWORD flags,
        REFERENCE_TIME d, REFERENCE_TIME p, const WAVEFORMATEX* f, LPCGUID s) {
    HRESULT hr = oInit(c, m, flags, d, p, f, s);
    if (SUCCEEDED(hr)) {
        std::lock_guard<std::mutex> g(lock_);
        if (IsFloat(f)) clients[c] = f->nChannels; else clients.erase(c);
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE hService(IAudioClient* c, REFIID id, void** out) {
    HRESULT hr = oService(c, id, out);
    if (SUCCEEDED(hr) && IsEqualGUID(id, __uuidof(IAudioRenderClient))) {
        std::lock_guard<std::mutex> g(lock_);
        auto r = (IAudioRenderClient*)*out;
        auto it = clients.find(c);
        if (it != clients.end()) streams[r] = Stream{ it->second, nullptr };
        else streams.erase(r);
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE hGet(IAudioRenderClient* r, UINT32 frames, BYTE** data) {
    HRESULT hr = oGet(r, frames, data);
    if (SUCCEEDED(hr)) {
        std::lock_guard<std::mutex> g(lock_);
        auto it = streams.find(r);
        if (it != streams.end()) it->second.buffer = *data;
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE hRel(IAudioRenderClient* r, UINT32 frames, DWORD flags) {
    if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT)) {
        std::lock_guard<std::mutex> g(lock_);
        auto it = streams.find(r);
        if (it != streams.end() && it->second.buffer) {
            float* s = (float*)it->second.buffer;
            size_t n = (size_t)frames * it->second.channels;
            for (size_t i = 0; i < n; i++) s[i] = Limit(s[i] * GAIN);
            it->second.buffer = nullptr;
        }
    }
    return oRel(r, frames, flags);
}

template <class T> static void Patch(void* obj, int slot, void* hook, T& original) {
    void** vt = *(void***)obj;
    DWORD old;
    if (!VirtualProtect(&vt[slot], sizeof(void*), PAGE_EXECUTE_READWRITE, &old)) return;
    original = (T)vt[slot];
    InterlockedExchangePointer(&vt[slot], hook);
    VirtualProtect(&vt[slot], sizeof(void*), old, &old);
}

// Create a temporary audio stream to locate the WASAPI functions, then hook them
static DWORD WINAPI Setup(LPVOID) {
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 0;
    IMMDeviceEnumerator* e = nullptr; IMMDevice* dev = nullptr;
    IAudioClient* c = nullptr; IAudioRenderClient* r = nullptr; WAVEFORMATEX* f = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
            __uuidof(IMMDeviceEnumerator), (void**)&e)) &&
        SUCCEEDED(e->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) &&
        SUCCEEDED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&c)) &&
        SUCCEEDED(c->GetMixFormat(&f)) &&
        SUCCEEDED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, f, nullptr)) &&
        SUCCEEDED(c->GetService(__uuidof(IAudioRenderClient), (void**)&r))) {
        Patch(r, 3, (void*)hGet, oGet);
        Patch(r, 4, (void*)hRel, oRel);
        Patch(c, 14, (void*)hService, oService);
        Patch(c, 3, (void*)hInit, oInit);
    }
    if (r) r->Release();
    if (c) c->Release();
    if (f) CoTaskMemFree(f);
    if (dev) dev->Release();
    if (e) e->Release();
    return 0;   // COM stays initialized so the audio DLL remains loaded
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        HANDLE t = CreateThread(nullptr, 0, Setup, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
