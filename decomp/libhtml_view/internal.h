/* Shared names and constants for the Help pages viewer module. */
#pragma once

#include "../common/ehsys.h"
#include "../common/swap.h"
#include <stddef.h>
#include <stdint.h>

#define MODULE "libhtml_view"
namespace nid = ehsys::nid;

namespace libhtml_view {

constexpr uint32_t kBase = 0x08efca00;
constexpr uint32_t off(uint32_t address) { return address - kBase; }

namespace fn {
constexpr uint32_t ModuleStart = off(0x08efca00);
constexpr uint32_t Main = off(0x08efca34);
constexpr uint32_t Exit = off(0x08efca84);
constexpr uint32_t LoadNetworkModules = off(0x08efca8c);
constexpr uint32_t UnloadNetworkModules = off(0x08efcb34);
constexpr uint32_t InitHttp = off(0x08efcb78);
constexpr uint32_t EndHttp = off(0x08efcc44);
constexpr uint32_t InitNetwork = off(0x08efcc78);
constexpr uint32_t EndNetwork = off(0x08efcd58);
constexpr uint32_t LanguageToDownloadIndex = off(0x08efcd9c);
constexpr uint32_t BuildUrl = off(0x08efce14);
constexpr uint32_t BuildSavePath = off(0x08efceb8);
constexpr uint32_t StartViewer = off(0x08efcf08);
constexpr uint32_t UpdateViewer = off(0x08efd034);
constexpr uint32_t Init = off(0x08efd0e4);
constexpr uint32_t Step = off(0x08efd104);
}  // namespace fn

/* Secondary entry points inside the language and URL helpers. The PRX stores these in callback tables. */
namespace entry {
constexpr uint32_t LanguageA = off(0x08efcdd4);
constexpr uint32_t LanguageB = off(0x08efcddc);
constexpr uint32_t LanguageC = off(0x08efcde4);
constexpr uint32_t LanguageD = off(0x08efcdec);
constexpr uint32_t LanguageE = off(0x08efcdf4);
constexpr uint32_t LanguageF = off(0x08efcdfc);
constexpr uint32_t UrlA = off(0x08efce50);
constexpr uint32_t UrlB = off(0x08efce68);
constexpr uint32_t UrlC = off(0x08efce80);
}  // namespace entry

struct CallbackTable6 { uint32_t entry[6]; };
struct CallbackTable7 { uint32_t entry[7]; };

/* PSP utility HTML viewer parameter block used by this build (0xA4 bytes). */
struct HtmlViewerParam {
    uint32_t size;                     /* +0 */
    uint32_t language;                 /* +4: game's language-specific download index */
    uint32_t buttonSwap;               /* +8 */
    uint32_t graphicsThreadPriority;   /* +12 */
    uint32_t accessThreadPriority;     /* +16 */
    uint32_t fontThreadPriority;       /* +20 */
    uint32_t soundThreadPriority;      /* +24 */
    int32_t result;                    /* +28: utility dialog result */
    uint32_t unknown32;
    uint32_t unknown36;
    uint32_t unknown40;
    uint32_t unknown44;
    uint32_t memoryPoolAddress;        /* +48 */
    uint32_t memoryPoolSize;           /* +52 */
    uint32_t unknown56;
    uint32_t unknown60;
    uint32_t initialUrl;               /* +64 */
    uint32_t tabCount;                 /* +68 */
    uint32_t interfaceMode;            /* +72 */
    uint32_t options;                  /* +76 */
    uint32_t downloadDirectory;        /* +80 */
    uint32_t downloadFilename;         /* +84 */
    uint32_t uploadDirectory;          /* +88 */
    uint32_t uploadFilename;           /* +92 */
    uint32_t cookieMode;               /* +96 */
    uint32_t unknown100;
    uint32_t homeUrl;                  /* +104 */
    uint32_t textSize;                 /* +108 */
    uint32_t displayMode;              /* +112 */
    uint32_t connectMode;              /* +116 */
    uint32_t disconnectMode;           /* +120 */
    uint32_t memoryUsed;               /* +124 */
    uint32_t unknown128[9];            /* +128..+160 */
};
static_assert(sizeof(HtmlViewerParam) == 164, "HTML viewer parameter block size");
static_assert(offsetof(HtmlViewerParam, memoryPoolAddress) == 48, "HTML viewer pool address offset");
static_assert(offsetof(HtmlViewerParam, initialUrl) == 64, "HTML viewer URL offset");
static_assert(offsetof(HtmlViewerParam, memoryUsed) == 124, "HTML viewer memory-used offset");

struct HtmlViewerGlobals {
    uint32_t step;                     /* 0x09501270 */
    HtmlViewerParam options;           /* 0x09501274 */
    uint32_t unknown168[165];
    uint32_t startArgument;            /* 0x095015AC; assigned the module's viewer data pointer */
};
static_assert(offsetof(HtmlViewerGlobals, startArgument) == 0x33C, "HTML viewer global argument offset");

constexpr uint32_t kLanguageCallbackTable = 0x08f01180;
constexpr uint32_t kUiModeCallbackTable = 0x08f01198;
constexpr uint32_t kUrlSuffixA = 0x08f011b4;
constexpr uint32_t kUrlSuffixB = 0x08f011e0;
constexpr uint32_t kUrlSuffixC = 0x08f01210;
constexpr uint32_t kSavePathPrefix = 0x08f01240;
constexpr uint32_t kViewerInitData = 0x08f01270;
constexpr uint32_t kViewerUrlBuffer = 0x09501328;
constexpr uint32_t kViewerDownloadDirectoryBuffer = 0x09501528;
constexpr uint32_t kViewerGlobalsAddress = 0x09501270;
constexpr uint32_t kViewerOptionsAddress = 0x09501274;

/* Opaque callback data passed to RegisterScript by module_start. */
constexpr uint32_t kScriptData = 0x08f01260;
constexpr uint32_t kHelpViewerScene = 14;

/* sceUtilityLoadNetModule ids, loaded in dependency order and unloaded in reverse. */
enum NetworkModule : uint32_t {
    kNetModuleCommon = 1,
    kNetModuleInet = 3,
    kNetModuleUriParser = 4,
    kNetModuleHttpParser = 5,
    kNetModuleHttp = 6,
    kNetModuleSsl = 7,
};

constexpr uint32_t kNetworkPoolSize = 0x20000;
constexpr uint32_t kNetworkThreadPriority = 42;
constexpr uint32_t kApctlStackSize = 48;
constexpr uint32_t kHttpPoolSize = 0x28000;
constexpr uint32_t kViewerPoolSize = 0x600000;
constexpr uint32_t kViewerOptionFlags = 698;

}  // namespace libhtml_view
