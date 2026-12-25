#include "Modules/ModuleManager.h"
class FGeoNavRuntimeModule final:public IModuleInterface{public:void StartupModule()override{} void ShutdownModule()override{} };
IMPLEMENT_MODULE(FGeoNavRuntimeModule,GeoNavRuntime)