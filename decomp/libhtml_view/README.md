# libhtml_view (Help pages viewer)

This module registers and runs the game's Help pages screen. It also initializes the PSP networking and HTTP/HTTPS services used by the viewer.

## Status

All 16 functions in this module now have swaps. They cover module registration and the main loop, network and HTTP setup/teardown, the viewer's language/URL/download-path helpers, and the PSP HTML viewer lifecycle.

The Help screen has not been reached by a recorded replay, so these swaps are not runtime-verified. They follow the EU-generated call order, arguments, error returns, callback-table choices, and state transitions.

## Network setup

The module loads network utility modules 1, 3, 4, 5, 6, and 7, then initializes `sceNet`, `sceNetInet`, `sceNetResolver`, `sceNetApctl`, SSL, HTTP, HTTPS certificates, and the system cookies. Teardown runs these services in reverse order. A failed initialization returns the original error after the same cleanup calls as the generated function.

## Viewer setup and state

The viewer helpers map the current language through the module's callback table, append the matching URL suffix, and build the download directory from its fixed prefix and the engine's region/title id. The viewer start routine fills the 164-byte utility parameter block, including its memory pool, URL, download directory, display options, and thread priorities. `Step` advances through network setup, viewer start/update, network teardown, and completion. The typed viewer parameter and global-state layouts assert the offsets used by the generated code.
