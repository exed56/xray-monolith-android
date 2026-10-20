"""Диагностический лог фазы солнца/теней на Android (из снапшота Tsifrokayf).

Коллега добавил в openxray-android лог состояния солнца и каскадов теней —
он нужен, чтобы на телефоне понять, почему тени «Зова Припяти» (CoP) или
«чистого неба» (Clear Sky) не рисуются.

Патч переносит только диагностику: проверка noshadows остаётся, иначе
опция -noshadows перестанет отключать фазу солнца.

Запуск:  python3 tools/port_sun_debug_log.py
"""
import os

p = 'src/Layers/xrRender_R2/render_phase_sun.cpp'
s = open(p, encoding='utf-8').read()

BLOCK = '''
#if defined(XR_PLATFORM_ANDROID)
    // XR_MONOLITH_PORT: диагностика фазы солнца на Android (из снапшота
    // Tsifrokayf). Периодически печатает состояние солнца, чтобы понять,
    // почему тени (CoP «Зов Припяти» / Clear Sky «чистое небо») не рисуются.
    static u32 s_sunLogFrames = 0;
    if ((++s_sunLogFrames % 150) == 0)
        Msg("* sunDBG active=%d flag_sun=%d sunstatic=%d sun_color=(%.3f,%.3f,%.3f) diffuse2s=%.4f eps=%.4f",
            int(o.active), int(ps_r2_ls_flags.test(R2FLAG_SUN)), int(RImplementation.o.sunstatic),
            sun_color.r, sun_color.g, sun_color.b, double(u_diffuse2s(sun_color.r, sun_color.g, sun_color.b)), double(EPS));
#endif
'''

anchor = '''    if (RImplementation.o.sunstatic || RImplementation.o.noshadows)
'''
if 'sunDBG' in s:
    print('уже добавлено')
elif anchor in s:
    s = s.replace(anchor, anchor + BLOCK, 1)
    open(p, 'w', encoding='utf-8').write(s)
    print('render_phase_sun.cpp: добавлена диагностика')
else:
    print('якорь не найден')
