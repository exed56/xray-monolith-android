#ifndef RenderVisual_included
#define RenderVisual_included
#pragma once

#include "../xrCore/vector.h"
// XR_MONOLITH_PORT: включения Kinematics.h здесь не было — из-за него
// IRenderVisual оказывался незавершённым в тот момент, когда Kinematics.h
// обращался к его членам («member access into incomplete type»).

class IKinematics;
class IKinematicsAnimated;
class IParticleCustom;
struct vis_data;

// XR_MONOLITH_PORT: флаги визуала из монолита.
enum IRenderVisualFlags
{
    eIgnoreOptimization = (1 << 0),
    eNoShadow = (1 << 1),
};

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

    // XR_MONOLITH_PORT: список дочерних визуалов (монолит) — используется
    // оптимизацией отрисовки (dsgraph).
    virtual xr_vector<IRenderVisual*>* get_children() { return nullptr; };
    virtual xr_vector<IRenderVisual*>* get_children_invisible() { return nullptr; };

    // XR_MONOLITH_PORT: отладочные методы монолита (в openxray их нет).
    virtual u32 getID() { return 1; }
    virtual LPCSTR getDebugShader() { return nullptr; }
    virtual LPCSTR getDebugTexture() { return nullptr; }
    virtual LPCSTR getDebugShaderDef() { return nullptr; }
    virtual LPCSTR getDebugTextureDef() { return nullptr; }

    // XR_MONOLITH_PORT: управление текстурами шейдера (из монолита).
    virtual void SetShaderTexture(LPCSTR shader, LPCSTR texture) {}
    virtual void ResetShaderTexture() {}
    virtual void MarkAsHot(bool is_hot) {}   //--DSR-- HeatVision
    virtual void MarkAsGlowing(bool is_glowing) {}   //--DSR-- SilencerOverheat

    // Флаги визуала (монолит).
    Flags16 flags;
};

inline IRenderVisual::~IRenderVisual() = default;

#endif //	RenderVisual_included
