# libconv_machine: Conversion Machine

The module implements the card-conversion screen, from loading its resources through choosing cards, running the conversion, showing the result, and leaving the screen. `ConvInit` initializes the runtime state, graphics, resource tables, model heap, and sound scene. `ConvUpdate` polls loading, then advances the intro, selection, insertion, conversion, result, and question stages in order before teardown.

## Resources and flow

`resources.cpp` sorts and searches the module's resource tables, loads language- or UI-specific textures and models, and tracks asynchronous pack loads. `lifecycle.cpp` initializes and tears down the module and coordinates its per-frame flow. The stage functions (`Intro`, `Select`, `Insert`, `Convert`, `Result`, and `Ask`) handle their part of the player's interaction; `PickCard` supplies card choices to that flow.

## Presentation

`graphics.cpp` and `animation.cpp` provide camera, model, lid, flash, texture, animation, and meter operations. `draw.cpp` renders the message, name, dim layer, and overall screen; `draw_cards.cpp` handles the moving cards. These drawing helpers are called by the flow stages as the screen changes.

`machine.h` describes the shared runtime and resource layouts used by the swaps. Fields whose purpose is not established remain named by offset rather than guessed.
