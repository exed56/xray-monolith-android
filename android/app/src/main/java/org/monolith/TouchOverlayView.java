package org.monolith;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.view.HapticFeedbackConstants;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;

import org.libsdl.app.SDLActivity;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;

public class TouchOverlayView extends View {

    public static final int TYPE_DEFAULT = 0;
    public static final int TYPE_LMB = 1;
    public static final int TYPE_RMB = 2;
    public static final int TYPE_MEDKIT = 3;
    public static final int TYPE_BANDAGE = 4;
    public static final int TYPE_QE = 5;
    public static final int TYPE_WEAPON = 6;
    public static final int TYPE_DETECTOR = 7;

    public static class TouchButton {
        public String id;
        public String label;
        public int keyCode;
        public boolean isMouseLeft;
        public boolean isMouseRight;
        public int buttonType = TYPE_DEFAULT;
        public RectF bounds;
        public float cx;
        public float cy;
        public float radius;
        public boolean isPressed;
        public int pointerId = -1;

        public TouchButton(String id, String label, int keyCode, float x, float y, float radius, int buttonType) {
            this.id = id;
            this.label = label;
            this.keyCode = keyCode;
            this.cx = x;
            this.cy = y;
            this.radius = radius;
            this.buttonType = buttonType;
            this.bounds = new RectF(x - radius, y - radius, x + radius, y + radius);
        }

        public TouchButton(String id, String label, boolean isLeft, float x, float y, float radius) {
            this.id = id;
            this.label = label;
            if (isLeft) {
                this.isMouseLeft = true;
                this.buttonType = TYPE_LMB;
            } else {
                this.isMouseRight = true;
                this.buttonType = TYPE_RMB;
            }
            this.cx = x;
            this.cy = y;
            this.radius = radius;
            this.bounds = new RectF(x - radius, y - radius, x + radius, y + radius);
        }

        public void setCenter(float x, float y) {
            this.cx = x;
            this.cy = y;
            this.bounds.set(x - radius, y - radius, x + radius, y + radius);
        }

        public boolean contains(float x, float y) {
            return bounds.contains(x, y);
        }

        public boolean containsWithMargin(float x, float y, float margin) {
            return (x >= bounds.left - margin && x <= bounds.right + margin &&
                    y >= bounds.top - margin && y <= bounds.bottom + margin);
        }
    }

    private final Paint mBasePaint;
    private final Paint mThumbPaint;
    private final Paint mThumbDotPaint;

    private final Paint mButtonPaint;
    private final Paint mButtonStrokePaint;
    private final Paint mButtonPressedPaint;

    private final Paint mLkmPaint;
    private final Paint mLkmStrokePaint;
    private final Paint mLkmPressedPaint;

    private final Paint mPkmPaint;
    private final Paint mPkmStrokePaint;
    private final Paint mPkmPressedPaint;

    private final Paint mMedkitPaint;
    private final Paint mMedkitStrokePaint;
    private final Paint mMedkitPressedPaint;

    private final Paint mBandagePaint;
    private final Paint mBandageStrokePaint;
    private final Paint mBandagePressedPaint;

    private final Paint mQePaint;
    private final Paint mQeStrokePaint;
    private final Paint mQePressedPaint;

    private final Paint mWeaponPaint;
    private final Paint mWeaponStrokePaint;
    private final Paint mWeaponPressedPaint;

    private final Paint mDetectorPaint;
    private final Paint mDetectorStrokePaint;
    private final Paint mDetectorPressedPaint;

    private final Paint mTextPaint;

    // Joystick state
    private float mJoyBaseX = 0;
    private float mJoyBaseY = 0;
    private float mJoyThumbX = 0;
    private float mJoyThumbY = 0;
    private float mJoyRadius = 140;
    private int mJoyPointerId = -1;
    private boolean mJoyActive = false;

    // Joystick keys currently pressed
    private boolean mKeyW = false;
    private boolean mKeyA = false;
    private boolean mKeyS = false;
    private boolean mKeyD = false;

    // Camera look / Trackpad state
    private int mLookPointerId = -1;
    private float mLastLookX = 0;
    private float mLastLookY = 0;
    private float mLookSensitivity = 1.6f;

    // Mouse button bitmask currently active
    private int mCurrentMouseButtonState = 0;

    private final List<TouchButton> mButtons = new ArrayList<>();
    private boolean mInitialized = false;

    private float mButtonScale = 1.0f;
    private float mOverlayAlpha = 0.6f;

    // Artifact detector button (CoP/Clear Sky only — SoC has no detector slot).
    private boolean mDetectorEnabled = false;

    public void setDetectorEnabled(boolean enabled) {
        this.mDetectorEnabled = enabled;
        reloadLayout();
    }

    // --- In-game menu mode -----------------------------------------------
    //
    // The engine drives every menu (main menu, PDA, inventory, NPC dialogs) from
    // ui_accept / ui_back / ui_move_* / ui_action_* actions bound to arrow keys,
    // Enter and Escape. Those are already what the joystick sends, so movement
    // through a menu worked by accident — but there was no on-screen way to press
    // Accept or Back, which made every menu unusable without a physical keyboard.
    //
    // When a modal dialog opens, the engine says so (see ui_touch_bridge.cpp) and
    // the gameplay pad is swapped for this one: an OK button, a BACK button, the
    // two ui_action_* keys the dialogs actually bind, and tab switching. Swapping
    // rather than adding matters — leaving the weapon and jump buttons on screen
    // over an open PDA is both clutter and a source of mis-taps.
    private boolean mUiDialogMode = false;
    private final List<TouchButton> mUiButtons = new ArrayList<>();

    /** Drag that moves the UI cursor while a menu is up. */
    private int mUiCursorPointerId = -1;
    private float mUiLastCursorX = 0;
    private float mUiLastCursorY = 0;
    /**
     * Положение курсора движка в пикселях экрана. При открытии диалога
     * CDialogHolder::StartDialog() ставит его в центр, а относительные
     * движения мыши перемещают его один-в-один с пальцем. Без учёта этого
     * положения тап мог только «кликнуть там, где курсор уже стоял», а не
     * в точке касания.
     */
    private float mUiCursorScreenX = 0;
    private float mUiCursorScreenY = 0;
    /**
     * Отличаем тап от перетаскивания: тап должен стать кликом по кнопке,
     * а перетаскивание — движением курсора. Если не разделять, любое касание
     * либо не работает вовсе, либо уводит курсор вместо нажатия.
     */
    private boolean mUiCursorMoved = false;
    /** Порог, ниже которого касание считаем тапом, а не перетаскиванием. */
    private static final float UI_TAP_SLOP_PX = 24f;
    /**
     * Motion is scaled to the UI's virtual resolution (UI_BASE_WIDTH x
     * UI_BASE_HEIGHT), not to screen pixels. Feeding raw pixel deltas makes the
     * cursor cross the whole menu on a small swipe, and the mouse sensitivity
     * setting is meant for camera look, not menus.
     *
     * <p>Kept in sync with xrUICore/ui_defs.h; if either side moves the other has
     * to, otherwise the cursor runs at the wrong speed relative to the menu.
     */
    private float mUiCursorSensitivity = 1.0f;

    /** Recomputed whenever the screen size changes. */
    private void updateUiCursorSensitivity() {
        if (getWidth() <= 0 || getHeight() <= 0) return;
        // The UI works in a fixed 1024x768 space; a full screen-width drag should
        // traverse it, so scale up on wide screens and down on narrow ones.
        mUiCursorSensitivity = 1024.0f / (float) getWidth();
        // Never let a small screen make the cursor unusably twitchy.
        mUiCursorSensitivity = Math.max(0.35f, Math.min(2.5f, mUiCursorSensitivity));
    }

    /**
     * Swaps between the gameplay pad and the menu pad.
     *
     * <p>Any button currently held is released first. Switching modes while a
     * fire button is down would otherwise leave that key stuck down forever,
     * because the release path looks the pointer up in the list that just got
     * swapped out.
     */
    public void setUiDialogMode(boolean dialogMode) {
        if (mUiDialogMode == dialogMode) return;
        mUiDialogMode = dialogMode;

        // Release everything, including the joystick's WASD, so no key outlives
        // the mode change.
        releaseAllButtons();
        resetJoystickKeys();
        mLookPointerId = -1;
        updateUiCursorSensitivity();

        if (dialogMode) {
            // CDialogHolder::StartDialog() центрирует курсор при показе
            // диалога, поэтому отсчёт начинаем с центра экрана.
            mUiCursorScreenX = getWidth() * 0.5f;
            mUiCursorScreenY = getHeight() * 0.5f;
        }

        buildUiButtons();
        invalidate();
    }

    public boolean isUiDialogMode() {
        return mUiDialogMode;
    }

    /** Drops every held button and its pointer, without sending key ups twice. */
    private void releaseAllButtons() {
        for (TouchButton b : mButtons) {
            if (b.isPressed) {
                sendButtonEvent(b, false);
                b.isPressed = false;
            }
            b.pointerId = -1;
        }
        for (TouchButton b : mUiButtons) {
            if (b.isPressed) {
                sendButtonEvent(b, false);
                b.isPressed = false;
            }
            b.pointerId = -1;
        }
        if (mJoyActive) {
            mJoyActive = false;
            mJoyPointerId = -1;
            mJoyThumbX = mJoyBaseX;
            mJoyThumbY = mJoyBaseY;
        }
        mLookPointerId = -1;
        mUiCursorPointerId = -1;
    }

    /**
     * Builds the menu pad from the stored button size so it matches the gameplay
     * controls rather than being a fixed size that looks wrong next to them.
     *
     * Positions are fixed rather than user-editable on purpose: the menu pad only
     * has to work, and putting entries the editor can move into a list the editor
     * cannot see would produce controls that vanish the moment someone resizes.
     */
    private void buildUiButtons() {
        mUiButtons.clear();
        if (getWidth() <= 0 || getHeight() <= 0) return;

        final float w = getWidth();
        final float h = getHeight();
        final float r = h * 0.075f * mButtonScale;

        // Right-hand cluster, where the thumb already rests in-game: OK is the
        // one that gets pressed constantly, so it is the biggest and lowest.
        addUiButton("ui_ok", "OK", KeyEvent.KEYCODE_ENTER, w * 0.88f, h * 0.72f, r * 1.15f);
        addUiButton("ui_back", "BACK", KeyEvent.KEYCODE_ESCAPE, w * 0.74f, h * 0.84f, r * 0.95f);

        // Left-hand cluster, mirroring where the weapon/action buttons sit.
        addUiButton("ui_action_1", "ACT", KeyEvent.KEYCODE_Y, w * 0.20f, h * 0.62f, r * 0.90f);
        addUiButton("ui_action_2", "ACT", KeyEvent.KEYCODE_N, w * 0.12f, h * 0.76f, r * 0.90f);
        addUiButton("ui_tab_prev", "TAB", KeyEvent.KEYCODE_Q, w * 0.28f, h * 0.78f, r * 0.85f);
        addUiButton("ui_tab_next", "TAB", KeyEvent.KEYCODE_E, w * 0.36f, h * 0.66f, r * 0.85f);
    }

    private void addUiButton(String id, String label, int keyCode, float x, float y, float radius) {
        mUiButtons.add(new TouchButton(id, label, keyCode, x, y, radius, TYPE_DEFAULT));
    }

    /** The buttons currently accepting input, i.e. whichever pad is active. */
    private List<TouchButton> activeButtons() {
        return mUiDialogMode ? mUiButtons : mButtons;
    }

    public TouchOverlayView(Context context) {
        super(context);

        mBasePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mBasePaint.setStyle(Paint.Style.STROKE);
        mBasePaint.setStrokeWidth(5);

        mThumbPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mThumbPaint.setStyle(Paint.Style.FILL);

        mThumbDotPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mThumbDotPaint.setStyle(Paint.Style.FILL);

        // Default buttons
        mButtonPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mButtonPaint.setStyle(Paint.Style.FILL);
        mButtonStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mButtonStrokePaint.setStyle(Paint.Style.STROKE);
        mButtonStrokePaint.setStrokeWidth(3);
        mButtonPressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mButtonPressedPaint.setStyle(Paint.Style.FILL);

        // LMB
        mLkmPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mLkmPaint.setStyle(Paint.Style.FILL);
        mLkmStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mLkmStrokePaint.setStyle(Paint.Style.STROKE);
        mLkmStrokePaint.setStrokeWidth(5);
        mLkmPressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mLkmPressedPaint.setStyle(Paint.Style.FILL);

        // RMB
        mPkmPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mPkmPaint.setStyle(Paint.Style.FILL);
        mPkmStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mPkmStrokePaint.setStyle(Paint.Style.STROKE);
        mPkmStrokePaint.setStrokeWidth(5);
        mPkmPressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mPkmPressedPaint.setStyle(Paint.Style.FILL);

        // Medkit (Red/Coral)
        mMedkitPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mMedkitPaint.setStyle(Paint.Style.FILL);
        mMedkitStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mMedkitStrokePaint.setStyle(Paint.Style.STROKE);
        mMedkitStrokePaint.setStrokeWidth(4);
        mMedkitPressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mMedkitPressedPaint.setStyle(Paint.Style.FILL);

        // Bandage (Teal/Cyan)
        mBandagePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mBandagePaint.setStyle(Paint.Style.FILL);
        mBandageStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mBandageStrokePaint.setStyle(Paint.Style.STROKE);
        mBandageStrokePaint.setStrokeWidth(4);
        mBandagePressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mBandagePressedPaint.setStyle(Paint.Style.FILL);

        // Q/E (Purple/Violet)
        mQePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mQePaint.setStyle(Paint.Style.FILL);
        mQeStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mQeStrokePaint.setStyle(Paint.Style.STROKE);
        mQeStrokePaint.setStrokeWidth(4);
        mQePressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mQePressedPaint.setStyle(Paint.Style.FILL);

        // Weapon (Amber/Charcoal)
        mWeaponPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mWeaponPaint.setStyle(Paint.Style.FILL);
        mWeaponStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mWeaponStrokePaint.setStyle(Paint.Style.STROKE);
        mWeaponStrokePaint.setStrokeWidth(3);
        mWeaponPressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mWeaponPressedPaint.setStyle(Paint.Style.FILL);

        // Detector (Lime Green / Dark Olive)
        mDetectorPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mDetectorPaint.setStyle(Paint.Style.FILL);
        mDetectorStrokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mDetectorStrokePaint.setStyle(Paint.Style.STROKE);
        mDetectorStrokePaint.setStrokeWidth(3);
        mDetectorPressedPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mDetectorPressedPaint.setStyle(Paint.Style.FILL);

        mTextPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        mTextPaint.setTextAlign(Paint.Align.CENTER);
        mTextPaint.setTypeface(Typeface.DEFAULT_BOLD);

        updatePaints();
    }

    private void updatePaints() {
        int a = (int) (mOverlayAlpha * 255);

        mBasePaint.setColor(Color.argb((int) (a * 0.45f), 255, 255, 255));
        mThumbPaint.setColor(Color.argb((int) (a * 0.55f), 255, 255, 255));
        mThumbDotPaint.setColor(Color.argb((int) (a * 0.90f), 255, 255, 255));

        // Default buttons
        mButtonPaint.setColor(Color.argb((int) (a * 0.50f), 30, 30, 30));
        mButtonStrokePaint.setColor(Color.argb((int) (a * 0.65f), 200, 200, 200));
        mButtonPressedPaint.setColor(Color.argb((int) (a * 0.85f), 220, 130, 25));

        // LMB (Fire / Primary Action - Amber Orange)
        mLkmPaint.setColor(Color.argb((int) (a * 0.60f), 65, 38, 12));
        mLkmStrokePaint.setColor(Color.argb((int) (a * 0.95f), 255, 160, 20));
        mLkmPressedPaint.setColor(Color.argb((int) (a * 0.95f), 255, 140, 0));

        // RMB (Aim / Secondary Action - Cyan Blue)
        mPkmPaint.setColor(Color.argb((int) (a * 0.60f), 12, 45, 65));
        mPkmStrokePaint.setColor(Color.argb((int) (a * 0.95f), 0, 195, 225));
        mPkmPressedPaint.setColor(Color.argb((int) (a * 0.95f), 0, 180, 220));

        // Medkit (Crimson Red / Salmon)
        mMedkitPaint.setColor(Color.argb((int) (a * 0.65f), 75, 15, 15));
        mMedkitStrokePaint.setColor(Color.argb((int) (a * 0.95f), 255, 65, 65));
        mMedkitPressedPaint.setColor(Color.argb((int) (a * 0.95f), 230, 30, 30));

        // Bandage (Teal / Cyan)
        mBandagePaint.setColor(Color.argb((int) (a * 0.65f), 15, 60, 55));
        mBandageStrokePaint.setColor(Color.argb((int) (a * 0.95f), 45, 215, 180));
        mBandagePressedPaint.setColor(Color.argb((int) (a * 0.95f), 20, 190, 155));

        // Q/E (Purple / Indigo)
        mQePaint.setColor(Color.argb((int) (a * 0.60f), 48, 25, 65));
        mQeStrokePaint.setColor(Color.argb((int) (a * 0.95f), 180, 105, 245));
        mQePressedPaint.setColor(Color.argb((int) (a * 0.95f), 160, 80, 230));

        // Weapons (Deep Charcoal / Amber Border)
        mWeaponPaint.setColor(Color.argb((int) (a * 0.55f), 24, 24, 28));
        mWeaponStrokePaint.setColor(Color.argb((int) (a * 0.85f), 240, 170, 40));
        mWeaponPressedPaint.setColor(Color.argb((int) (a * 0.90f), 220, 140, 20));

        // Detector (Dark Olive / Lime Border)
        mDetectorPaint.setColor(Color.argb((int) (a * 0.55f), 30, 55, 20));
        mDetectorStrokePaint.setColor(Color.argb((int) (a * 0.90f), 150, 230, 60));
        mDetectorPressedPaint.setColor(Color.argb((int) (a * 0.90f), 120, 200, 40));

        mTextPaint.setColor(Color.argb((int) (a * 0.95f), 255, 255, 255));
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        initLayout(w, h);
        updateUiCursorSensitivity();
        // The menu pad is positioned in absolute pixels, so it has to be rebuilt
        // on rotation like the gameplay buttons are. Without this a rotation while
        // a menu is open leaves it drawing at the old screen's coordinates.
        buildUiButtons();

        if (mUiDialogMode) {
            // После смены размера движок снова центрирует диалог.
            mUiCursorScreenX = w * 0.5f;
            mUiCursorScreenY = h * 0.5f;
        }
    }

    public void setLookSensitivity(float sens) {
        this.mLookSensitivity = 1.6f * sens;
    }

    public void setControlsScale(float scale) {
        this.mButtonScale = Math.max(0.6f, Math.min(2.0f, scale));
        if (getWidth() > 0 && getHeight() > 0) {
            initLayout(getWidth(), getHeight());
            buildUiButtons();
            invalidate();
        }
    }

    public void setOverlayAlpha(float alpha) {
        this.mOverlayAlpha = Math.max(0.1f, Math.min(1.0f, alpha));
        updatePaints();
        invalidate();
    }

    public void reloadLayout() {
        if (getWidth() > 0 && getHeight() > 0) {
            initLayout(getWidth(), getHeight());
            invalidate();
        }
    }

    private void initLayout(int w, int h) {
        mButtons.clear();

        TouchLayoutConfig.LayoutData layout = TouchLayoutConfig.loadLayout(getContext());

        mJoyBaseX = layout.joyRelX * w;
        mJoyBaseY = layout.joyRelY * h;
        mJoyThumbX = mJoyBaseX;
        mJoyThumbY = mJoyBaseY;
        mJoyRadius = h * layout.joyRelRadius * mButtonScale;

        // Build every button the layout actually contains, using the action each
        // one carries. The list used to be hardcoded here, which meant a layout
        // could not contain a button this code did not already know about, and
        // what a button did was decided by its id rather than by its data.
        TouchLayoutConfig.resolveActions(layout);
        for (Map.Entry<String, TouchLayoutConfig.ButtonPos> e : layout.buttons.entrySet()) {
            addButton(layout, e.getValue());
        }

        // Without this the overlay never draws anything. onDraw() bails out at
        // the top while this is false, so every control was invisible in-game --
        // the layout loaded, the buttons were all there and all hittable, and
        // the player just could not see any of it.
        mInitialized = true;
    }

    /**
     * Instantiates one configured button from its stored action.
     *
     * Mouse buttons have to go through the isMouseLeft/isMouseRight flags: the
     * press handler branches on those, not on buttonType, and a synthetic
     * left-button event is what makes an aim/fire tap work at all. Every other
     * action is a key press and takes the keycode constructor.
     *
     * The convenience constructor that takes a boolean cannot be used for both
     * cases -- it treats "not left" as right-button -- so the two are built
     * separately here.
     */
    private void addButton(TouchLayoutConfig.LayoutData layout, TouchLayoutConfig.ButtonPos bp) {
        if (bp == null) return;
        float x = bp.relX * getWidth();
        float y = bp.relY * getHeight();
        float r = bp.relRadius * getHeight() * mButtonScale;
        final String label = (bp.label != null) ? bp.label : bp.id;

        final TouchButton btn;
        if (bp.type == TYPE_LMB) {
            btn = new TouchButton(bp.id, label, true, x, y, r);
        } else if (bp.type == TYPE_RMB) {
            btn = new TouchButton(bp.id, label, false, x, y, r);
        } else {
            btn = new TouchButton(bp.id, label, bp.keyCode, x, y, r, bp.type);
        }
        mButtons.add(btn);
    }

    private void addButtonFromConfig(TouchLayoutConfig.LayoutData layout, String id, String label, boolean isLeft) {
        TouchLayoutConfig.ButtonPos pos = layout.buttons.get(id);
        if (pos == null) return;
        float x = pos.relX * getWidth();
        float y = pos.relY * getHeight();
        float r = pos.relRadius * getHeight() * mButtonScale;
        mButtons.add(new TouchButton(id, label, isLeft, x, y, r));
    }

    private void addButtonFromConfig(TouchLayoutConfig.LayoutData layout, String id, String label, int keyCode, int type) {
        TouchLayoutConfig.ButtonPos pos = layout.buttons.get(id);
        if (pos == null) return;
        float x = pos.relX * getWidth();
        float y = pos.relY * getHeight();
        float r = pos.relRadius * getHeight() * mButtonScale;
        mButtons.add(new TouchButton(id, label, keyCode, x, y, r, type));
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        int action = event.getActionMasked();
        int actionIndex = event.getActionIndex();

        switch (action) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                int pointerId = event.getPointerId(actionIndex);
                float x = event.getX(actionIndex);
                float y = event.getY(actionIndex);

                // 1. Check Buttons first
                boolean hitButton = false;
                for (TouchButton btn : activeButtons()) {
                    if (btn.contains(x, y) && btn.pointerId == -1) {
                        btn.isPressed = true;
                        btn.pointerId = pointerId;
                        try {
                            performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
                        } catch (Exception ignored) {}
                        sendButtonEvent(btn, true);
                        hitButton = true;
                        break;
                    }
                }
                if (hitButton) {
                    invalidate();
                    break;
                }

                // 2. Check Joystick area (Near joystick base)
                float joyDist = (float) Math.hypot(x - mJoyBaseX, y - mJoyBaseY);
                if ((joyDist <= mJoyRadius * 1.6f || (x < getWidth() * 0.35f && y > getHeight() * 0.45f)) && mJoyPointerId == -1) {
                    mJoyPointerId = pointerId;
                    mJoyActive = true;
                    updateJoystick(x, y);
                    invalidate();
                    break;
                }

                // 3. Any touch not on a button or joystick is trackpad / camera look.
                //    Suppressed while a menu is up: the relative mouse motion here
                //    would drive the UI cursor as well as the camera, so dragging
                //    to aim the character also drags the selection out from under
                //    the thumb that is about to press OK.
                if (!mUiDialogMode && mLookPointerId == -1) {
                    mLookPointerId = pointerId;
                    mLastLookX = x;
                    mLastLookY = y;
                    break;
                }

                // 4. Меню: пустое касание — это курсор, а не мёртвый тап.
                //    Кнопки в диалогах рисует движок и обрабатывает он же
                //    (CDialogHolder::IR_UIOnKeyboardPress пробрасывает клики в
                //    GetUICursor().GetCursorPosition()), поэтому тап должен
                //    превращаться в настоящий клик мышью в этой точке.
                //    Без этого тап по «Отказаться»/«Принять» не делал
                //    ничего, а перетаскивание двигало курсор.
                if (mUiDialogMode) {
                    if (mUiCursorPointerId == -1) {
                        mUiCursorPointerId = pointerId;
                        mUiLastCursorX = x;
                        mUiLastCursorY = y;
                        mUiCursorMoved = false;
                    }
                    break;
                }
                break;
            }

            case MotionEvent.ACTION_MOVE: {
                for (int i = 0; i < event.getPointerCount(); i++) {
                    int pId = event.getPointerId(i);
                    float x = event.getX(i);
                    float y = event.getY(i);

                    // Update joystick
                    if (pId == mJoyPointerId) {
                        updateJoystick(x, y);
                    }

                    // Update camera look / relative mouse motion
                    if (pId == mLookPointerId) {
                        float dx = (x - mLastLookX) * mLookSensitivity;
                        float dy = (y - mLastLookY) * mLookSensitivity;
                        mLastLookX = x;
                        mLastLookY = y;
                        if (Math.abs(dx) > 0.01f || Math.abs(dy) > 0.01f) {
                            SDLActivity.onNativeMouse(0, MotionEvent.ACTION_MOVE, dx, dy, true);
                        }
                    }

                    // Курсор в меню двигает только перетаскивание — в отличие от камеры.
                    if (pId == mUiCursorPointerId) {
                        float rawDx = x - mUiLastCursorX;
                        float rawDy = y - mUiLastCursorY;
                        float dx = rawDx * mUiCursorSensitivity;
                        float dy = rawDy * mUiCursorSensitivity;
                        if (Math.abs(rawDx) > UI_TAP_SLOP_PX
                                || Math.abs(rawDy) > UI_TAP_SLOP_PX) {
                            mUiCursorMoved = true;
                        }
                        mUiLastCursorX = x;
                        mUiLastCursorY = y;
                        mUiCursorScreenX = clamp(mUiCursorScreenX + rawDx, 0, getWidth());
                        mUiCursorScreenY = clamp(mUiCursorScreenY + rawDy, 0, getHeight());
                        if (Math.abs(dx) > 0.01f || Math.abs(dy) > 0.01f) {
                            SDLActivity.onNativeMouse(0, MotionEvent.ACTION_MOVE, dx, dy, true);
                        }
                    }

                    // Update button dragging (with margin slop so holding while moving doesn't accidentally cancel)
                    for (TouchButton btn : activeButtons()) {
                        if (btn.pointerId == pId) {
                            if (!btn.containsWithMargin(x, y, 28.0f)) {
                                btn.isPressed = false;
                                btn.pointerId = -1;
                                sendButtonEvent(btn, false);
                            }
                        }
                    }
                }
                invalidate();
                break;
            }

            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP: {
                int pointerId = event.getPointerId(actionIndex);
                float x = event.getX(actionIndex);
                float y = event.getY(actionIndex);

                // Release Joystick
                if (pointerId == mJoyPointerId) {
                    mJoyPointerId = -1;
                    mJoyActive = false;
                    mJoyThumbX = mJoyBaseX;
                    mJoyThumbY = mJoyBaseY;
                    resetJoystickKeys();
                    invalidate();
                }

                // Release Look
                if (pointerId == mLookPointerId) {
                    mLookPointerId = -1;
                }
                if (pointerId == mUiCursorPointerId) {
                    mUiCursorPointerId = -1;
                    // Тап без перетаскивания — это клик по кнопке диалога.
                    // Именно этого не хватало: кнопки диалогов рисует и
                    // обрабатывает движок, а оверлей перехватывал касание и
                    // молча уводил курсор, из-за чего «Принять»/«Отказаться»
                    // не нажимались вообще.
                    if (!mUiCursorMoved && mUiDialogMode) {
                        sendUiClick(x, y);
                    }
                    mUiCursorMoved = false;
                }

                // Release Buttons
                for (TouchButton btn : activeButtons()) {
                    if (btn.pointerId == pointerId) {
                        btn.isPressed = false;
                        btn.pointerId = -1;
                        sendButtonEvent(btn, false);
                        invalidate();
                    }
                }
                break;
            }

            case MotionEvent.ACTION_CANCEL: {
                if (mJoyPointerId != -1) {
                    mJoyPointerId = -1;
                    mJoyActive = false;
                    mJoyThumbX = mJoyBaseX;
                    mJoyThumbY = mJoyBaseY;
                    resetJoystickKeys();
                }
                mLookPointerId = -1;
                mUiCursorPointerId = -1;
                for (TouchButton btn : activeButtons()) {
                    if (btn.isPressed) {
                        btn.isPressed = false;
                        btn.pointerId = -1;
                        sendButtonEvent(btn, false);
                    }
                }
                invalidate();
                break;
            }
        }

        return true;
    }

    private void updateJoystick(float x, float y) {
        float dx = x - mJoyBaseX;
        float dy = y - mJoyBaseY;
        float dist = (float) Math.hypot(dx, dy);

        if (dist > mJoyRadius) {
            dx = (dx / dist) * mJoyRadius;
            dy = (dy / dist) * mJoyRadius;
        }

        mJoyThumbX = mJoyBaseX + dx;
        mJoyThumbY = mJoyBaseY + dy;

        // Deadzone threshold
        float deadzone = mJoyRadius * 0.25f;
        boolean w = dy < -deadzone;
        boolean s = dy > deadzone;
        boolean a = dx < -deadzone;
        boolean d = dx > deadzone;

        updateKey(KeyEvent.KEYCODE_W, w, mKeyW); mKeyW = w;
        updateKey(KeyEvent.KEYCODE_S, s, mKeyS); mKeyS = s;
        updateKey(KeyEvent.KEYCODE_A, a, mKeyA); mKeyA = a;
        updateKey(KeyEvent.KEYCODE_D, d, mKeyD); mKeyD = d;
    }

    private void resetJoystickKeys() {
        if (mKeyW) { SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_W); mKeyW = false; }
        if (mKeyS) { SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_S); mKeyS = false; }
        if (mKeyA) { SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_A); mKeyA = false; }
        if (mKeyD) { SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_D); mKeyD = false; }
    }

    private void updateKey(int keyCode, boolean target, boolean current) {
        if (target != current) {
            if (target) {
                SDLActivity.onNativeKeyDown(keyCode);
            } else {
                SDLActivity.onNativeKeyUp(keyCode);
            }
        }
    }

    /**
     * Клик мышью в конкретной точке экрана — для кнопок, которые рисует движок.
     *
     * <p>Курсор сначала переводится в точку касания, иначе движок кликнет туда,
     * где курсор остался с прошлого раза, а не туда, куда ткнули. Дельта
     * считается в пикселях экрана: движок масштабирует их в своё
     * виртуальное пространство 1024x768 сам.
     *
     * <p>Нажимаем и отпускаем сразу, без паузы. Держать кнопку зажатой нечем —
     * палец уже оторвался, а держать ACTION_DOWN до следующего кадра значило бы
     * ждать события, которого не будет.
     */
    private void sendUiClick(float x, float y) {
        // Сначала переводим курсор из его текущего положения в точку тапа.
        // Движок ждёт относительное смещение в единицах UI (1024x768), а
        // mUiCursorScreenX/Y хранится в пикселях экрана.
        float rawDx = x - mUiCursorScreenX;
        float rawDy = y - mUiCursorScreenY;
        float dx = rawDx * mUiCursorSensitivity;
        float dy = rawDy * mUiCursorSensitivity;
        if (Math.abs(dx) > 0.01f || Math.abs(dy) > 0.01f) {
            SDLActivity.onNativeMouse(0, MotionEvent.ACTION_MOVE, dx, dy, true);
        }
        mUiCursorScreenX = clamp(x, 0, getWidth());
        mUiCursorScreenY = clamp(y, 0, getHeight());
        mCurrentMouseButtonState |= MotionEvent.BUTTON_PRIMARY;
        SDLActivity.onNativeMouse(mCurrentMouseButtonState, MotionEvent.ACTION_DOWN, 0, 0, true);
        mCurrentMouseButtonState &= ~MotionEvent.BUTTON_PRIMARY;
        SDLActivity.onNativeMouse(mCurrentMouseButtonState, MotionEvent.ACTION_UP, 0, 0, true);
    }

    private static float clamp(float value, float min, float max) {
        return Math.max(min, Math.min(max, value));
    }

    private void sendButtonEvent(TouchButton btn, boolean pressed) {
        if (btn.isMouseLeft) {
            boolean anyLeftPressed = false;
            for (TouchButton b : mButtons) {
                if (b.isMouseLeft && b.isPressed) {
                    anyLeftPressed = true;
                    break;
                }
            }
            if (anyLeftPressed) {
                mCurrentMouseButtonState |= MotionEvent.BUTTON_PRIMARY;
                SDLActivity.onNativeMouse(mCurrentMouseButtonState, MotionEvent.ACTION_DOWN, 0, 0, true);
            } else {
                mCurrentMouseButtonState &= ~MotionEvent.BUTTON_PRIMARY;
                SDLActivity.onNativeMouse(mCurrentMouseButtonState, MotionEvent.ACTION_UP, 0, 0, true);
            }
        } else if (btn.isMouseRight) {
            boolean anyRightPressed = false;
            for (TouchButton b : mButtons) {
                if (b.isMouseRight && b.isPressed) {
                    anyRightPressed = true;
                    break;
                }
            }
            if (anyRightPressed) {
                mCurrentMouseButtonState |= MotionEvent.BUTTON_SECONDARY;
                SDLActivity.onNativeMouse(mCurrentMouseButtonState, MotionEvent.ACTION_DOWN, 0, 0, true);
            } else {
                mCurrentMouseButtonState &= ~MotionEvent.BUTTON_SECONDARY;
                SDLActivity.onNativeMouse(mCurrentMouseButtonState, MotionEvent.ACTION_UP, 0, 0, true);
            }
        } else {
            if (pressed) {
                SDLActivity.onNativeKeyDown(btn.keyCode);
                if ("qsave".equals(btn.id)) {
                    SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_F5);
                } else if ("qload".equals(btn.id)) {
                    SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_F9);
                }
            } else {
                SDLActivity.onNativeKeyUp(btn.keyCode);
                if ("qsave".equals(btn.id)) {
                    SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_F5);
                } else if ("qload".equals(btn.id)) {
                    SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_F9);
                }
            }
        }
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        if (!mInitialized) return;

        // The joystick stays put in both modes: it already emits WASD, which is
        // exactly what ui_move_up/down/left/right are bound to, so it is the menu's
        // cursor and there is no reason to hide it.
        canvas.drawCircle(mJoyBaseX, mJoyBaseY, mJoyRadius, mBasePaint);
        canvas.drawCircle(mJoyThumbX, mJoyThumbY, mJoyRadius * 0.45f, mThumbPaint);
        canvas.drawCircle(mJoyThumbX, mJoyThumbY, mJoyRadius * 0.15f, mThumbDotPaint);

        // 2. Draw Touch Buttons — only the pad that is actually accepting input.
        for (TouchButton btn : activeButtons()) {
            float cornerRadius = btn.bounds.width() * 0.28f;

            Paint fillPaint;
            Paint strokePaint;

            switch (btn.buttonType) {
                case TYPE_LMB:
                    fillPaint = btn.isPressed ? mLkmPressedPaint : mLkmPaint;
                    strokePaint = mLkmStrokePaint;
                    break;
                case TYPE_RMB:
                    fillPaint = btn.isPressed ? mPkmPressedPaint : mPkmPaint;
                    strokePaint = mPkmStrokePaint;
                    break;
                case TYPE_MEDKIT:
                    fillPaint = btn.isPressed ? mMedkitPressedPaint : mMedkitPaint;
                    strokePaint = mMedkitStrokePaint;
                    break;
                case TYPE_BANDAGE:
                    fillPaint = btn.isPressed ? mBandagePressedPaint : mBandagePaint;
                    strokePaint = mBandageStrokePaint;
                    break;
                case TYPE_QE:
                    fillPaint = btn.isPressed ? mQePressedPaint : mQePaint;
                    strokePaint = mQeStrokePaint;
                    break;
                case TYPE_WEAPON:
                    fillPaint = btn.isPressed ? mWeaponPressedPaint : mWeaponPaint;
                    strokePaint = mWeaponStrokePaint;
                    break;
                case TYPE_DETECTOR:
                    fillPaint = btn.isPressed ? mDetectorPressedPaint : mDetectorPaint;
                    strokePaint = mDetectorStrokePaint;
                    break;
                default:
                    fillPaint = btn.isPressed ? mButtonPressedPaint : mButtonPaint;
                    strokePaint = mButtonStrokePaint;
                    break;
            }

            // Fill
            canvas.drawRoundRect(btn.bounds, cornerRadius, cornerRadius, fillPaint);
            // Stroke
            canvas.drawRoundRect(btn.bounds, cornerRadius, cornerRadius, strokePaint);

            // Text Label
            float fontSize = btn.bounds.height() * (btn.label.length() > 6 ? 0.22f : (btn.label.length() > 4 ? 0.26f : (btn.label.length() > 2 ? 0.32f : 0.40f)));
            mTextPaint.setTextSize(fontSize);

            float textY = btn.bounds.centerY() - ((mTextPaint.descent() + mTextPaint.ascent()) / 2);
            canvas.drawText(btn.label, btn.bounds.centerX(), textY, mTextPaint);
        }
    }
}
