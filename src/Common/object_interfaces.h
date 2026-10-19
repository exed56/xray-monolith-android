#pragma once

// XR_MONOLITH_PORT: в дереве монолита были две версии этого заголовка —
// эта (общая, из Common) и в xrServerEntities. Обе объявляют IPureDestroyableObject
// и IPureServerObject, поэтому при попадании в один TU они давали
// «redefinition of 'IPureDestroyableObject'».
//
// Каноничной делаем версию xrServerEntities: в ней есть метод destroy(),
// на который рассчитывает игровой код, и она используется самим
// monolith-кодом. Здесь оставляем только перенаправление.
#include "../xrServerEntities/object_interfaces.h"
