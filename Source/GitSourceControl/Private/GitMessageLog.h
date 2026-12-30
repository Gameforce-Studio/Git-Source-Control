// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "ISourceControlModule.h"
#include "Internationalization/Text.h"
#include "Logging/MessageLog.h"
#include "Logging/TokenizedMessage.h"
#include "Templates/SharedPointer.h"

/** 
 * A thread safe replacement for FMessageLog which can be called from background threads. 
 * It only exposes methods from FMessageLog that we would be able to safely delay, such 
 * as messages. We do not provide any functionality to open error dialogs etc.
 * At the moment if we detect a message is being queued when not on the game thread we log
 * it instead of sending to the FMessageLog system. In the future we will store the messages
 * and marshal them to the GameThread so that they can be displayed as originally intended.
 */
class FTSMessageLog
{
public:
	FTSMessageLog() = delete;
	FTSMessageLog(const FName& InLogName)
		: Log(InLogName)
	{}

	FTSMessageLog(FTSMessageLog&&) = default;
	FTSMessageLog& operator = (FTSMessageLog&&) = default;

	FTSMessageLog(const FTSMessageLog&) = delete;
	FTSMessageLog& operator = (const FTSMessageLog&) = delete;

	~FTSMessageLog() = default;

	TSharedRef<FTokenizedMessage> Message(EMessageSeverity::Type InSeverity, const FText& InMessage = FText())
	{
		if (IsInGameThread())
		{
			return Log.Message(InSeverity, InMessage);
		}
		else
		{
			TSharedRef<FTokenizedMessage> Message = FTokenizedMessage::Create(InSeverity, InMessage);
			UE_LOG(LogSourceControl, Display, TEXT("%s"), *Message->ToText().ToString());

			return Message;
		}
	}

	TSharedRef<FTokenizedMessage> Error(const FText& InMessage = FText())
	{
		if (IsInGameThread())
		{
			return Log.Error(InMessage);
		}
		else
		{
			TSharedRef<FTokenizedMessage> Message = FTokenizedMessage::Create(EMessageSeverity::Error, InMessage);
			UE_LOG(LogSourceControl, Error, TEXT("%s"), *Message->ToText().ToString());

			return Message;
		}
	}

	TSharedRef<FTokenizedMessage> PerformanceWarning(const FText& InMessage = FText())
	{
		if (IsInGameThread())
		{
			return Log.PerformanceWarning(InMessage);
		}
		else
		{
			TSharedRef<FTokenizedMessage> Message = FTokenizedMessage::Create(EMessageSeverity::PerformanceWarning, InMessage);
			UE_LOG(LogSourceControl, Warning, TEXT("%s"), *Message->ToText().ToString());

			return Message;
		}
	}

	TSharedRef<FTokenizedMessage> Warning(const FText& InMessage = FText())
	{
		if (IsInGameThread())
		{
			return Log.Warning(InMessage);
		}
		else
		{
			TSharedRef<FTokenizedMessage> Message = FTokenizedMessage::Create(EMessageSeverity::Warning, InMessage);
			UE_LOG(LogSourceControl, Warning, TEXT("%s"), *Message->ToText().ToString());

			return Message;
		}
	}

	TSharedRef<FTokenizedMessage> Info(const FText& InMessage = FText())
	{
		if (IsInGameThread())
		{
			return Log.Info(InMessage);
		}
		else
		{
			TSharedRef<FTokenizedMessage> Message = FTokenizedMessage::Create(EMessageSeverity::Info, InMessage);
			UE_LOG(LogSourceControl, Display, TEXT("%s"), *Message->ToText().ToString());

			return Message;
		}
	}

	void GitDiagnostic(const FString& Line, bool bCommandFailed)
	{
		const TCHAR* Prefix = *Line;
		if (Line.StartsWith(TEXT("remote: ")))
		{
			Prefix += FCString::Strlen(TEXT("remote: "));
		}
		const FText Text = FText::FromString(Line);
		if (FCString::Strnicmp(Prefix, TEXT("hint:"), 5) == 0)
		{
			Info(Text);
		}
		else if (FCString::Strnicmp(Prefix, TEXT("warning:"), 8) == 0)
		{
			Warning(Text);
		}
		else if (bCommandFailed || FCString::Strnicmp(Prefix, TEXT("error:"), 6) == 0 || FCString::Strnicmp(Prefix, TEXT("fatal:"), 6) == 0)
		{
			Error(Text);
		}
		else
		{
			Info(Text);
		}
	}

private:

	FMessageLog Log;
};

inline void LogGitMessages(const TArray<FString>& InfoMessages, const TArray<FString>& ErrorMessages)
{
	FTSMessageLog Log(TEXT("SourceControl"));
	for (const FString& Message : InfoMessages)
	{
		Log.Info(FText::FromString(Message));
	}
	for (const FString& Message : ErrorMessages)
	{
		Log.GitDiagnostic(Message, true);
	}
}
