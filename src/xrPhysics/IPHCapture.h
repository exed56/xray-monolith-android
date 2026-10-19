#pragma once
class IPhysicsShellHolder;

class IPHCapture
{
public:
	virtual bool Failed() =0;
	virtual void RemoveConnection(IPhysicsShellHolder* O) = 0;
	virtual void Release() =0;
protected:
	virtual ~IPHCapture() =0;

};


// XR_MONOLITH_PORT: чисто виртуальный деструктор обязан иметь
// определение — компилятор строит vtable и ссылается на него.
// MSVC на Windows это почему-то прощал, clang требует.
inline IPHCapture::~IPHCapture() {}
class CPHCharacter;
struct NearestToPointCallback;
XRPHYSICS_API IPHCapture* phcapture_create(CPHCharacter* ch, IPhysicsShellHolder* object,
                                           NearestToPointCallback* cb /*=0*/);
XRPHYSICS_API IPHCapture* phcapture_create(CPHCharacter* ch, IPhysicsShellHolder* object, u16 element);
XRPHYSICS_API void phcapture_destroy(IPHCapture* & c);
