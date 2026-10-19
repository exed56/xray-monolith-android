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

// XR_MONOLITH_PORT: в дереве монолита класса ISerializable нет (в openxray это
// базовый интерфейс с save/load, см. openxray-android/src/Common/
// object_interfaces.h). Шаблоны object_saver/object_loader проверяют
// is_base_and_derived<ISerializable, T> — объявляем пустой базовый класс,
// чтобы проверка всегда давала false и ветка сериализации не включалась.
class ISerializable
{
};
