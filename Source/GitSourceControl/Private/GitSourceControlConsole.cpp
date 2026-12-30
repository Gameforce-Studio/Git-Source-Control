// Copyright (c) 2014-2022 Sebastien Rombauts (sebastien.rombauts@gmail.com)

#include "GitSourceControlConsole.h"

#include "GitMessageLog.h"
#include "HAL/IConsoleManager.h"
#include "ISourceControlModule.h"

#include "GitSourceControlModule.h"
#include "GitSourceControlUtils.h"

// Auto-registered console commands:
// No re-register on hot reload, and unregistered only once on editor shutdown.
static FAutoConsoleCommand g_executeGitConsoleCommand(TEXT("git"),
	TEXT("Git Command Line Interface.\n")
	TEXT("Run any 'git' command directly from the Unreal Editor Console.\n")
	TEXT("Type 'git help' to get a command list."),
	FConsoleCommandWithArgsDelegate::CreateStatic(&GitSourceControlConsole::ExecuteGitConsoleCommand));

void GitSourceControlConsole::ExecuteGitConsoleCommand(const TArray<FString>& a_args)
{
	FGitSourceControlModule& GitSourceControl = FModuleManager::LoadModuleChecked<FGitSourceControlModule>("GitSourceControl");
	const FString& PathToGitBinary = GitSourceControl.AccessSettings().GetBinaryPath();
	const FString& RepositoryRoot = GitSourceControl.GetProvider().GetPathToRepositoryRoot();

	// The first argument is the command to send to git, the following ones are forwarded as parameters for the command
	TArray<FString> Parameters = a_args;
	FString Command;
	if (a_args.Num() > 0)
	{
		Command = a_args[0];
		Parameters.RemoveAt(0);
	}
	else
	{
		// If no command is provided, use "help" to emulate the behavior of the git CLI
		Command = TEXT("help");
	}

	FString Results;
	FString Errors;
	const bool bSucceeded = GitSourceControlUtils::RunCommandInternalRaw(Command, PathToGitBinary, RepositoryRoot, Parameters, TArray<FString>(), Results, Errors);

	if (!Results.IsEmpty())
	{
		UE_LOG(LogSourceControl, Log, TEXT("%s"), *Results);
	}
	TArray<FString> Diagnostics;
	Errors.ParseIntoArrayLines(Diagnostics);
	FTSMessageLog Log(TEXT("SourceControl"));
	for (const FString& Line : Diagnostics)
	{
		Log.GitDiagnostic(Line, !bSucceeded);
	}
	if (!bSucceeded && Diagnostics.Num() == 0)
	{
		UE_LOG(LogSourceControl, Error, TEXT("Git command '%s' failed."), *Command);
	}
}
