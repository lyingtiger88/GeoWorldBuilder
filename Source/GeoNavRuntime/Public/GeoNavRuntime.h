#pragma once

#include "Modules/ModuleManager.h"

class FGeoNavRuntimeModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
};