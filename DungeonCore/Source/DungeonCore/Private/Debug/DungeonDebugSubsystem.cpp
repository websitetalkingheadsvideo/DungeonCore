// Copyright Epic Games, Inc. All Rights Reserved.

#include "Debug/DungeonDebugSubsystem.h"

#include "Debug/DungeonDebugTarget.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogDungeonDebug);

void UDungeonDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

#if !UE_BUILD_SHIPPING
	RegisterCommand(
		TEXT("dc.ping"),
		TEXT("Dungeon Core: confirms the dc.* console commands are registered."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateUObject(
			this,
			&UDungeonDebugSubsystem::HandlePing
		)
	);

	RegisterCommand(
		TEXT("dc.mana"),
		TEXT("Dungeon Core: dc.mana prints the mana pool; dc.mana <amount> adds it (negative subtracts)."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateUObject(
			this,
			&UDungeonDebugSubsystem::HandleMana
		)
	);

	RegisterCommand(
		TEXT("dc.fog.clear"),
		TEXT("Dungeon Core: clears the fog so the whole level is visible."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateUObject(
			this,
			&UDungeonDebugSubsystem::HandleFogClear
		)
	);

	RegisterCommand(
		TEXT("fog_clear"),
		TEXT("Dungeon Core: clears the fog so the whole level is visible."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateUObject(
			this,
			&UDungeonDebugSubsystem::HandleFogClear
		)
	);

	RegisterCommand(
		TEXT("dc.fog.reset"),
		TEXT("Dungeon Core: puts back the normal fog around what has been dug."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateUObject(
			this,
			&UDungeonDebugSubsystem::HandleFogReset
		)
	);

	RegisterCommand(
		TEXT("fog_reset"),
		TEXT("Dungeon Core: puts back the normal fog around what has been dug."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateUObject(
			this,
			&UDungeonDebugSubsystem::HandleFogReset
		)
	);
#endif
}

void UDungeonDebugSubsystem::Deinitialize()
{
	UnregisterAllCommands();

	Super::Deinitialize();
}

void UDungeonDebugSubsystem::RegisterCommand(
	const TCHAR* Name,
	const TCHAR* Help,
	const FConsoleCommandWithWorldArgsAndOutputDeviceDelegate& Command
)
{
	IConsoleManager& ConsoleManager = IConsoleManager::Get();

	// An editor session that closed without Deinitialize running can leave the name behind.
	if (IConsoleObject* Existing = ConsoleManager.FindConsoleObject(Name))
	{
		ConsoleManager.UnregisterConsoleObject(Existing, false);
	}

	if (IConsoleCommand* Registered = ConsoleManager.RegisterConsoleCommand(Name, Help, Command, ECVF_Cheat))
	{
		RegisteredCommands.Add(Registered);
	}
	else
	{
		UE_LOG(LogDungeonDebug, Warning, TEXT("Failed to register console command %s."), Name);
	}
}

void UDungeonDebugSubsystem::UnregisterAllCommands()
{
	IConsoleManager& ConsoleManager = IConsoleManager::Get();

	for (IConsoleObject* Command : RegisteredCommands)
	{
		if (Command != nullptr)
		{
			ConsoleManager.UnregisterConsoleObject(Command, false);
		}
	}

	RegisteredCommands.Reset();
}

UObject* UDungeonDebugSubsystem::FindDungeonTarget(UWorld* World, FOutputDevice& Ar) const
{
	if (World == nullptr)
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("No world; run this from a running game."));

		return nullptr;
	}

	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsWithInterface(World, UDungeonDebugTarget::StaticClass(), Found);

	if (Found.Num() == 0)
	{
		Ar.Logf(
			ELogVerbosity::Warning,
			TEXT("No dungeon grid in this level. BP_DungeonGrid must implement DungeonDebugTarget ")
			TEXT("(Class Settings > Interfaces > Add).")
		);

		return nullptr;
	}

	if (Found.Num() > 1)
	{
		Ar.Logf(
			ELogVerbosity::Warning,
			TEXT("%d actors implement DungeonDebugTarget; using %s."),
			Found.Num(),
			*Found[0]->GetName()
		);
	}

	return Found[0];
}

void UDungeonDebugSubsystem::HandlePing(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	const FString MapName = (World != nullptr)
		? UWorld::RemovePIEPrefix(World->GetMapName())
		: TEXT("<no world>");

	Ar.Logf(
		TEXT("dc.ping: Dungeon Core debug console is live. Map: %s. Args received: %d."),
		*MapName,
		Args.Num()
	);

	UE_LOG(LogDungeonDebug, Log, TEXT("dc.ping on %s with %d argument(s)."), *MapName, Args.Num());
}

void UDungeonDebugSubsystem::HandleMana(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	if (Args.Num() == 0)
	{
		Ar.Logf(TEXT("dc.mana: %d."), IDungeonDebugTarget::Execute_DebugGetMana(Target));

		return;
	}

	if (!Args[0].IsNumeric())
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("dc.mana expects a whole number, got '%s'."), *Args[0]);

		return;
	}

	const int32 Amount = FCString::Atoi(*Args[0]);
	const int32 Before = IDungeonDebugTarget::Execute_DebugGetMana(Target);

	IDungeonDebugTarget::Execute_DebugAddMana(Target, Amount);

	const int32 After = IDungeonDebugTarget::Execute_DebugGetMana(Target);

	Ar.Logf(TEXT("dc.mana: %+d applied. %d -> %d."), Amount, Before, After);
}

void UDungeonDebugSubsystem::HandleFogClear(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	const int32 Revealed = IDungeonDebugTarget::Execute_DebugSetFogCleared(Target, true);

	Ar.Logf(TEXT("Fog cleared: %d cells revealed."), Revealed);
}

void UDungeonDebugSubsystem::HandleFogReset(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	const int32 Revealed = IDungeonDebugTarget::Execute_DebugSetFogCleared(Target, false);

	Ar.Logf(TEXT("Fog restored: %d cells revealed."), Revealed);
}
