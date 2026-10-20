#ifndef RenderVisual_included
#define RenderVisual_included
#pragma once
// XR_MONOLITH_PORT: включения Kinematics.h здесь не было — из-за него
// IRenderVisual оказывался незавершённым в тот момент, когда Kinematics.h
// обращался к его членам («member access into incomplete type»).

class IKinematics;
class IKinematicsAnimated;
class IParticleCustom;
struct vis_data;

class XR_NOVTABLE IRenderVisual
{
public:
    virtual ~IRenderVisual() = 0;
    virtual vis_data& getVisData() = 0;
    virtual u32 getType() const = 0;

#ifdef DEBUG
    virtual shared_str getDebugName() = 0;
#endif

    virtual IRenderVisual* getSubModel(u8 idx) { return nullptr; } //--#SM+#--
    virtual IKinematics* dcast_PKinematics() { return nullptr; }
    virtual IKinematicsAnimated* dcast_PKinematicsAnimated() { return nullptr; }
    virtual IParticleCustom* dcast_ParticleCustom() { return nullptr; }
};

inline IRenderVisual::~IRenderVisual() = default;

#endif //	RenderVisual_included
