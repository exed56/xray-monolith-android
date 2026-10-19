#pragma once

// Bridge that tells the Android touch overlay when a modal UI dialog is up.
//
// Why this exists: the overlay is the only input device there is, but the game's
// menus are driven by ui_accept / ui_back / ui_move_* actions and a mouse cursor.
// Without a signal the overlay has to guess, and guessing wrong is worse than
// showing nothing -- it either leaves the player with no way to press Accept, or
// keeps the menu pad on screen while they are walking around.
//
// The engine already knows the answer in two places: CUIGameCustom sees the list
// of dialogs being rendered (PDA, inventory, dialog with an NPC, ...), and
// CMainMenu::Activate() is the front end. Both push their state here, the state
// is kept in one place so whichever fired last wins, and the change is pushed to
// Java only when it actually flips -- per-frame this would otherwise be a JNI
// call 60 times a second for a boolean that rarely moves.
//
// No-ops off Android.

namespace ui_touch
{
/** Records whether a modal dialog is up. Cheap, safe to call every frame. */
void set_dialog_open(bool open);

/**
 * Pushes any pending change to the overlay. Call once per frame.
 *
 * <p>Separate from the setter so the hot path stays a single bool store and the
 * JNIEnv lookup, class caching and static method lookup happen only on the frames
 * where something actually changed.
 */
void tick();
} // namespace ui_touch