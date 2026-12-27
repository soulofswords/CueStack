#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class SDockTab;
class FSpawnTabArgs;

class FCueStackEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static const FName CueStackTabName;

private:
	TSharedRef<SDockTab> SpawnCueStackTab(const FSpawnTabArgs& Args);
	void RegisterMenus();
	void OpenCueStackTab();
};
