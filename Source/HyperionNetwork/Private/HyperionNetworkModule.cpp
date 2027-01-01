#if defined(UE_BUILD_DEBUG) || defined(UE_BUILD_DEVELOPMENT) || defined(UE_BUILD_TEST) || defined(UE_BUILD_SHIPPING)
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl,
                 HyperionNetwork)
#endif
