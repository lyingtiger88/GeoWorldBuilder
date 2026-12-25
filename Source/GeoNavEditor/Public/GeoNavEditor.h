#pragma once

#include "Modules/ModuleManager.h"

class FGeoNavEditorModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;

private:
    void RegisterMenus();
    void OpenGeoNavWindow();
    TSharedPtr<class FUICommandList> PluginCommands;
};