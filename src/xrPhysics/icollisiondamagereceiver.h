#pragma once

class ICollisionDamageReceiver
{
public:

	virtual void CollisionHit(u16 source_id, u16 bone_id, float power, const Fvector& dir, Fvector& pos) =0;
protected:
	virtual ~ICollisionDamageReceiver() =0;
;
};


// XR_MONOLITH_PORT: чисто виртуальный деструктор обязан иметь
// определение — компилятор строит vtable и ссылается на него.
// MSVC на Windows это почему-то прощал, clang требует.
inline ICollisionDamageReceiver::~ICollisionDamageReceiver() {}
struct dContact;
struct SGameMtl;
XRPHYSICS_API void DamageReceiverCollisionCallback(bool& do_colide, bool bo1, dContact& c, SGameMtl* material_1,
                                                   SGameMtl* material_2);
XRPHYSICS_API void BreakableObjectCollisionCallback(bool& do_colide, bool bo1, dContact& c, SGameMtl* material_1,
                                                    SGameMtl* material_2);
