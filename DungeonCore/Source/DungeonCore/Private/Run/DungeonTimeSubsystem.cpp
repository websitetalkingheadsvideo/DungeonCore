// Copyright Epic Games, Inc. All Rights Reserved.

#include "Run/DungeonTimeSubsystem.h"

#include "DungeonCore.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Run/RandomEventSubsystem.h"

UWorld* UDungeonTimeSubsystem::GetWorldForTime() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance != nullptr ? GameInstance->GetWorld() : nullptr;
}

float UDungeonTimeSubsystem::GetWorldTimeScale() const
{
	const UWorld* World = GetWorldForTime();
	const AWorldSettings* Settings = World != nullptr ? World->GetWorldSettings() : nullptr;
	return Settings != nullptr ? Settings->TimeDilation : NormalScale;
}

void UDungeonTimeSubsystem::SetFastForwarding(const bool bEnabled)
{
	UWorld* World = GetWorldForTime();
	if (World == nullptr)
	{
		UE_LOG(LogDungeonCore, Warning, TEXT("Fast-forward ignored: there is no world"));
		return;
	}

	if (bEnabled && bPaused)
	{
		UE_LOG(LogDungeonCore, Log, TEXT("Fast-forward ignored: the game is paused"));
		return;
	}

	if (bEnabled)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		const URandomEventSubsystem* Events = GameInstance != nullptr
			? UGameInstance::GetSubsystem<URandomEventSubsystem>(GameInstance)
			: nullptr;

		if (Events != nullptr && Events->bEventInFlight)
		{
			UE_LOG(LogDungeonCore, Log, TEXT("Fast-forward ignored: a random event is in flight"));
			return;
		}
	}

	if (bFastForwarding == bEnabled)
	{
		return;
	}

	bFastForwarding = bEnabled;

	const float Scale = bEnabled ? FastForwardScale : NormalScale;
	UGameplayStatics::SetGlobalTimeDilation(World, Scale);

	UE_LOG(LogDungeonCore, Log, TEXT("Time scale -> %.1fx (%s)"),
		Scale, bEnabled ? TEXT("held") : TEXT("released"));

	OnTimeScaleChanged.Broadcast(Scale);
}

void UDungeonTimeSubsystem::SetPaused(const bool bInPaused)
{
	UWorld* World = GetWorldForTime();
	if (World == nullptr)
	{
		UE_LOG(LogDungeonCore, Warning, TEXT("Pause ignored: there is no world"));
		return;
	}

	if (bPaused == bInPaused)
	{
		return;
	}

	// Stop dilation before pausing: a paused world must not resume at 4x.
	if (bInPaused && bFastForwarding)
	{
		SetFastForwarding(false);
	}

	bPaused = bInPaused;
	UGameplayStatics::SetGamePaused(World, bPaused);

	UE_LOG(LogDungeonCore, Log, TEXT("Game %s"), bPaused ? TEXT("paused") : TEXT("resumed"));
}

void UDungeonTimeSubsystem::ResetTime()
{
	if (bFastForwarding)
	{
		SetFastForwarding(false);
	}

	if (bPaused)
	{
		SetPaused(false);
	}

	UWorld* World = GetWorldForTime();
	if (World == nullptr)
	{
		return;
	}

	// Force the scale even when the flags were already clear: something else may have left it high.
	if (!FMath::IsNearlyEqual(GetWorldTimeScale(), NormalScale))
	{
		UGameplayStatics::SetGlobalTimeDilation(World, NormalScale);
		UE_LOG(LogDungeonCore, Log, TEXT("Time scale reset to %.1fx"), NormalScale);
		OnTimeScaleChanged.Broadcast(NormalScale);
	}
}

void UDungeonTimeSubsystem::Deinitialize()
{
	ResetTime();
	Super::Deinitialize();
}
