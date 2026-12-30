// Distributed under the MIT License (MIT) (See accompanying file LICENSE.txt
// or copy at http://opensource.org/licenses/MIT)

#include "GitSourceControlProjectSettings.h"

#include "GitSourceControlModule.h"

#if WITH_EDITOR
void UGitSourceControlProjectSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (FGitSourceControlModule* GitSourceControl = FModuleManager::GetModulePtr<FGitSourceControlModule>("GitSourceControl"))
	{
		GitSourceControl->GetProvider().UpdateStatusBranchSettings();
	}
}
#endif

TArray<FString> UGitSourceControlProjectSettings::GetStatusBranchOptions() const
{
	TArray<FString> Options;
	if (const FGitSourceControlModule* GitSourceControl = FModuleManager::GetModulePtr<FGitSourceControlModule>("GitSourceControl"))
	{
		Options = GitSourceControl->GetProvider().GetRemoteBranches();
	}
	for (const FString& Branch : StatusBranches)
	{
		if (!Branch.IsEmpty())
		{
			Options.AddUnique(Branch);
		}
	}
	return Options;
}
