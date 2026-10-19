#!/usr/bin/env python3
"""XR_MONOLITH_PORT: автодоставка #include по выводу компилятора.

Движок X-Ray на Windows собирался с единым precompiled header редактора, откуда
в любой файл попадали все заголовки движка. В Android-порту редактора нет, и
каждый модуль должен тянуть нужное сам. Список отсутствующих символов велик,
и большую его часть составляют одни и те же несколько типов.

Этот скрипт разбирает вывод компилятора, сопоставляет «неизвестный символ» ->
заголовок и дописывает include в файл, где символ не найден. Повторяет, пока
есть прогресс.

Запуск:  python3 tools/fix_missing_includes.py [максимум_итераций]
"""
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
BUILD = os.path.join(ROOT, "build", "android")

# Символ -> заголовок, который его объявляет.
SYMBOLS = {
    "Device":                 "../../xrEngine/device.h",
    "CRenderDevice":          "../../xrEngine/device.h",
    "CObject":                "../../xrEngine/xr_object.h",
    "CGameFont":              "../../xrEngine/GameFont.h",
    "ref_sound":              "../../xrSound/Sound.h",
    "ref_sound_data_ptr":     "../../xrSound/Sound.h",
    "smart_cast":             "../../xrServerEntities/smart_cast.h",
    "g_pGameLevel":           "../../xrEngine/IGame_Level.h",
    "g_pGamePersistent":      "../../xrEngine/IGame_Persistent.h",
    "ISheduled":              "../../xrEngine/ISheduled.h",
    "CDUInterface":           "../../xrEngine/EngineAPI.h",
    "DLL_Pure":               "../../xrEngine/EngineAPI.h",
    "CEF_Storage":            "../../xrGame/ef_storage.h",
    "CALifeRegistryContainer": "../../xrGame/alife_registry_container.h",
    "CSpaceRestriction":      "../../xrGame/space_restriction.h",
    "IPureSerializeObject":   "../../xrServerEntities/object_interfaces.h",
    "IPureDestroyableObject": "../../xrServerEntities/object_interfaces.h",
    "IPureServerObject":      "../../xrServerEntities/object_interfaces.h",
    "CPureSerializeObject":   "../../xrServerEntities/object_interfaces.h",
    "ISerializable":          "../../xrServerEntities/object_interfaces.h",
    "xr_lua":                 "../../xrServerEntities/script_engine.h",
    "CUIWindow":              "../../xrGame/ui/UIWindow.h",
    "CGameObject":            "../../xrGame/GameObject.h",
    "CEntityAlive":           "../../xrGame/Actor.h",
    "net_manager":            "../../xrNetServer/NET_Common.h",
    "IEventReceiver":         "../../xrEngine/EventAPI.h",
    "IInputReceiver":         "../../xrEngine/IInputReceiver.h",
    "IWindowedApplication":   "../../xrEngine/Application.h",
    "CSound_Manager":         "../../xrSound/Sound.h",
    "FRUSTUM_MAXPLANES":      "../../xrCDB/xrCDB.h",
    "M_PI":                   "../../xrCore/_math.h",
    "CDB":                    "../../xrCDB/xrCDB.h",
    "TRI":                    "../../xrCDB/xrCDB.h",
    "ISerializable":          "../../xrServerEntities/object_interfaces.h",
    "IClassSerializable":     "../../xrServerEntities/object_interfaces.h",
    "IPureSerializeObject":   "../../xrServerEntities/object_interfaces.h",
    "IPureDestroyableObject": "../../xrServerEntities/object_interfaces.h",
    "IPureServerObject":      "../../xrServerEntities/object_interfaces.h",
    "IPureSchedulableObject": "../../xrServerEntities/object_interfaces.h",
    "CPureSerializeObject":   "../../xrServerEntities/object_interfaces.h",
    "ai":                     "../../xrGame/ai_space.h",
    "g_ai_space":             "../../xrGame/ai_space.h",
    "smart_cast":             "../../xrServerEntities/smart_cast.h",
    "u32":                    "../../xrCore/xr_types.h",
    "u64":                    "../../xrCore/xr_types.h",
    "u8":                     "../../xrCore/xr_types.h",
    "u16":                    "../../xrCore/xr_types.h",
    "xr_string":              "../../xrCore/xrstring.h",
    "shared_str":             "../../xrCore/xrstring.h",
    "string64":               "../../xrCore/xrstring.h",
    "string128":              "../../xrCore/xrstring.h",
    "string256":              "../../xrCore/xrstring.h",
    "string_path":            "../../xrCore/xrstring.h",
    "IInputReceiver":         "../../xrEngine/IInputReceiver.h",
    "IEventReceiver":         "../../xrEngine/EventAPI.h",
    "CEF_Storage":            "../../xrGame/ef_storage.h",
    "CALifeRegistryContainer": "../../xrGame/alife_registry_container.h",
    "CSpaceRestriction":      "../../xrGame/space_restriction.h",
    "CLocationSelector":      "../../xrGame/game_location_selector.h",
    "detail_path_manager":    "../../xrGame/detail_path_manager.h",
    "CGameMtlLibrary":        "../../xrEngine/GameMtlLib.h",
    "IPhysicsShellHolder":   "../../xrPhysics/IPhysicsShellHolder.h",
    "CPHCharacter":           "../../xrPhysics/PHCharacter.h",
    "IPHStaticGeomShell":     "../../xrPhysics/IPHStaticGeomShell.h",
    "ICollisionDamageInfo":   "../../xrPhysics/IColisiondamageInfo.h",
    "ICollisionDamageReceiver": "../../xrPhysics/icollisiondamagereceiver.h",
    "IPHCapture":             "../../xrPhysics/IPHCapture.h",
    "IElevatorState":         "../../xrPhysics/IElevatorState.h",
    "IClimableObject":        "../../xrPhysics/iclimableobject.h",
    "IObject":                "../../xrEngine/xr_object.h",
    "IEventReceiver":         "../../xrEngine/EventAPI.h",
    "SE_R1_NORMAL_HQ":        "../../Layers/xrRender/Shader.h",
    "SE_R1_NORMAL_LQ":        "../../Layers/xrRender/Shader.h",
    "L_textures":             "../../Layers/xrRender/Shader.h",
    "iElement":               "../../Layers/xrRender/Shader.h",
    "CSpaceRestriction":      "../../xrGame/space_restriction.h",
    "object_rep":             "../../3rd party/luabind/detail/class_rep.hpp",
    "destruct_only_s":        "../../3rd party/luabind/detail/policy.hpp",
    "pureRender":             "../../xrEngine/pure.h",
    "pureFrame":              "../../xrEngine/pure.h",
    "m_graph":                "../../xrGame/game_location_selector.h",
    "m_failed":               "../../xrGame/detail_path_manager.h",
    "ISerializable":          "../../xrServerEntities/object_interfaces.h",
    "IClassSerializable":     "../../xrServerEntities/object_interfaces.h",
    "xr_allocator":           "../../xrCommon/xr_allocator.h",
    "xr_stack":               "../../xrCommon/xr_stack.h",
    "xr_vector":              "../../xrCommon/xr_vector.h",
    "strlwr":                 "../../xrCommon/xr_string.h",
    "FRUSTUM_MAXPLANES":      "../../xrCDB/xrCDB.h",
    "ID3DBaseTexture":        "../../Layers/xrRender/dxRenderFactory.h",
    "T_INDEX":                "../../xrCommon/xr_string.h",
    "g_pGameLevel":           "../../xrEngine/IGame_Level.h",
    "IWindowedApplication":   "../../xrEngine/Application.h",
    "RCache":                 "../../Layers/xrRender/R_Backend.h",
    "CBackend":               "../../Layers/xrRender/R_Backend.h",
    "SH_Constant":            "../../Layers/xrRender/SH_Constant.h",
    "SH_Atomic":              "../../Layers/xrRender/SH_Atomic.h",
    "r_constants_cache":      "../../Layers/xrRender/r_constants_cache.h",
}

ERR_RE = re.compile(
    r"^(?P<file>/[^\s:]+\.(?:cpp|h|hpp|inl)):\d+:\d+: error: "
    r"(?:unknown type name|use of undeclared identifier|no member named) '(?P<sym>[^']+)'",
    re.M)


def add_include(path, header):
    """Добавляет include в начало файла, если его там ещё нет."""
    rel = os.path.relpath(os.path.join(ROOT, "src", header.lstrip("./")), os.path.dirname(path))
    rel = rel.replace(os.sep, "/")
    try:
        s = open(path, encoding="utf-8", errors="ignore").read()
    except OSError:
        return False
    if '"%s"' % rel in s or '<%s>' % rel in s:
        return False
    lines = s.split("\n")
    idx = None
    for i, l in enumerate(lines[:40]):
        if l.startswith("#include"):
            idx = i
    if idx is None:
        for i, l in enumerate(lines[:40]):
            if l.startswith("#pragma once"):
                idx = i
                break
    if idx is None:
        return False
    lines.insert(idx + 1, '#include "%s"' % rel)
    open(path, "w", encoding="utf-8").write("\n".join(lines))
    return True


def main():
    max_iter = int(sys.argv[1]) if len(sys.argv) > 1 else 6
    for it in range(max_iter):
        p = subprocess.run(["ninja", "-C", BUILD, "-k", "0"],
                           capture_output=True, text=True, cwd=ROOT)
        out = p.stdout + p.stderr
        errs = list(ERR_RE.finditer(out))
        if not errs:
            print("итерация %d: неизвестных символов нет" % (it + 1))
            break
        changed = 0
        seen = set()
        for m in errs:
            f = m.group("file")
            sym = m.group("sym")
            if sym not in SYMBOLS:
                continue
            key = (f, sym)
            if key in seen:
                continue
            seen.add(key)
            if add_include(f, SYMBOLS[sym]):
                changed += 1
        print("итерация %d: файлов с ошибками %d, добавлено include %d"
              % (it + 1, len(set(m.group("file") for m in errs)), changed))
        if not changed:
            print("прогресса нет — останавливаюсь")
            break


if __name__ == "__main__":
    main()
