"""Дописывает в monolith src/xrEngine/Render.h недостающие типы openxray.

После tools/merge_render_interface.py интерфейс рендера содержит методы
openxray, но не содержит их вспомогательных типов (RenderContext,
BackendAPI, ScopedContext, RenderStatistics) и предварительных объявлений
(IGameFont, IPerformanceAlert, SDL_Window, SPPInfo).
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
MON = os.path.join(ROOT, 'src/xrEngine/Render.h')
OPX = '/home/lesad/project/stalker-mobilw/openxray-android/src/xrEngine/Render.h'

FWD = '''// XR_MONOLITH_PORT: предварительные объявления, добавленные в openxray при
// модернизации слоя рендера.
struct SDL_Window;
struct SPPInfo;
class IGameFont;
class IPerformanceAlert;

'''

BLOCKS = '''	enum class BackendAPI : u32
	{
		D3D9,
		D3D10,
		D3D11,
		OpenGL
	};

	enum RenderContext
	{
		NoContext = -1,
		PrimaryContext,
		HelperContext
	};

	class ENGINE_API ScopedContext
	{
		RenderContext previousContext;

	public:
		ScopedContext(RenderContext context);
		~ScopedContext();
	};

'''


def main():
    mon = open(MON, encoding='utf-8').read()
    opx = open(OPX, encoding='utf-8', errors='ignore').read()

    # 1) RenderStatistics из openxray
    i = opx.find('    struct RenderStatistics')
    j = opx.find('\n    };', i)
    stats = opx[i:j + len('\n    };')]
    # переносим в тело класса IRender
    anchor = 'class ENGINE_API IRender\n{\npublic:\n'
    assert anchor in mon
    mon = mon.replace(anchor, anchor + stats + '\n\n' + BLOCKS, 1)

    # 2) предварительные объявления
    marker = '//////////////////////////////////////////////////////////////////////////\n// definition (Renderer)'
    if marker in mon:
        mon = mon.replace(marker, FWD + marker, 1)
    else:
        mon = mon.replace('class ENGINE_API IRender\n', FWD + 'class ENGINE_API IRender\n', 1)

    # 3) CStatTimer (xrCore/FTimer.h) нужен для RenderStatistics
    if 'FTimer.h' not in mon and 'xrCore/FTimer.h' not in mon:
        mon = mon.replace('#include "../xrCDB/Frustum.h"',
                          '#include "../xrCDB/Frustum.h"\n'
                          '// XR_MONOLITH_PORT: CStatTimer — из xrCore/FTimer.h; используется в\n'
                          '// RenderStatistics.\n'
                          '#include "../xrCore/FTimer.h"', 1)

    open(MON, 'w', encoding='utf-8').write(mon)
    print('Render.h: добавлены типы openxray (RenderStatistics, RenderContext, '
          'BackendAPI, ScopedContext) и предварительные объявления')


if __name__ == '__main__':
    main()
