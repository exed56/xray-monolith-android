#pragma once

// XR_MONOLITH_PORT: в дереве монолита были две копии этого
// заголовка — здесь и в src/Common. Обе попадали в один TU и давали
// «redefinition of CCloner/compare». Каноничная версия — в
// src/Common (в ней ISerializable и type_traits).
#include "../Common/object_destroyer.h"
