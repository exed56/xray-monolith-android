import re

# 1) вызываем init_game_mode() в InitEngine() — до инициализации устройства
p = 'src/xrEngine/x_ray.cpp'
s = open(p, encoding='utf-8').read()

if 'init_game_mode();' not in s:
    anchor = '''void InitEngine()
{
	Engine.Initialize();'''
    new = '''void InitEngine()
{
	// XR_MONOLITH_PORT: режим игровой сборки (-soc / -cs / -cop) должен быть
	// известен до инициализации устройства и загрузки конфигов.
	init_game_mode();
	Engine.Initialize();'''
    if anchor in s:
        s = s.replace(anchor, new, 1)
        open(p, 'w', encoding='utf-8').write(s)
        print('x_ray.cpp: init_game_mode() вызывается в InitEngine()')
    else:
        print('якорь InitEngine не найден')
else:
    print('уже вызывается')
