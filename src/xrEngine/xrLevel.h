#pragma once

// XR_MONOLITH_PORT: описания вершин графа и константы версий живут в
// src/Common/LevelStructure.hpp (версия openxray, оттуда взят стек навигации
// xrAICore). Раньше те же определения были продублированы здесь, и при
// обоих включениях получалось «redefinition of NodeCompressed13».
//
// Старый формат вершин (версии 10/13, Anomaly) больше не используется:
// граф читается в формате openxray.

#include "../Common/LevelStructure.hpp"
