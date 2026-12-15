# Initial swap quality review

Review of PR #161 against CONTRIBUTOR_GUIDE.md, on master f25277f0981f794a244d49235b3b95d1fa683eb3.

The initial seven swaps already use semantic names, fixed-width guest types, module-relative addresses and explicit registrations. PR #162 added ABI comments; subsequent batches shared the effect-program and candidate registry layouts and corrected scanner compatibility.

This patch adds explicit field-offset assertions, documents sorted registry boundaries, names the exact side-inversion policy ID set and RNG result extraction, and reuses the existing RNG function offset in effect_program.h. The policy loop retains full-width equality. No registration names, offsets, purity flags or write regions are intentionally changed.

The original seven contracts and historical comparison counts are in README.md, ENGINE_MAP.md and RUNTIME_VALIDATION.md. The complete historical differential runner and detailed contract archive are not included in this patch: they must be recovered and reviewed before publication. No new runtime or full scanner run is claimed here.

Review gates: compile against real headers, run the official scanner and check_progress.py, and repeat the initial seven-swap replay with verification disabled. Verify the dashboard still attributes the same 24 swaps. Do not count this maintenance patch as new decompiled functions.
