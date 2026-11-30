#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// 1. Clang platform version check
extern "C" int32_t __isPlatformVersionAtLeast(uint32_t platform, uint32_t major, uint32_t minor, uint32_t build) {
    return 1;
}

// 2. RuntimeImports::ecvt_s
namespace il2cpp {
namespace icalls {
namespace mscorlib {
namespace System {
namespace Runtime {
namespace RuntimeImports {
    __attribute__((visibility("default"))) __attribute__((used))
    void ecvt_s(char* buffer, int32_t sizeInBytes, double value, int32_t count, int32_t* dec, int32_t* sign) {
        int d = 0, s = 0;
        char* res = ecvt(value, count, &d, &s);
        if (res && buffer && sizeInBytes > 0) {
            strncpy(buffer, res, sizeInBytes - 1);
            buffer[sizeInBytes - 1] = '\0';
        }
        if (dec) *dec = d;
        if (sign) *sign = s;
    }
} // RuntimeImports
} // Runtime
} // System
} // mscorlib
} // icalls
} // il2cpp

// 3. Unity class and icall registration
void RegisterAllClassesGranular();
void RegisterAllClasses() {
    RegisterAllClassesGranular();
}

void __deprecated_RegisterAllStrippedInternalCalls() {
}

// 4. Statically linked modules (63 engine modules)
#define DECL_MODULE(name) extern "C" void RegisterModule_##name();
DECL_MODULE(SharedInternals)
DECL_MODULE(Core)
DECL_MODULE(AI)
DECL_MODULE(AR)
DECL_MODULE(Accessibility)
DECL_MODULE(AndroidJNI)
DECL_MODULE(Animation)
DECL_MODULE(AssetBundle)
DECL_MODULE(Audio)
DECL_MODULE(Cloth)
DECL_MODULE(ContentLoad)
DECL_MODULE(CrashReporting)
DECL_MODULE(DSPGraph)
DECL_MODULE(Director)
DECL_MODULE(GI)
DECL_MODULE(GameCenter)
DECL_MODULE(Grid)
DECL_MODULE(HotReload)
DECL_MODULE(IMGUI)
DECL_MODULE(ImageConversion)
DECL_MODULE(Input)
DECL_MODULE(InputLegacy)
DECL_MODULE(JSONSerialize)
DECL_MODULE(Localization)
DECL_MODULE(ParticleSystem)
DECL_MODULE(PerformanceReporting)
DECL_MODULE(Physics)
DECL_MODULE(Physics2D)
DECL_MODULE(Profiler)
DECL_MODULE(Properties)
DECL_MODULE(RuntimeInitializeOnLoadManagerInitializer)
DECL_MODULE(ScreenCapture)
DECL_MODULE(SpriteMask)
DECL_MODULE(SpriteShape)
DECL_MODULE(Streaming)
DECL_MODULE(Substance)
DECL_MODULE(Subsystems)
DECL_MODULE(TLS)
DECL_MODULE(Terrain)
DECL_MODULE(TerrainPhysics)
DECL_MODULE(TextCoreFontEngine)
DECL_MODULE(TextCoreTextEngine)
DECL_MODULE(TextRendering)
DECL_MODULE(Tilemap)
DECL_MODULE(UI)
DECL_MODULE(UIElements)
DECL_MODULE(Umbra)
DECL_MODULE(UnityAnalytics)
DECL_MODULE(UnityAnalyticsCommon)
DECL_MODULE(UnityConnect)
DECL_MODULE(UnityCurl)
DECL_MODULE(UnityTestProtocol)
DECL_MODULE(UnityWebRequest)
DECL_MODULE(UnityWebRequestAssetBundle)
DECL_MODULE(UnityWebRequestAudio)
DECL_MODULE(UnityWebRequestTexture)
DECL_MODULE(UnityWebRequestWWW)
DECL_MODULE(VFX)
DECL_MODULE(VR)
DECL_MODULE(Vehicles)
DECL_MODULE(Video)
DECL_MODULE(Wind)
DECL_MODULE(XR)

extern "C" void RegisterStaticallyLinkedModulesGranular() {
    RegisterModule_SharedInternals();
    RegisterModule_Core();
    RegisterModule_AI();
    RegisterModule_AR();
    RegisterModule_Accessibility();
    RegisterModule_AndroidJNI();
    RegisterModule_Animation();
    RegisterModule_AssetBundle();
    RegisterModule_Audio();
    RegisterModule_Cloth();
    RegisterModule_ContentLoad();
    RegisterModule_CrashReporting();
    RegisterModule_DSPGraph();
    RegisterModule_Director();
    RegisterModule_GI();
    RegisterModule_GameCenter();
    RegisterModule_Grid();
    RegisterModule_HotReload();
    RegisterModule_IMGUI();
    RegisterModule_ImageConversion();
    RegisterModule_Input();
    RegisterModule_InputLegacy();
    RegisterModule_JSONSerialize();
    RegisterModule_Localization();
    RegisterModule_ParticleSystem();
    RegisterModule_PerformanceReporting();
    RegisterModule_Physics();
    RegisterModule_Physics2D();
    RegisterModule_Profiler();
    RegisterModule_Properties();
    RegisterModule_RuntimeInitializeOnLoadManagerInitializer();
    RegisterModule_ScreenCapture();
    RegisterModule_SpriteMask();
    RegisterModule_SpriteShape();
    RegisterModule_Streaming();
    RegisterModule_Substance();
    RegisterModule_Subsystems();
    RegisterModule_TLS();
    RegisterModule_Terrain();
    RegisterModule_TerrainPhysics();
    RegisterModule_TextCoreFontEngine();
    RegisterModule_TextCoreTextEngine();
    RegisterModule_TextRendering();
    RegisterModule_Tilemap();
    RegisterModule_UI();
    RegisterModule_UIElements();
    RegisterModule_Umbra();
    RegisterModule_UnityAnalytics();
    RegisterModule_UnityAnalyticsCommon();
    RegisterModule_UnityConnect();
    RegisterModule_UnityCurl();
    RegisterModule_UnityTestProtocol();
    RegisterModule_UnityWebRequest();
    RegisterModule_UnityWebRequestAssetBundle();
    RegisterModule_UnityWebRequestAudio();
    RegisterModule_UnityWebRequestTexture();
    RegisterModule_UnityWebRequestWWW();
    RegisterModule_VFX();
    RegisterModule_VR();
    RegisterModule_Vehicles();
    RegisterModule_Video();
    RegisterModule_Wind();
    RegisterModule_XR();
}

// 5. InvokeRegisterStaticallyLinkedModuleClasses
#define DECL_MOD_CLS(name) void RegisterModuleClasses_##name();
DECL_MOD_CLS(SharedInternals)
DECL_MOD_CLS(Core)
DECL_MOD_CLS(AI)
DECL_MOD_CLS(AR)
DECL_MOD_CLS(Accessibility)
DECL_MOD_CLS(AndroidJNI)
DECL_MOD_CLS(Animation)
DECL_MOD_CLS(AssetBundle)
DECL_MOD_CLS(Audio)
DECL_MOD_CLS(Cloth)
DECL_MOD_CLS(ContentLoad)
DECL_MOD_CLS(CrashReporting)
DECL_MOD_CLS(DSPGraph)
DECL_MOD_CLS(Director)
DECL_MOD_CLS(GI)
DECL_MOD_CLS(GameCenter)
DECL_MOD_CLS(Grid)
DECL_MOD_CLS(HotReload)
DECL_MOD_CLS(IMGUI)
DECL_MOD_CLS(ImageConversion)
DECL_MOD_CLS(Input)
DECL_MOD_CLS(InputLegacy)
DECL_MOD_CLS(JSONSerialize)
DECL_MOD_CLS(Localization)
DECL_MOD_CLS(ParticleSystem)
DECL_MOD_CLS(PerformanceReporting)
DECL_MOD_CLS(Physics)
DECL_MOD_CLS(Physics2D)
DECL_MOD_CLS(Profiler)
DECL_MOD_CLS(Properties)
DECL_MOD_CLS(RuntimeInitializeOnLoadManagerInitializer)
DECL_MOD_CLS(ScreenCapture)
DECL_MOD_CLS(SpriteMask)
DECL_MOD_CLS(SpriteShape)
DECL_MOD_CLS(Streaming)
DECL_MOD_CLS(Substance)
DECL_MOD_CLS(Subsystems)
DECL_MOD_CLS(TLS)
DECL_MOD_CLS(Terrain)
DECL_MOD_CLS(TerrainPhysics)
DECL_MOD_CLS(TextCoreFontEngine)
DECL_MOD_CLS(TextCoreTextEngine)
DECL_MOD_CLS(TextRendering)
DECL_MOD_CLS(Tilemap)
DECL_MOD_CLS(UI)
DECL_MOD_CLS(UIElements)
DECL_MOD_CLS(Umbra)
DECL_MOD_CLS(UnityAnalytics)
DECL_MOD_CLS(UnityAnalyticsCommon)
DECL_MOD_CLS(UnityConnect)
DECL_MOD_CLS(UnityCurl)
DECL_MOD_CLS(UnityTestProtocol)
DECL_MOD_CLS(UnityWebRequest)
DECL_MOD_CLS(UnityWebRequestAssetBundle)
DECL_MOD_CLS(UnityWebRequestAudio)
DECL_MOD_CLS(UnityWebRequestTexture)
DECL_MOD_CLS(UnityWebRequestWWW)
DECL_MOD_CLS(VFX)
DECL_MOD_CLS(VR)
DECL_MOD_CLS(Vehicles)
DECL_MOD_CLS(Video)
DECL_MOD_CLS(Wind)
DECL_MOD_CLS(XR)

void InvokeRegisterStaticallyLinkedModuleClasses() {
    RegisterModuleClasses_SharedInternals();
    RegisterModuleClasses_Core();
    RegisterModuleClasses_AI();
    RegisterModuleClasses_AR();
    RegisterModuleClasses_Accessibility();
    RegisterModuleClasses_AndroidJNI();
    RegisterModuleClasses_Animation();
    RegisterModuleClasses_AssetBundle();
    RegisterModuleClasses_Audio();
    RegisterModuleClasses_Cloth();
    RegisterModuleClasses_ContentLoad();
    RegisterModuleClasses_CrashReporting();
    RegisterModuleClasses_DSPGraph();
    RegisterModuleClasses_Director();
    RegisterModuleClasses_GI();
    RegisterModuleClasses_GameCenter();
    RegisterModuleClasses_Grid();
    RegisterModuleClasses_HotReload();
    RegisterModuleClasses_IMGUI();
    RegisterModuleClasses_ImageConversion();
    RegisterModuleClasses_Input();
    RegisterModuleClasses_InputLegacy();
    RegisterModuleClasses_JSONSerialize();
    RegisterModuleClasses_Localization();
    RegisterModuleClasses_ParticleSystem();
    RegisterModuleClasses_PerformanceReporting();
    RegisterModuleClasses_Physics();
    RegisterModuleClasses_Physics2D();
    RegisterModuleClasses_Profiler();
    RegisterModuleClasses_Properties();
    RegisterModuleClasses_RuntimeInitializeOnLoadManagerInitializer();
    RegisterModuleClasses_ScreenCapture();
    RegisterModuleClasses_SpriteMask();
    RegisterModuleClasses_SpriteShape();
    RegisterModuleClasses_Streaming();
    RegisterModuleClasses_Substance();
    RegisterModuleClasses_Subsystems();
    RegisterModuleClasses_TLS();
    RegisterModuleClasses_Terrain();
    RegisterModuleClasses_TerrainPhysics();
    RegisterModuleClasses_TextCoreFontEngine();
    RegisterModuleClasses_TextCoreTextEngine();
    RegisterModuleClasses_TextRendering();
    RegisterModuleClasses_Tilemap();
    RegisterModuleClasses_UI();
    RegisterModuleClasses_UIElements();
    RegisterModuleClasses_Umbra();
    RegisterModuleClasses_UnityAnalytics();
    RegisterModuleClasses_UnityAnalyticsCommon();
    RegisterModuleClasses_UnityConnect();
    RegisterModuleClasses_UnityCurl();
    RegisterModuleClasses_UnityTestProtocol();
    RegisterModuleClasses_UnityWebRequest();
    RegisterModuleClasses_UnityWebRequestAssetBundle();
    RegisterModuleClasses_UnityWebRequestAudio();
    RegisterModuleClasses_UnityWebRequestTexture();
    RegisterModuleClasses_UnityWebRequestWWW();
    RegisterModuleClasses_VFX();
    RegisterModuleClasses_VR();
    RegisterModuleClasses_Vehicles();
    RegisterModuleClasses_Video();
    RegisterModuleClasses_Wind();
    RegisterModuleClasses_XR();
}
