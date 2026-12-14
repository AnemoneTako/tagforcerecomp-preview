# Working on the duel engine (humans and coding agents)

This is a module-specific companion to [DECOMP.md](../DECOMP.md), not a replacement for the project's claim, coding or review rules. Start with [ENGINE_MAP.md](ENGINE_MAP.md), the existing [duel engine README](../../decomp/libduel_eng/README.md) and [proposed_functions.csv](proposed_functions.csv).

## Before implementing a function

1. Claim the focused group via the project workflow; inspect existing SwapReg registrations by module and offset. A different proposed name is not a new function. Keep existing names unless a rename is reviewed.
2. Identify the EU ULES-00600 function start and secondary entries in the local generated C. Read the entire function, its callers and actual register setup. The research catalog uses base 0x09E6B800; a module-relative offset is not a file offset.
3. Establish argument widths, valid input domains, return register(s), side effects, native callees and call order. Distinguish printed card IDs, physical keys, packed references, slot indices and guest addresses.
4. Identify which claims are supported by an isolated original-MIPS fixture, static ABI review or runtime replay. A registry reference or US/EU layout match is not proof of behavior. Unknown fields stay unknownNN.
5. Check whether plugins hook the target or any native callees. Use the existing hook-aware call mechanism instead of inlining a native call just to make code shorter.

## Readable C++17

- Organize files by responsibility (registry, candidate selection, action queue, etc.), not arbitrary address batches.
- Use English names and explicit fixed-width guest types. Keep semantic operations separate from the SwapCtx adapter when that improves clarity.
- Put shared layouts and offsets in the appropriate module header; reuse existing definitions. Add sizeof and offsetof assertions for newly established fields. Avoid packed host pointers and host-owned STL objects in guest memory.
- Use named constants for masks, card IDs, modes, command codes and boundaries. Use x.addr or x.moved for module-owned addresses. Do not invent a gameplay meaning for an unexplained numeric policy.
- Prefer straightforward branches and loops to register-by-register transliteration. Preserve the native width, wrap, signedness, bounds, order and missing-value behavior. Do not repair a native quirk while decompiling.
- Do not prematurely abstract distinct native protocols into a universal event bus or card effect API.
- Explain why the implementation is shaped this way; do not narrate every assignment. Keep large reverse-engineering discussions in linked documentation.

## Function comment template

A short comment above a swap should identify the EU address or offset, meaning of arguments and return, side effects, and non-obvious invariants. Longer evidence and unresolved branches belong in a companion contract.

```cpp
/* EU FUN_09eb4574 (module +0x48D74).
 * Input: a0 = guest address of an activation-context prefix.
 * Result: guest address of the matching registry row, or zero.
 * Reads only the context prefix and selected registry table.
 * Group 2/event 0x23 uses group 0; inclusive final index.
 * See docs/tf1effects/ENGINE_MAP.md for the related callback ABI.
 */
```

For each new contract, record: function ID; purpose; arguments/return; reads/writes; dependencies; edge cases; evidence and test scope; open questions. State explicitly when a dependency was stubbed in a historical fixture.

## Review and validation

- Compile the real module and run the project's static registration check. Confirm exactly one intended registration per function address and module copy.
- Compare original and replacement on inputs that cover observed branches, including empty/full, missing ID, boundary index, duplicate card ID with distinct physical keys, and both players as appropriate.
- Use pure only for functions with no side effects. Declare all written regions for eligible stateful swaps, and the correct return register type. Verify mode keeps the original outcome; also play/replay with verification disabled and swaps enabled.
- Inspect first-call coverage, MISMATCH and crash logs, process exit status and replay completion. A registered but uncalled swap is unverified. A partial build must be labelled partial.
- Test vanilla before mods; separately exercise any affected hook/extension path. Do not submit generated C, original modules, ISO contents, or proprietary save data. Never copy or translate US GPL implementation code.
- Record exact source commit, game version, toolchain, active swap names, covered functions and remaining gaps. Historical test counts are not new runtime evidence.

A focused patch with a small, well-understood contract is preferable to a larger patch full of uncertain names or untested changes.
