/* Character voice event lookup and cut-in/field resource lifecycle. */
#include "../common/swap.h"
#include "../common/ehsys.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

constexpr uint32_t kVoiceEventTable = 0x09A8937C;
constexpr uint32_t kVoiceCastTable = 0x09A8C214;
constexpr uint32_t kDefaultVoiceCast = 0x09A8C674;
constexpr uint32_t kDefaultVoiceEvent = 0x09A8C690;
constexpr uint32_t kCharacterVoiceBusy = 0x09E6A940;
constexpr uint32_t kFieldResourcesInitialized = 0x09E4D130;
constexpr uint32_t kVoiceTableSearch = 0xE821E845; /* inferred ehsys bsearch-style helper */
constexpr uint32_t kVoiceChannelState = 0x0977A12F; /* inferred sound-channel state query */
constexpr uint32_t kQueuePartnerVoice = 0xD319DD3A; /* inferred partner voice clip request */
constexpr uint32_t kCreateFieldResource = 0xDFCA450B; /* inferred field-resource constructor */
constexpr uint32_t kSetFieldResourceColor = 0x1D98951B; /* inferred field-resource setup */
constexpr uint32_t kSetFieldResourcePropertyA = 0x399AC68A; /* inferred field-resource setup */
constexpr uint32_t kSetFieldResourcePropertyB = 0x42110BF9; /* inferred field-resource setup */
constexpr uint32_t kSetFieldResourceMode = 0xC62F9EAC; /* inferred field-resource setup */
constexpr uint32_t kFinishFieldResource = 0x1EC5342B; /* inferred field-resource setup */

struct VoiceEventStep { int32_t clipGroup; int32_t trigger; };
struct VoiceEvent { int32_t id; VoiceEventStep steps[4]; };
struct VoiceCastKey { uint16_t character; uint16_t costume; };
struct CharacterModel {
    uint8_t unknown00[52];
    uint32_t soundChannel;
    uint8_t unknown38[40];
    int32_t voiceClips[4][4];
    int32_t currentVoiceStep;
    uint32_t voiceCursor;
    uint32_t voicePlaying;
};
struct CutinArchiveRequest {
    uint8_t unknown00[8];
    uint32_t archive;
    uint32_t pendingSize;
    uint32_t mounted;
};

static void swap_FindVoiceEvent(SwapCtx &x) {
    const uint32_t eventId = x.arg(0);
    GuestStack key(x, sizeof(uint32_t));
    x.at<uint32_t>(key.addr()) = eventId;
    const uint32_t comparator = x.moved(0x09A2EE1C, kModuleBase);
    x.ret(x.callNid(kVoiceTableSearch, key.addr(), kVoiceEventTable, 312, sizeof(VoiceEvent), comparator));
}
SwapReg reg_FindVoiceEvent({"libduel_draw.FindVoiceEvent", MODULE, offsetOf(0x09A74D8C), swap_FindVoiceEvent, true});

static void swap_FindVoiceCast(SwapCtx &x) {
    const uint16_t character = (uint16_t)x.arg(0);
    const uint16_t costume = (uint16_t)x.arg(1);
    GuestStack key(x, sizeof(VoiceCastKey));
    VoiceCastKey &query = x.at<VoiceCastKey>(key.addr());
    query.character = character;
    query.costume = costume;
    const uint32_t comparator = x.moved(0x09A2EE1C, kModuleBase);
    const uint32_t found = x.callNid(kVoiceTableSearch, key.addr(), kVoiceCastTable, 41, 28, comparator);
    x.ret(found ? found : kDefaultVoiceCast);
}
SwapReg reg_FindVoiceCast({"libduel_draw.FindVoiceCast", MODULE, offsetOf(0x09A75CB0), swap_FindVoiceCast, true});

static void swap_GetCharacterVoiceBusy(SwapCtx &x) {
    x.ret(x.at<uint32_t>(kCharacterVoiceBusy));
}
SwapReg reg_GetCharacterVoiceBusy({"libduel_draw.GetCharacterVoiceBusy", MODULE, offsetOf(0x09A5DB98), swap_GetCharacterVoiceBusy, true});

static void swap_MarkCutinArchiveLoaded(SwapCtx &x) {
    const uint32_t requestAddress = x.arg(0);
    const int32_t size = (int32_t)x.arg(1);
    if (size <= 0) { x.ret(0); return; }
    CutinArchiveRequest &request = x.at<CutinArchiveRequest>(requestAddress);
    x.callNid(ehsys::nid::RegisterArchive, 0, request.archive);
    request.mounted = 1;
    request.pendingSize = 0;
    x.ret(1);
}
SwapReg reg_MarkCutinArchiveLoaded({"libduel_draw.MarkCutinArchiveLoaded", MODULE, offsetOf(0x09A16C7C), swap_MarkCutinArchiveLoaded});

static void swap_AdvanceCharacterVoiceEvent(SwapCtx &x) {
    const uint32_t modelAddress = x.arg(0);
    const uint32_t eventId = x.arg(1);
    const uint32_t trigger = x.arg(3);
    const bool advance = x.arg(4) != 0;
    CharacterModel &model = x.at<CharacterModel>(modelAddress);

    const uint32_t eventAddress = x.callLocal(offsetOf(0x09A74D8C), eventId);
    if (x.callLocal(offsetOf(0x09A5DB98)) != 0) return;

    GuestStack fallbackStorage(x, sizeof(VoiceEvent));
    VoiceEvent *event;
    if (eventAddress) {
        event = &x.at<VoiceEvent>(eventAddress);
    } else {
        event = &x.at<VoiceEvent>(fallbackStorage.addr());
        event->id = (int32_t)eventId;
        const uint32_t defaultSteps = kDefaultVoiceEvent + sizeof(uint32_t);
        for (uint32_t i = 0; i < 4; ++i) {
            event->steps[i].clipGroup = x.at<int32_t>(defaultSteps + i * sizeof(VoiceEventStep));
            event->steps[i].trigger = x.at<int32_t>(defaultSteps + i * sizeof(VoiceEventStep) + sizeof(int32_t));
        }
    }

    if (model.voicePlaying && x.callNid(kVoiceChannelState, model.soundChannel) == 0) model.voicePlaying = 0;
    if (!advance) return;

    const int32_t step = model.currentVoiceStep + 1;
    if (step >= 4 || model.voiceClips[step][0] < 0 || event->steps[step].trigger != (int32_t)trigger) return;

    model.currentVoiceStep = step;
    model.voiceCursor = 0;
    for (uint32_t clip = 0; clip < 4 && model.voiceClips[step][clip] >= 0; ++clip) {
        x.callNid(kQueuePartnerVoice, model.soundChannel, (uint32_t)model.voiceClips[step][clip], 8);
    }
    model.voicePlaying = 1;
}
SwapReg reg_AdvanceCharacterVoiceEvent({"libduel_draw.AdvanceCharacterVoiceEvent", MODULE, offsetOf(0x09A74DC4), swap_AdvanceCharacterVoiceEvent});

static void swap_InitializeFieldPresentationResources(SwapCtx &x) {
    x.at<uint32_t>(kFieldResourcesInitialized) = 1;
    uint32_t resource = x.callNid(kCreateFieldResource, 2, 0);
    resource = x.callNid(kSetFieldResourceColor, resource, 0xFF000000);
    resource = x.callNid(kSetFieldResourcePropertyA, resource, 0);
    resource = x.callNid(kSetFieldResourcePropertyB, resource, 0);
    resource = x.callNid(kSetFieldResourceMode, resource, 23);
    x.callNid(kFinishFieldResource, resource);
}
SwapReg reg_InitializeFieldPresentationResources({"libduel_draw.InitializeFieldPresentationResources", MODULE, offsetOf(0x09A19EDC), swap_InitializeFieldPresentationResources});

}  // namespace
