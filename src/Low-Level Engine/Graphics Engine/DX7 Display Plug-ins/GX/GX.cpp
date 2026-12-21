// GX core (include/gx/GX.h): the wgpu device, the command stream, pixel formats, surfaces with their CPU and GPU
// copies, the blits, presentation and the display object. The 3D device is GXDevice.cpp.
#include <atomic>
#include <stdarg.h>
#include "platform/PlatMessage.h"
#include "platform/PlatTime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <chrono>
#include <string>
#include <unordered_map>
#include <vector>

#include "GXInternal.h"
#include "lle/LowLevelEngineCore.h"

GXRecursiveLock gGXLock;

// Diagnostics: EE_GX_FRAMES=1 logs each second the frames presented: the time between presents (the median, the
// 90th and 99th percentiles, the longest), the part of it spent waiting for the swap chain's next image (vsync) and
// the rest (the game's work), and each frame that took over 1.5 times the median, with where its time went. Even
// frames at a high rate feel smooth; a few long ones among them judder
static bool FramesOn()
{
    static const bool sOn = getenv("EE_GX_FRAMES") != NULL;
    return sOn;
}

static double FrameNow()
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static void NoteFrame(double inWaited)
{
    static double sLast = 0.0, sSecond = 0.0;
    static std::vector<double> sIntervals, sWaits, sWorks;
    double theNow = FrameNow();
    if (sLast == 0.0) {
        sLast = sSecond = theNow;
        return;
    }
    double theInterval = theNow - sLast;
    sLast = theNow;
    sIntervals.push_back(theInterval);
    sWaits.push_back(inWaited);
    sWorks.push_back(theInterval - inWaited);
    if (theNow - sSecond < 1000.0)
        return;
    std::vector<double> theSorted = sIntervals;
    std::sort(theSorted.begin(), theSorted.end());
    size_t n = theSorted.size();
    double theMedian = theSorted[n / 2];
    std::vector<double> theWorks = sWorks;
    std::sort(theWorks.begin(), theWorks.end());
    std::vector<double> theWaits = sWaits;
    std::sort(theWaits.begin(), theWaits.end());
    unsigned long theLong = 0;
    for (size_t i = 0; i < n; i++)
        if (sIntervals[i] > theMedian * 1.5)
            theLong++;
    GXLog("GX frames: %u in %.0f ms; interval median %.2f p90 %.2f p99 %.2f max %.2f; work median %.2f p99 %.2f max "
          "%.2f; wait median %.2f; over 1.5x median %lu",
          (unsigned)n, theNow - sSecond, theMedian, theSorted[n * 9 / 10], theSorted[n * 99 / 100], theSorted[n - 1],
          theWorks[n / 2], theWorks[n * 99 / 100], theWorks[n - 1], theWaits[n / 2], theLong);
    for (size_t i = 0; i < n; i++)
        if (sIntervals[i] > theMedian * 1.5)
            GXLog("GX long frame: %.2f ms (work %.2f, wait %.2f), frame %u of the second", sIntervals[i], sWorks[i],
                  sWaits[i], (unsigned)i);
    sIntervals.clear();
    sWaits.clear();
    sWorks.clear();
    sSecond = theNow;
}

void GXLog(const char* inFormat, ...)
{
    char theText[1024];
    va_list theArguments;
    va_start(theArguments, inFormat);
    vsnprintf(theText, sizeof(theText) - 2, inFormat, theArguments);
    va_end(theArguments);
    strcat(theText, "\n");
    PlatDebugOutput(theText);
    if (getenv("EE_GX_LOG"))
        fputs(theText, stderr);
}

static unsigned long CountTrailingZeros(unsigned long inValue)
{
    unsigned long n = 0;
    if (!inValue)
        return 0;
    while (!(inValue & 1)) {
        inValue >>= 1;
        n++;
    }
    return n;
}

static unsigned long CountBits(unsigned long inValue)
{
    unsigned long n = 0;
    for (; inValue; inValue &= inValue - 1)
        n++;
    return n;
}

void GXFormat::Set(const GXPIXELFORMAT& inFormat)
{
    this->mIsZ = (inFormat.dwFlags & GXPF_ZBUFFER) != 0;
    this->mBits = inFormat.dwRGBBitCount;
    this->mMask[0] = inFormat.dwRBitMask;
    this->mMask[1] = inFormat.dwGBitMask;
    this->mMask[2] = inFormat.dwBBitMask;
    this->mMask[3] = (inFormat.dwFlags & GXPF_ALPHAPIXELS) ? inFormat.dwRGBAlphaBitMask : 0;
    for (int i = 0; i < 4; i++) {
        this->mShift[i] = CountTrailingZeros(this->mMask[i]);
        this->mWidth[i] = CountBits(this->mMask[i]);
    }
}

void GXFormat::ToBGRA(unsigned long inPixel, unsigned char* outBGRA) const
{
    static const int kOrder[4] = {2, 1, 0, 3};   // R, G, B, A -> byte positions in BGRA
    for (int i = 0; i < 4; i++) {
        unsigned long theWidth = this->mWidth[i];
        unsigned long theValue;
        if (theWidth == 0)
            theValue = i == 3 ? 255 : 0;
        else {
            theValue = (inPixel & this->mMask[i]) >> this->mShift[i];
            if (theWidth >= 8)
                theValue >>= theWidth - 8;
            else {
                unsigned long theMax = (1u << theWidth) - 1;
                theValue = (theValue * 255 + theMax / 2) / theMax;
            }
        }
        outBGRA[kOrder[i]] = (unsigned char)theValue;
    }
}

unsigned long GXFormat::FromBGRA(const unsigned char* inBGRA) const
{
    static const int kOrder[4] = {2, 1, 0, 3};
    unsigned long thePixel = 0;
    for (int i = 0; i < 4; i++) {
        unsigned long theWidth = this->mWidth[i];
        if (theWidth == 0)
            continue;
        unsigned long theValue = inBGRA[kOrder[i]];
        if (theWidth >= 8)
            theValue <<= theWidth - 8;
        else {
            unsigned long theMax = (1u << theWidth) - 1;
            theValue = (theValue * theMax + 127) / 255;
        }
        thePixel |= (theValue << this->mShift[i]) & this->mMask[i];
    }
    return thePixel;
}

// ---- core

// a wgpu error, also in the error log: a frame that fails as it is submitted ends the game, and the error before it
// says why
static void OnError(WGPUDevice const* inDevice, WGPUErrorType inType, WGPUStringView inMessage, void*, void*)
{
    int theLength = (int)(inMessage.length == WGPU_STRLEN ? strlen(inMessage.data) : inMessage.length);
    const char* theText = inMessage.data ? inMessage.data : "";
    GXLog("GX: wgpu error %d: %.*s", (int)inType, theLength, theText);
    ESReportMessage("GX: wgpu error %d: %.*s\n", (int)inType, theLength, theText);
}

static void OnLog(WGPULogLevel inLevel, WGPUStringView inMessage, void*)
{
    GXLog("GX: wgpu log %d: %.*s", (int)inLevel, (int)(inMessage.length == WGPU_STRLEN ? strlen(inMessage.data) :
                                                      inMessage.length), inMessage.data ? inMessage.data : "");
}

static void OnAdapter(WGPURequestAdapterStatus inStatus, WGPUAdapter inAdapter, WGPUStringView, void* inCore, void* inDone)
{
    if (inStatus == WGPURequestAdapterStatus_Success)
        static_cast<GXCore*>(inCore)->mAdapter = inAdapter;
    *static_cast<int*>(inDone) = 1;
}

static void OnDevice(WGPURequestDeviceStatus inStatus, WGPUDevice inDevice, WGPUStringView, void* inCore, void* inDone)
{
    if (inStatus == WGPURequestDeviceStatus_Success)
        static_cast<GXCore*>(inCore)->mDevice = inDevice;
    *static_cast<int*>(inDone) = 1;
}

GXCore& GXGetCore()
{
    static GXCore sCore;
    return sCore;
}

extern const char* const kGXFixedFunctionShader;   // GXDevice.cpp
static const char* const kBlitShader = R"WGSL(
struct B { dst: vec4f, src: vec4f, key: vec4f, color: vec4f, mode: vec4u, misc: vec4f };
@group(0) @binding(0) var<uniform> b: B;
@group(0) @binding(1) var t: texture_2d<f32>;
@group(0) @binding(2) var s: sampler;
struct V { @builtin(position) p: vec4f, @location(0) uv: vec2f };
@vertex fn vertex_main(@builtin(vertex_index) i: u32) -> V {
    var c = array<vec2f, 6>(vec2f(0.0, 0.0), vec2f(1.0, 0.0), vec2f(0.0, 1.0), vec2f(0.0, 1.0), vec2f(1.0, 0.0),
                            vec2f(1.0, 1.0));
    let k = c[i];
    var o: V;
    o.p = vec4f(mix(b.dst.x, b.dst.z, k.x), mix(b.dst.y, b.dst.w, k.y), b.misc.x, 1.0);
    o.uv = mix(b.src.xy, b.src.zw, k);
    return o;
}
@fragment fn fragment_main(v: V) -> @location(0) vec4f {
    let c = textureSampleLevel(t, s, v.uv, 0.0);
    if (b.mode.x == 2u) { return b.color; }
    if (b.mode.z == 1u) {
        // a keyed source that is stretched, smoothed: the four texels around the sample weighted as a linear
        // sampler weights them, the keyed ones left out, so that none of the key's colour is mixed in. Drawn where
        // the texels that are not keyed have half the weight (the nearest texel's edge, as a point sample has it)
        let d = vec2i(textureDimensions(t));
        let p = v.uv * vec2f(d) - vec2f(0.5);
        let f = fract(p);
        let i = vec2i(floor(p));
        var sum = vec4f(0.0);
        var weight = 0.0;
        for (var n = 0; n < 4; n++) {
            let o = vec2i(n & 1, n >> 1u);
            let x = textureLoad(t, clamp(i + o, vec2i(0), d - vec2i(1)), 0);
            let w = mix(1.0 - f.x, f.x, f32(o.x)) * mix(1.0 - f.y, f.y, f32(o.y));
            if (!all(abs(x.rgb - b.key.rgb) < vec3f(0.002))) {
                sum += x * w;
                weight += w;
            }
        }
        if (weight < 0.5) { discard; }
        return sum / weight;
    }
    if (b.mode.x == 1u && all(abs(c.rgb - b.key.rgb) < vec3f(0.002))) { discard; }
    if (b.mode.y == 1u) { return vec4f(c.rgb, 1.0); }   // presentation: opaque
    return c;
}
)WGSL";

static WGPUStringView View(const char* inText)
{
    WGPUStringView theView;
    theView.data = inText;
    theView.length = WGPU_STRLEN;
    return theView;
}

WGPUShaderModule GXCreateShader(const char* inSource)
{
    WGPUShaderSourceWGSL theSource = {};
    theSource.chain.sType = WGPUSType_ShaderSourceWGSL;
    theSource.code = View(inSource);
    WGPUShaderModuleDescriptor theDescriptor = {};
    theDescriptor.nextInChain = &theSource.chain;
    return wgpuDeviceCreateShaderModule(GXGetCore().mDevice, &theDescriptor);
}

static WGPUBuffer CreateBuffer(unsigned long inSize, WGPUBufferUsage inUsage)
{
    WGPUBufferDescriptor theDescriptor = {};
    theDescriptor.size = inSize;
    theDescriptor.usage = inUsage | WGPUBufferUsage_CopyDst;
    return wgpuDeviceCreateBuffer(GXGetCore().mDevice, &theDescriptor);
}

// A text of the adapter's information (wgpu gives a pointer and a length, or a C string)
static std::string InfoText(const WGPUStringView& inText)
{
    if (inText.data == NULL)
        return std::string();
    return inText.length == WGPU_STRLEN ? std::string(inText.data) : std::string(inText.data, inText.length);
}

// The adapters' list (GX.h): their names, in its order, the place of the one asked for (GXSetAdapterChoice) and of
// the one that draws
static std::vector<std::string> sAdapterNames;
static unsigned long sAdapterChoice = 0;
static unsigned long sActiveAdapter = 0;

// One adapter the system lists
struct GXAdapterEntry {
    WGPUAdapter mAdapter;
    std::string mName;
    WGPUAdapterType mType;
    uint32_t mVendorID, mDeviceID;
    bool IsSameAs(const GXAdapterEntry& inOther) const
    {
        return this->mName == inOther.mName && this->mVendorID == inOther.mVendorID && this->mDeviceID == inOther.mDeviceID;
    }
};

static GXAdapterEntry DescribeAdapter(WGPUAdapter inAdapter)
{
    GXAdapterEntry theEntry;
    WGPUAdapterInfo theInfo = {};
    wgpuAdapterGetInfo(inAdapter, &theInfo);
    theEntry.mAdapter = inAdapter;
    theEntry.mName = InfoText(theInfo.device);
    if (theEntry.mName.empty())
        theEntry.mName = InfoText(theInfo.description);
    if (theEntry.mName.empty())
        theEntry.mName = InfoText(theInfo.vendor);
    if (theEntry.mName.empty())
        theEntry.mName = "Display";
    theEntry.mType = theInfo.adapterType;
    theEntry.mVendorID = theInfo.vendorID;
    theEntry.mDeviceID = theInfo.deviceID;
    wgpuAdapterInfoFreeMembers(theInfo);
    return theEntry;
}

// A kind's place in the list: a graphics card, graphics built into the processor, one that does not say
static int AdapterRank(WGPUAdapterType inType)
{
    return inType == WGPUAdapterType_DiscreteGPU ? 0 : inType == WGPUAdapterType_IntegratedGPU ? 1 : 2;
}

// The list of the adapters that draw through the interface of the system's own choice inDefault (wgpu lists an
// adapter once for each interface it has, and the game draws through one), that one first. inDefault is the list's
// to keep or release
static std::vector<GXAdapterEntry> ListAdapters(WGPUInstance inInstance, WGPUAdapter inDefault)
{
    GXAdapterEntry theDefault = DescribeAdapter(inDefault);
    WGPUAdapterInfo theInfo = {};
    wgpuAdapterGetInfo(inDefault, &theInfo);
    WGPUInstanceEnumerateAdapterOptions theOptions = {};
    switch (theInfo.backendType) {
    case WGPUBackendType_D3D12: theOptions.backends = WGPUInstanceBackend_DX12; break;
    case WGPUBackendType_D3D11: theOptions.backends = WGPUInstanceBackend_DX11; break;
    case WGPUBackendType_Vulkan: theOptions.backends = WGPUInstanceBackend_Vulkan; break;
    case WGPUBackendType_Metal: theOptions.backends = WGPUInstanceBackend_Metal; break;
    case WGPUBackendType_OpenGL:
    case WGPUBackendType_OpenGLES: theOptions.backends = WGPUInstanceBackend_GL; break;
    default: theOptions.backends = WGPUInstanceBackend_All; break;
    }
    wgpuAdapterInfoFreeMembers(theInfo);
    std::vector<WGPUAdapter> theAdapters(wgpuInstanceEnumerateAdapters(inInstance, &theOptions, NULL));
    if (!theAdapters.empty())
        theAdapters.resize(wgpuInstanceEnumerateAdapters(inInstance, &theOptions, &theAdapters[0]));
    std::vector<GXAdapterEntry> theList(1, theDefault);
    for (size_t i = 0; i < theAdapters.size(); i++) {
        GXAdapterEntry theEntry = DescribeAdapter(theAdapters[i]);
        bool theIsListed = false;
        for (size_t k = 0; k < theList.size() && !theIsListed; k++)
            theIsListed = theList[k].IsSameAs(theEntry);
        // (a software renderer, which draws on the processor, is no choice of a video card: it is listed only when
        // it is the system's own choice, on a machine with nothing else)
        if (theIsListed || theEntry.mType == WGPUAdapterType_CPU) {
            wgpuAdapterRelease(theAdapters[i]);
            continue;
        }
        // (after the last of its kind or of a kind before it; the system's choice stays first)
        size_t thePlace = 1;
        while (thePlace < theList.size() && AdapterRank(theList[thePlace].mType) <= AdapterRank(theEntry.mType))
            thePlace++;
        theList.insert(theList.begin() + thePlace, theEntry);
    }
    return theList;
}

void GXSetAdapterChoice(unsigned long inIndex)
{
    GX_GUARD;
    sAdapterChoice = inIndex;
}

unsigned long GXGetAdapterCount()
{
    GX_GUARD;
    GXGetCore().Start();
    return sAdapterNames.empty() ? 1 : (unsigned long)sAdapterNames.size();
}

const char* GXGetAdapterName(unsigned long inIndex)
{
    GX_GUARD;
    GXGetCore().Start();
    return inIndex < sAdapterNames.size() ? sAdapterNames[inIndex].c_str() : "Display";
}

unsigned long GXGetActiveAdapter()
{
    GX_GUARD;
    GXGetCore().Start();
    return sActiveAdapter;
}

// A device of the core's adapter into mDevice (NULL when the adapter gives none)
static void RequestDevice(GXCore* inCore)
{
    WGPUDeviceDescriptor theDeviceDescriptor = {};
    theDeviceDescriptor.uncapturedErrorCallbackInfo.callback = OnError;
    int theDone = 0;
    WGPURequestDeviceCallbackInfo theCallback = {};
    theCallback.mode = WGPUCallbackMode_AllowProcessEvents;
    theCallback.callback = OnDevice;
    theCallback.userdata1 = inCore;
    theCallback.userdata2 = &theDone;
    wgpuAdapterRequestDevice(inCore->mAdapter, &theDeviceDescriptor, theCallback);
    for (int i = 0; i < 5000 && !theDone; i++) {
        wgpuInstanceProcessEvents(inCore->mInstance);
        if (!theDone)
            PlatSleep(1);
    }
}

bool GXCore::Start()
{
    if (this->mDevice)
        return true;
    if (this->mFailed)
        return false;
    this->mFailed = true;
    if (const char* theFile = getenv("EE_GX_STDERR")) {   // debugging: wgpu's panic messages go to stderr
#ifdef _WIN32
        HANDLE theHandle = CreateFileA(theFile, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
        if (theHandle != INVALID_HANDLE_VALUE)
            SetStdHandle(STD_ERROR_HANDLE, theHandle);
#else
        freopen(theFile, "w", stderr);
#endif
    }
    if (getenv("EE_GX_LOG")) {   // wgpu's own log (backend details of validation errors)
        wgpuSetLogCallback(OnLog, NULL);
        const char* theLevel = getenv("EE_GX_LOG");
        wgpuSetLogLevel(!strcmp(theLevel, "debug") ? WGPULogLevel_Debug : !strcmp(theLevel, "info") ? WGPULogLevel_Info :
                        WGPULogLevel_Warn);
    }
    WGPUInstanceExtras theExtras = {};
    theExtras.chain.sType = (WGPUSType)WGPUSType_InstanceExtras;
    // Windows: DX12 (WARP without a GPU), else Vulkan; Linux and Android: Vulkan; macOS: Metal
    theExtras.backends = WGPUInstanceBackend_DX12 | WGPUInstanceBackend_Vulkan | WGPUInstanceBackend_Metal;
    if (const char* theFlags = getenv("EE_WGPU_FLAGS"))   // wgpu instance flags (debugging: 1 debug, 2 validation)
        theExtras.flags = (WGPUInstanceFlag)strtoul(theFlags, NULL, 0);
    if (const char* theCompiler = getenv("EE_WGPU_DX12_COMPILER"))   // fxc or dxc (with dxcompiler.dll)
        theExtras.dx12ShaderCompiler = !PlatStrICmp(theCompiler, "dxc") ? WGPUDx12Compiler_Dxc : WGPUDx12Compiler_Fxc;
    if (const char* theBackend = getenv("EE_WGPU_BACKEND")) {
        if (!PlatStrICmp(theBackend, "dx12")) theExtras.backends = WGPUInstanceBackend_DX12;
        else if (!PlatStrICmp(theBackend, "vulkan")) theExtras.backends = WGPUInstanceBackend_Vulkan;
        else if (!PlatStrICmp(theBackend, "gl")) theExtras.backends = WGPUInstanceBackend_GL;
        else if (!PlatStrICmp(theBackend, "metal")) theExtras.backends = WGPUInstanceBackend_Metal;
    }
    WGPUInstanceDescriptor theInstanceDescriptor = {};
    theInstanceDescriptor.nextInChain = &theExtras.chain;
    this->mInstance = wgpuCreateInstance(&theInstanceDescriptor);
    if (!this->mInstance) {
        GXLog("GX: no wgpu instance");
        return false;
    }
    // the adapters asked for in turn: on Windows a Direct3D 12 one first, then one of any backend, at last a
    // software one (WARP). Left to itself wgpu takes Vulkan where a machine has both, and Direct3D 12 sets a window's
    // swap chain up for a new size in less than half the time, which a window whose edge is dragged needs for every
    // size it passes through
    static const WGPUBackendType kBackends[] = {
#ifdef _WIN32
        WGPUBackendType_D3D12,
#endif
        WGPUBackendType_Undefined, WGPUBackendType_Undefined};
    const int kBackendCount = (int)(sizeof(kBackends) / sizeof(kBackends[0]));
    for (int theTry = 0; theTry < kBackendCount && !this->mAdapter; theTry++) {
        WGPURequestAdapterOptions theOptions = {};
        theOptions.featureLevel = WGPUFeatureLevel_Core;
        theOptions.powerPreference = WGPUPowerPreference_HighPerformance;
        theOptions.backendType = kBackends[theTry];
        theOptions.forceFallbackAdapter = theTry == kBackendCount - 1 || getenv("EE_WGPU_FALLBACK") != NULL;
        int theDone = 0;
        WGPURequestAdapterCallbackInfo theCallback = {};
        theCallback.mode = WGPUCallbackMode_AllowProcessEvents;
        theCallback.callback = OnAdapter;
        theCallback.userdata1 = this;
        theCallback.userdata2 = &theDone;
        wgpuInstanceRequestAdapter(this->mInstance, &theOptions, theCallback);
        for (int i = 0; i < 5000 && !theDone; i++) {
            wgpuInstanceProcessEvents(this->mInstance);
            if (!theDone)
                PlatSleep(1);
        }
    }
    if (!this->mAdapter) {
        GXLog("GX: no adapter");
        return false;
    }
    // the adapters' list (GX.h), the system's choice first; the one asked for draws when it gives a device, else
    // the system's choice
    std::vector<GXAdapterEntry> theList = ListAdapters(this->mInstance, this->mAdapter);
    sAdapterNames.clear();
    for (size_t i = 0; i < theList.size(); i++)
        sAdapterNames.push_back(theList[i].mType == WGPUAdapterType_CPU ? theList[i].mName + " (software)" : theList[i].mName);
    sActiveAdapter = sAdapterChoice < theList.size() ? sAdapterChoice : 0;
    this->mAdapter = theList[sActiveAdapter].mAdapter;
    RequestDevice(this);
    if (!this->mDevice && sActiveAdapter != 0) {
        GXLog("GX: the chosen adapter %s gives no device: the system's choice draws", sAdapterNames[sActiveAdapter].c_str());
        sActiveAdapter = 0;
        this->mAdapter = theList[0].mAdapter;
        RequestDevice(this);
    }
    for (size_t i = 0; i < theList.size(); i++)
        if (i != sActiveAdapter)
            wgpuAdapterRelease(theList[i].mAdapter);
    wgpuAdapterGetInfo(this->mAdapter, &this->mInfo);
    if (!this->mDevice) {
        GXLog("GX: no device");
        return false;
    }
    this->mQueue = wgpuDeviceGetQueue(this->mDevice);
    GXLog("GX: adapter %.*s (backend %d, type %d)", (int)(this->mInfo.device.length == WGPU_STRLEN ?
          strlen(this->mInfo.device.data) : this->mInfo.device.length), this->mInfo.device.data ? this->mInfo.device.data : "",
          (int)this->mInfo.backendType, (int)this->mInfo.adapterType);

    // (the vertex ring is also where the ground's fog of war is copied into its texture from: SetGroundVisibility)
    this->mVertexRing = CreateBuffer(kVertexRingSize, WGPUBufferUsage_Vertex | WGPUBufferUsage_CopySrc);
    this->mIndexRing = CreateBuffer(kIndexRingSize, WGPUBufferUsage_Index);
    this->mUniformRing = CreateBuffer(kUniformRingSize, WGPUBufferUsage_Uniform);

    WGPUBindGroupLayoutEntry theEntries[4] = {};
    theEntries[0].binding = 0;
    theEntries[0].visibility = WGPUShaderStage_Vertex | WGPUShaderStage_Fragment;
    theEntries[0].buffer.type = WGPUBufferBindingType_Uniform;
    theEntries[0].buffer.hasDynamicOffset = 1;
    theEntries[1].binding = 1;
    theEntries[1].visibility = WGPUShaderStage_Fragment;
    theEntries[1].texture.sampleType = WGPUTextureSampleType_Float;
    theEntries[1].texture.viewDimension = WGPUTextureViewDimension_2D;
    theEntries[2].binding = 2;
    theEntries[2].visibility = WGPUShaderStage_Fragment;
    theEntries[2].sampler.type = WGPUSamplerBindingType_Filtering;
    theEntries[3].binding = 3;   // the ground's fog of war (mGroundVisibility)
    theEntries[3].visibility = WGPUShaderStage_Vertex;
    theEntries[3].texture.sampleType = WGPUTextureSampleType_UnfilterableFloat;
    theEntries[3].texture.viewDimension = WGPUTextureViewDimension_2D;
    WGPUBindGroupLayoutDescriptor theLayout = {};
    theLayout.entryCount = 4;
    theLayout.entries = theEntries;
    this->mLayout = wgpuDeviceCreateBindGroupLayout(this->mDevice, &theLayout);
    WGPUPipelineLayoutDescriptor thePipelineLayout = {};
    thePipelineLayout.bindGroupLayoutCount = 1;
    thePipelineLayout.bindGroupLayouts = &this->mLayout;
    this->mPipelineLayout = wgpuDeviceCreatePipelineLayout(this->mDevice, &thePipelineLayout);

    // the models' parts: the pools, the instances' ring, and their group (the parts' pipelines' second)
    this->mPartVertices = CreateBuffer(kPartVertexSize, WGPUBufferUsage_Storage);
    this->mPartIndices = CreateBuffer(kPartIndexSize, WGPUBufferUsage_Index);
    this->mPartRing = CreateBuffer(kPartRingSize, WGPUBufferUsage_Storage);
    WGPUBindGroupLayoutEntry thePartEntries[2] = {};
    for (int i = 0; i < 2; i++) {
        thePartEntries[i].binding = i;
        thePartEntries[i].visibility = WGPUShaderStage_Vertex;
        thePartEntries[i].buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
    }
    WGPUBindGroupLayoutDescriptor thePartLayout = {};
    thePartLayout.entryCount = 2;
    thePartLayout.entries = thePartEntries;
    this->mPartLayout = wgpuDeviceCreateBindGroupLayout(this->mDevice, &thePartLayout);
    WGPUBindGroupLayout theBothLayouts[2] = {this->mLayout, this->mPartLayout};
    thePipelineLayout.bindGroupLayoutCount = 2;
    thePipelineLayout.bindGroupLayouts = theBothLayouts;
    this->mPartPipelineLayout = wgpuDeviceCreatePipelineLayout(this->mDevice, &thePipelineLayout);
    WGPUBindGroupEntry thePartGroup[2] = {};
    thePartGroup[0].binding = 0;
    thePartGroup[0].buffer = this->mPartVertices;
    thePartGroup[0].size = kPartVertexSize;
    thePartGroup[1].binding = 1;
    thePartGroup[1].buffer = this->mPartRing;
    thePartGroup[1].size = kPartRingSize;
    WGPUBindGroupDescriptor thePartGroupDescriptor = {};
    thePartGroupDescriptor.layout = this->mPartLayout;
    thePartGroupDescriptor.entryCount = 2;
    thePartGroupDescriptor.entries = thePartGroup;
    this->mPartGroup = wgpuDeviceCreateBindGroup(this->mDevice, &thePartGroupDescriptor);
    // the water's, when it shows its reflection (GXDevice.cpp): the picture and its sampler, at bindings of their own
    // (the shader declares the parts' group 1 too)
    WGPUBindGroupLayoutEntry theWaterEntries[2] = {};
    theWaterEntries[0].binding = 2;
    theWaterEntries[0].visibility = WGPUShaderStage_Fragment;
    theWaterEntries[0].texture.sampleType = WGPUTextureSampleType_Float;
    theWaterEntries[0].texture.viewDimension = WGPUTextureViewDimension_2D;
    theWaterEntries[1].binding = 3;
    theWaterEntries[1].visibility = WGPUShaderStage_Fragment;
    theWaterEntries[1].sampler.type = WGPUSamplerBindingType_Filtering;
    WGPUBindGroupLayoutDescriptor theWaterLayout = {};
    theWaterLayout.entryCount = 2;
    theWaterLayout.entries = theWaterEntries;
    this->mWaterLayout = wgpuDeviceCreateBindGroupLayout(this->mDevice, &theWaterLayout);
    WGPUBindGroupLayout theWaterLayouts[2] = {this->mLayout, this->mWaterLayout};
    thePipelineLayout.bindGroupLayouts = theWaterLayouts;
    this->mWaterPipelineLayout = wgpuDeviceCreatePipelineLayout(this->mDevice, &thePipelineLayout);

    std::string theSmooth(kGXFixedFunctionShader), theFlat(kGXFixedFunctionShader);
    for (size_t p; (p = theSmooth.find("INTERP")) != std::string::npos;)
        theSmooth.replace(p, 6, "");
    for (size_t p; (p = theFlat.find("INTERP")) != std::string::npos;)
        theFlat.replace(p, 6, "@interpolate(flat)");
    this->mShader[0] = GXCreateShader(theSmooth.c_str());
    this->mShader[1] = GXCreateShader(theFlat.c_str());
    this->mBlitShader = GXCreateShader(kBlitShader);

    WGPUTextureDescriptor theWhite = {};
    theWhite.usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
    theWhite.dimension = WGPUTextureDimension_2D;
    theWhite.size.width = theWhite.size.height = theWhite.size.depthOrArrayLayers = 1;
    theWhite.format = WGPUTextureFormat_BGRA8Unorm;
    theWhite.mipLevelCount = theWhite.sampleCount = 1;
    this->mWhite = wgpuDeviceCreateTexture(this->mDevice, &theWhite);
    this->mWhiteView = wgpuTextureCreateView(this->mWhite, NULL);
    static const unsigned char kWhite[4] = {255, 255, 255, 255};
    WGPUTexelCopyTextureInfo theTo = {};
    theTo.texture = this->mWhite;
    theTo.aspect = WGPUTextureAspect_All;
    WGPUTexelCopyBufferLayout theLayoutData = {};
    theLayoutData.bytesPerRow = 4;
    theLayoutData.rowsPerImage = 1;
    WGPUExtent3D theSize = {1, 1, 1};
    wgpuQueueWriteTexture(this->mQueue, &theTo, kWhite, 4, &theLayoutData, &theSize);
    // the ground's fog of war: all unexplored until it is given (a texture starts zeroed)
    WGPUTextureDescriptor theVisibility = {};
    theVisibility.usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
    theVisibility.dimension = WGPUTextureDimension_2D;
    theVisibility.size.width = theVisibility.size.height = GXGROUND_VISIBILITY_SIZE;
    theVisibility.size.depthOrArrayLayers = 1;
    theVisibility.format = WGPUTextureFormat_R8Unorm;
    theVisibility.mipLevelCount = theVisibility.sampleCount = 1;
    this->mGroundVisibility = wgpuDeviceCreateTexture(this->mDevice, &theVisibility);
    this->mGroundVisibilityView = wgpuTextureCreateView(this->mGroundVisibility, NULL);
    this->mFailed = false;
    GXWarmPipelines();
    return true;
}

void GXCore::EndPass()
{
    GXFlushParts();   // (the parts waiting are the open pass's, or come before what ends it)
    if (this->mPass) {
        wgpuRenderPassEncoderEnd(this->mPass);
        wgpuRenderPassEncoderRelease(this->mPass);
        this->mPass = NULL;
    }
    this->mPassTarget = NULL;
    this->mPassDepth = NULL;
    this->mPassPipeline = NULL;
    this->ForgetPassState();
}

void GXCore::ForgetPassState()
{
    this->mPassGroup[0] = this->mPassGroup[1] = NULL;
    this->mPassGroupOffset = 0;
    memset(this->mPassViewport, 0, sizeof(this->mPassViewport));
    memset(this->mPassScissor, 0, sizeof(this->mPassScissor));
    this->mPassIndexBuffer = NULL;
    this->mPassIndexOffset = this->mPassIndexBytes = 0;
    this->mPassVertexBuffer = NULL;
}

void GXCore::SetGroup(uint32_t inIndex, WGPUBindGroup inGroup, uint32_t inOffset, bool inHasOffset)
{
    if (this->mPassGroup[inIndex] == inGroup && (!inHasOffset || this->mPassGroupOffset == inOffset))
        return;
    wgpuRenderPassEncoderSetBindGroup(this->mPass, inIndex, inGroup, inHasOffset ? 1 : 0,
                                      inHasOffset ? &inOffset : NULL);
    this->mPassGroup[inIndex] = inGroup;
    if (inHasOffset)
        this->mPassGroupOffset = inOffset;
}

void GXCore::SetViewport(float inX, float inY, float inWidth, float inHeight, float inMinZ, float inMaxZ)
{
    const float theViewport[6] = {inX, inY, inWidth, inHeight, inMinZ, inMaxZ};
    if (!memcmp(this->mPassViewport, theViewport, sizeof(theViewport)))
        return;
    wgpuRenderPassEncoderSetViewport(this->mPass, inX, inY, inWidth, inHeight, inMinZ, inMaxZ);
    memcpy(this->mPassViewport, theViewport, sizeof(theViewport));
}

void GXCore::SetScissor(uint32_t inX, uint32_t inY, uint32_t inWidth, uint32_t inHeight)
{
    const uint32_t theScissor[4] = {inX, inY, inWidth, inHeight};
    if (!memcmp(this->mPassScissor, theScissor, sizeof(theScissor)))
        return;
    wgpuRenderPassEncoderSetScissorRect(this->mPass, inX, inY, inWidth, inHeight);
    memcpy(this->mPassScissor, theScissor, sizeof(theScissor));
}

void GXCore::SetVertexBuffer(WGPUBuffer inBuffer)
{
    if (this->mPassVertexBuffer == inBuffer)
        return;
    wgpuRenderPassEncoderSetVertexBuffer(this->mPass, 0, inBuffer, 0, WGPU_WHOLE_SIZE);
    this->mPassVertexBuffer = inBuffer;
}

void GXCore::ReleaseGroup(WGPUBindGroup inGroup)
{
    for (int i = 0; i < 2; i++)
        if (this->mPassGroup[i] == inGroup)
            this->mPassGroup[i] = NULL;
    wgpuBindGroupRelease(inGroup);
}

void GXCore::ReleaseBuffer(WGPUBuffer inBuffer)
{
    if (this->mPassVertexBuffer == inBuffer)
        this->mPassVertexBuffer = NULL;
    if (this->mPassIndexBuffer == inBuffer)
        this->mPassIndexBuffer = NULL;
    wgpuBufferRelease(inBuffer);
}

void GXCore::SetIndexBuffer(WGPUBuffer inBuffer, uint64_t inOffset, uint64_t inBytes)
{
    if (this->mPassIndexBuffer == inBuffer && this->mPassIndexOffset == inOffset && this->mPassIndexBytes == inBytes)
        return;
    wgpuRenderPassEncoderSetIndexBuffer(this->mPass, inBuffer, WGPUIndexFormat_Uint16, inOffset, inBytes);
    this->mPassIndexBuffer = inBuffer;
    this->mPassIndexOffset = inOffset;
    this->mPassIndexBytes = inBytes;
}

void GXCore::BeginPass(GXSurfaceData* inTarget, GXSurfaceData* inDepth)
{
    if (this->mPass && this->mPassTarget == inTarget && this->mPassDepth == inDepth)
        return;
    this->EndPass();
    if (!this->mEncoder)
        this->mEncoder = wgpuDeviceCreateCommandEncoder(this->mDevice, NULL);
    WGPURenderPassColorAttachment theColor = {};
    theColor.view = inTarget->mTargetView;
    theColor.depthSlice = WGPU_DEPTH_SLICE_UNDEFINED;
    theColor.loadOp = WGPULoadOp_Load;
    theColor.storeOp = WGPUStoreOp_Store;
    WGPURenderPassDepthStencilAttachment theDepth = {};
    WGPURenderPassDescriptor thePass = {};
    thePass.colorAttachmentCount = 1;
    thePass.colorAttachments = &theColor;
    if (inDepth) {
        theDepth.view = inDepth->mTargetView;
        theDepth.depthLoadOp = WGPULoadOp_Load;
        theDepth.depthStoreOp = WGPUStoreOp_Store;
        thePass.depthStencilAttachment = &theDepth;
        inDepth->mUsedSerial = this->mSerial;
    }
    // the open scene's target is drawn through the scene's own attachments (GXEffects.cpp)
    this->mPass = GXSceneTarget() == inTarget ? GXSceneBeginPass()
                                              : wgpuCommandEncoderBeginRenderPass(this->mEncoder, &thePass);
    this->mPassTarget = inTarget;
    this->mPassDepth = inDepth;
    this->mPassesBegun++;
    this->ForgetPassState();
    inTarget->mUsedSerial = this->mSerial;
}

void GXCore::BeginOwnPass(WGPUTextureView inColor, WGPUTextureView inDepth, bool inClear)
{
    this->EndPass();
    if (!this->mEncoder)
        this->mEncoder = wgpuDeviceCreateCommandEncoder(this->mDevice, NULL);
    WGPURenderPassColorAttachment theColor = {};
    theColor.view = inColor;
    theColor.depthSlice = WGPU_DEPTH_SLICE_UNDEFINED;
    theColor.loadOp = inClear ? WGPULoadOp_Clear : WGPULoadOp_Load;
    theColor.storeOp = WGPUStoreOp_Store;
    WGPURenderPassDepthStencilAttachment theDepth = {};
    theDepth.view = inDepth;
    theDepth.depthLoadOp = inClear ? WGPULoadOp_Clear : WGPULoadOp_Load;
    theDepth.depthStoreOp = WGPUStoreOp_Store;
    theDepth.depthClearValue = 1.0f;
    WGPURenderPassDescriptor thePass = {};
    thePass.colorAttachmentCount = 1;
    thePass.colorAttachments = &theColor;
    thePass.depthStencilAttachment = &theDepth;
    this->mPass = wgpuCommandEncoderBeginRenderPass(this->mEncoder, &thePass);
    this->mPassesBegun++;
    this->ForgetPassState();
}

void GXCore::Submit()
{
    this->EndPass();
    // what was added to the parts' pools, in one piece each (before any commands that read it)
    if (!this->mPartVertexData.empty())
        wgpuQueueWriteBuffer(this->mQueue, this->mPartVertices, this->mPartVertexWritten, &this->mPartVertexData[0],
                             this->mPartVertexData.size());
    if (!this->mPartIndexData.empty())
        wgpuQueueWriteBuffer(this->mQueue, this->mPartIndices, this->mPartIndexWritten, &this->mPartIndexData[0],
                             this->mPartIndexData.size());
    this->mPartVertexWritten = this->mPartVertexOffset;
    this->mPartIndexWritten = this->mPartIndexOffset;
    this->mPartVertexData.clear();
    this->mPartIndexData.clear();
    if (this->mEncoder) {
        // what the draws put in the rings, before the commands that read it
        if (this->mVertexOffset)
            wgpuQueueWriteBuffer(this->mQueue, this->mVertexRing, 0, &this->mVertexData[0], this->mVertexOffset);
        if (this->mIndexOffset)
            wgpuQueueWriteBuffer(this->mQueue, this->mIndexRing, 0, &this->mIndexData[0], this->mIndexOffset);
        if (this->mUniformOffset)
            wgpuQueueWriteBuffer(this->mQueue, this->mUniformRing, 0, &this->mUniformData[0], this->mUniformOffset);
        if (this->mPartRingOffset)
            wgpuQueueWriteBuffer(this->mQueue, this->mPartRing, 0, &this->mPartRingData[0], this->mPartRingOffset);
        WGPUCommandBuffer theCommands = wgpuCommandEncoderFinish(this->mEncoder, NULL);
        wgpuQueueSubmit(this->mQueue, 1, &theCommands);
        wgpuCommandBufferRelease(theCommands);
        wgpuCommandEncoderRelease(this->mEncoder);
        this->mEncoder = NULL;
    }
    this->mVertexOffset = this->mIndexOffset = this->mUniformOffset = this->mPartRingOffset = 0;
    this->mSerial++;
}

void GXCore::Wait()
{
    wgpuDevicePoll(this->mDevice, 1, NULL);
}

unsigned long GXSamplerKey(unsigned long inAddress, unsigned long inMin, unsigned long inMag, unsigned long inMip)
{
    return (inAddress & 3) | ((inMin & 3) << 2) | ((inMag & 3) << 4) | ((inMip & 3) << 6);
}

WGPUSampler GXCore::Sampler(unsigned long inKey)
{
    std::map<unsigned long, WGPUSampler>::iterator theFound = this->mSamplers.find(inKey);
    if (theFound != this->mSamplers.end())
        return theFound->second;
    WGPUSamplerDescriptor theDescriptor = {};
    WGPUAddressMode theAddress;
    switch (inKey & 3) {
    case GXTADDRESS_WRAP: theAddress = WGPUAddressMode_Repeat; break;
    case GXTADDRESS_MIRROR: theAddress = WGPUAddressMode_MirrorRepeat; break;
    default: theAddress = WGPUAddressMode_ClampToEdge; break;
    }
    theDescriptor.addressModeU = theDescriptor.addressModeV = theDescriptor.addressModeW = theAddress;
    theDescriptor.minFilter = ((inKey >> 2) & 3) >= GXTFN_LINEAR ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    theDescriptor.magFilter = ((inKey >> 4) & 3) >= GXTFG_LINEAR ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    unsigned long theMip = (inKey >> 6) & 3;
    theDescriptor.mipmapFilter = theMip == GXTFP_LINEAR ? WGPUMipmapFilterMode_Linear : WGPUMipmapFilterMode_Nearest;
    theDescriptor.lodMinClamp = 0.0f;
    theDescriptor.lodMaxClamp = theMip == GXTFP_NONE || theMip == 0 ? 0.0f : 32.0f;
    theDescriptor.maxAnisotropy = 1;
    WGPUSampler theSampler = wgpuDeviceCreateSampler(this->mDevice, &theDescriptor);
    this->mSamplers[inKey] = theSampler;
    return theSampler;
}

WGPUBindGroup GXCore::Group(GXSurfaceData* inTexture, unsigned long inSamplerKey)
{
    // a mip level samples its chain's texture; a surface without one (primary, Z) samples white
    if (inTexture)
        inTexture = inTexture->Top();
    if (inTexture && !inTexture->mView) {
        GXLog("GX: sampling a surface without a texture (%lux%lu)", inTexture->mWidth, inTexture->mHeight);
        inTexture = NULL;
    }
    std::map<unsigned long, WGPUBindGroup>& theGroups = inTexture ? inTexture->mGroups : this->mWhiteGroups;
    std::map<unsigned long, WGPUBindGroup>::iterator theFound = theGroups.find(inSamplerKey);
    if (theFound != theGroups.end())
        return theFound->second;
    WGPUBindGroupEntry theEntries[4] = {};
    theEntries[0].binding = 0;
    theEntries[0].buffer = this->mUniformRing;
    theEntries[0].size = 2048;
    theEntries[1].binding = 1;
    theEntries[1].textureView = inTexture ? inTexture->mView : this->mWhiteView;
    theEntries[2].binding = 2;
    theEntries[2].sampler = this->Sampler(inSamplerKey);
    theEntries[3].binding = 3;
    theEntries[3].textureView = this->mGroundVisibilityView;
    WGPUBindGroupDescriptor theDescriptor = {};
    theDescriptor.layout = this->mLayout;
    theDescriptor.entryCount = 4;
    theDescriptor.entries = theEntries;
    WGPUBindGroup theGroup = wgpuDeviceCreateBindGroup(this->mDevice, &theDescriptor);
    theGroups[inSamplerKey] = theGroup;
    return theGroup;
}

unsigned long GXCore::Ring(WGPUBuffer inRing, unsigned long& ioOffset, unsigned long inSize, const void* inData,
                           unsigned long inBytes, unsigned long inAlign)
{
    unsigned long theOffset = (ioOffset + inAlign - 1) / inAlign * inAlign;
    unsigned long thePadded = (inBytes + 3) & ~3u;
    if (theOffset + thePadded > inSize) {
        this->Submit();
        theOffset = 0;
    }
    std::vector<unsigned char>& theData = inRing == this->mVertexRing ? this->mVertexData :
                                          inRing == this->mIndexRing ? this->mIndexData :
                                          inRing == this->mPartRing ? this->mPartRingData : this->mUniformData;
    if (theData.size() < inSize)
        theData.resize(inSize);
    memcpy(&theData[theOffset], inData, inBytes);
    if (thePadded != inBytes)
        memset(&theData[theOffset + inBytes], 0, thePadded - inBytes);
    ioOffset = theOffset + thePadded;
    return theOffset;
}

// ---- surfaces

bool GXSurfaceData::AllocateMemory()
{
    if (this->mMemory)
        return true;
    if (this->mIsZ || this->mIsPrimary || this->mFormat.mBits == 0)
        return false;
    this->mPitch = (long)((this->mWidth * (this->mFormat.mBits / 8) + 3) & ~3u);
    this->mMemory = (unsigned char*)calloc((size_t)this->mPitch * this->mHeight, 1);
    return this->mMemory != NULL;
}

// The textures of released surfaces, kept for new ones of their size: the game makes some small surfaces anew at
// every frame (its interface's), and making a texture, its views and its bindings costs the GPU's driver more than the
// draws do. A kept texture is given out once the encoder that last used it was submitted (a queue write to it goes
// before the open encoder's commands); its first upload writes all of it, as a new texture's starts. Plain textures
// only: one level, not Z
struct GXKeptTexture {
    WGPUTexture mTexture;
    WGPUTextureView mView;
    WGPUTextureView mTargetView;
    unsigned long mWidth, mHeight;
    unsigned long long mUsedSerial;
};
static std::vector<GXKeptTexture> sKeptTextures;
static const size_t kMaximumKeptTextures = 64;

static bool IsKeepable(const GXSurfaceData* inData)
{
    return inData->mTexture && !inData->mMipTop && !inData->mIsZ && !inData->mIsPrimary && inData->mMipLevels == 1 &&
           !inData->mSwapChain;
}

static void KeepTexture(GXSurfaceData* inData)
{
    if (sKeptTextures.size() >= kMaximumKeptTextures) {
        GXKeptTexture& theOldest = sKeptTextures.front();
        wgpuTextureViewRelease(theOldest.mTargetView);
        wgpuTextureViewRelease(theOldest.mView);
        wgpuTextureRelease(theOldest.mTexture);
        sKeptTextures.erase(sKeptTextures.begin());
    }
    GXKeptTexture theKept = {inData->mTexture, inData->mView, inData->mTargetView, inData->mWidth ? inData->mWidth : 1,
                             inData->mHeight ? inData->mHeight : 1, inData->mUsedSerial};
    sKeptTextures.push_back(theKept);
    inData->mTexture = NULL;
    inData->mView = inData->mTargetView = NULL;
}

static bool TakeKeptTexture(GXSurfaceData* ioTop, unsigned long inWidth, unsigned long inHeight)
{
    GXCore& theCore = GXGetCore();
    for (size_t i = sKeptTextures.size(); i-- > 0;) {
        const GXKeptTexture& theKept = sKeptTextures[i];
        if (theKept.mWidth != inWidth || theKept.mHeight != inHeight || theKept.mUsedSerial >= theCore.mSerial)
            continue;
        if (!ioTop->mMemory && !ioTop->AllocateMemory())   // (its first upload writes all of it)
            return false;
        ioTop->mTexture = theKept.mTexture;
        ioTop->mView = theKept.mView;
        ioTop->mTargetView = theKept.mTargetView;
        sKeptTextures.erase(sKeptTextures.begin() + i);
        return true;
    }
    return false;
}

bool GXSurfaceData::CreateTexture()
{
    GXSurfaceData* theTop = this->Top();
    if (theTop->mTexture)
        return true;
    if (theTop->mIsPrimary)
        return false;
    GXCore& theCore = GXGetCore();
    if (!theTop->mIsZ && theTop->mMipLevels == 1 && !theTop->mGPUValid &&
        TakeKeptTexture(theTop, theTop->mWidth ? theTop->mWidth : 1, theTop->mHeight ? theTop->mHeight : 1))
        return true;
    WGPUTextureDescriptor theDescriptor = {};
    theDescriptor.dimension = WGPUTextureDimension_2D;
    theDescriptor.size.width = theTop->mWidth ? theTop->mWidth : 1;
    theDescriptor.size.height = theTop->mHeight ? theTop->mHeight : 1;
    theDescriptor.size.depthOrArrayLayers = 1;
    theDescriptor.mipLevelCount = theTop->mMipLevels;
    theDescriptor.sampleCount = 1;
    if (theTop->mIsZ) {
        theDescriptor.format = WGPUTextureFormat_Depth32Float;
        // (bound as a texture where a multisampled scene starts from it: GXEffects.cpp)
        theDescriptor.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_TextureBinding;
    } else {
        theDescriptor.format = WGPUTextureFormat_BGRA8Unorm;
        theDescriptor.usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst | WGPUTextureUsage_CopySrc |
                              WGPUTextureUsage_RenderAttachment;
    }
    theTop->mTexture = wgpuDeviceCreateTexture(theCore.mDevice, &theDescriptor);
    if (!theTop->mTexture)
        return false;
    theTop->mView = wgpuTextureCreateView(theTop->mTexture, NULL);
    WGPUTextureViewDescriptor theTarget = {};
    theTarget.format = theDescriptor.format;
    theTarget.dimension = WGPUTextureViewDimension_2D;
    theTarget.baseMipLevel = 0;
    theTarget.mipLevelCount = 1;
    theTarget.arrayLayerCount = 1;
    theTarget.aspect = WGPUTextureAspect_All;
    theTop->mTargetView = wgpuTextureCreateView(theTop->mTexture, &theTarget);
    return true;
}

void GXSurfaceData::UploadLevel(GXSurfaceData* inLevel)
{
    GXCore& theCore = GXGetCore();
    GXSurfaceData* theTop = this->Top();
    if (!inLevel->mMemory || !theTop->mTexture)
        return;
    if (theTop->mUsedSerial == theCore.mSerial)
        theCore.Submit();   // the open encoder used the old pixels: keep them for it
    unsigned long theWidth = inLevel->mWidth, theHeight = inLevel->mHeight;
    std::vector<unsigned char> thePixels((size_t)theWidth * theHeight * 4);
    const GXFormat& theFormat = inLevel->mFormat;
    bool theKeyed = theTop->mIsTexture && theTop->mHasKey;
    for (unsigned long y = 0; y < theHeight; y++) {
        const unsigned char* theRow = inLevel->mMemory + (size_t)y * inLevel->mPitch;
        unsigned char* theOut = &thePixels[(size_t)y * theWidth * 4];
        if (theFormat.IsBGRA32()) {
            memcpy(theOut, theRow, theWidth * 4);
            if (!theFormat.mMask[3])
                for (unsigned long x = 0; x < theWidth; x++)
                    theOut[x * 4 + 3] = 255;
        } else
            for (unsigned long x = 0; x < theWidth; x++)
                theFormat.ToBGRA(inLevel->ReadPixel(x, y), theOut + x * 4);
        if (theKeyed)   // colour-keyed texels are transparent to the 3D device (COLORKEYENABLE and blending)
            for (unsigned long x = 0; x < theWidth; x++)
                if ((inLevel->ReadPixel(x, y) & ~theFormat.mMask[3]) == (theTop->mKey & ~theFormat.mMask[3]))
                    theOut[x * 4 + 3] = 0;
    }
    WGPUTexelCopyTextureInfo theTo = {};
    theTo.texture = theTop->mTexture;
    theTo.mipLevel = inLevel->mMipLevel;
    theTo.aspect = WGPUTextureAspect_All;
    WGPUTexelCopyBufferLayout theLayout = {};
    theLayout.bytesPerRow = theWidth * 4;
    theLayout.rowsPerImage = theHeight;
    WGPUExtent3D theSize = {theWidth, theHeight, 1};
    wgpuQueueWriteTexture(theCore.mQueue, &theTo, &thePixels[0], thePixels.size(), &theLayout, &theSize);
    inLevel->mGPUValid = true;
}

void GXSurfaceData::Upload()
{
    GXSurfaceData* theTop = this->Top();
    if (!theTop->CreateTexture())
        return;
    if (!theTop->mGPUValid)
        theTop->UploadLevel(theTop);
    if (theTop->mLevelsDirty) {
        for (GXSurfaceData* theLevel = theTop; theLevel;) {
            if (!theLevel->mGPUValid)
                theTop->UploadLevel(theLevel);
            GXSurfaceData* theNext = NULL;
            for (size_t i = 0; i < theLevel->mAttached.size(); i++)
                if (theLevel->mAttached[i]->mData->mMipTop == theTop)
                    theNext = theLevel->mAttached[i]->mData;
            theLevel = theNext;
        }
        theTop->mLevelsDirty = false;
    }
    theTop->mGPUValid = true;
}

static void OnMap(WGPUMapAsyncStatus inStatus, WGPUStringView, void* inDone, void*)
{
    *static_cast<int*>(inDone) = inStatus == WGPUMapAsyncStatus_Success ? 1 : -1;
}

void GXSurfaceData::Download()
{
    if (this->mCPUValid)
        return;
    GXCore& theCore = GXGetCore();
    if (!this->AllocateMemory() || !this->mTexture) {
        this->mCPUValid = true;
        return;
    }
    theCore.Submit();
    unsigned long theRow = (this->mWidth * 4 + 255) & ~255u;
    WGPUBufferDescriptor theDescriptor = {};
    theDescriptor.size = (uint64_t)theRow * this->mHeight;
    theDescriptor.usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst;
    WGPUBuffer theBuffer = wgpuDeviceCreateBuffer(theCore.mDevice, &theDescriptor);
    WGPUCommandEncoder theEncoder = wgpuDeviceCreateCommandEncoder(theCore.mDevice, NULL);
    WGPUTexelCopyTextureInfo theFrom = {};
    theFrom.texture = this->mTexture;
    theFrom.aspect = WGPUTextureAspect_All;
    WGPUTexelCopyBufferInfo theTo = {};
    theTo.buffer = theBuffer;
    theTo.layout.bytesPerRow = theRow;
    theTo.layout.rowsPerImage = this->mHeight;
    WGPUExtent3D theSize = {this->mWidth, this->mHeight, 1};
    wgpuCommandEncoderCopyTextureToBuffer(theEncoder, &theFrom, &theTo, &theSize);
    WGPUCommandBuffer theCommands = wgpuCommandEncoderFinish(theEncoder, NULL);
    wgpuQueueSubmit(theCore.mQueue, 1, &theCommands);
    wgpuCommandBufferRelease(theCommands);
    wgpuCommandEncoderRelease(theEncoder);
    int theDone = 0;
    WGPUBufferMapCallbackInfo theCallback = {};
    theCallback.mode = WGPUCallbackMode_AllowProcessEvents;
    theCallback.callback = OnMap;
    theCallback.userdata1 = &theDone;
    wgpuBufferMapAsync(theBuffer, WGPUMapMode_Read, 0, (size_t)theDescriptor.size, theCallback);
    // poll without a blocking wait (a blocking device poll never returned in an x64 session, wgpu-native v29 on
    // DX12/WARP): give the copy up to 10 s
    unsigned long long theStart = PlatTimeMilliseconds64();
    for (unsigned long theSpin = 0; !theDone; theSpin++) {
        wgpuDevicePoll(theCore.mDevice, 0, NULL);
        wgpuInstanceProcessEvents(theCore.mInstance);
        if (theDone)
            break;
        if (PlatTimeMilliseconds64() - theStart > 10000) {
            GXLog("GX: read-back of %lux%lu timed out", this->mWidth, this->mHeight);
            break;
        }
        if (theSpin > 64)
            PlatSleep(theSpin > 1000 ? 1 : 0);
    }
    if (theDone > 0) {
        const unsigned char* theData = (const unsigned char*)wgpuBufferGetConstMappedRange(theBuffer, 0,
                                                                                            (size_t)theDescriptor.size);
        for (unsigned long y = 0; y < this->mHeight; y++) {
            const unsigned char* theIn = theData + (size_t)y * theRow;
            if (this->mFormat.IsBGRA32())
                memcpy(this->mMemory + (size_t)y * this->mPitch, theIn, this->mWidth * 4);
            else
                for (unsigned long x = 0; x < this->mWidth; x++)
                    this->WritePixel(x, y, this->mFormat.FromBGRA(theIn + x * 4));
        }
        wgpuBufferUnmap(theBuffer);
    } else
        GXLog("GX: read-back failed");
    wgpuBufferRelease(theBuffer);
    this->mCPUValid = true;
}

void GXSurfaceData::ForGPURead()
{
    GXSurfaceData* theTop = this->Top();
    if (!theTop->mGPUValid || theTop->mLevelsDirty || !theTop->mTexture)
        theTop->Upload();
}

void GXSurfaceData::ForGPUWrite()
{
    this->ForGPURead();
    this->mCPUValid = false;
    this->Top()->mGlowKnown = false;
}

void GXSurfaceData::ForCPURead()
{
    GXSceneEndFor(this);   // the open scene's target is whole once the scene ends
    if (!this->mCPUValid)
        this->Download();
    this->AllocateMemory();
}

void GXSurfaceData::ForCPUWrite()
{
    this->ForCPURead();
    this->mGPUValid = false;
    this->Top()->mGlowKnown = false;
    if (this->mMipTop)
        this->mMipTop->mLevelsDirty = true;
}

unsigned long GXSurfaceData::ReadPixel(unsigned long x, unsigned long y) const
{
    const unsigned char* p = this->mMemory + (size_t)y * this->mPitch;
    if (this->mFormat.mBits == 32)
        return ((const uint32_t*)p)[x];
    return ((const uint16_t*)p)[x];
}

void GXSurfaceData::WritePixel(unsigned long x, unsigned long y, unsigned long inPixel)
{
    unsigned char* p = this->mMemory + (size_t)y * this->mPitch;
    if (this->mFormat.mBits == 32)
        ((uint32_t*)p)[x] = (uint32_t)inPixel;
    else
        ((uint16_t*)p)[x] = (uint16_t)inPixel;
}

static bool GPUPreferred(GXSurfaceData* inSurface)
{
    return inSurface->mIsRenderTarget || !inSurface->mCPUValid;
}

static void ToNDC(const RECT& inRect, unsigned long inWidth, unsigned long inHeight, float outNDC[4])
{
    outNDC[0] = 2.0f * inRect.left / inWidth - 1.0f;
    outNDC[1] = 1.0f - 2.0f * inRect.top / inHeight;
    outNDC[2] = 2.0f * inRect.right / inWidth - 1.0f;
    outNDC[3] = 1.0f - 2.0f * inRect.bottom / inHeight;
}

struct GXBlitUniform {
    float mDestination[4], mSource[4], mKey[4], mColor[4];
    uint32_t mMode[4];
    float mMisc[4];
};

static WGPURenderPipeline BlitPipeline(GXBlitMode inMode, WGPUTextureFormat inFormat, bool inDepth)
{
    GXCore& theCore = GXGetCore();
    unsigned long theKey = (unsigned long)inMode | (inDepth ? 8 : 0) | ((unsigned long)inFormat << 4);
    std::map<unsigned long, WGPURenderPipeline>::iterator theFound = theCore.mBlitPipelines.find(theKey);
    if (theFound != theCore.mBlitPipelines.end())
        return theFound->second;
    WGPUBlendState theBlend = {};
    theBlend.color.operation = theBlend.alpha.operation = WGPUBlendOperation_Add;
    theBlend.color.srcFactor = theBlend.alpha.srcFactor = WGPUBlendFactor_One;
    theBlend.color.dstFactor = theBlend.alpha.dstFactor = WGPUBlendFactor_OneMinusSrcAlpha;
    WGPUColorTargetState theTarget = {};
    theTarget.format = inFormat;
    theTarget.blend = inMode == kGXBlitPremultiplied ? &theBlend : NULL;
    theTarget.writeMask = inMode == kGXBlitDepth ? WGPUColorWriteMask_None : WGPUColorWriteMask_All;
    WGPUFragmentState theFragment = {};
    theFragment.module = theCore.mBlitShader;
    theFragment.entryPoint = View("fragment_main");
    theFragment.targetCount = 1;
    theFragment.targets = &theTarget;
    WGPUDepthStencilState theDepth = {};
    theDepth.format = WGPUTextureFormat_Depth32Float;
    theDepth.depthWriteEnabled = inMode == kGXBlitDepth ? WGPUOptionalBool_True : WGPUOptionalBool_False;
    theDepth.depthCompare = WGPUCompareFunction_Always;
    theDepth.stencilFront.compare = theDepth.stencilBack.compare = WGPUCompareFunction_Always;
    theDepth.stencilFront.failOp = theDepth.stencilBack.failOp = WGPUStencilOperation_Keep;
    theDepth.stencilFront.depthFailOp = theDepth.stencilBack.depthFailOp = WGPUStencilOperation_Keep;
    theDepth.stencilFront.passOp = theDepth.stencilBack.passOp = WGPUStencilOperation_Keep;
    WGPURenderPipelineDescriptor theDescriptor = {};
    theDescriptor.layout = theCore.mPipelineLayout;
    theDescriptor.vertex.module = theCore.mBlitShader;
    theDescriptor.vertex.entryPoint = View("vertex_main");
    theDescriptor.primitive.topology = WGPUPrimitiveTopology_TriangleList;
    theDescriptor.primitive.frontFace = WGPUFrontFace_CCW;
    theDescriptor.primitive.cullMode = WGPUCullMode_None;
    theDescriptor.depthStencil = inDepth ? &theDepth : NULL;
    theDescriptor.multisample.count = 1;
    theDescriptor.multisample.mask = 0xffffffff;
    theDescriptor.fragment = &theFragment;
    WGPURenderPipeline thePipeline = wgpuDeviceCreateRenderPipeline(theCore.mDevice, &theDescriptor);
    theCore.mBlitPipelines[theKey] = thePipeline;
    return thePipeline;
}

// records the blit quad into the open pass (the caller opened it on the target)
static void DrawBlit(WGPUTextureFormat inFormat, unsigned long inWidth, unsigned long inHeight,
                     const RECT& inDestination, GXSurfaceData* inSource, const RECT* inSourceRect, GXBlitMode inMode,
                     const float inColor[4], float inDepth, bool inLinear, unsigned long inUniformOffset)
{
    GXCore& theCore = GXGetCore();
    WGPURenderPipeline thePipeline = BlitPipeline(inMode, inFormat, theCore.mPassDepth != NULL);
    if (thePipeline != theCore.mPassPipeline) {
        wgpuRenderPassEncoderSetPipeline(theCore.mPass, thePipeline);
        theCore.mPassPipeline = thePipeline;
    }
    theCore.SetViewport(0.0f, 0.0f, (float)inWidth, (float)inHeight, 0.0f, 1.0f);
    theCore.SetScissor(0, 0, inWidth, inHeight);
    WGPUBindGroup theGroup = theCore.Group(inSource, GXSamplerKey(GXTADDRESS_CLAMP, inLinear ? GXTFN_LINEAR : GXTFN_POINT,
                                                                  inLinear ? GXTFG_LINEAR : GXTFG_POINT, GXTFP_NONE));
    theCore.SetGroup(0, theGroup, (uint32_t)inUniformOffset, true);
    wgpuRenderPassEncoderDraw(theCore.mPass, 6, 1, 0, 0);
    if (inSource)
        inSource->Top()->mUsedSerial = theCore.mSerial;
}

static unsigned long BlitUniform(unsigned long inWidth, unsigned long inHeight, const RECT& inDestination,
                                 GXSurfaceData* inSource, const RECT* inSourceRect, GXBlitMode inMode,
                                 const float inColor[4], float inDepth, bool inOpaque = false)
{
    GXCore& theCore = GXGetCore();
    GXBlitUniform theUniform = {};
    ToNDC(inDestination, inWidth, inHeight, theUniform.mDestination);
    if (inSource && inSourceRect) {
        theUniform.mSource[0] = (float)inSourceRect->left / inSource->mWidth;
        theUniform.mSource[1] = (float)inSourceRect->top / inSource->mHeight;
        theUniform.mSource[2] = (float)inSourceRect->right / inSource->mWidth;
        theUniform.mSource[3] = (float)inSourceRect->bottom / inSource->mHeight;
    } else {
        theUniform.mSource[2] = 1.0f;
        theUniform.mSource[3] = 1.0f;
    }
    if (inSource && (inMode == kGXBlitKeyed || inMode == kGXBlitKeyedSmooth)) {
        unsigned char theKey[4];
        inSource->mFormat.ToBGRA(inSource->mKey, theKey);
        theUniform.mKey[0] = theKey[2] / 255.0f;
        theUniform.mKey[1] = theKey[1] / 255.0f;
        theUniform.mKey[2] = theKey[0] / 255.0f;
    }
    if (inColor)
        memcpy(theUniform.mColor, inColor, sizeof(theUniform.mColor));
    theUniform.mMode[0] = inMode == kGXBlitKeyed || inMode == kGXBlitKeyedSmooth ? 1 :
                          inMode == kGXBlitFill || inMode == kGXBlitDepth ? 2 : 0;
    theUniform.mMode[2] = inMode == kGXBlitKeyedSmooth ? 1 : 0;
    theUniform.mMisc[0] = inDepth;
    theUniform.mMode[1] = inOpaque ? 1 : 0;
    return theCore.Ring(theCore.mUniformRing, theCore.mUniformOffset, GXCore::kUniformRingSize - 2048, &theUniform,
                        sizeof(theUniform), 256);
}

void GXBlit(GXSurfaceData* inTarget, const RECT& inDestination, GXSurfaceData* inSource, const RECT* inSourceRect,
            GXBlitMode inMode, const float inColor[4], float inDepth, bool inLinear)
{
    GXCore& theCore = GXGetCore();
    GXFlushParts();            // (drawn before it)
    GXSceneEndFor(inTarget);   // a blit is no part of the 3D view, and reads a target that is whole
    if (inSource) {
        GXSceneEndFor(inSource->Top());
        inSource->ForGPURead();
    }
    if (inMode == kGXBlitDepth) {
        if (!inTarget->mDepth)
            return;
        inTarget->mDepth->CreateTexture();
    }
    inTarget->ForGPUWrite();
    if (!inTarget->CreateTexture())
        return;
    // the uniform first: a full ring submits, which would close the pass
    unsigned long theOffset = BlitUniform(inTarget->mWidth, inTarget->mHeight, inDestination, inSource, inSourceRect,
                                          inMode, inColor, inDepth);
    GXSurfaceData* theDepth = inMode == kGXBlitDepth ? inTarget->mDepth :
        (theCore.mPass && theCore.mPassTarget == inTarget ? theCore.mPassDepth : NULL);
    theCore.BeginPass(inTarget, theDepth);
    DrawBlit(WGPUTextureFormat_BGRA8Unorm, inTarget->mWidth, inTarget->mHeight, inDestination, inSource, inSourceRect,
             inMode, inColor, inDepth, inLinear, theOffset);
}

// TEST ONLY (tools/harness/presentation_bridge.c finds these by map address): a callback before every presented
// frame, and a read-back of a frame as 32-bit BGRA rows. Kept by /include so the linker does not drop them.
// (inWindow: the window's native handle, an HWND on Win32)
typedef void (*GXTestPresentHook)(void* inWindow, GXSurface* inFrame);
static GXTestPresentHook sTestPresentHook;
#if defined(_M_IX86)
#pragma comment(linker, "/include:_GXTestSetPresentHook")
#pragma comment(linker, "/include:_GXTestReadFrame")
#else
#pragma comment(linker, "/include:GXTestSetPresentHook")
#pragma comment(linker, "/include:GXTestReadFrame")
#endif

extern "C" void GXTestSetPresentHook(GXTestPresentHook inHook)
{
    GX_GUARD;
    sTestPresentHook = inHook;
}

extern "C" long GXTestReadFrame(GXSurface* inFrame, void* outPixels, unsigned long inCapacity, unsigned long* outWidth,
                                unsigned long* outHeight)
{
    GX_GUARD;
    GXSurfaceData* theData = inFrame->mData;
    *outWidth = theData->mWidth;
    *outHeight = theData->mHeight;
    if (!outPixels || inCapacity < theData->mWidth * theData->mHeight * 4)
        return 1;
    theData->ForCPURead();   // a read-back; the GPU copy stays valid
    if (!theData->mMemory)
        return 1;
    for (unsigned long y = 0; y < theData->mHeight; y++) {
        unsigned char* theOut = (unsigned char*)outPixels + (size_t)y * theData->mWidth * 4;
        if (theData->mFormat.IsBGRA32())
            memcpy(theOut, theData->mMemory + (size_t)y * theData->mPitch, theData->mWidth * 4);
        else
            for (unsigned long x = 0; x < theData->mWidth; x++)
                theData->mFormat.ToBGRA(theData->ReadPixel(x, y), theOut + x * 4);
    }
    return 0;
}

// The pointer's picture over the presented frame (gx/GX.h GXSetPointerOverlay): its pixels multiplied by their
// alpha (the blit's blend), the surface that holds them (made again when the picture changes), its place, and the
// frames presented with it
static std::vector<uint32_t> sPointerPixels;
static int sPointerWidth = 0, sPointerHeight = 0;
static bool sPointerChanged = false;
static GXSurface* sPointerSurface = NULL;
static float sPointerX = 0.0f, sPointerY = 0.0f;
static std::atomic<unsigned long> sPointerFrames(0);

void GXSetPointerOverlay(const uint32_t* inBGRA, int inWidth, int inHeight, float inX, float inY, bool inSolidOnly)
{
    GX_GUARD;
    if (!inBGRA || inWidth <= 0 || inHeight <= 0) {
        sPointerWidth = sPointerHeight = 0;
        sPointerPixels.clear();
        sPointerFrames = 0;
        return;
    }
    std::vector<uint32_t> thePixels((size_t)inWidth * inHeight);
    for (size_t i = 0; i < thePixels.size(); i++) {
        uint32_t theAlpha = inBGRA[i] >> 24;
        if (inSolidOnly && theAlpha != 255)
            theAlpha = 0;
        uint32_t theOut = theAlpha << 24;
        for (int c = 0; c < 3; c++)
            theOut |= ((((inBGRA[i] >> (c * 8)) & 0xff) * theAlpha + 127) / 255) << (c * 8);
        thePixels[i] = theOut;
    }
    if (inWidth != sPointerWidth || inHeight != sPointerHeight || thePixels != sPointerPixels) {
        sPointerPixels.swap(thePixels);
        sPointerWidth = inWidth;
        sPointerHeight = inHeight;
        sPointerChanged = true;
    }
    sPointerX = inX;
    sPointerY = inY;
}

unsigned long GXPointerOverlayFrames()
{
    return sPointerFrames;
}

// The pointer's surface with its picture, ready to be read by the pass -> NULL when there is none
static GXSurfaceData* PointerOverlaySurface()
{
    if (sPointerWidth <= 0 || sPointerHeight <= 0)
        return NULL;
    GXSurfaceData* theData = sPointerSurface ? sPointerSurface->mData : NULL;
    if (theData && ((int)theData->mWidth != sPointerWidth || (int)theData->mHeight != sPointerHeight)) {
        sPointerSurface->Release();
        sPointerSurface = NULL;
        theData = NULL;
    }
    if (!theData) {
        sPointerSurface = GXSurfaceData::NewSurface();
        theData = sPointerSurface->mData;
        theData->mWidth = sPointerWidth;
        theData->mHeight = sPointerHeight;
        GXPIXELFORMAT theFormat = {sizeof(GXPIXELFORMAT), GXPF_RGB | GXPF_ALPHAPIXELS, 0, 32, 0xff0000, 0xff00, 0xff,
                                   0xff000000};
        theData->mPixelFormat = theFormat;
        theData->mFormat.Set(theFormat);
        if (!theData->AllocateMemory()) {
            sPointerSurface->Release();
            sPointerSurface = NULL;
            return NULL;
        }
        sPointerChanged = true;
    }
    if (sPointerChanged) {
        for (int y = 0; y < sPointerHeight; y++)
            memcpy(theData->mMemory + (size_t)y * theData->mPitch, &sPointerPixels[(size_t)y * sPointerWidth],
                   (size_t)sPointerWidth * 4);
        theData->mCPUValid = true;
        theData->mGPUValid = false;
        sPointerChanged = false;
    }
    theData->Upload();
    return theData->mTexture ? theData : NULL;
}

static bool IsSrgb(WGPUTextureFormat inFormat)
{
    return inFormat == WGPUTextureFormat_BGRA8UnormSrgb || inFormat == WGPUTextureFormat_RGBA8UnormSrgb;
}

// The game's colours are already gamma encoded, so the swap chain must be a plain (UNORM) format: an sRGB one encodes
// them a second time (washed out, grey blacks). BGRA8Unorm first (what the desktops offer), then RGBA8Unorm (Android's
// Vulkan has no BGRA8, and often lists the sRGB variant first), then any other format that is not sRGB, then the
// first offered; BGRA8Unorm when nothing is
WGPUTextureFormat GXChooseSwapFormat(const WGPUTextureFormat* inFormats, size_t inCount)
{
    WGPUTextureFormat theChoice = inCount ? inFormats[0] : WGPUTextureFormat_BGRA8Unorm;
    int theBestRank = 4;   // 0 BGRA8Unorm, 1 RGBA8Unorm, 2 another format, 3 an sRGB format
    for (size_t i = 0; i < inCount; i++) {
        WGPUTextureFormat theFormat = inFormats[i];
        int theRank = theFormat == WGPUTextureFormat_BGRA8Unorm ? 0
                    : theFormat == WGPUTextureFormat_RGBA8Unorm ? 1
                    : IsSrgb(theFormat)                         ? 3
                                                                : 2;
        if (theRank < theBestRank) {
            theBestRank = theRank;
            theChoice = theFormat;
        }
    }
    return theChoice;
}

// The surface goes, to be made again from the window's native handles at the next present
static void ReleaseSwapChain(GXSurfaceData* inData)
{
    if (inData->mSwapChain) {
        wgpuSurfaceRelease(inData->mSwapChain);
        inData->mSwapChain = NULL;
    }
    inData->mSwapWidth = inData->mSwapHeight = 0;
    inData->mSwapFormat = WGPUTextureFormat_Undefined;   // (a new surface may offer other formats)
}

void GXSurfaceData::Present(GXSurfaceData* inSource, bool inWait)
{
    GXCore& theCore = GXGetCore();
    GXSceneEnd();   // a frame shown is a frame done
    GXReflectionFrameShown();
    theCore.mFramesShown++;
    if (!this->mWindow || !inSource)
        return;
    if (sTestPresentHook)
        sTestPresentHook(this->mNative.mWindow, inSource->mOwner);
    int32_t theClientWidth = 0, theClientHeight = 0;
    PlatWindowGetClientSize(this->mWindow, &theClientWidth, &theClientHeight);
    if (theClientWidth <= 0 || theClientHeight <= 0)
        return;
    RECT theClient = {0, 0, theClientWidth, theClientHeight};
    static unsigned long sLastWidth, sLastHeight;
    if (inSource->mWidth != sLastWidth || inSource->mHeight != sLastHeight) {
        GXLog("GX: presenting %lux%lu frames into a %dx%d window", inSource->mWidth, inSource->mHeight, theClientWidth,
              theClientHeight);
        sLastWidth = inSource->mWidth;
        sLastHeight = inSource->mHeight;
    }
    // The native handles are taken again for every frame: a system may give the window new ones (Android does when
    // the app comes back from the background), and a surface over the old ones must not be configured again
    PlatNativeWindow theNative = {};
    if (!PlatWindowGetNative(this->mWindow, &theNative)) {
        if (this->mSwapChain)
            GXLog("GX: the window has no native window now: surface released");
        ReleaseSwapChain(this);
        return;
    }
    if (theNative.mWindow != this->mNative.mWindow || theNative.mDisplay != this->mNative.mDisplay) {
        if (this->mSwapChain)
            GXLog("GX: native window %p -> %p: new surface", this->mNative.mWindow, theNative.mWindow);
        ReleaseSwapChain(this);
        this->mNative = theNative;
    }
    inSource->ForGPURead();
    static const bool sCheck = getenv("EE_GX_CHECK_PRESENT") != NULL;
    if (sCheck && inSource->mCPUValid && inSource->mMemory) {
        // diagnostic: the GPU copy about to be presented against the CPU copy (both are marked valid, so they must
        // be equal); logs the differing pixels' count and bounds, then keeps the CPU copy as it was
        static unsigned long sFrame;
        std::vector<unsigned char> theCPU(inSource->mMemory, inSource->mMemory + (size_t)inSource->mPitch * inSource->mHeight);
        inSource->mCPUValid = false;
        inSource->Download();
        unsigned long theBytes = inSource->mFormat.mBits / 8, theCount = 0;
        long theL = 1 << 30, theT = 1 << 30, theR = -1, theB = -1;
        for (unsigned long y = 0; y < inSource->mHeight; y++)
            for (unsigned long x = 0; x < inSource->mWidth; x++) {
                size_t i = (size_t)y * inSource->mPitch + x * theBytes;
                if (memcmp(&theCPU[i], inSource->mMemory + i, theBytes)) {
                    theCount++;
                    theL = std::min<long>(theL, x); theT = std::min<long>(theT, y);
                    theR = std::max<long>(theR, x); theB = std::max<long>(theB, y);
                }
            }
        memcpy(inSource->mMemory, &theCPU[0], theCPU.size());
        if (theCount || (sFrame++ % 200) == 0)
            GXLog("GX: present check: %lu pixels of %lux%lu differ GPU vs CPU (bounds %ld,%ld-%ld,%ld)", theCount,
                  inSource->mWidth, inSource->mHeight, theL, theT, theR, theB);
    }
    if (!this->mSwapChain) {
        // the wgpu surface of the window's native kind (Win32 HWND, X11 Window, Wayland surface, Metal layer, Android
        // native window)
        WGPUSurfaceDescriptor theDescriptor = {};
        WGPUSurfaceSourceWindowsHWND theWin32 = {};
        WGPUSurfaceSourceXlibWindow theX11 = {};
        WGPUSurfaceSourceWaylandSurface theWayland = {};
        WGPUSurfaceSourceMetalLayer theMetal = {};
        WGPUSurfaceSourceAndroidNativeWindow theAndroid = {};
        const PlatNativeWindow& n = this->mNative;
        switch (n.mKind) {
        case PLAT_NATIVE_WIN32:
            theWin32.chain.sType = WGPUSType_SurfaceSourceWindowsHWND;
            theWin32.hinstance = n.mDisplay;
            theWin32.hwnd = n.mWindow;
            theDescriptor.nextInChain = &theWin32.chain;
            break;
        case PLAT_NATIVE_X11:
            theX11.chain.sType = WGPUSType_SurfaceSourceXlibWindow;
            theX11.display = n.mDisplay;
            theX11.window = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(n.mWindow));
            theDescriptor.nextInChain = &theX11.chain;
            break;
        case PLAT_NATIVE_WAYLAND:
            theWayland.chain.sType = WGPUSType_SurfaceSourceWaylandSurface;
            theWayland.display = n.mDisplay;
            theWayland.surface = n.mWindow;
            theDescriptor.nextInChain = &theWayland.chain;
            break;
        case PLAT_NATIVE_METAL:
            theMetal.chain.sType = WGPUSType_SurfaceSourceMetalLayer;
            theMetal.layer = n.mWindow;
            theDescriptor.nextInChain = &theMetal.chain;
            break;
        case PLAT_NATIVE_ANDROID:
            theAndroid.chain.sType = WGPUSType_SurfaceSourceAndroidNativeWindow;
            theAndroid.window = n.mWindow;
            theDescriptor.nextInChain = &theAndroid.chain;
            break;
        default:
            return;
        }
        this->mSwapChain = wgpuInstanceCreateSurface(theCore.mInstance, &theDescriptor);
        if (!this->mSwapChain)
            return;
    }
    WGPUPresentMode theMode = WGPUPresentMode_Fifo;
    if (!inWait || getenv("EE_GX_NOVSYNC")) {
        WGPUSurfaceCapabilities theCaps = {};
        wgpuSurfaceGetCapabilities(this->mSwapChain, theCore.mAdapter, &theCaps);
        for (size_t i = 0; i < theCaps.presentModeCount; i++)
            if (theCaps.presentModes[i] == WGPUPresentMode_Immediate || theCaps.presentModes[i] == WGPUPresentMode_Mailbox)
                theMode = theCaps.presentModes[i];
        wgpuSurfaceCapabilitiesFreeMembers(theCaps);
    }
    if (this->mSwapFormat == WGPUTextureFormat_Undefined) {
        WGPUSurfaceCapabilities theCaps = {};
        wgpuSurfaceGetCapabilities(this->mSwapChain, theCore.mAdapter, &theCaps);
        this->mSwapFormat = GXChooseSwapFormat(theCaps.formats, theCaps.formatCount);
        GXLog("GX: swap chain format %d (of %d offered)", (int)this->mSwapFormat, (int)theCaps.formatCount);
        wgpuSurfaceCapabilitiesFreeMembers(theCaps);
    }
    if ((unsigned long)theClient.right != this->mSwapWidth || (unsigned long)theClient.bottom != this->mSwapHeight ||
        theMode != this->mSwapMode) {
        WGPUSurfaceConfiguration theConfig = {};
        theConfig.device = theCore.mDevice;
        theConfig.format = this->mSwapFormat;
        theConfig.usage = WGPUTextureUsage_RenderAttachment;
        theConfig.width = theClient.right;
        theConfig.height = theClient.bottom;
        theConfig.alphaMode = WGPUCompositeAlphaMode_Auto;
        theConfig.presentMode = theMode;
        wgpuSurfaceConfigure(this->mSwapChain, &theConfig);
        this->mSwapWidth = theClient.right;
        this->mSwapHeight = theClient.bottom;
        this->mSwapMode = theMode;
    }
    WGPUSurfaceTexture theTexture = {};
    double theWaitStart = FramesOn() ? FrameNow() : 0.0;
    wgpuSurfaceGetCurrentTexture(this->mSwapChain, &theTexture);
    double theWaited = FramesOn() ? FrameNow() - theWaitStart : 0.0;
    if (theTexture.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal &&
        theTexture.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) {
        if (theTexture.texture)
            wgpuTextureRelease(theTexture.texture);
        // the frame is skipped and the surface configured again (outdated: the window's size changed). A lost surface is
        // made again from the window, which a configure cannot mend (Android, after the app comes back)
        static unsigned long sFailures;
        if ((sFailures++ % 60) == 0)
            GXLog("GX: getting the frame's texture failed (status %d, %lu times)", (int)theTexture.status, sFailures);
        if (theTexture.status == WGPUSurfaceGetCurrentTextureStatus_Lost)
            ReleaseSwapChain(this);
        else if (theTexture.status != WGPUSurfaceGetCurrentTextureStatus_Timeout)
            this->mSwapWidth = 0;
        // Still drain completed GPU work on skipped frames so Metal submissions do not pile up during occlusion.
        wgpuDevicePoll(theCore.mDevice, 0, NULL);
        return;
    }
    // the frame keeps its shape in the window, with black beside it (PlatWindowGetPictureArea)
    int32_t theLeft = 0, theTop = 0, theWidth = 0, theHeight = 0;
    PlatWindowGetPictureArea(this->mWindow, &theLeft, &theTop, &theWidth, &theHeight);
    RECT theAll = {theLeft, theTop, theLeft + theWidth, theTop + theHeight};
    bool theLinear = (unsigned long)theWidth != inSource->mWidth || (unsigned long)theHeight != inSource->mHeight;
    // the pointer's picture over it (GXSetPointerOverlay): its own pixels at the window's, where the window system
    // puts its pointer for that place of the picture (its upload first: it may submit, and the uniforms follow)
    GXSurfaceData* thePointer = theWidth >= 2 && theHeight >= 2 ? PointerOverlaySurface() : NULL;
    unsigned long theOffset = BlitUniform(this->mSwapWidth, this->mSwapHeight, theAll, inSource, NULL, kGXBlitCopy, NULL,
                                          0.0f, true);
    RECT thePointerAt = {};
    unsigned long thePointerOffset = 0;
    if (thePointer) {
        thePointerAt.left = theLeft + (long)(sPointerX * (float)(theWidth - 1) + 0.5f);
        thePointerAt.top = theTop + (long)(sPointerY * (float)(theHeight - 1) + 0.5f);
        thePointerAt.right = thePointerAt.left + (long)thePointer->mWidth;
        thePointerAt.bottom = thePointerAt.top + (long)thePointer->mHeight;
        thePointerOffset = BlitUniform(this->mSwapWidth, this->mSwapHeight, thePointerAt, thePointer, NULL,
                                       kGXBlitPremultiplied, NULL, 0.0f);
    }
    theCore.EndPass();
    if (!theCore.mEncoder)
        theCore.mEncoder = wgpuDeviceCreateCommandEncoder(theCore.mDevice, NULL);
    WGPUTextureView theView = wgpuTextureCreateView(theTexture.texture, NULL);
    WGPURenderPassColorAttachment theColor = {};
    theColor.view = theView;
    theColor.depthSlice = WGPU_DEPTH_SLICE_UNDEFINED;
    theColor.loadOp = WGPULoadOp_Clear;
    theColor.storeOp = WGPUStoreOp_Store;
    theColor.clearValue.a = 1.0;
    WGPURenderPassDescriptor thePass = {};
    thePass.colorAttachmentCount = 1;
    thePass.colorAttachments = &theColor;
    theCore.mPass = wgpuCommandEncoderBeginRenderPass(theCore.mEncoder, &thePass);
    DrawBlit(this->mSwapFormat, this->mSwapWidth, this->mSwapHeight, theAll, inSource, NULL, kGXBlitCopy, NULL, 0.0f,
             theLinear, theOffset);
    if (thePointer) {
        DrawBlit(this->mSwapFormat, this->mSwapWidth, this->mSwapHeight, thePointerAt, thePointer, NULL,
                 kGXBlitPremultiplied, NULL, 0.0f, false, thePointerOffset);
        sPointerFrames++;
    }
    theCore.Submit();
    double thePresentStart = FramesOn() ? FrameNow() : 0.0;
    wgpuSurfacePresent(this->mSwapChain);
    // Drain completed GPU submissions and staging belts once per frame without blocking so wgpu-native does not
    // accumulate unbounded command/buffer state across long sessions (notably on macOS Metal).
    wgpuDevicePoll(theCore.mDevice, 0, NULL);
    wgpuTextureViewRelease(theView);
    wgpuTextureRelease(theTexture.texture);
    if (FramesOn())
        NoteFrame(theWaited + (FrameNow() - thePresentStart));   // (the swap chain's waits: acquiring and presenting)
}

GXSurface::GXSurface() : mData(new GXSurfaceData)
{
    this->mData->mOwner = this;
}

GXSurface* GXSurfaceData::NewSurface()
{
    return new GXSurface;
}

GXSurface::~GXSurface()
{
    GXSurfaceData* theData = this->mData;
    GXCore& theCore = GXGetCore();
    GXSceneForget(theData);
    if (theCore.mPassTarget == theData || theCore.mPassDepth == theData)
        theCore.EndPass();
    for (size_t i = 0; i < theData->mAttached.size(); i++)
        theData->mAttached[i]->Release();
    if (theData->mLastFrame)
        theData->mLastFrame->Release();
    if (theData->mWindowImage)
        theData->mWindowImage->Release();
    for (std::map<unsigned long, WGPUBindGroup>::iterator i = theData->mGroups.begin(); i != theData->mGroups.end(); ++i)
        theCore.ReleaseGroup(i->second);
    free(theData->mMemory);
    if (IsKeepable(theData))
        KeepTexture(theData);   // (for a new surface of its size: CreateTexture)
    if (theData->mTargetView)
        wgpuTextureViewRelease(theData->mTargetView);
    if (theData->mView)
        wgpuTextureViewRelease(theData->mView);
    if (theData->mTexture)
        wgpuTextureRelease(theData->mTexture);
    if (theData->mSwapChain)
        wgpuSurfaceRelease(theData->mSwapChain);
    delete theData;
}

unsigned long GXSurface::AddRef()
{
    GX_GUARD;
    return ++this->mData->mReferences;
}

unsigned long GXSurface::Release()
{
    GX_GUARD;
    unsigned long theCount = --this->mData->mReferences;
    if (theCount == 0)
        delete this;
    return theCount;
}

GXRESULT GXSurface::AddAttachedSurface(GXSurface* inSurface)
{
    GX_GUARD;
    if (!inSurface)
        return GXERR_INVALIDPARAMS;
    inSurface->AddRef();
    this->mData->mAttached.push_back(inSurface);
    if (inSurface->mData->mIsZ) {
        GXCore& theCore = GXGetCore();
        if (theCore.mPassTarget == this->mData)
            theCore.EndPass();
        this->mData->mDepth = inSurface->mData;
    }
    return GX_OK;
}

GXRESULT GXSurface::DeleteAttachedSurface(unsigned long inFlags, GXSurface* inSurface)
{
    GX_GUARD;
    std::vector<GXSurface*>& theAttached = this->mData->mAttached;
    std::vector<GXSurface*>::iterator theFound = std::find(theAttached.begin(), theAttached.end(), inSurface);
    if (theFound == theAttached.end())
        return GXERR_NOTFOUND;
    theAttached.erase(theFound);
    if (this->mData->mDepth == inSurface->mData) {
        GXCore& theCore = GXGetCore();
        if (theCore.mPassTarget == this->mData)
            theCore.EndPass();
        this->mData->mDepth = NULL;
    }
    inSurface->Release();
    return GX_OK;
}

GXRESULT GXSurface::GetAttachedSurface(GXSCAPS* inCaps, GXSurface** outSurface)
{
    GX_GUARD;
    *outSurface = NULL;
    for (size_t i = 0; i < this->mData->mAttached.size(); i++) {
        GXSurfaceData* theData = this->mData->mAttached[i]->mData;
        bool theMatch = (inCaps->dwCaps & GXSCAPS_ZBUFFER) ? theData->mIsZ :
                        (inCaps->dwCaps & GXSCAPS_MIPMAP) ? theData->mMipTop != NULL :
                        (inCaps->dwCaps & GXSCAPS_FLIP) ? !theData->mIsZ && !theData->mMipTop : false;
        if (theMatch) {
            *outSurface = this->mData->mAttached[i];
            (*outSurface)->AddRef();
            return GX_OK;
        }
    }
    return GXERR_NOTFOUND;
}

// DirectDraw Blt on the CPU: nearest-neighbour stretch, source colour key compared in the source format
// The mode of a blit with the source's colour key: a source that is stretched is smoothed (the game's mouse pointer
// at a scale), unless the textures are not filtered (GXEFFECT_TEXTUREFILTER)
static GXBlitMode KeyedMode(const RECT& inDestination, const RECT& inSourceRect)
{
    bool theStretched = inDestination.right - inDestination.left != inSourceRect.right - inSourceRect.left ||
                        inDestination.bottom - inDestination.top != inSourceRect.bottom - inSourceRect.top;
    return theStretched && GXGetEffects().mTextureFilter ? kGXBlitKeyedSmooth : kGXBlitKeyed;
}

static void CPUBlt(GXSurfaceData* inTarget, const RECT& inDestination, GXSurfaceData* inSource, const RECT& inSourceRect,
                   bool inKeyed)
{
    long theDW = inDestination.right - inDestination.left, theDH = inDestination.bottom - inDestination.top;
    long theSW = inSourceRect.right - inSourceRect.left, theSH = inSourceRect.bottom - inSourceRect.top;
    if (theDW <= 0 || theDH <= 0 || theSW <= 0 || theSH <= 0)
        return;
    bool theSame = inTarget->mFormat.mBits == inSource->mFormat.mBits &&
                   !memcmp(inTarget->mFormat.mMask, inSource->mFormat.mMask, sizeof(inTarget->mFormat.mMask));
    unsigned long theBytes = inTarget->mFormat.mBits / 8;
    if (theSame && !inKeyed && theDW == theSW && theDH == theSH && inSource != inTarget) {
        for (long y = 0; y < theDH; y++)
            memcpy(inTarget->mMemory + (size_t)(inDestination.top + y) * inTarget->mPitch + inDestination.left * theBytes,
                   inSource->mMemory + (size_t)(inSourceRect.top + y) * inSource->mPitch + inSourceRect.left * theBytes,
                   theDW * theBytes);
        return;
    }
    unsigned long theKeyMask = ~inSource->mFormat.mMask[3];
    for (long y = 0; y < theDH; y++) {
        long theSY = inSourceRect.top + (long)((long long)y * theSH / theDH);
        if (theSY < 0 || theSY >= (long)inSource->mHeight || inDestination.top + y < 0 ||
            inDestination.top + y >= (long)inTarget->mHeight)
            continue;
        for (long x = 0; x < theDW; x++) {
            long theSX = inSourceRect.left + (long)((long long)x * theSW / theDW);
            long theX = inDestination.left + x;
            if (theSX < 0 || theSX >= (long)inSource->mWidth || theX < 0 || theX >= (long)inTarget->mWidth)
                continue;
            unsigned long thePixel = inSource->ReadPixel(theSX, theSY);
            if (inKeyed && (thePixel & theKeyMask) == (inSource->mKey & theKeyMask))
                continue;
            if (!theSame) {
                unsigned char theBGRA[4];
                inSource->mFormat.ToBGRA(thePixel, theBGRA);
                thePixel = inTarget->mFormat.FromBGRA(theBGRA);
            }
            inTarget->WritePixel(theX, inDestination.top + y, thePixel);
        }
    }
}

static RECT Whole(GXSurfaceData* inSurface)
{
    RECT theRect = {0, 0, (long)inSurface->mWidth, (long)inSurface->mHeight};
    return theRect;
}

static RECT Clip(const RECT& inRect, GXSurfaceData* inSurface)
{
    RECT theRect = inRect;
    theRect.left = std::max<LONG>(theRect.left, 0);
    theRect.top = std::max<LONG>(theRect.top, 0);
    theRect.right = std::min<LONG>(theRect.right, (LONG)inSurface->mWidth);
    theRect.bottom = std::min<LONG>(theRect.bottom, (LONG)inSurface->mHeight);
    return theRect;
}

// Whether a frame is of the size of the picture its window is set to show (PlatWindowSetPictureSize). One of another
// size was drawn before the game's size changed, in a window whose edge the user drags: it is not shown. Showing it
// would set the window's swap chain up for it, and again for the frame at the new size, which follows at once
static bool IsPicture(GXSurfaceData* inPrimary, GXSurfaceData* inFrame)
{
    int32_t theWidth = 0, theHeight = 0;
    if (inPrimary->mWindow)
        PlatWindowGetPictureSize(inPrimary->mWindow, &theWidth, &theHeight);
    return theWidth <= 0 || theHeight <= 0 ||
           ((unsigned long)theWidth == inFrame->mWidth && (unsigned long)theHeight == inFrame->mHeight);
}

static const uint32_t kFrameFlowMilliseconds = 50;   // frames less than this apart follow one another (PrimaryBlt)

// A blit to the window (the primary surface). A whole frame (the back buffer at the client origin) is presented as it
// is and remembered. Anything smaller (the mouse pointer the game draws straight onto the screen while a mode change
// has no frame yet) goes onto a copy of the last frame at its place, and that copy is presented: as DirectDraw drew
// it into the visible screen, instead of stretching the small source over the whole window.
static GXRESULT PrimaryBlt(GXSurfaceData* inPrimary, RECT* inDestination, GXSurface* inSource, RECT* inSourceRect,
                           bool inKeyed)
{
    GXSurfaceData* theSource = inSource->mData;
    RECT theSourceRect = inSourceRect ? *inSourceRect : Whole(theSource);
    long theWidth = theSourceRect.right - theSourceRect.left, theHeight = theSourceRect.bottom - theSourceRect.top;
    // a frame fills the window (the back buffer is the client size; at least half of it in each direction, so a
    // window resized before the next mode change still counts); the pointer is a whole 32x32 source, not a frame
    int32_t theClientWidth = 0, theClientHeight = 0;
    if (inPrimary->mWindow)
        PlatWindowGetClientSize(inPrimary->mWindow, &theClientWidth, &theClientHeight);
    bool theFrame = theSourceRect.left == 0 && theSourceRect.top == 0 && theWidth == (long)theSource->mWidth &&
                    theHeight == (long)theSource->mHeight && theWidth * 2 >= theClientWidth &&
                    theHeight * 2 >= theClientHeight;
    if (theFrame) {
        if (inDestination) {
            inPrimary->mOriginX = inDestination->left;
            inPrimary->mOriginY = inDestination->top;
        }
        inSource->AddRef();
        if (inPrimary->mLastFrame)
            inPrimary->mLastFrame->Release();
        inPrimary->mLastFrame = inSource;
        // the copy the smaller blits go onto is taken now, from the frame as it is shown. The frame is the game's back
        // buffer, which is drawn into again before the next small blit: copied then, it could be half drawn
        GXSurfaceData* theCopy = inPrimary->mWindowImage ? inPrimary->mWindowImage->mData : NULL;
        inPrimary->mWindowImageCurrent = theCopy && theCopy->mWidth == theSource->mWidth &&
                                         theCopy->mHeight == theSource->mHeight;
        if (inPrimary->mWindowImageCurrent)
            GXBlit(theCopy, Whole(theCopy), theSource, &theSourceRect, kGXBlitCopy, NULL, 0.0f, false);
        if (IsPicture(inPrimary, theSource)) {
            inPrimary->mLastFrameTime = PlatTimeMilliseconds();
            inPrimary->Present(theSource, true);
        }
        return GX_OK;
    }
    GXSurfaceData* theLast = inPrimary->mLastFrame ? inPrimary->mLastFrame->mData : NULL;
    if (!theLast || theWidth <= 0 || theHeight <= 0 || !IsPicture(inPrimary, theLast))
        return GX_OK;   // nothing shown yet to draw into, or a frame of the size before
    GXSurfaceData* theImage = inPrimary->mWindowImage ? inPrimary->mWindowImage->mData : NULL;
    if (!theImage || theImage->mWidth != theLast->mWidth || theImage->mHeight != theLast->mHeight) {
        if (inPrimary->mWindowImage)
            inPrimary->mWindowImage->Release();
        GXSurface* theSurface = GXSurfaceData::NewSurface();
        theImage = theSurface->mData;
        theImage->mWidth = theLast->mWidth;
        theImage->mHeight = theLast->mHeight;
        GXPIXELFORMAT theFormat = {sizeof(GXPIXELFORMAT), GXPF_RGB | GXPF_ALPHAPIXELS, 0, 32, 0xff0000, 0xff00, 0xff,
                                   0xff000000};
        theImage->mPixelFormat = theFormat;
        theImage->mFormat.Set(theFormat);
        theImage->mIsRenderTarget = true;
        if (!theImage->CreateTexture()) {
            theSurface->Release();
            inPrimary->mWindowImage = NULL;
            return GX_OK;
        }
        theImage->mCPUValid = false;
        theImage->mGPUValid = true;
        inPrimary->mWindowImage = theSurface;
        inPrimary->mWindowImageCurrent = false;
    }
    if (!inPrimary->mWindowImageCurrent) {
        RECT theAll = Whole(theLast);
        GXBlit(theImage, Whole(theImage), theLast, &theAll, kGXBlitCopy, NULL, 0.0f, false);
        inPrimary->mWindowImageCurrent = true;
    }
    RECT theDestination = inDestination ? *inDestination : Whole(theImage);
    if (inDestination) {   // screen coordinates -> the frame's
        theDestination.left -= inPrimary->mOriginX;
        theDestination.right -= inPrimary->mOriginX;
        theDestination.top -= inPrimary->mOriginY;
        theDestination.bottom -= inPrimary->mOriginY;
    }
    if (theSource != theImage)
        GXBlit(theImage, theDestination, theSource, &theSourceRect,
               inKeyed ? KeyedMode(theDestination, theSourceRect) : kGXBlitCopy, NULL, 0.0f, false);
    // while the game's frames follow one another the pointer is drawn on each of them, and what is drawn here is not
    // shown: shown in between, it takes a frame's turn at the screen (with the wait for the vertical sync a second
    // has as many turns as the screen has refreshes) and shows the frame before once more
    if (PlatTimeMilliseconds() - inPrimary->mLastFrameTime < kFrameFlowMilliseconds)
        return GX_OK;
    inPrimary->Present(theImage, true);
    return GX_OK;
}

GXRESULT GXSurface::Blt(RECT* inDestination, GXSurface* inSource, RECT* inSourceRect, unsigned long inFlags, GXBLTFX* inFX)
{
    GX_GUARD;
    GXSurfaceData* theTarget = this->mData;
    if (theTarget->mIsZ)
        return GXERR_UNSUPPORTED;
    if (inFlags & GXBLT_COLORFILL) {
        if (theTarget->mIsPrimary)
            return GX_OK;
        RECT theRect = Clip(inDestination ? *inDestination : Whole(theTarget), theTarget);
        if (theRect.right <= theRect.left || theRect.bottom <= theRect.top)
            return GX_OK;
        unsigned long theFill = inFX ? inFX->dwFillColor : 0;
        if (!GPUPreferred(theTarget)) {
            theTarget->ForCPUWrite();
            for (long y = theRect.top; y < theRect.bottom; y++)
                for (long x = theRect.left; x < theRect.right; x++)
                    theTarget->WritePixel(x, y, theFill);
        } else {
            unsigned char theBGRA[4];
            theTarget->mFormat.ToBGRA(theFill, theBGRA);
            float theColor[4] = {theBGRA[2] / 255.0f, theBGRA[1] / 255.0f, theBGRA[0] / 255.0f, theBGRA[3] / 255.0f};
            GXBlit(theTarget, theRect, NULL, NULL, kGXBlitFill, theColor, 0.0f, false);
        }
        return GX_OK;
    }
    if (!inSource)
        return GXERR_INVALIDPARAMS;
    GXSurfaceData* theSource = inSource->mData;
    if (theTarget->mIsPrimary)   // windowed presentation
        return PrimaryBlt(theTarget, inDestination, inSource, inSourceRect, (inFlags & GXBLT_KEYSRC) && theSource->mHasKey);
    if (theSource->mIsPrimary) {
        // a copy from the primary reads what the window shows, as DirectDraw read the screen (the mouse-pointer
        // thread saves the screen under the pointer so): the window image while it holds partial blits, else the
        // last whole frame, in that frame's coordinates. With nothing shown here (none yet, or full screen, whose
        // Flip presents without PrimaryBlt) the target is left as it was. The primary has no texture: sampling it
        // drew white.
        GXSurfaceData* theShown = theSource->mWindowImageCurrent && theSource->mWindowImage ?
            theSource->mWindowImage->mData : theSource->mLastFrame ? theSource->mLastFrame->mData : NULL;
        if (!theShown || theShown == theTarget)
            return GX_OK;
        RECT theShownRect = inSourceRect ? *inSourceRect : Whole(theShown);
        if (inSourceRect) {   // screen coordinates -> the frame's
            theShownRect.left -= theSource->mOriginX;
            theShownRect.right -= theSource->mOriginX;
            theShownRect.top -= theSource->mOriginY;
            theShownRect.bottom -= theSource->mOriginY;
        }
        GXBlit(theTarget, inDestination ? *inDestination : Whole(theTarget), theShown, &theShownRect, kGXBlitCopy, NULL,
               0.0f, false);
        return GX_OK;
    }
    RECT theSourceRect = inSourceRect ? *inSourceRect : Whole(theSource);
    RECT theDestination = inDestination ? *inDestination : Whole(theTarget);
    bool theKeyed = (inFlags & GXBLT_KEYSRC) && theSource->mHasKey;
    if (!GPUPreferred(theTarget) && theSource->mCPUValid && theSource->mMemory && theSource != theTarget) {
        theTarget->ForCPUWrite();
        CPUBlt(theTarget, theDestination, theSource, theSourceRect, theKeyed);
    } else if (theSource == theTarget) {
        // overlapping copy inside one surface: through the CPU
        theSource->ForCPUWrite();
        std::vector<unsigned char> theCopy((size_t)theSource->mPitch * theSource->mHeight);
        memcpy(&theCopy[0], theSource->mMemory, theCopy.size());
        GXSurfaceData theTemporary = *theSource;
        theTemporary.mMemory = &theCopy[0];
        CPUBlt(theTarget, theDestination, &theTemporary, theSourceRect, theKeyed);
        theTemporary.mMemory = NULL;
        theTemporary.mAttached.clear();
        theTemporary.mGroups.clear();
        theTemporary.mTexture = NULL;
        theTemporary.mView = theTemporary.mTargetView = NULL;
        theTemporary.mSwapChain = NULL;
    } else
        GXBlit(theTarget, theDestination, theSource, &theSourceRect,
               theKeyed ? KeyedMode(theDestination, theSourceRect) : kGXBlitCopy, NULL, 0.0f, false);
    return GX_OK;
}

GXRESULT GXSurface::Flip(GXSurface* inOverride, unsigned long inFlags)
{
    GX_GUARD;
    GXSurfaceData* theBack = NULL;
    for (size_t i = 0; i < this->mData->mAttached.size(); i++)
        if (!this->mData->mAttached[i]->mData->mIsZ)
            theBack = this->mData->mAttached[i]->mData;
    if (theBack)
        this->mData->Present(theBack, !(inFlags & GXFLIP_NOVSYNC));
    return GX_OK;
}

GXRESULT GXSurface::Lock(RECT* inRect, GXSURFACEDESC* outDescription, unsigned long inFlags, HANDLE inEvent)
{
    GX_GUARD;
    GXSurfaceData* theData = this->mData;
    if (theData->mIsPrimary || theData->mIsZ)
        return GXERR_UNSUPPORTED;
    if (inFlags & (GXLOCK_WRITEONLY | GXLOCK_DISCARDCONTENTS))
        theData->mCPUValid = true;   // the old pixels are not wanted
    theData->ForCPURead();
    if (!theData->mMemory)
        return GXERR_OUTOFMEMORY;
    theData->mLocked = true;
    this->GetSurfaceDesc(outDescription);
    outDescription->lpSurface = theData->mMemory;
    if (inRect)
        outDescription->lpSurface = theData->mMemory + (size_t)inRect->top * theData->mPitch +
                                    inRect->left * (theData->mFormat.mBits / 8);
    return GX_OK;
}

GXRESULT GXSurface::Unlock(RECT* inRect)
{
    GX_GUARD;
    if (!this->mData->mLocked)
        return GXERR_NOTLOCKED;
    this->mData->mLocked = false;
    this->mData->ForCPUWrite();
    return GX_OK;
}

GXRESULT GXSurface::SetColorKey(unsigned long inFlags, GXCOLORKEY* inKey)
{
    GX_GUARD;
    if (inKey) {
        bool theChanged = !this->mData->mHasKey || this->mData->mKey != inKey->dwColorSpaceLowValue;
        this->mData->mHasKey = true;
        this->mData->mKey = inKey->dwColorSpaceLowValue;
        if (theChanged && this->mData->mIsTexture) {   // the key is baked into the texture's alpha
            this->mData->ForCPURead();
            this->mData->mGPUValid = false;
        }
    } else
        this->mData->mHasKey = false;
    return GX_OK;
}

GXRESULT GXSurface::GetSurfaceDesc(GXSURFACEDESC* outDescription)
{
    GX_GUARD;
    memset(outDescription, 0, sizeof(*outDescription));
    outDescription->dwSize = sizeof(*outDescription);
    outDescription->dwFlags = GXSD_CAPS | GXSD_WIDTH | GXSD_HEIGHT | GXSD_PIXELFORMAT;
    outDescription->dwWidth = this->mData->mWidth;
    outDescription->dwHeight = this->mData->mHeight;
    outDescription->lPitch = this->mData->mPitch ? this->mData->mPitch :
                             (long)((this->mData->mWidth * (this->mData->mFormat.mBits / 8) + 3) & ~3u);
    outDescription->ddpfPixelFormat = this->mData->mPixelFormat;
    outDescription->ddsCaps.dwCaps = this->mData->mCaps;
    outDescription->ddsCaps.dwCaps2 = this->mData->mCaps2;
    return GX_OK;
}

GXRESULT GXSurface::Restore()
{
    return GX_OK;
}

GXRESULT GXSurface::IsLost()
{
    return GX_OK;
}

bool GXSurface::IsGPUResident() const
{
    GX_GUARD;
    return !this->mData->mCPUValid;
}

// The texts drawn onto GPU-resident surfaces, by their keys (GXSurface::DrawText): the interface draws its labels
// again every frame, and drawing a text glyph by glyph into a texture of its own costs far more than blending it from
// one kept. A text no frame has used for a while goes when there are many: by the frames shown (Present), not by the
// encoders submitted, of which a frame may have several (each would make every text on the screen old)
struct GXKeptText {
    GXSurfaceData* mText;           // NULL: the text draws nothing there
    unsigned long long mUsedFrame;
};
static std::unordered_map<std::string, GXKeptText> sKeptTexts;
static const size_t kMaximumKeptTexts = 2048;
static const unsigned long long kKeptTextFrames = 60;   // the frames a text no frame drew is kept for
// (the frames: GXCore::mFramesShown, counted by Present)

static void ReleaseText(GXSurfaceData* inText)
{
    if (inText == NULL)
        return;
    for (std::map<unsigned long, WGPUBindGroup>::iterator i = inText->mGroups.begin(); i != inText->mGroups.end(); ++i)
        GXGetCore().ReleaseGroup(i->second);
    wgpuTextureViewRelease(inText->mTargetView);
    wgpuTextureViewRelease(inText->mView);
    wgpuTextureRelease(inText->mTexture);
    delete inText;
}

GXRESULT GXSurface::DrawText(const RECT& inBounds, TextCallback inDraw, void* inContext, const char* inKey,
                             size_t inKeyLength, const RECT* inShow)
{
    GX_GUARD;
    GXSurfaceData* theTarget = this->mData;
    RECT theBounds = Clip(inBounds, theTarget);
    long theWidth = theBounds.right - theBounds.left, theHeight = theBounds.bottom - theBounds.top;
    if (theWidth <= 0 || theHeight <= 0)
        return GX_OK;
    if (theTarget->mIsPrimary || theTarget->mIsZ)
        return GXERR_UNSUPPORTED;
    // the part put on the surface (the source: its place in the bounds)
    RECT theShow = theBounds;
    if (inShow != NULL && !theTarget->mCPUValid) {
        theShow.left = (std::max)(theShow.left, inShow->left);
        theShow.top = (std::max)(theShow.top, inShow->top);
        theShow.right = (std::min)(theShow.right, inShow->right);
        theShow.bottom = (std::min)(theShow.bottom, inShow->bottom);
        if (theShow.right <= theShow.left || theShow.bottom <= theShow.top)
            return GX_OK;
    }
    RECT theSource = {theShow.left - theBounds.left, theShow.top - theBounds.top, theShow.right - theBounds.left,
                      theShow.bottom - theBounds.top};
    std::string theKey;
    if (!theTarget->mCPUValid && inKey != NULL) {
        // the key, and what the surface's edge cut off the bounds
        char thePlace[64];
        int n = snprintf(thePlace, sizeof(thePlace), "%ld %ld %ld %ld|", theBounds.left - inBounds.left,
                         theBounds.top - inBounds.top, theWidth, theHeight);
        theKey.assign(thePlace, n);
        theKey.append(inKey, inKeyLength);
        std::unordered_map<std::string, GXKeptText>::iterator theKept = sKeptTexts.find(theKey);
        if (theKept != sKeptTexts.end()) {
            theKept->second.mUsedFrame = GXGetCore().mFramesShown;
            if (theKept->second.mText != NULL)
                GXBlit(theTarget, theShow, theKept->second.mText, &theSource, kGXBlitPremultiplied, NULL, 0.0f, false);
            return GX_OK;
        }
    }
    std::vector<unsigned char> theBits((size_t)theWidth * theHeight * 4);
    PlatFontTarget theDraw = {&theBits[0], (int32_t)(theWidth * 4), (int32_t)theWidth, (int32_t)theHeight, 0};
    if (!theTarget->mCPUValid) {
        // GPU-resident (a render target drawn into): the text goes onto a transparent buffer as premultiplied colour
        // and coverage, which is blended onto the GPU copy (no read-back)
        theDraw.mFlags = PLAT_FONT_TARGET_PREMULTIPLIED;
        if (!inDraw(theDraw, theBounds.left, theBounds.top, inContext))
            return GXERR_GENERIC;
        bool theAny = false;
        for (size_t i = 3; i < theBits.size() && !theAny; i += 4)
            theAny = theBits[i] != 0;
        if (!theKey.empty() && sKeptTexts.size() >= kMaximumKeptTexts)
            for (std::unordered_map<std::string, GXKeptText>::iterator i = sKeptTexts.begin(); i != sKeptTexts.end();)
                if (i->second.mUsedFrame + kKeptTextFrames < GXGetCore().mFramesShown) {
                    ReleaseText(i->second.mText);
                    i = sKeptTexts.erase(i);
                } else
                    ++i;
        if (!theAny) {
            if (!theKey.empty()) {
                GXKeptText theNone = {NULL, GXGetCore().mFramesShown};
                sKeptTexts[theKey] = theNone;
            }
            return GX_OK;
        }
        GXSurfaceData* theText = new GXSurfaceData;
        theText->mWidth = theWidth;
        theText->mHeight = theHeight;
        GXPIXELFORMAT theFormat = {sizeof(GXPIXELFORMAT), GXPF_RGB | GXPF_ALPHAPIXELS, 0, 32, 0xff0000, 0xff00, 0xff,
                                   0xff000000};
        theText->mPixelFormat = theFormat;
        theText->mFormat.Set(theFormat);
        theText->mMemory = &theBits[0];
        theText->mPitch = theWidth * 4;
        theText->mGPUValid = false;
        theText->Upload();
        GXBlit(theTarget, theShow, theText, &theSource, kGXBlitPremultiplied, NULL, 0.0f, false);
        theText->mMemory = NULL;
        if (!theKey.empty()) {
            GXKeptText theKept = {theText, GXGetCore().mFramesShown};
            sKeptTexts[theKey] = theKept;
        } else
            ReleaseText(theText);
        return GX_OK;
    }
    // the CPU copy: the text draws onto a 32-bit copy of the bounds and the pixels it changed are written back in the
    // surface's format (alpha opaque), as the original's GDI text on the surface's DC
    if (!theTarget->AllocateMemory())   // a new CPU-side surface has no memory until first used
        return GXERR_OUTOFMEMORY;
    for (long y = 0; y < theHeight; y++)
        for (long x = 0; x < theWidth; x++)
            theTarget->mFormat.ToBGRA(theTarget->ReadPixel(theBounds.left + x, theBounds.top + y),
                                      &theBits[((size_t)y * theWidth + x) * 4]);
    std::vector<unsigned char> theBefore(theBits);
    if (!inDraw(theDraw, theBounds.left, theBounds.top, inContext))
        return GXERR_GENERIC;
    for (long y = 0; y < theHeight; y++)
        for (long x = 0; x < theWidth; x++) {
            size_t i = ((size_t)y * theWidth + x) * 4;
            if (memcmp(&theBefore[i], &theBits[i], 3)) {
                theBits[i + 3] = 255;
                theTarget->WritePixel(theBounds.left + x, theBounds.top + y, theTarget->mFormat.FromBGRA(&theBits[i]));
            }
        }
    theTarget->ForCPUWrite();
    return GX_OK;
}

// ---- vertex buffers

GXVertexBuffer::GXVertexBuffer() : mVertices(NULL), mStride(0), mCount(0), mGPUBuffer(NULL), mReferences(1)
{
}

GXVertexBuffer::~GXVertexBuffer()
{
    if (this->mGPUBuffer)
        GXGetCore().ReleaseBuffer(this->mGPUBuffer);
    free(this->mVertices);
}

// the size of a vertex buffer's GPU copy: its vertices, in whole words
static unsigned long GPUBytes(const GXVertexBuffer* inBuffer)
{
    return (inBuffer->mStride * inBuffer->mCount + 3) & ~3u;
}

// gives the GPU's copy the vertices in memory (the queue writes it before the commands that are submitted next)
static void UploadVertexBuffer(GXVertexBuffer* inBuffer)
{
    unsigned long theBytes = GPUBytes(inBuffer);
    if (inBuffer->mGPUBuffer && theBytes)
        wgpuQueueWriteBuffer(GXGetCore().mQueue, inBuffer->mGPUBuffer, 0, inBuffer->mVertices, theBytes);
}

GXRESULT GXVertexBuffer::Optimize(GXDevice* inDevice, unsigned long inFlags)
{
    GX_GUARD;
    if (!this->mGPUBuffer) {
        unsigned long theBytes = GPUBytes(this);
        if (!theBytes)
            return GXERR_INVALIDPARAMS;
        this->mGPUBuffer = CreateBuffer(theBytes, WGPUBufferUsage_Vertex);
        if (!this->mGPUBuffer)
            return GXERR_GENERIC;
    }
    UploadVertexBuffer(this);
    return GX_OK;
}

unsigned long GXVertexBuffer::AddRef()
{
    GX_GUARD;
    return ++this->mReferences;
}

unsigned long GXVertexBuffer::Release()
{
    GX_GUARD;
    unsigned long theCount = --this->mReferences;
    if (!theCount)
        delete this;
    return theCount;
}

GXRESULT GXVertexBuffer::Lock(unsigned long inFlags, void** outData, unsigned long* outSize)
{
    *outData = this->mVertices;
    if (outSize)
        *outSize = this->mStride * this->mCount;
    return GX_OK;
}

GXRESULT GXVertexBuffer::Unlock()
{
    GX_GUARD;
    UploadVertexBuffer(this);   // (an optimized buffer's GPU copy; nothing else)
    return GX_OK;
}

GXRESULT GXVertexBuffer::UnlockRange(unsigned long inFirst, unsigned long inCount)
{
    GX_GUARD;
    if (inFirst + inCount > this->mCount)
        return GXERR_INVALIDPARAMS;
    unsigned long theStart = inFirst * this->mStride & ~3u;   // (whole words: the copy's ends rounded out)
    unsigned long theEnd = std::min(((inFirst + inCount) * this->mStride + 3) & ~3u, GPUBytes(this));
    if (this->mGPUBuffer && theEnd > theStart)
        wgpuQueueWriteBuffer(GXGetCore().mQueue, this->mGPUBuffer, theStart, this->mVertices + theStart,
                             theEnd - theStart);
    return GX_OK;
}

// ---- the display object

static const GXPIXELFORMAT kXRGB32 = {sizeof(GXPIXELFORMAT), GXPF_RGB, 0, 32, 0x00ff0000, 0x0000ff00, 0x000000ff, 0};
static const GXPIXELFORMAT kRGB565 = {sizeof(GXPIXELFORMAT), GXPF_RGB, 0, 16, 0xf800, 0x07e0, 0x001f, 0};

static void DesktopSize(unsigned long& outWidth, unsigned long& outHeight)
{
    int32_t theWidth = 0, theHeight = 0;
    PlatWindowGetDisplaySize(NULL, &theWidth, &theHeight);   // the primary display (the window system is started)
    outWidth = (unsigned long)theWidth;
    outHeight = (unsigned long)theHeight;
    if (!outWidth || !outHeight) {
        outWidth = 1024;
        outHeight = 768;
    }
}

GXDirectDraw::GXDirectDraw() : mReferences(1), mWindow(NULL), mCooperativeFlags(0), mModeBitCount(32)
{
    DesktopSize(this->mModeWidth, this->mModeHeight);
}

GXDirectDraw::~GXDirectDraw()
{
}

GXRESULT GXDirectDrawCreate(GUID* inGUID, GXDirectDraw** outDirectDraw)
{
    GX_GUARD;
    *outDirectDraw = NULL;
    if (!GXGetCore().Start())
        return GXERR_GENERIC;
    *outDirectDraw = new GXDirectDraw;
    return GX_OK;
}

const char* GXGetRendererName()
{
    GX_GUARD;
    static std::string sName;
    sName = "WebGPU";
    if (GXGetCore().Start()) {
        const char* theBackend = NULL;
        switch (GXGetCore().mInfo.backendType) {
        case WGPUBackendType_D3D11: theBackend = "Direct3D 11"; break;
        case WGPUBackendType_D3D12: theBackend = "Direct3D 12"; break;
        case WGPUBackendType_Metal: theBackend = "Metal"; break;
        case WGPUBackendType_Vulkan: theBackend = "Vulkan"; break;
        case WGPUBackendType_OpenGL: theBackend = "OpenGL"; break;
        case WGPUBackendType_OpenGLES: theBackend = "OpenGL ES"; break;
        default: break;
        }
        if (theBackend != NULL)
            sName = std::string("WebGPU (") + theBackend + ")";
    }
    return sName.c_str();
}

GXRESULT GXDirectDrawEnumerateEx(GXDDENUMCALLBACKEX inCallback, void* inContext, unsigned long inFlags)
{
    // a display for each adapter of the list (GX.h), under its own name: one of them draws (GXGetActiveAdapter),
    // whichever display is asked for
    char theName[] = "display";
    static char sPrimaryDisplay;   // the token of the displays (DirectDraw's HMONITOR)
    unsigned long theCount = GXGetAdapterCount();
    for (unsigned long i = 0; i < theCount; i++) {
        std::string theAdapter = GXGetAdapterName(i);
        inCallback(NULL, &theAdapter[0], theName, inContext, &sPrimaryDisplay);
    }
    return GX_OK;
}

unsigned long GXDirectDraw::AddRef()
{
    GX_GUARD;
    return ++this->mReferences;
}

unsigned long GXDirectDraw::Release()
{
    GX_GUARD;
    unsigned long theCount = --this->mReferences;
    if (!theCount)
        delete this;
    return theCount;
}

GXRESULT GXDirectDraw::QueryInterface(GXIID inIID, void** outObject)
{
    if (inIID != GXIID_Direct3D7) {
        *outObject = NULL;
        return GXERR_UNSUPPORTED;
    }
    this->AddRef();
    *outObject = this;
    return GX_OK;
}

GXRESULT GXDirectDraw::GetCaps(GXCAPS* outCaps, GXCAPS* outHELCaps)
{
    if (outCaps) {
        outCaps->dwCaps = GXCAPS_3D;
        outCaps->dwFXCaps = GXFXCAPS_BLTARITHSTRETCHY | GXFXCAPS_BLTSHRINKX | GXFXCAPS_BLTSHRINKY |
                            GXFXCAPS_BLTSTRETCHX | GXFXCAPS_BLTSTRETCHY;
    }
    if (outHELCaps) {
        outHELCaps->dwCaps = 0;
        outHELCaps->dwFXCaps = 0;
    }
    return GX_OK;
}

GXRESULT GXDirectDraw::EnumDisplayModes(unsigned long inFlags, GXSURFACEDESC* inFilter, void* inContext,
                                        GXENUMMODESCALLBACK inCallback)
{
    // The modes come from the display. The fixed sizes (4:3, 16:9 and three others) are offered when they fit it;
    // 640x480 and 800x600 whatever the display (the menus' and the start-up probe's sizes). From the display's own
    // size: itself (always a mode: the screen's current mode is looked up among them); its half, third and quarter,
    // the only smaller sizes whose every pixel covers a whole block of the display's, down to 720 lines; and the 4:3
    // and the 16:9 size of the display's own height, when that width is a whole number. In 16 and 32 bits.
    static const unsigned long kSizes[][2] = {
        {640, 480}, {800, 600}, {1024, 768}, {1152, 864}, {1280, 960}, {1600, 1200},           // 4:3
        {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160},                    // 16:9
        {1366, 768}, {1280, 1024}, {1920, 1200}};
    unsigned long theDesktopWidth, theDesktopHeight;
    DesktopSize(theDesktopWidth, theDesktopHeight);
    std::vector<std::pair<unsigned long, unsigned long> > theSizes;
    for (size_t i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); i++)
        if ((kSizes[i][0] <= theDesktopWidth && kSizes[i][1] <= theDesktopHeight) || kSizes[i][0] <= 800)
            theSizes.push_back(std::make_pair(kSizes[i][0], kSizes[i][1]));
    for (unsigned long theDivisor = 1; theDivisor <= 4; theDivisor++) {
        std::pair<unsigned long, unsigned long> theSize(theDesktopWidth / theDivisor, theDesktopHeight / theDivisor);
        if ((theDivisor == 1 || (theDesktopWidth % theDivisor == 0 && theDesktopHeight % theDivisor == 0 && theSize.second >= 720)) &&
            std::find(theSizes.begin(), theSizes.end(), theSize) == theSizes.end())
            theSizes.push_back(theSize);
    }
    static const unsigned long kShapes[][2] = {{4, 3}, {16, 9}};
    for (size_t i = 0; i < 2; i++) {
        std::pair<unsigned long, unsigned long> theSize(theDesktopHeight * kShapes[i][0] / kShapes[i][1], theDesktopHeight);
        if (theDesktopHeight * kShapes[i][0] % kShapes[i][1] == 0 && theSize.first <= theDesktopWidth &&
            theSize.second >= 720 && std::find(theSizes.begin(), theSizes.end(), theSize) == theSizes.end())
            theSizes.push_back(theSize);
    }
    for (int theDepth = 0; theDepth < 2; theDepth++)
        for (size_t i = 0; i < theSizes.size(); i++) {
            unsigned long theWidth = theSizes[i].first;
            unsigned long theHeight = theSizes[i].second;
            GXSURFACEDESC theMode = {};
            theMode.dwSize = sizeof(theMode);
            theMode.dwFlags = GXSD_WIDTH | GXSD_HEIGHT | GXSD_PIXELFORMAT;
            theMode.dwWidth = theWidth;
            theMode.dwHeight = theHeight;
            theMode.dwRefreshRate = 60;
            theMode.ddpfPixelFormat = theDepth ? kXRGB32 : kRGB565;
            if (inCallback(&theMode, inContext) == GXENUMRET_CANCEL)
                return GX_OK;
        }
    return GX_OK;
}

GXRESULT GXDirectDraw::GetDisplayMode(GXSURFACEDESC* outMode)
{
    memset(outMode, 0, sizeof(*outMode));
    outMode->dwSize = sizeof(*outMode);
    outMode->dwFlags = GXSD_WIDTH | GXSD_HEIGHT | GXSD_PIXELFORMAT;
    outMode->dwWidth = this->mModeWidth;
    outMode->dwHeight = this->mModeHeight;
    outMode->dwRefreshRate = 60;
    outMode->ddpfPixelFormat = this->mModeBitCount == 16 ? kRGB565 : kXRGB32;
    return GX_OK;
}

GXRESULT GXDirectDraw::SetDisplayMode(unsigned long inWidth, unsigned long inHeight, unsigned long inBitCount,
                                      unsigned long inRefreshRate, unsigned long inFlags)
{
    // no mode switch: the game renders at this size and the frame is scaled to the window
    this->mModeWidth = inWidth;
    this->mModeHeight = inHeight;
    this->mModeBitCount = inBitCount;
    return GX_OK;
}

GXRESULT GXDirectDraw::SetCooperativeLevel(PlatWindow* inWindow, unsigned long inFlags)
{
    this->mWindow = inWindow;
    this->mCooperativeFlags = inFlags;
    return GX_OK;
}

GXRESULT GXDirectDraw::CreateSurface(GXSURFACEDESC* inDescription, GXSurface** outSurface, void* inOuter)
{
    GX_GUARD;
    *outSurface = NULL;
    unsigned long theCaps = inDescription->ddsCaps.dwCaps;
    GXSurface* theSurface = new GXSurface;
    GXSurfaceData* theData = theSurface->mData;
    theData->mCaps = theCaps;
    theData->mCaps2 = inDescription->ddsCaps.dwCaps2;
    theData->mIsPrimary = (theCaps & GXSCAPS_PRIMARYSURFACE) != 0;
    theData->mIsZ = (theCaps & GXSCAPS_ZBUFFER) != 0;
    theData->mIsTexture = (theCaps & GXSCAPS_TEXTURE) != 0;
    theData->mIsRenderTarget = (theCaps & GXSCAPS_3DDEVICE) != 0 && !theData->mIsTexture;
    if (theData->mIsPrimary) {
        theData->mWidth = this->mModeWidth;
        theData->mHeight = this->mModeHeight;
        theData->mPixelFormat = this->mModeBitCount == 16 ? kRGB565 : kXRGB32;
        theData->mWindow = this->mWindow;
        if (this->mWindow)
            PlatWindowGetNative(this->mWindow, &theData->mNative);
    } else {
        theData->mWidth = inDescription->dwWidth;
        theData->mHeight = inDescription->dwHeight;
        theData->mPixelFormat = (inDescription->dwFlags & GXSD_PIXELFORMAT) ? inDescription->ddpfPixelFormat :
                                (this->mModeBitCount == 16 ? kRGB565 : kXRGB32);
    }
    theData->mFormat.Set(theData->mPixelFormat);
    if (!theData->mIsZ && !theData->mIsPrimary && theData->mFormat.mBits != 16 && theData->mFormat.mBits != 32) {
        theSurface->Release();   // DXT1 and other formats the renderer never creates
        return GXERR_UNSUPPORTED;
    }
    if (theData->mIsZ) {
        theData->mCPUValid = false;
        theData->mGPUValid = true;
    }
    if (inDescription->dwFlags & GXSD_CKSRCBLT) {
        theData->mHasKey = true;
        theData->mKey = inDescription->ddckCKSrcBlt.dwColorSpaceLowValue;
    }
    if ((theCaps & GXSCAPS_MIPMAP) && (inDescription->dwFlags & GXSD_MIPMAPCOUNT) && inDescription->dwMipMapCount > 1) {
        unsigned long theLevels = inDescription->dwMipMapCount;
        theData->mMipLevels = theLevels;
        GXSurfaceData* theParent = theData;
        for (unsigned long i = 1; i < theLevels; i++) {
            GXSurface* theLevel = new GXSurface;
            GXSurfaceData* theLevelData = theLevel->mData;
            theLevelData->mCaps = theCaps;
            theLevelData->mIsTexture = true;
            theLevelData->mWidth = std::max(1ul, theData->mWidth >> i);
            theLevelData->mHeight = std::max(1ul, theData->mHeight >> i);
            theLevelData->mPixelFormat = theData->mPixelFormat;
            theLevelData->mFormat = theData->mFormat;
            theLevelData->mMipTop = theData;
            theLevelData->mMipLevel = i;
            theParent->mAttached.push_back(theLevel);
            theParent = theLevelData;
        }
    }
    if (theData->mIsPrimary && (theCaps & GXSCAPS_FLIP)) {
        unsigned long theCount = std::max(1ul, inDescription->dwBackBufferCount);
        GXSurfaceData* theParent = theData;
        for (unsigned long i = 0; i < theCount && i < 1; i++) {   // one back buffer is enough: frames are presented
            GXSurface* theBack = new GXSurface;
            GXSurfaceData* theBackData = theBack->mData;
            theBackData->mCaps = (theCaps & ~(GXSCAPS_PRIMARYSURFACE | GXSCAPS_FLIP)) | GXSCAPS_3DDEVICE;
            theBackData->mIsRenderTarget = true;
            theBackData->mWidth = theData->mWidth;
            theBackData->mHeight = theData->mHeight;
            theBackData->mPixelFormat = theData->mPixelFormat;
            theBackData->mFormat = theData->mFormat;
            theParent->mAttached.push_back(theBack);
        }
    }
    *outSurface = theSurface;
    return GX_OK;
}

GXRESULT GXDirectDraw::GetAvailableVidMem(GXSCAPS* inCaps, unsigned long* outTotal, unsigned long* outFree)
{
    *outTotal = 512u << 20;
    *outFree = 448u << 20;
    return GX_OK;
}

GXRESULT GXDirectDraw::GetDeviceIdentifier(GXDEVICEIDENTIFIER* outIdentifier, unsigned long inFlags)
{
    GX_GUARD;
    GXCore& theCore = GXGetCore();
    memset(outIdentifier, 0, sizeof(*outIdentifier));
    const WGPUStringView& theName = theCore.mInfo.device;
    size_t theLength = theName.data ? (theName.length == WGPU_STRLEN ? strlen(theName.data) : theName.length) : 0;
    snprintf(outIdentifier->szDescription, sizeof(outIdentifier->szDescription), "wgpu %.*s", (int)theLength,
             theName.data ? theName.data : "");
    outIdentifier->dwVendorId = theCore.mInfo.vendorID;
    outIdentifier->dwDeviceId = theCore.mInfo.deviceID;
    return GX_OK;
}

GXRESULT GXDirectDraw::RestoreAllSurfaces()
{
    return GX_OK;
}

GXRESULT GXDirectDraw::TestCooperativeLevel()
{
    return GX_OK;
}

GXRESULT GXDirectDraw::FlipToGDISurface()
{
    return GX_OK;
}

GXRESULT GXDirectDraw::EnumDevices(GXENUMDEVICESCALLBACK inCallback, void* inContext)
{
    GXDEVICEDESC theCaps = {};
    theCaps.dwDevCaps = GXDEVCAPS_HWRASTERIZATION | GXDEVCAPS_HWTRANSFORMANDLIGHT | GXDEVCAPS_FLOATTLVERTEX;
    theCaps.dwDeviceRenderBitDepth = GXBD_16 | GXBD_32;
    char theDescription[] = "wgpu";
    char theName[] = "wgpu";
    inCallback(theDescription, theName, &theCaps, inContext);
    return GX_OK;
}

GXRESULT GXDirectDraw::CreateVertexBuffer(GXVERTEXBUFFERDESC* inDescription, GXVertexBuffer** outBuffer,
                                          unsigned long inFlags)
{
    GX_GUARD;
    unsigned long theStride = 0;
    if (inDescription->dwFVF & GXFVF_XYZ) theStride += 12;
    if (inDescription->dwFVF & GXFVF_NORMAL) theStride += 12;
    if (inDescription->dwFVF & GXFVF_DIFFUSE) theStride += 4;
    if (inDescription->dwFVF & GXFVF_TEX1) theStride += 8;
    GXVertexBuffer* theBuffer = new GXVertexBuffer;
    theBuffer->mStride = theStride;
    theBuffer->mCount = inDescription->dwNumVertices;
    theBuffer->mVertices = (unsigned char*)calloc(theStride, inDescription->dwNumVertices);
    *outBuffer = theBuffer;
    return GX_OK;
}
