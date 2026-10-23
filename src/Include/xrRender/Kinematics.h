#ifndef Kinematics_included
#define Kinematics_included
#pragma once

// XR_MONOLITH_PORT: ISpatial нужен для поля spatialParent.
#include "../xrCDB/ISpatial.h"

#include "RenderVisual.h"
#include "../../Layers/xrRender/KinematicsAddBoneTransform.hpp" //--#SM+#--

typedef void (*UpdateCallback)(IKinematics* P);

class CBoneData;
class IBoneData;
class IKinematicsAnimated;
class IRenderVisual;
class CBoneInstance;
struct SEnumVerticesCallback;

// XR_MONOLITH_PORT: Fbox3 и Fobb определены в xrCore
// (src/xrCore/_fbox.h, src/xrCore/_obb.h) — здесь объявлять
// заново нельзя, это конфликт типов.
#include "../../xrCore/_fbox.h"
#include "../../xrCore/_obb.h"
#include "./Kinematics.h"

// Fbox3/Fobb — см. xrCore/_fbox.h и xrCore/_obb.h выше.

// 100 ms = 10 fps
#define UCalc_Interval (u32(100))

class XR_NOVTABLE IKinematics
{
public:
    // XR_MONOLITH_PORT: родитель в иерархии сцены (монолит) — используется
    // при пересчёте костей.
    ISpatial* spatialParent = nullptr;

    typedef xr_vector<std::pair<shared_str, u16>> accel;
    struct pick_result
    {
        Fvector normal;
        float dist;
        Fvector tri[3];
    };

public:
    // XR_MONOLITH_PORT: признак «нужен пересчёт» (монолит).
    virtual bool NeedUCalc() { return false; }

    // XR_MONOLITH_PORT: поиск визуала по кости (монолит) — используется при
    // проверке попадания выстрела.
    virtual IRenderVisual* GetVisualByBone(u16 bone_id) { return nullptr; }
    // XR_MONOLITH_PORT: в монолите есть перегрузка по имени кости (DSR-фича:
    // подсветка глушителя и т.п.). GL-бэкенд её не реализует.
    virtual IRenderVisual* GetVisualByBone(LPCSTR bone_name) { return nullptr; }

    virtual void Bone_Calculate(CBoneData* bd, Fmatrix* parent) = 0;
    virtual void Bone_GetAnimPos(Fmatrix& pos, u16 id, u8 channel_mask, bool ignore_callbacks) = 0;

    virtual bool PickBone(const Fmatrix& parent_xform, pick_result& r, float dist, const Fvector& start,
        const Fvector& dir, u16 bone_id) = 0;
    virtual void EnumBoneVertices(SEnumVerticesCallback& C, u16 bone_id) = 0;

    // Low level interface
    virtual u16 LL_BoneID(LPCSTR B) = 0;
    virtual u16 LL_BoneID(const shared_str& B) = 0;
    virtual LPCSTR LL_BoneName_dbg(u16 ID) = 0;

    virtual CInifile* LL_UserData() = 0;
    virtual accel* LL_Bones() = 0;

    virtual CBoneInstance& LL_GetBoneInstance(u16 bone_id) = 0;

    virtual CBoneData& LL_GetData(u16 bone_id) = 0;

    virtual const IBoneData& GetBoneData(u16 bone_id) const = 0;

    virtual u16 LL_BoneCount() const = 0;
    virtual u16 LL_VisibleBoneCount() = 0;

    virtual Fmatrix& LL_GetTransform(u16 bone_id) = 0;
    virtual const Fmatrix& LL_GetTransform(u16 bone_id) const = 0;

    virtual Fmatrix& LL_GetTransform_R(u16 bone_id) = 0;
    virtual Fobb& LL_GetBox(u16 bone_id) = 0;
    virtual const Fbox& GetBox() const = 0;
    virtual void LL_GetBindTransform(xr_vector<Fmatrix>& matrices) = 0;
    virtual int LL_GetBoneGroups(xr_vector<xr_vector<u16>>& groups) = 0;

    virtual u16 LL_GetBoneRoot() = 0;
    virtual void LL_SetBoneRoot(u16 bone_id) = 0;

    virtual BOOL LL_GetBoneVisible(u16 bone_id) = 0;
    virtual void LL_SetBoneVisible(u16 bone_id, BOOL val, BOOL bRecursive) = 0;
    virtual u64 LL_GetBonesVisible() = 0;
    virtual void LL_SetBonesVisible(u64 mask) = 0;

    virtual void LL_AddTransformToBone(KinematicsABT::additional_bone_transform& offset) = 0; //--#SM+#--
    virtual void LL_ClearAdditionalTransform(u16 bone_id) = 0; //--#SM+#--

    // Main functionality
    virtual void CalculateBones(BOOL bForceExact = FALSE) = 0; // Recalculate skeleton
    virtual void CalculateBones_Invalidate() = 0;
    virtual void Callback(UpdateCallback C, void* Param) = 0;

    //	Callback: data manipulation
    virtual void SetUpdateCallback(UpdateCallback pCallback) = 0;
    virtual void SetUpdateCallbackParam(void* pCallbackParam) = 0;

    virtual UpdateCallback GetUpdateCallback() = 0;
    virtual void* GetUpdateCallbackParam() = 0;
    // UpdateCallback						Update_Callback;
    // void*								Update_Callback_Param;
    virtual IRenderVisual* dcast_RenderVisual() = 0;
    virtual IKinematicsAnimated* dcast_PKinematicsAnimated() = 0;

// debug
#ifdef DEBUG
    virtual void DebugRender(Fmatrix& XFORM) = 0;
    virtual shared_str getDebugName() = 0;
#endif
};

IC IKinematics* PKinematics(IRenderVisual* V) { return V ? V->dcast_PKinematics() : 0; }
#endif //	Kinematics_included
