"""Открывает члены CStatGraph, которые использует рендер.

dxStatGraphRender.cpp (слой рендера) обращается к subgraphs, m_Markers,
back_color и элементам графа напрямую, но в StatGraph.h они объявлены в
защищённой секции. В исходниках монолита это работало, потому что там
рендер был частью того же модуля; после переноса слоя рендера доступ
перестал быть законным.

Решение: сделать эти члены публичными.

Запуск:  python3 tools/fix_stat_graph_access.py
"""
import re

p = 'src/xrEngine/StatGraph.h'
s = open(p, encoding='utf-8').read()

# первая защищённая секция — с данными графа
s = s.replace('''protected:
	struct SElement
	{
		u32 color;
		float data;''', '''// XR_MONOLITH_PORT: слой рендера (dxStatGraphRender.cpp) обращается к этим
// членам напрямую — в монолите это был один модуль, после переноса слоя
// рендера доступ перестал быть законным. Делаем члены публичными.
public:
	struct SElement
	{
		u32 color;
		float data;''', 1)

# вторая защищённая секция — перед RenderBack()
s = s.replace('''protected:
	// virtual void RenderBack ();''', '''public:
	// virtual void RenderBack ();''', 1)

open(p, 'w', encoding='utf-8').write(s)
print('StatGraph.h: члены графа открыты')
