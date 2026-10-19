package org.monolith;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/**
 * Declarative catalogue of the graphics settings the launcher exposes.
 *
 * <p>Every console variable here was read out of the engine's own console
 * registration rather than guessed, and so was every accepted value. That
 * matters more than it looks: a user.ltx line whose value does not match the
 * console command's type is rejected with "~ Invalid syntax in call to
 * 'r2_smap_size'" and then silently keeps the preset's value, so the slider
 * reads one number and the engine runs another. Three value shapes live here:
 *
 * <ul>
 *   <li>mask commands ({@code CCC_Mask}) take {@code on} / {@code off}
 *       -- {@code r2_sun}, {@code r2_dof_enable}, {@code r2_aa};</li>
 *   <li>token commands ({@code CCC_Token}) take the literal token strings from
 *       the engine's own token table -- {@code r3_msaa} is
 *       {@code st_opt_off|2x|4x|8x}, {@code r2_ssao_mode} is
 *       {@code disabled|default|hdao|hbao};</li>
 *   <li>ranged commands ({@code CCC_Float} / {@code CCC_Integer}) take a
 *       number, and anything outside the declared range is refused --
 *       {@code r2_slight_fade} below 0.2 is rejected outright.</li>
 * </ul>
 *
 * <p>Grouping follows how the effects actually relate to each other rather than
 * how they are implemented, because that is what decides whether a combination
 * on screen makes sense. The clearest case is brightness/contrast/gamma sitting
 * next to the tonemap controls: gamma lives in the {@code CCC_Gamma} colour
 * pass that runs before the tonemap shader, and the tonemap itself is the same
 * luminance phase that carries bloom. Turning the tonemap off does not disable
 * bloom, it only zeroes the tonemap curve -- so bloom and tonemap belong in one
 * group, and the labels say so.
 */
public final class GraphicsOptions {

    private GraphicsOptions() {}

    public static final int TOGGLE = 0;
    public static final int TOKEN = 1;
    public static final int SLIDER = 2;

    /** One exposed setting. */
    public static final class Opt {
        public final String cv;
        public final String label;
        public final int kind;
        /** TOKEN: the exact strings the engine's token table accepts. */
        public final String[] tokenValues;
        /** TOKEN: what to show for each token. */
        public final String[] tokenLabels;
        /** SLIDER: inclusive range and step. */
        public final float min, max, step;
        public final int decimals;
        /**
         * Value per preset, in PRESET_IDS order. This is what the control falls
         * back to when the user has not overridden it, so switching preset
         * moves the sliders to match what the engine will actually run.
         */
        public final String[] perPreset;

        Opt(String cv, String label, int kind, String[] tokenValues, String[] tokenLabels,
            float min, float max, float step, int decimals, String[] perPreset) {
            this.cv = cv;
            this.label = label;
            this.kind = kind;
            this.tokenValues = tokenValues;
            this.tokenLabels = tokenLabels;
            this.min = min;
            this.max = max;
            this.step = step;
            this.decimals = decimals;
            this.perPreset = perPreset;
        }

        public String presetDefault(String presetId) {
            int i = Arrays.asList(PRESET_IDS).indexOf(presetId);
            if (i < 0) i = PRESET_DEFAULT_INDEX;
            return perPreset[i];
        }

        int sliderSteps() {
            return Math.max(1, Math.round((max - min) / step));
        }

        String format(float raw) {
            if (decimals == 0) return String.valueOf(Math.round(raw));
            return String.format(java.util.Locale.US, "%." + decimals + "f", raw);
        }

        float clampToStep(float raw) {
            float snapped = min + Math.round((raw - min) / step) * step;
            return Math.max(min, Math.min(max, snapped));
        }
    }

    /** A titled group of related settings. */
    public static final class Group {
        public final String title;
        /** Shown under the title when the group's controls are interdependent. */
        public final String note;
        public final List<Opt> opts = new ArrayList<>();

        Group(String title, String note) { this.title = title; this.note = note; }
    }

    public static final String[] PRESET_IDS =
        { "potato", "minimum", "low", "balanced", "high", "extreme" };

    /** "balanced" -- the index every out-of-range preset id falls back to. */
    public static final int PRESET_DEFAULT_INDEX = 3;

    // Shared token tables, verbatim from the engine. Labels are ours; values
    // are the engine's, and writing anything else gets the line rejected.
    private static final String[] T_ONOFF = { "on", "off" };
    private static final String[] T_ONOFF_L = { "On", "Off" };
    private static final String[] T_LEVEL = { "st_opt_off", "st_opt_low", "st_opt_medium", "st_opt_high" };
    private static final String[] L_LEVEL = { "Off", "Low", "Medium", "High" };
    private static final String[] T_MSMAA = { "st_opt_off", "2x", "4x", "8x" };
    private static final String[] L_MSMAA = { "Off", "2x", "4x", "8x" };
    private static final String[] T_SSAO = { "disabled", "default", "hdao", "hbao" };
    private static final String[] L_SSAO = { "Off", "Cheap", "HDAO", "HBAO" };
    private static final String[] T_SMAP = { "512", "1024", "2048", "4096" };
    private static final String[] L_SMAP = { "512 (fastest)", "1024", "2048", "4096 (best)" };
    private static final String[] T_WATER = { "st_opt_off", "st_opt_low", "st_opt_medium", "st_opt_high", "st_opt_ultra" };
    private static final String[] L_WATER = { "Off", "Low", "Medium", "High", "Ultra" };
    // texture_lod is an integer 0..4 where LOWER is better: it drops mip levels
    // (glTexture.cpp reduce_lod_texture_list / calc_texture_size), trading
    // sharpness and VRAM for fill rate.
    private static final String[] T_TEXLOD = { "0", "1", "2", "3", "4" };
    private static final String[] L_TEXLOD =
        { "Full detail", "High", "Medium", "Low", "Minimal (fastest)" };

    private static Group g(String title, String note) { return new Group(title, note); }

    private static Opt toggle(String cv, String label, String... perPreset) {
        return new Opt(cv, label, TOGGLE, T_ONOFF, T_ONOFF_L, 0, 0, 0, 0, perPreset);
    }

    private static Opt token(String cv, String label, String[] tv, String[] tl, String... perPreset) {
        return new Opt(cv, label, TOKEN, tv, tl, 0, 0, 0, 0, perPreset);
    }

    private static Opt slider(String cv, String label, float min, float max, float step, int dec,
            String... perPreset) {
        return new Opt(cv, label, SLIDER, null, null, min, max, step, dec, perPreset);
    }

    /** The full panel, in display order. Built once, read-only. */
    public static List<Group> build() {
        List<Group> groups = new ArrayList<>();

        // ------------------------------------------------------------------
        // Textures. texture_lod is the coarse lever -- it strips mip levels off
        // every texture in the game -- and the three below shape what is left.
        // ------------------------------------------------------------------
        Group tex = g("TEXTURES & DETAIL", null);
        tex.opts.add(token("texture_lod", "Texture detail", T_TEXLOD, L_TEXLOD,
                "3", "3", "2", "1", "1", "0"));
        tex.opts.add(slider("r__tf_aniso", "Anisotropic filtering", 1, 16, 1, 0,
                "1", "2", "4", "4", "8", "16"));
        tex.opts.add(slider("r2_tf_mipbias", "Texture sharpness", -3, 3, 0.5f, 1,
                "1.0", "0.5", "0.0", "0.0", "0.0", "0.0"));
        tex.opts.add(slider("r__detail_density", "Grass density", 0.1f, 0.99f, 0.01f, 2,
                "0.30", "0.30", "0.45", "0.60", "0.75", "0.90"));
        tex.opts.add(toggle("r2_detail_bump", "Detail bump mapping",
                "off", "off", "on", "on", "on", "on"));
        tex.opts.add(toggle("r2_steep_parallax", "Steep parallax",
                "off", "off", "off", "off", "off", "on"));
        groups.add(tex);

        // ------------------------------------------------------------------
        // Lighting & shadows. The heaviest group: the sun pass is a second full
        // scene render plus a shadow map.
        //
        // Deliberately NOT here: r2_sun, r2_sun_details, r__actor_shadow,
        // r2_volumetric_lights, r2_static_lighting, r2_slight_fade. Those are
        // owned by the "No shadows / No sun / Dynamic light" checkboxes, which
        // also set the matching -noshadows / -nodlights launch flags. Offering
        // them twice gave one setting two owners -- unticking the checkbox left
        // the panel toggle showing "on" while the engine ran off, which is worse
        // than not offering it at all. The controls below are the ones the
        // checkboxes leave alone.
        // ------------------------------------------------------------------
        Group light = g("LIGHTING & SHADOWS", null);
        light.opts.add(token("r2_sun_quality", "Shadow detail quality", T_LEVEL, L_LEVEL,
                "st_opt_low", "st_opt_low", "st_opt_low", "st_opt_medium", "st_opt_high", "st_opt_high"));
        light.opts.add(token("r2_smap_size", "Shadow map resolution", T_SMAP, L_SMAP,
                "512", "512", "1024", "2048", "2048", "4096"));
        light.opts.add(token("r3_water_refl", "Water reflection", T_WATER, L_WATER,
                "st_opt_off", "st_opt_low", "st_opt_low", "st_opt_medium", "st_opt_high", "st_opt_high"));
        light.opts.add(slider("r2_ls_squality", "Lightmap quality", 0.5f, 1.0f, 0.05f, 2,
                "0.50", "0.60", "0.80", "1.00", "1.00", "1.00"));
        light.opts.add(slider("r2_gloss_factor", "Surface shine", 0, 10, 1, 0,
                "0", "1", "2", "4", "6", "8"));
        light.opts.add(toggle("ai_use_torch_dynamic_lights", "Torch casts light",
                "off", "on", "on", "on", "on", "on"));
        groups.add(light);

        // ------------------------------------------------------------------
        // Colour. Gamma/brightness/contrast are the CCC_Gamma colour pass, which
        // runs before everything else here and is the cheapest way to fix a
        // washed-out or crushed image without touching the scene.
        //
        // The tonemap is a different beast: it is a full-screen luminance pass
        // with an eye-adaptation term that smooths over time, so it costs real
        // frame time and is off for the fast presets.
        // ------------------------------------------------------------------
        Group colour = g("BRIGHTNESS, CONTRAST & TONEMAP", null);
        colour.opts.add(slider("rs_c_brightness", "Brightness", 0.5f, 1.5f, 0.05f, 2,
                "1.05", "1.05", "1.00", "1.00", "1.00", "1.00"));
        colour.opts.add(slider("rs_c_contrast", "Contrast", 0.5f, 1.5f, 0.05f, 2,
                "1.05", "1.05", "1.00", "1.00", "1.00", "1.00"));
        colour.opts.add(slider("rs_c_gamma", "Gamma", 0.5f, 1.5f, 0.05f, 2,
                "0.95", "0.95", "1.00", "1.00", "1.00", "1.00"));
        colour.opts.add(toggle("r2_tonemap", "Tonemapping (HDR compression)",
                "off", "off", "off", "on", "on", "on"));
        colour.opts.add(slider("r2_tonemap_amount", "Tonemap strength", 0, 1, 0.05f, 2,
                "0.00", "0.00", "0.00", "0.70", "0.70", "0.80"));
        colour.opts.add(slider("r2_tonemap_middlegray", "Tonemap mid grey", 0, 2, 0.05f, 2,
                "0.00", "0.00", "0.00", "1.00", "1.00", "1.05"));
        colour.opts.add(slider("r2_tonemap_lowlum", "Tonemap low light", 0.0001f, 1, 0.01f, 4,
                "0.0001", "0.0001", "0.0001", "0.0001", "0.0500", "0.1000"));
        colour.opts.add(slider("r2_tonemap_adaptation", "Eye adaptation speed", 0.01f, 10, 0.05f, 2,
                "0.01", "0.01", "0.01", "1.00", "1.00", "2.00"));
        groups.add(colour);

        // ------------------------------------------------------------------
        // Bloom shares the luminance phase with the tonemap: bright-pass ->
        // blur -> composite. r2_ls_bloom_threshold gates what counts as bright,
        // so raising it is what makes only real highlights glow.
        // ------------------------------------------------------------------
        Group bloom = g("BLOOM", "Same pass as tonemapping; works with it off.");
        bloom.opts.add(toggle("r2_ls_bloom_fast", "Fast bloom",
                "on", "on", "on", "on", "off", "off"));
        bloom.opts.add(slider("r2_ls_bloom_threshold", "Bloom threshold", 0, 1, 0.01f, 2,
                "0.90", "0.90", "0.80", "0.60", "0.40", "0.30"));
        bloom.opts.add(slider("r2_ls_bloom_speed", "Bloom fade speed", 0, 100, 1, 0,
                "100", "100", "100", "100", "60", "40"));
        bloom.opts.add(slider("r2_ls_bloom_kernel_g", "Bloom blur passes", 1, 7, 1, 0,
                "1", "1", "2", "3", "4", "6"));
        bloom.opts.add(slider("r2_ls_bloom_kernel_scale", "Bloom blur radius", 0.5f, 2, 0.05f, 2,
                "0.50", "0.50", "0.70", "0.70", "1.00", "1.50"));
        groups.add(bloom);

        // ------------------------------------------------------------------
        // Post-processing and atmospheric effects. Cheap individually, expensive
        // all at once -- which is why the fast presets turn most of them off.
        // ------------------------------------------------------------------
        Group fx = g("POST-PROCESSING & EFFECTS", null);
        fx.opts.add(token("r3_msaa", "Anti-aliasing (MSAA)", T_MSMAA, L_MSMAA,
                "st_opt_off", "st_opt_off", "st_opt_off", "st_opt_off", "2x", "4x"));
        fx.opts.add(token("r2_ssao_mode", "Ambient occlusion", T_SSAO, L_SSAO,
                "disabled", "disabled", "disabled", "default", "hdao", "hbao"));
        fx.opts.add(token("r2_sun_shafts", "Sun shafts (god rays)", T_LEVEL, L_LEVEL,
                "st_opt_off", "st_opt_off", "st_opt_off", "st_opt_medium", "st_opt_medium", "st_opt_high"));
        fx.opts.add(toggle("r2_dof_enable", "Depth of field",
                "off", "off", "off", "off", "on", "on"));
        fx.opts.add(toggle("r2_aa", "Anti-aliasing (FXAA)",
                "off", "off", "off", "on", "on", "on"));
        fx.opts.add(toggle("r3_volumetric_smoke", "Volumetric smoke",
                "off", "off", "on", "on", "on", "on"));
        fx.opts.add(toggle("r3_dynamic_wet_surfaces", "Rain wetness on surfaces",
                "off", "off", "on", "on", "on", "on"));
        fx.opts.add(toggle("r2_soft_particles", "Soft particles",
                "off", "off", "off", "on", "on", "on"));
        fx.opts.add(toggle("r2_soft_water", "Soft water",
                "off", "off", "off", "on", "on", "on"));
        fx.opts.add(slider("r2_gi_refl", "Screen space reflections", 0, 0.99f, 0.01f, 2,
                "0.00", "0.00", "0.00", "0.00", "0.50", "0.90"));
        groups.add(fx);

        // ------------------------------------------------------------------
        // Performance. Visibility distance is the single biggest lever on both
        // frame time and how much of the world fits in memory; skeleton update
        // rate is what turns crowd animation into a slideshow if left high.
        // ------------------------------------------------------------------
        Group perf = g("PERFORMANCE & VIEW", null);
        perf.opts.add(slider("rs_vis_distance", "Draw distance", 0.4f, 1.5f, 0.05f, 2,
                "0.50", "0.60", "0.80", "1.00", "1.20", "1.40"));
        perf.opts.add(slider("r__geometry_lod", "Model detail", 0.1f, 2.0f, 0.05f, 2,
                "0.50", "0.60", "0.75", "0.90", "1.00", "1.25"));
        perf.opts.add(slider("rs_skeleton_update", "Animation update rate", 2, 128, 1, 0,
                "32", "24", "16", "10", "8", "4"));
        perf.opts.add(slider("r2_ssa_lod_a", "Distant object LOD", 16, 96, 1, 0,
                "32", "32", "48", "64", "64", "96"));
        perf.opts.add(slider("r2_sun_far", "Sun shadow far plane", 51, 180, 1, 0,
                "60", "70", "80", "100", "120", "150"));
        perf.opts.add(slider("fov", "Field of view", 50, 110, 1, 0,
                "60", "70", "70", "75", "80", "85"));
        groups.add(perf);

        return groups;
    }

    /** Every console variable the panel owns, in order. */
    public static List<String> allKeys() {
        List<String> keys = new ArrayList<>();
        for (Group grp : build()) {
            for (Opt o : grp.opts) {
                keys.add(o.cv);
            }
        }
        return keys;
    }

    /** Lookup by console variable, or null when the panel does not own it. */
    public static Opt find(String cv) {
        for (Group grp : build()) {
            for (Opt o : grp.opts) {
                if (o.cv.equals(cv)) return o;
            }
        }
        return null;
    }

    /** Preset id -> the settings that preset applies, for the keys we expose. */
    public static Map<String, String> presetValues(String presetId) {
        Map<String, String> m = new LinkedHashMap<>();
        for (Group grp : build()) {
            for (Opt o : grp.opts) {
                m.put(o.cv, o.presetDefault(presetId));
            }
        }
        return m;
    }
}