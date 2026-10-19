"""Генерация CMake-списков для GL-таргета рендера.

Берёт готовый список файлов из openxray-android (src/Layers/xrRenderPC_GL/
CMakeLists.txt) и раскладывает его по трём OBJECT-библиотекам:

    xrRender_obj      — общий слой рендера (src/Layers/xrRender)
    xrRenderGL_obj    — GL-замены D3D-файлов (src/Layers/xrRenderGL)
    xrRenderPC_GL_obj — точка входа GL-рендера (src/Layers/xrRenderPC_GL)

Запуск:  python3 tools/gen_gl_render_cmake.py
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OPENXRAY = '/home/lesad/project/stalker-mobilw/openxray-android'

SRC = os.path.join(OPENXRAY, 'src/Layers/xrRenderPC_GL/CMakeLists.txt')
OUT_DIR = os.path.join(ROOT, 'src/Layers/xrRenderPC_GL')

RE_ITEM = re.compile(r'^\s*(?:\.\./xrRenderGL/|\.\./xrRender/)?[A-Za-z0-9_]+\.(?:cpp|h|hpp)\s*$')


def parse():
    local, render, rendergl = [], [], []
    for line in open(SRC, encoding='utf-8', errors='ignore'):
        line = line.split('#')[0].strip()
        if not line or line.startswith('..'):
            continue
        if not RE_ITEM.match(line):
            continue
        if line.endswith('.h') and not line.endswith('.hpp'):
            # заголовочки в списке openxay не компилируются, но нужны для
            # списка зависимостей — оставляем, cmake их проигнорирует как SOURCE
            pass
        local.append(line)
    # отдельно вычитываем блоки с ../xrRender и ../xrRenderGL
    text = open(SRC, encoding='utf-8', errors='ignore').read()
    for m in re.finditer(r'\.\./xrRenderGL/([A-Za-z0-9_./()]+)', text):
        rendergl.append(m.group(1))
    for m in re.finditer(r'\.\./xrRender/([A-Za-z0-9_./()]+)', text):
        render.append(m.group(1))
    return local, sorted(set(render)), sorted(set(rendergl))


INCLUDES = '''    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrRender"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrRenderGL"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrRender_R2"
    "${CMAKE_SOURCE_DIR}/src/Include/xrRender"
    "${CMAKE_SOURCE_DIR}/src/Layers/xrAPI"
    "${CMAKE_SOURCE_DIR}/src/Include/xrAPI"
    "${CMAKE_SOURCE_DIR}/sdk/include"
    "${CMAKE_SOURCE_DIR}/sdk/include/DirectXMesh"
    "${CMAKE_SOURCE_DIR}/Externals"
    "${CMAKE_SOURCE_DIR}/Externals/gli"
    "${CMAKE_SOURCE_DIR}/Externals/gli/external"
'''


def emit(name, files, header):
    out = [header, '']
    out.append('set(%s_FILES' % name)
    for f in files:
        # имена вида Blender_Lm(EbB).cpp содержат скобки — CMake считает их
        # списком аргументов, поэтому такое имя берём в кавычки
        if re.search(r'[()\s]', f):
            out.append('    "%s"' % f)
        else:
            out.append('    %s' % f)
    out.append(')')
    out.append('')
    out.append('add_library(%s OBJECT ${%s_FILES})' % (name, name))
    out.append('')
    out.append('target_include_directories(%s PUBLIC' % name)
    out.append(INCLUDES.rstrip())
    out.append(')')
    out.append('')
    # PCH общего слоя рендера — stdafx.h из xrRenderPC_GL
    out.append('# PCH общего слоя рендера: в openxray это stdafx.h из xrRenderPC_GL,')
    out.append('# он подключается принудительно ко всем TU слоя xrRender.')
    out.append('target_compile_options(%s PUBLIC -include "${CMAKE_SOURCE_DIR}/src/Layers/xrRenderPC_GL/stdafx.h")' % name)
    out.append('')
    return '\n'.join(out)


def main():
    local, render, rendergl = parse()
    os.makedirs(OUT_DIR, exist_ok=True)

    hdr_gl = ('# src/Layers/xrRenderPC_GL/CMakeLists.txt\n'
              '# XR_MONOLITH_PORT: GLES-таргет рендера, перенесённый из openxray-android.\n'
              '#\n'
              '# В openxray-android это единая библиотека xrRender_GL: общий слой xrRender\n'
              '# (104 файла), GL-замены (src/Layers/xrRenderGL) и точка входа\n'
              '# (src/Layers/xrRenderPC_GL). Здесь та же раскладка, но общий слой и GL-замены\n'
              '# вынесены в отдельные OBJECT-библиотеки, чтобы их можно было\n'
              '# переиспользовать и для других бэкендов.\n'
              '#\n'
              '# Файл xrRender/stdafx.h не используется: PCH слоя — здесь.\n')

    hdr_render = ('# src/Layers/xrRender/CMakeLists.txt\n'
                  '# XR_MONOLITH_PORT: общий слой рендера. Список файлов взят из GL-таргета\n'
                  '# openxray-android (src/Layers/xrRenderPC_GL/CMakeLists.txt) — это ровно\n'
                  '# те файлы, которые умеют собираться с GLES-бэкендом.\n')

    hdr_rendergl = ('# src/Layers/xrRenderGL/CMakeLists.txt\n'
                    '# XR_MONOLITH_PORT: GL-замены D3D-файлов рендера (gl*.cpp). Перенесены\n'
                    '# из openxray-android без изменений.\n')

    with open(os.path.join(OUT_DIR, 'CMakeLists.txt'), 'w', encoding='utf-8') as f:
        f.write(emit('xrRenderPC_GL_obj', local, hdr_gl))
    with open(os.path.join(ROOT, 'src/Layers/xrRender/CMakeLists.txt'), 'w', encoding='utf-8') as f:
        f.write(emit('xrRender_obj', render, hdr_render))
    with open(os.path.join(ROOT, 'src/Layers/xrRenderGL/CMakeLists.txt'), 'w', encoding='utf-8') as f:
        f.write(emit('xrRenderGL_obj', rendergl, hdr_rendergl))

    print('xrRender_obj: %d файлов' % len(render))
    print('xrRenderGL_obj: %d файлов' % len(rendergl))
    print('xrRenderPC_GL_obj: %d файлов' % len(local))


if __name__ == '__main__':
    main()
