/* Language, URL, save-path and PSP utility HTML viewer swaps. */
#include "internal.h"

using namespace libhtml_view;

static uint32_t languageIndexForEntry(uint32_t address, SwapCtx &x) {
    if (address == x.addr(entry::LanguageA)) return 0;
    if (address == x.addr(entry::LanguageB)) return 1;
    if (address == x.addr(entry::LanguageC)) return 6;
    if (address == x.addr(entry::LanguageD)) return 2;
    if (address == x.addr(entry::LanguageE)) return 5;
    if (address == x.addr(entry::LanguageF)) return 3;
    return x.callAddr(address);
}

/* The module's language callback table selects one of six small return-value entries. */
static void swap_LanguageToDownloadIndex(SwapCtx &x) {
    const uint32_t language = x.callNid(nid::GetLanguage);
    if (language >= 6) {
        x.ret(1);
        return;
    }

    const CallbackTable6 &callbacks = x.at<CallbackTable6>(x.moved(kLanguageCallbackTable, kBase));
    const uint32_t callback = callbacks.entry[language];
    x.ret(languageIndexForEntry(callback, x));
}
static SwapReg reg_LanguageToDownloadIndex({"libhtml_view.LanguageToDownloadIndex", MODULE, fn::LanguageToDownloadIndex, swap_LanguageToDownloadIndex});

/* Select the URL suffix through the module's UI-mode callback table. */
static void swap_BuildUrl(SwapCtx &x) {
    const uint32_t destination = x.arg(0);
    const uint32_t uiMode = x.callNid(nid::GetUiMode);
    uint32_t suffix;

    if (uiMode >= 7) {
        suffix = kUrlSuffixB;
    } else {
        const CallbackTable7 &callbacks = x.at<CallbackTable7>(x.moved(kUiModeCallbackTable, kBase));
        const uint32_t callback = callbacks.entry[uiMode];
        if (callback == x.addr(entry::UrlA)) suffix = kUrlSuffixA;
        else if (callback == x.addr(entry::UrlB)) suffix = kUrlSuffixB;
        else if (callback == x.addr(entry::UrlC)) suffix = kUrlSuffixC;
        else {
            x.ret(x.callAddr(callback, destination));
            return;
        }
    }

    x.ret(x.callNid(nid::StringAppend, destination, x.moved(suffix, kBase)));
}
static SwapReg reg_BuildUrl({"libhtml_view.BuildUrl", MODULE, fn::BuildUrl, swap_BuildUrl});

/* Build the download directory from its fixed prefix and the title/region id returned by the engine. */
static void swap_BuildSavePath(SwapCtx &x) {
    const uint32_t destination = x.arg(0);
    x.callNid(nid::CopyString, destination, x.moved(kSavePathPrefix, kBase));

    GuestStack temporary(x, 32);
    const uint32_t gameId = temporary.addr();
    x.callNid(nid::MemSet, gameId, 0, 32);
    x.callNid(nid::GetRegionGameId, gameId, 0, 32);
    x.ret(x.callNid(nid::StringAppend, destination, gameId));
}
static SwapReg reg_BuildSavePath({"libhtml_view.BuildSavePath", MODULE, fn::BuildSavePath, swap_BuildSavePath});

/* Initialize the PSP HTML viewer's 164-byte parameter block and start the utility dialog. */
static void swap_StartViewer(SwapCtx &x) {
    const uint32_t memoryPool = x.arg(0);
    HtmlViewerGlobals &globals = x.at<HtmlViewerGlobals>(kViewerGlobalsAddress);
    x.callNid(nid::MemSet, kViewerOptionsAddress, 0, sizeof(HtmlViewerParam));
    HtmlViewerParam &options = globals.options;

    options.size = sizeof(HtmlViewerParam);
    options.language = x.callLocal(fn::LanguageToDownloadIndex);
    options.buttonSwap = ((x.callNid(nid::GetButtonMask, 0) & 0xffffu) == 0x2000u) ? 0u : 1u;
    options.graphicsThreadPriority = 17;
    options.accessThreadPriority = 19;
    options.fontThreadPriority = 18;
    options.soundThreadPriority = 16;
    options.memoryPoolAddress = memoryPool;
    options.memoryPoolSize = kViewerPoolSize;

    x.callLocal(fn::BuildUrl, kViewerUrlBuffer);
    options.initialUrl = kViewerUrlBuffer;
    options.tabCount = 3;
    options.interfaceMode = 2;
    options.options = kViewerOptionFlags;

    x.callLocal(fn::BuildSavePath, kViewerDownloadDirectoryBuffer);
    options.downloadDirectory = kViewerDownloadDirectoryBuffer;
    options.cookieMode = 3;
    options.unknown100 = 512;
    options.homeUrl = kViewerUrlBuffer;
    options.textSize = 1;
    options.displayMode = 1;
    options.connectMode = 1;
    options.disconnectMode = 1;

    x.ret(x.callImport("sceUtilityHtmlViewerInitStart", kViewerOptionsAddress));
}
static SwapReg reg_StartViewer({"libhtml_view.StartViewer", MODULE, fn::StartViewer, swap_StartViewer});

/* Synchronize the graphics utility, then advance or shut down the viewer according to its status. */
static void swap_UpdateViewer(SwapCtx &x) {
    HtmlViewerGlobals &globals = x.at<HtmlViewerGlobals>(kViewerGlobalsAddress);
    x.callNid(nid::GuSync, 0, 0);
    const uint32_t status = x.callImport("sceUtilityHtmlViewerGetStatus");

    if (status == 0) {
        x.ret(globals.options.result == 0 ? 1u : 2u);
        return;
    }
    if (status == 2) {
        if (x.callImport("sceUtilityHtmlViewerUpdate", 0) == 0) {
            x.ret(0);
            return;
        }
        /* A nonzero update result continues into the shutdown request, as in the original. */
    } else if (status != 3) {
        x.ret(0);
        return;
    }

    x.ret(x.callImport("sceUtilityHtmlViewerShutdownStart") == 0 ? 0u : 2u);
}
static SwapReg reg_UpdateViewer({"libhtml_view.UpdateViewer", MODULE, fn::UpdateViewer, swap_UpdateViewer});

/* Reset the viewer state and retain the module-local data pointer used as the utility pool argument. */
static void swap_Init(SwapCtx &x) {
    HtmlViewerGlobals &globals = x.at<HtmlViewerGlobals>(kViewerGlobalsAddress);
    globals.step = 1;
    globals.startArgument = x.moved(kViewerInitData, kBase);
}
static SwapReg reg_Init({"libhtml_view.Init", MODULE, fn::Init, swap_Init});

/* Run network setup, the viewer, and teardown as a five-state scene lifecycle. */
static void swap_Step(SwapCtx &x) {
    HtmlViewerGlobals &globals = x.at<HtmlViewerGlobals>(kViewerGlobalsAddress);
    switch (globals.step) {
    case 1: {
        const int32_t networkResult = (int32_t)x.callLocal(fn::InitNetwork);
        if (networkResult < 0) {
            globals.step = 3;
            x.ret(0);
            return;
        }

        const uint32_t startArgument = globals.startArgument;
        const int32_t viewerResult = (int32_t)x.callLocal(fn::StartViewer, startArgument);
        if (viewerResult < 0) {
            globals.step = 3;
        } else {
            globals.step += 1;
        }
        x.ret(0);
        return;
    }
    case 2:
        if (x.callLocal(fn::UpdateViewer) != 0) globals.step += 1;
        x.ret(0);
        return;
    case 3:
        x.callLocal(fn::EndNetwork);
        globals.step += 1;
        x.ret(0);
        return;
    case 4:
        x.ret(1);
        return;
    default:
        x.ret(0);
        return;
    }
}
static SwapReg reg_Step({"libhtml_view.Step", MODULE, fn::Step, swap_Step});
