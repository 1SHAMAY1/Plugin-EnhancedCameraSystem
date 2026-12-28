// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#pragma once

#include "Modules/ModuleManager.h"

class FEnhancedCameraSystemModule : public IModuleInterface
{
public:

	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
