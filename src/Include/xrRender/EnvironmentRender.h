#pragma once

namespace particles_systems
{
class library_interface;
} // namespace particle_systems

class CEnvironment;
class CEnvDescriptor;
class CEnvDescriptorMixer;

class XR_NOVTABLE IEnvDescriptorRender
{
public:
    virtual ~IEnvDescriptorRender() = 0;
    virtual void Copy(IEnvDescriptorRender& _in) = 0;

    virtual void OnDeviceCreate(CEnvDescriptor& owner) = 0;
    virtual void OnDeviceDestroy() = 0;
};

inline IEnvDescriptorRender::~IEnvDescriptorRender() = default;

class XR_NOVTABLE IEnvironmentRender
{
public:
    virtual ~IEnvironmentRender() = 0;
    virtual void Copy(IEnvironmentRender& _in) = 0;
    // XR_MONOLITH_PORT: монолитные хуки окружения (вызываются при смене
    // времени суток/загрузке уровня). В openxray их нет — реализуем пусто.
    virtual void OnFrame(CEnvironment& env) {}
    virtual void OnLoad() {}
    virtual void OnUnload() {}
    virtual void RenderSky(CEnvironment& env) = 0;
    virtual void RenderClouds(CEnvironment& env) = 0;
    virtual void OnDeviceCreate() = 0;
    virtual void OnDeviceDestroy() = 0;
    virtual void Clear() = 0;
    virtual void lerp(CEnvDescriptorMixer& currentEnv, IEnvDescriptorRender* inA, IEnvDescriptorRender* inB) = 0;
    virtual particles_systems::library_interface const& particles_systems_library() = 0;
};

inline IEnvironmentRender::~IEnvironmentRender() = default;
