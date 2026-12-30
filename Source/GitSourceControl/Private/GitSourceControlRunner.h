// Copyright Project Borealis

#pragma once

#include "CoreMinimal.h"

#include "HAL/Runnable.h"

#include "ISourceControlProvider.h"
#include "ISourceControlOperation.h"

namespace GitSourceControlUtils { struct FGitBackgroundStatusCache; }

/**
 *
 */
class FGitSourceControlRunner : public FRunnable
{
public:
	FGitSourceControlRunner();

	// Destructor
	virtual ~FGitSourceControlRunner() override;

	bool Init() override;
	uint32 Run() override;
	void Stop() override;
	void OnSourceControlOperationComplete(const FSourceControlOperationRef& InOperation, ECommandResult::Type InResult);


private:
	FRunnableThread* Thread;
	FEvent* StopEvent;
	TAtomic<bool> bRunThread{true};
	TAtomic<bool> bRefreshSpawned{false};
	TSharedPtr<GitSourceControlUtils::FGitBackgroundStatusCache, ESPMode::ThreadSafe> StatusCache;
};
