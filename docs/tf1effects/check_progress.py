"""Check TF1Effects registrations against the official coordination scanner.

Run scan_swaps.py on the checkout first, then pass its JSON output here.
This script does not change the progress data or claim behavioral equivalence.
"""
import json
import sys

EXPECTED = {
    "libduel_eng.FindEffectProgram": 0x48D74,
    "libduel_eng.IsSideInversionPolicyCard": 0x1D54C,
    "libduel_eng.AdvanceDuelRandomState": 0x47884,
    "libduel_eng.IsResolverExecutionDeferred": 0x49B6C,
    "libduel_eng.FindCandidateEnumeratorIndex": 0xB8B58,
    "libduel_eng.FindSerialByCardId": 0xDEDA4,
    "libduel_eng.CountOccupiedMonsterRecords": 0xE2354,
    "libduel_eng.DispatchEffectFeasibility": 0x48ED0,
    "libduel_eng.DispatchCandidatePredicate": 0x48F1C,
    "libduel_eng.RevalidateCandidatePredicate": 0x48F78,
    "libduel_eng.DispatchEffectPreparation": 0x49644,
    "libduel_eng.HasEffectPreparation": 0x49690,
    "libduel_eng.DispatchOperandSelection": 0x496C4,
    "libduel_eng.HasOperandSelection": 0x49710,
    "libduel_eng.HasNativeResolverCallback": 0x49808,
    "libduel_eng.BoundedDuelRandom": 0x478B8,
    "libduel_eng.DispatchEffectResolution": 0x49744,
    "libduel_eng.AppendNativeCandidate": 0xB88B4,
    "libduel_eng.ResetAndEnumerateCandidates": 0xB8BC8,
    "libduel_eng.CountCandidateDelta": 0xB8C28,
    "libduel_eng.ReadNativeSetupKey": 0x48508,
    "libduel_eng.WriteNativeSetupKey": 0x48574,
    "libduel_eng.RaiseNativeSetupKey": 0x48640,
    "libduel_eng.AddNativeSetupKey": 0x48688,
    "libduel_eng.MatchEffectFeasibility": 0x49520,
    "libduel_eng.BuildAdmissionContextAndCheck": 0x65AE0,
    "libduel_eng.AppendPackedCardRef": 0xA2E18,
    "libduel_eng.ReadPersistedOperandIdentity": 0xA3118,
    "libduel_eng.EnqueueSelectedOperandCommand": 0xC45C8,
    "libduel_eng.ResolveRevalidatedFieldTarget": 0x780D8,
    "libduel_eng.ResolveThroughSharedTargetHelper": 0x7835C,
    "libduel_eng.ReadCalculatedAttack": 0xEEA04,
    "libduel_eng.ReadCalculatedDefense": 0xEEA44,
}

def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: python check_progress.py swaps.json")
    with open(sys.argv[1], encoding="utf-8") as file:
        data = json.load(file)
    by_name = {}
    for swap in data["swaps"]:
        by_name.setdefault(swap["name"], []).append(swap)
    errors = []
    for name, offset in EXPECTED.items():
        rows = by_name.get(name, [])
        if len(rows) != 1 or rows[0]["module"] != "libduel_eng" or rows[0]["offset"] != offset:
            errors.append(f"{name}: expected libduel_eng +{offset:#x}; got {rows!r}")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"PASS: {len(EXPECTED)} TF1Effects registrations recognized at the correct module offsets.")

if __name__ == "__main__":
    main()
