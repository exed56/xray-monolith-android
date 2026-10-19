package org.monolith;

import android.content.Context;
import android.content.SharedPreferences;

import org.json.JSONObject;

import java.util.HashMap;
import java.util.Map;

public class TouchLayoutConfig {

    public static final String PREFS_NAME = "monolith_touch_layout";
    private static final String KEY_LAYOUT_JSON = "layout_json";

    /**
     * One action the player can put on screen: what it is called and what it
     * does. The editor offers these; nothing here is tied to a fixed position
     * any more, so any of them can be placed, moved, resized or deleted, and
     * the same action can be used more than once.
     */
    public static class ActionDef {
        public final String id;
        public final String label;
        public final int keyCode;   // 0 when the action is not a key press
        public final int type;      // TouchOverlayView.TYPE_*
        public final boolean isLeft; // mouse-style buttons carry this instead

        public ActionDef(String id, String label, int keyCode, int type, boolean isLeft) {
            this.id = id;
            this.label = label;
            this.keyCode = keyCode;
            this.type = type;
            this.isLeft = isLeft;
        }
    }

    public static class ButtonPos {
        public String id;
        public float relX; // 0.0 to 1.0 (relative to screen width)
        public float relY; // 0.0 to 1.0 (relative to screen height)
        public float relRadius; // relative to screen height
        public float customRadius = 0; // if > 0, overrides default radius

        // The action travels with the button. It used to be implied by the id:
        // TouchOverlayView had a hardcoded list of addButtonFromConfig() calls,
        // so a new button could not be introduced without a code change, and
        // changing what a button did meant changing the source.
        public int keyCode = 0;
        public int type = 0;
        public boolean isLeft = false;
        public String label = null; // shown on screen; defaults to the action's

        public ButtonPos(String id, float relX, float relY, float relRadius) {
            this.id = id;
            this.relX = relX;
            this.relY = relY;
            this.relRadius = relRadius;
        }

        public ButtonPos copy() {
            ButtonPos cp = new ButtonPos(id, relX, relY, relRadius);
            cp.customRadius = this.customRadius;
            cp.keyCode = this.keyCode;
            cp.type = this.type;
            cp.isLeft = this.isLeft;
            cp.label = this.label;
            return cp;
        }
    }

    public static class LayoutData {
        public float joyRelX;
        public float joyRelY;
        public float joyRelRadius;
        public final Map<String, ButtonPos> buttons = new HashMap<>();

        public LayoutData copy() {
            LayoutData cp = new LayoutData();
            cp.joyRelX = this.joyRelX;
            cp.joyRelY = this.joyRelY;
            cp.joyRelRadius = this.joyRelRadius;
            for (Map.Entry<String, ButtonPos> entry : this.buttons.entrySet()) {
                cp.buttons.put(entry.getKey(), entry.getValue().copy());
            }
            return cp;
        }
    }

    // Mirrors of TouchOverlayView's TYPE_*, kept as plain ints here so this
    // class stays free of a dependency on the view.
    public static final int TYPE_DEFAULT = 0;
    public static final int TYPE_LMB = 1;
    public static final int TYPE_RMB = 2;
    public static final int TYPE_MEDKIT = 3;
    public static final int TYPE_BANDAGE = 4;
    public static final int TYPE_QE = 5;
    public static final int TYPE_WEAPON = 6;
    public static final int TYPE_DETECTOR = 7;

    private static final java.util.LinkedHashMap<String, ActionDef> CATALOG = new java.util.LinkedHashMap<>();

    static {
        // Mouse-style buttons: no keycode, the view synthesises a touch.
        CATALOG.put("lmb_main", new ActionDef("lmb_main", "LMB", 0, TYPE_LMB, true));
        CATALOG.put("lmb_left", new ActionDef("lmb_left", "LMB", 0, TYPE_LMB, true));
        CATALOG.put("rmb_main", new ActionDef("rmb_main", "RMB", 0, TYPE_RMB, false));

        // Every id the default layout uses, with the keycode and type it had
        // before actions moved out of the code and into the layout data. These
        // ids have to exist by name: resolveActions() looks an id up in the
        // catalog to recover its keycode, and an id that is missing there keeps
        // keyCode 0 -- the button draws and can be tapped, but presses nothing.
        // That is how esc/e/q/pda/inv/jump/crouch/shift/sprint/qsave/qload/r/f
        // silently became dead.
        def(android.view.KeyEvent.KEYCODE_R, "r", "R", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_F, "f", "F", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_X, "sprint", "SPRINT", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_SPACE, "jump", "JUMP", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_CTRL_LEFT, "crouch", "CROUCH", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_SHIFT_LEFT, "shift", "SHIFT", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_Q, "q", "Q", TYPE_QE);
        def(android.view.KeyEvent.KEYCODE_E, "e", "E", TYPE_QE);
        def(android.view.KeyEvent.KEYCODE_ESCAPE, "esc", "ESC", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_I, "inv", "INV", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_P, "pda", "PDA", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_L, "torch", "TORCH", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_O, "detector", "DETECT", TYPE_DETECTOR);
        def(android.view.KeyEvent.KEYCODE_F6, "qsave", "QSAVE", TYPE_DEFAULT);
        def(android.view.KeyEvent.KEYCODE_F7, "qload", "QLOAD", TYPE_DEFAULT);

        // Extra actions that were reachable but had no button, so a layout could
        // be built around them instead of around the eight that shipped.
        put(android.view.KeyEvent.KEYCODE_B, "USE ALT");
        put(android.view.KeyEvent.KEYCODE_C, "LEAN C");
        put(android.view.KeyEvent.KEYCODE_Z, "ZOOM");
        put(android.view.KeyEvent.KEYCODE_M, "MAP");
        put(android.view.KeyEvent.KEYCODE_N, "NIGHTVISION");
        put(android.view.KeyEvent.KEYCODE_G, "TOSS");
        put(android.view.KeyEvent.KEYCODE_H, "LAST ITEM");
        put(android.view.KeyEvent.KEYCODE_P, "PEEK");
        put(android.view.KeyEvent.KEYCODE_O, "PIPE");
        put(android.view.KeyEvent.KEYCODE_1 + 9, "W10");
        put(android.view.KeyEvent.KEYCODE_U, "USE ITEM");
        put(android.view.KeyEvent.KEYCODE_L, "LAST WP");

        CATALOG.put("medkit", new ActionDef("medkit", "AID KIT", android.view.KeyEvent.KEYCODE_LEFT_BRACKET, TYPE_MEDKIT, false));
        CATALOG.put("bandage", new ActionDef("bandage", "BAND", android.view.KeyEvent.KEYCODE_RIGHT_BRACKET, TYPE_BANDAGE, false));
        CATALOG.put("ammo", new ActionDef("ammo", "AMMO", android.view.KeyEvent.KEYCODE_Y, TYPE_WEAPON, false));
        CATALOG.put("gl", new ActionDef("gl", "GL", android.view.KeyEvent.KEYCODE_V, TYPE_WEAPON, false));
        for (int i = 1; i <= 6; i++) {
            def(android.view.KeyEvent.KEYCODE_1 + (i - 1), "wpn_" + i, String.valueOf(i), TYPE_WEAPON);
            def(android.view.KeyEvent.KEYCODE_1 + (i - 1), "w" + i, "W" + i, TYPE_DEFAULT);
        }
    }

    /** Registers an action under the id the default layout already uses. */
    private static void def(int keyCode, String id, String label, int type) {
        CATALOG.put(id, new ActionDef(id, label, keyCode, type, false));
    }

    private static void put(int keyCode, String label) {
        CATALOG.put("k" + keyCode, new ActionDef("k" + keyCode, label, keyCode, TYPE_DEFAULT, false));
    }

    /** Every action that can be placed on screen, in a stable order. */
    public static java.util.Collection<ActionDef> catalog() {
        return CATALOG.values();
    }

    public static ActionDef action(String id) {
        return CATALOG.get(id);
    }

    /**
     * Builds a button at the given spot for the given action. Returns null when
     * the action is unknown, so a layout saved by a newer build cannot inject
     * anything the engine would not know how to press.
     */
    public static ButtonPos createButton(String actionId, float relX, float relY, float relRadius) {
        final ActionDef a = CATALOG.get(actionId);
        if (a == null) {
            return null;
        }
        final ButtonPos bp = new ButtonPos(actionId, relX, relY, relRadius);
        bp.keyCode = a.keyCode;
        bp.type = a.type;
        bp.isLeft = a.isLeft;
        bp.label = a.label;
        return bp;
    }

    /** Fills in the action fields for buttons from older layouts. */
    public static void resolveActions(LayoutData ld) {
        for (Map.Entry<String, ButtonPos> e : ld.buttons.entrySet()) {
            final ActionDef a = CATALOG.get(e.getKey());
            if (a == null) {
                continue;
            }
            final ButtonPos bp = e.getValue();
            bp.keyCode = a.keyCode;
            bp.type = a.type;
            bp.isLeft = a.isLeft;
            if (bp.label == null) {
                bp.label = a.label;
            }
        }
    }

    /**
     * Default positions calculated proportionally for landscape screens.
     */
    public static LayoutData getDefaultLayout() {
        LayoutData ld = new LayoutData();

        // 1. Movement Joystick
        ld.joyRelX = 0.16f;
        ld.joyRelY = 0.72f;
        ld.joyRelRadius = 0.16f;

        float baseRadius = 0.082f;
        float smallRadius = 0.058f;

        // 2. Primary Fire & Aim
        ld.buttons.put("lmb_main", new ButtonPos("lmb_main", 0.90f, 0.85f, baseRadius * 1.35f));
        ld.buttons.put("rmb_main", new ButtonPos("rmb_main", 0.78f, 0.85f, baseRadius * 1.15f));
        ld.buttons.put("lmb_left", new ButtonPos("lmb_left", 0.16f, 0.44f, smallRadius * 1.30f));

        // 3. Q and E (Camera Turn / Lean)
        ld.buttons.put("q", new ButtonPos("q", 0.07f, 0.44f, smallRadius * 1.15f));
        ld.buttons.put("e", new ButtonPos("e", 0.25f, 0.44f, smallRadius * 1.15f));

        // 4. Action buttons (Right side)
        ld.buttons.put("r", new ButtonPos("r", 0.91f, 0.63f, baseRadius * 0.90f));
        ld.buttons.put("f", new ButtonPos("f", 0.81f, 0.68f, baseRadius * 0.90f));
        // Переключение типа патронов (wpn_next, клавиша Y) и подствола (wpn_func, клавиша V)
        ld.buttons.put("ammo", new ButtonPos("ammo", 0.72f, 0.68f, smallRadius * 1.10f));
        ld.buttons.put("gl", new ButtonPos("gl", 0.64f, 0.68f, smallRadius * 1.10f));
        ld.buttons.put("jump", new ButtonPos("jump", 0.92f, 0.44f, baseRadius * 0.95f));
        ld.buttons.put("crouch", new ButtonPos("crouch", 0.82f, 0.50f, baseRadius * 0.95f));
        ld.buttons.put("shift", new ButtonPos("shift", 0.72f, 0.50f, baseRadius * 0.95f));
        ld.buttons.put("sprint", new ButtonPos("sprint", 0.32f, 0.82f, smallRadius * 1.15f));

        // 5. Quick Medical Items (Medkit & Bandage)
        ld.buttons.put("medkit", new ButtonPos("medkit", 0.29f, 0.67f, smallRadius * 1.10f));
        ld.buttons.put("bandage", new ButtonPos("bandage", 0.37f, 0.67f, smallRadius * 1.10f));

        // 6. Weapon Selection 1-6 (Bottom Center)
        ld.buttons.put("wpn_1", new ButtonPos("wpn_1", 0.28f, 0.92f, smallRadius * 0.92f));
        ld.buttons.put("wpn_2", new ButtonPos("wpn_2", 0.36f, 0.92f, smallRadius * 0.92f));
        ld.buttons.put("wpn_3", new ButtonPos("wpn_3", 0.44f, 0.92f, smallRadius * 0.92f));
        ld.buttons.put("wpn_4", new ButtonPos("wpn_4", 0.52f, 0.92f, smallRadius * 0.92f));
        ld.buttons.put("wpn_5", new ButtonPos("wpn_5", 0.60f, 0.92f, smallRadius * 0.92f));
        ld.buttons.put("wpn_6", new ButtonPos("wpn_6", 0.68f, 0.92f, smallRadius * 0.92f));

        // 7. Top Bar System / UI Buttons
        float topY = smallRadius * 1.6f;
        ld.buttons.put("esc", new ButtonPos("esc", 0.05f, topY, smallRadius));
        ld.buttons.put("inv", new ButtonPos("inv", 0.35f, topY, smallRadius));
        ld.buttons.put("pda", new ButtonPos("pda", 0.48f, topY, smallRadius));
        ld.buttons.put("torch", new ButtonPos("torch", 0.61f, topY, smallRadius));
        // Детектор артефактов — видна только в CoP/CS (см. TouchOverlayView.setDetectorEnabled).
        ld.buttons.put("detector", new ButtonPos("detector", 0.72f, topY, smallRadius));
        ld.buttons.put("qsave", new ButtonPos("qsave", 0.85f, topY, smallRadius));
        ld.buttons.put("qload", new ButtonPos("qload", 0.95f, topY, smallRadius));

        return ld;
    }

    public static LayoutData loadLayout(Context context) {
        LayoutData ld = getDefaultLayout();
        SharedPreferences prefs = context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        String jsonStr = prefs.getString(KEY_LAYOUT_JSON, null);

        if (jsonStr == null || jsonStr.trim().isEmpty()) {
            return ld;
        }

        try {
            JSONObject root = new JSONObject(jsonStr);
            if (root.has("joy_x") && root.has("joy_y")) {
                ld.joyRelX = (float) root.getDouble("joy_x");
                ld.joyRelY = (float) root.getDouble("joy_y");
            }
            if (root.has("buttons")) {
                JSONObject btns = root.getJSONObject("buttons");
                // Start from the saved set, not from the defaults: a button the
                // player added has no entry in getDefaultLayout(), and a button
                // they deleted has one. The old loop iterated the *default* ids
                // and only overwrote x/y, which is why added buttons vanished on
                // restart and resizes were forgotten.
                ld.buttons.clear();
                for (java.util.Iterator<String> it = btns.keys(); it.hasNext(); ) {
                    final String id = it.next();
                    final ActionDef def = CATALOG.get(id);
                    final JSONObject o = btns.getJSONObject(id);
                    final ButtonPos bp = new ButtonPos(
                            id,
                            (float) o.getDouble("x"),
                            (float) o.getDouble("y"),
                            o.has("r") ? (float) o.getDouble("r") : 0.082f);
                    if (o.has("kc")) bp.keyCode = o.getInt("kc");
                    if (o.has("t"))  bp.type = o.getInt("t");
                    if (o.has("ml")) bp.isLeft = o.getBoolean("ml");
                    if (o.has("lbl")) bp.label = o.getString("lbl");
                    if (def != null) {
                        // A saved layout wins on position and size, but an action
                        // it does not know about is dropped rather than trusted.
                        bp.id = def.id;
                        if (bp.label == null) bp.label = def.label;
                    }
                    ld.buttons.put(id, bp);
                }
            }
        } catch (Exception e) {
            AppLog.e("TouchLayoutConfig", "Failed to parse saved touch layout json: " + e.getMessage(), e);
        }

        return ld;
    }

    public static void saveLayout(Context context, LayoutData layout) {
        try {
            JSONObject root = new JSONObject();
            root.put("joy_x", (double) layout.joyRelX);
            root.put("joy_y", (double) layout.joyRelY);

            JSONObject btns = new JSONObject();
            for (Map.Entry<String, ButtonPos> entry : layout.buttons.entrySet()) {
                final ButtonPos v = entry.getValue();
                final ActionDef def = CATALOG.get(entry.getKey());
                JSONObject bObj = new JSONObject();
                bObj.put("x", (double) v.relX);
                bObj.put("y", (double) v.relY);
                bObj.put("r", (double) v.relRadius);
                bObj.put("kc", def != null ? def.keyCode : v.keyCode);
                bObj.put("t", def != null ? def.type : v.type);
                bObj.put("ml", def != null ? def.isLeft : v.isLeft);
                if (def == null || !def.label.equals(v.label)) {
                    bObj.put("lbl", v.label != null ? v.label : entry.getKey());
                }
                btns.put(entry.getKey(), bObj);
            }
            root.put("buttons", btns);

            SharedPreferences prefs = context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
            prefs.edit().putString(KEY_LAYOUT_JSON, root.toString()).apply();
            AppLog.i("TouchLayoutConfig", "Saved custom touch layout successfully");
        } catch (Exception e) {
            AppLog.e("TouchLayoutConfig", "Failed to save touch layout: " + e.getMessage(), e);
        }
    }

    public static void resetLayout(Context context) {
        SharedPreferences prefs = context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        prefs.edit().remove(KEY_LAYOUT_JSON).apply();
        AppLog.i("TouchLayoutConfig", "Reset touch layout to defaults");
    }
}
