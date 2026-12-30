// Copyright Epic Games, Inc. All Rights Reserved.

#include "Debug/DungeonDebugSubsystem.h"

#include "Debug/DungeonDebugTarget.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Map/DungeonMapLibrary.h"
#include "Meta/DungeonMetaSubsystem.h"
#include "Run/DungeonTimeSubsystem.h"
#include "Save/DungeonSaveSubsystem.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY(LogDungeonDebug);

namespace DungeonDebug
{
	/** ApplyTheme's index order, matching the New Game screen. */
	static const TArray<FString> ThemeNames = {
		TEXT("Gothic"),
		TEXT("Goblin Tunnels"),
		TEXT("Fungal Warren"),
		TEXT("Sunken Ruins")
	};

	static constexpr int32 MaxDigRadius = 10;

	static constexpr int32 WholeLevel = -1;

	static constexpr float GridOverlayInterval = 0.25f;

	/** Longer than the interval so the overlay never blinks between redraws. */
	static constexpr float GridOverlayLifetime = 0.3f;

	static FString Simplify(const FString& Text)
	{
		return Text.Replace(TEXT(" "), TEXT("")).ToLower();
	}

	/** Splits "mana generator 17 18" into the name and its trailing whole numbers. */
	static void SplitNameAndNumbers(const TArray<FString>& Args, FString& OutName, TArray<int32>& OutNumbers)
	{
		int32 NameCount = Args.Num();
		while (NameCount > 0 && Args[NameCount - 1].IsNumeric())
		{
			--NameCount;
		}

		TArray<FString> Words(Args.GetData(), NameCount);
		OutName = FString::Join(Words, TEXT(" "));

		for (int32 Index = NameCount; Index < Args.Num(); ++Index)
		{
			OutNumbers.Add(FCString::Atoi(*Args[Index]));
		}
	}

	/** Index of the one name matching Query, ignoring case and spaces; prints the options and returns INDEX_NONE otherwise. */
	static int32 FindByName(const TArray<FString>& Names, const FString& Query, FOutputDevice& Ar)
	{
		const FString Wanted = Simplify(Query);
		TArray<int32> Matches;

		for (int32 Index = 0; Index < Names.Num(); ++Index)
		{
			const FString Name = Simplify(Names[Index]);
			if (Name == Wanted)
			{
				return Index;
			}

			if (!Wanted.IsEmpty() && Name.Contains(Wanted))
			{
				Matches.Add(Index);
			}
		}

		if (Matches.Num() == 1)
		{
			return Matches[0];
		}

		if (Matches.Num() == 0 && !Wanted.IsEmpty())
		{
			Ar.Logf(ELogVerbosity::Warning, TEXT("Nothing is called '%s'."), *Query);
		}

		TArray<FString> Options;
		for (int32 Index = 0; Index < Names.Num(); ++Index)
		{
			if (Matches.Num() == 0 || Matches.Contains(Index))
			{
				Options.Add(Names[Index]);
			}
		}

		Ar.Logf(TEXT("Pick one of: %s"), *FString::Join(Options, TEXT(", ")));

		return INDEX_NONE;
	}

	/** The first two numbers as a cell, or the cell under the mouse when there are none. */
	static bool ResolveCell(UObject* Target, const TArray<int32>& Numbers, int32& OutX, int32& OutY, FOutputDevice& Ar)
	{
		const int32 Side = IDungeonDebugTarget::Execute_DebugGetGridSide(Target);

		if (Numbers.Num() >= 2)
		{
			OutX = Numbers[0];
			OutY = Numbers[1];
		}
		else
		{
			const int32 Cell = IDungeonDebugTarget::Execute_DebugGetCursorCell(Target);
			if (Cell < 0 || Side <= 0)
			{
				Ar.Logf(ELogVerbosity::Warning, TEXT("Point the mouse at a tile, or give its x and y."));

				return false;
			}

			OutX = Cell % Side;
			OutY = Cell / Side;
		}

		if (OutX < 0 || OutY < 0 || OutX >= Side || OutY >= Side)
		{
			Ar.Logf(ELogVerbosity::Warning, TEXT("%d %d is off the grid; x and y run from 0 to %d."), OutX, OutY, Side - 1);

			return false;
		}

		return true;
	}

	/** First argument as on/off, or the opposite of bCurrent when there is none. */
	static bool ReadToggle(const TArray<FString>& Args, const bool bCurrent)
	{
		return Args.Num() > 0 ? Args[0].ToBool() : !bCurrent;
	}

	static bool ReadSlot(const TArray<FString>& Args, int32& OutSlot, FOutputDevice& Ar)
	{
		if (Args.Num() == 1 && Args[0].IsNumeric())
		{
			OutSlot = FCString::Atoi(*Args[0]);
			if (OutSlot >= 0 && OutSlot < UDungeonSaveSubsystem::MaxSlots)
			{
				return true;
			}
		}

		Ar.Logf(ELogVerbosity::Warning, TEXT("Give a slot from 0 to %d."), UDungeonSaveSubsystem::MaxSlots - 1);

		return false;
	}
}

void UDungeonDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

#if !UE_BUILD_SHIPPING
	RegisterCommand(TEXT("dc.ping"), TEXT("Dungeon Core: confirms the dc.* console commands are registered."), &UDungeonDebugSubsystem::HandlePing);
	RegisterCommand(TEXT("dc.mana"), TEXT("Dungeon Core: dc.mana prints the mana pool; dc.mana <amount> adds it (negative subtracts)."), &UDungeonDebugSubsystem::HandleMana);
	RegisterCommand(TEXT("dc.manaregen"), TEXT("Dungeon Core: dc.manaregen prints mana per second; dc.manaregen <rate> sets it."), &UDungeonDebugSubsystem::HandleManaRegen);
	RegisterCommand(TEXT("dc.dig"), TEXT("Dungeon Core: dc.dig [x y] [radius] digs for free, at the tile under the mouse by default."), &UDungeonDebugSubsystem::HandleDig);
	RegisterCommand(TEXT("dc.place"), TEXT("Dungeon Core: dc.place <item> [x y] places a store item for free, at the tile under the mouse by default."), &UDungeonDebugSubsystem::HandlePlace);
	RegisterCommand(TEXT("dc.monster"), TEXT("Dungeon Core: dc.monster <name> [x y] spawns a monster for free, at the tile under the mouse by default."), &UDungeonDebugSubsystem::HandleMonster);
	RegisterCommand(TEXT("dc.theme"), TEXT("Dungeon Core: dc.theme prints the theme; dc.theme <name or 0-3> switches it."), &UDungeonDebugSubsystem::HandleTheme);
	RegisterCommand(TEXT("dc.ff"), TEXT("Dungeon Core: dc.ff [0|1] turns fast-forward on or off."), &UDungeonDebugSubsystem::HandleFastForward);
	RegisterCommand(TEXT("dc.pause"), TEXT("Dungeon Core: dc.pause [0|1] pauses or resumes."), &UDungeonDebugSubsystem::HandlePause);
	RegisterCommand(TEXT("dc.save"), TEXT("Dungeon Core: dc.save <0-2> saves the dungeon, overwriting that slot."), &UDungeonDebugSubsystem::HandleSave);
	RegisterCommand(TEXT("dc.load"), TEXT("Dungeon Core: dc.load <0-2> loads the dungeon in that slot."), &UDungeonDebugSubsystem::HandleLoad);
	RegisterCommand(TEXT("dc.slots"), TEXT("Dungeon Core: lists the save slots."), &UDungeonDebugSubsystem::HandleSlots);
	RegisterCommand(TEXT("dc.clear"), TEXT("Dungeon Core: dc.clear [items|monsters|all] [level | x y] [radius] removes placed items and monsters, at the tile under the mouse by default."), &UDungeonDebugSubsystem::HandleClear);
	RegisterCommand(TEXT("dc.locations"), TEXT("Dungeon Core: lists the hidden places in the rock and where they are."), &UDungeonDebugSubsystem::HandleLocations);
	RegisterCommand(TEXT("dc.debug.grid"), TEXT("Dungeon Core: dc.debug.grid [0|1] draws cell state, the core, breaches, hidden places and the last pathfinding distances."), &UDungeonDebugSubsystem::HandleDebugGrid);
	RegisterCommand(TEXT("dc.fog.clear"), TEXT("Dungeon Core: clears the fog so the whole level is visible."), &UDungeonDebugSubsystem::HandleFogClear);
	RegisterCommand(TEXT("fog_clear"), TEXT("Dungeon Core: clears the fog so the whole level is visible."), &UDungeonDebugSubsystem::HandleFogClear);
	RegisterCommand(TEXT("dc.fog.reset"), TEXT("Dungeon Core: puts back the normal fog around what has been dug."), &UDungeonDebugSubsystem::HandleFogReset);
	RegisterCommand(TEXT("fog_reset"), TEXT("Dungeon Core: puts back the normal fog around what has been dug."), &UDungeonDebugSubsystem::HandleFogReset);
#endif
}

void UDungeonDebugSubsystem::Deinitialize()
{
	StopGridOverlay();
	UnregisterAllCommands();

	Super::Deinitialize();
}

void UDungeonDebugSubsystem::RegisterCommand(
	const TCHAR* Name,
	const TCHAR* Help,
	const FCommandHandler Handler
)
{
	IConsoleManager& ConsoleManager = IConsoleManager::Get();

	// An editor session that closed without Deinitialize running can leave the name behind.
	if (IConsoleObject* Existing = ConsoleManager.FindConsoleObject(Name))
	{
		ConsoleManager.UnregisterConsoleObject(Existing, false);
	}

	const FConsoleCommandWithWorldArgsAndOutputDeviceDelegate Command =
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateUObject(this, Handler);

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

void UDungeonDebugSubsystem::HandleManaRegen(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	const bool bApply = Args.Num() > 0;

	if (bApply && !Args[0].IsNumeric())
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("dc.manaregen expects a number, got '%s'."), *Args[0]);

		return;
	}

	const float Rate = IDungeonDebugTarget::Execute_DebugSetManaRegen(Target, bApply, bApply ? FCString::Atof(*Args[0]) : 0.0f);

	Ar.Logf(TEXT("Mana regen: %.2f per second."), Rate);
}

void UDungeonDebugSubsystem::HandleDig(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	FString Extra;
	TArray<int32> Numbers;
	DungeonDebug::SplitNameAndNumbers(Args, Extra, Numbers);

	if (!Extra.IsEmpty() || Numbers.Num() > 3)
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("Use: dc.dig [x y] [radius]"));

		return;
	}

	// One or three numbers end in a radius; two are only a position.
	const int32 Radius = (Numbers.Num() % 2 == 1) ? FMath::Clamp(Numbers.Last(), 0, DungeonDebug::MaxDigRadius) : 0;

	int32 X = 0;
	int32 Y = 0;
	if (!DungeonDebug::ResolveCell(Target, Numbers, X, Y, Ar))
	{
		return;
	}

	const int32 Dug = IDungeonDebugTarget::Execute_DebugDig(Target, X, Y, Radius);

	Ar.Logf(TEXT("Dug %d cells around %d %d (radius %d)."), Dug, X, Y, Radius);
}

void UDungeonDebugSubsystem::HandlePlace(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	FString Query;
	TArray<int32> Numbers;
	DungeonDebug::SplitNameAndNumbers(Args, Query, Numbers);

	const TArray<FString> Names = IDungeonDebugTarget::Execute_DebugGetItemNames(Target);
	const int32 Index = DungeonDebug::FindByName(Names, Query, Ar);

	int32 X = 0;
	int32 Y = 0;
	if (Index == INDEX_NONE || !DungeonDebug::ResolveCell(Target, Numbers, X, Y, Ar))
	{
		return;
	}

	if (IDungeonDebugTarget::Execute_DebugPlaceItem(Target, Index, X, Y))
	{
		Ar.Logf(TEXT("Placed %s at %d %d."), *Names[Index], X, Y);
	}
	else
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("%s can't go at %d %d; it needs an empty square inside a room."), *Names[Index], X, Y);
	}
}

void UDungeonDebugSubsystem::HandleMonster(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	FString Query;
	TArray<int32> Numbers;
	DungeonDebug::SplitNameAndNumbers(Args, Query, Numbers);

	const TArray<FString> Names = IDungeonDebugTarget::Execute_DebugGetMonsterNames(Target);
	const int32 Index = DungeonDebug::FindByName(Names, Query, Ar);

	int32 X = 0;
	int32 Y = 0;
	if (Index == INDEX_NONE || !DungeonDebug::ResolveCell(Target, Numbers, X, Y, Ar))
	{
		return;
	}

	if (IDungeonDebugTarget::Execute_DebugSpawnMonster(Target, Index, X, Y))
	{
		Ar.Logf(TEXT("Spawned %s at %d %d."), *Names[Index], X, Y);
	}
	else
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("%s can't spawn at %d %d; that isn't open floor."), *Names[Index], X, Y);
	}
}

void UDungeonDebugSubsystem::HandleTheme(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	int32 Index = INDEX_NONE;

	if (Args.Num() == 1 && Args[0].IsNumeric())
	{
		Index = FCString::Atoi(*Args[0]);
		if (!DungeonDebug::ThemeNames.IsValidIndex(Index))
		{
			Ar.Logf(ELogVerbosity::Warning, TEXT("Themes run from 0 to %d."), DungeonDebug::ThemeNames.Num() - 1);

			return;
		}
	}
	else if (Args.Num() > 0)
	{
		Index = DungeonDebug::FindByName(DungeonDebug::ThemeNames, FString::Join(Args, TEXT(" ")), Ar);
		if (Index == INDEX_NONE)
		{
			return;
		}
	}

	const int32 Current = IDungeonDebugTarget::Execute_DebugSetTheme(Target, Index);

	Ar.Logf(
		TEXT("Theme: %s (%d)."),
		DungeonDebug::ThemeNames.IsValidIndex(Current) ? *DungeonDebug::ThemeNames[Current] : TEXT("unknown"),
		Current
	);
}

void UDungeonDebugSubsystem::HandleFastForward(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UDungeonTimeSubsystem* Time = GetGameInstance()->GetSubsystem<UDungeonTimeSubsystem>();

	if (Time == nullptr)
	{
		return;
	}

	Time->SetFastForwarding(DungeonDebug::ReadToggle(Args, Time->IsFastForwarding()));

	// The subsystem refuses while paused or during a random event, so report what it did.
	Ar.Logf(
		TEXT("Fast-forward %s. Time scale %.0fx."),
		Time->IsFastForwarding() ? TEXT("on") : TEXT("off"),
		Time->GetWorldTimeScale()
	);
}

void UDungeonDebugSubsystem::HandlePause(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UDungeonTimeSubsystem* Time = GetGameInstance()->GetSubsystem<UDungeonTimeSubsystem>();

	if (Time == nullptr)
	{
		return;
	}

	Time->SetPaused(DungeonDebug::ReadToggle(Args, Time->IsPaused()));

	Ar.Logf(TEXT("%s"), Time->IsPaused() ? TEXT("Paused.") : TEXT("Running."));
}

void UDungeonDebugSubsystem::HandleSave(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	int32 Slot = 0;
	if (!DungeonDebug::ReadSlot(Args, Slot, Ar))
	{
		return;
	}

	const bool bSaved = IDungeonDebugTarget::Execute_DebugSaveSlot(Target, Slot);
	const UDungeonSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UDungeonSaveSubsystem>();

	if (bSaved)
	{
		if (UDungeonMetaSubsystem* Meta = World->GetSubsystem<UDungeonMetaSubsystem>())
		{
			Meta->SaveMeta(Slot);
		}
	}

	if (bSaved && Saves != nullptr)
	{
		Ar.Logf(TEXT("Saved slot %d: %s"), Slot, *Saves->GetSlotSummary(Slot));
	}
	else
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("Slot %d was not saved."), Slot);
	}
}

void UDungeonDebugSubsystem::HandleLoad(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	int32 Slot = 0;
	if (!DungeonDebug::ReadSlot(Args, Slot, Ar))
	{
		return;
	}

	const UDungeonSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UDungeonSaveSubsystem>();

	if (Saves == nullptr || !Saves->DoesSlotExist(Slot))
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("Slot %d is empty."), Slot);

		return;
	}

	if (!IDungeonDebugTarget::Execute_DebugLoadSlot(Target, Slot))
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("Slot %d was not loaded: it is from an older version of the game or unreadable."), Slot);

		return;
	}

	if (UDungeonMetaSubsystem* Meta = World->GetSubsystem<UDungeonMetaSubsystem>())
	{
		Meta->LoadMeta(Slot);
	}

	Ar.Logf(TEXT("Loaded slot %d: %s"), Slot, *Saves->GetSlotSummary(Slot));
}

void UDungeonDebugSubsystem::HandleSlots(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	const UDungeonSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UDungeonSaveSubsystem>();

	if (Saves == nullptr)
	{
		return;
	}

	for (int32 Slot = 0; Slot < UDungeonSaveSubsystem::MaxSlots; ++Slot)
	{
		Ar.Logf(TEXT("Slot %d: %s"), Slot, *Saves->GetSlotSummary(Slot));
	}
}

void UDungeonDebugSubsystem::HandleClear(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	FString Words;
	TArray<int32> Numbers;
	DungeonDebug::SplitNameAndNumbers(Args, Words, Numbers);

	TArray<FString> Options;
	Words.ToLower().ParseIntoArrayWS(Options);

	const bool bWholeLevel = Options.Remove(TEXT("level")) > 0;
	const bool bOnlyItems = Options.Remove(TEXT("items")) > 0;
	const bool bOnlyMonsters = Options.Remove(TEXT("monsters")) > 0;
	Options.Remove(TEXT("all"));

	if (Options.Num() > 0 || Numbers.Num() > 3 || (bWholeLevel && Numbers.Num() > 0))
	{
		Ar.Logf(ELogVerbosity::Warning, TEXT("Use: dc.clear [items|monsters|all] [level | x y] [radius]"));

		return;
	}

	// Naming neither, or both, clears both.
	const bool bItems = bOnlyItems || !bOnlyMonsters;
	const bool bMonsters = bOnlyMonsters || !bOnlyItems;

	int32 X = 0;
	int32 Y = 0;
	int32 Radius = DungeonDebug::WholeLevel;

	if (!bWholeLevel)
	{
		if (!DungeonDebug::ResolveCell(Target, Numbers, X, Y, Ar))
		{
			return;
		}

		// One or three numbers end in a radius; two are only a position.
		Radius = (Numbers.Num() % 2 == 1) ? FMath::Max(Numbers.Last(), 0) : 0;
	}

	const int32 Removed = IDungeonDebugTarget::Execute_DebugClear(Target, X, Y, Radius, bItems, bMonsters);
	const TCHAR* Kind = (bItems && bMonsters) ? TEXT("items and monsters") : (bItems ? TEXT("items") : TEXT("monsters"));

	if (bWholeLevel)
	{
		Ar.Logf(TEXT("Removed %d %s from the level."), Removed, Kind);
	}
	else
	{
		Ar.Logf(TEXT("Removed %d %s around %d %d (radius %d)."), Removed, Kind, X, Y, Radius);
	}
}

void UDungeonDebugSubsystem::HandleLocations(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	UObject* Target = FindDungeonTarget(World, Ar);

	if (Target == nullptr)
	{
		return;
	}

	const TArray<FDungeonLocation> Locations = IDungeonDebugTarget::Execute_DebugGetLocations(Target);

	if (Locations.Num() == 0)
	{
		Ar.Logf(TEXT("This dungeon has no hidden places."));

		return;
	}

	for (const FDungeonLocation& Location : Locations)
	{
		Ar.Logf(
			TEXT("%s: %s, %dx%d squares from %d %d."),
			*Location.Name,
			Location.bRevealed ? TEXT("found") : TEXT("hidden"),
			Location.SizeX,
			Location.SizeY,
			Location.X,
			Location.Y
		);
	}
}

void UDungeonDebugSubsystem::HandleDebugGrid(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
{
	if (FindDungeonTarget(World, Ar) == nullptr)
	{
		return;
	}

	FTimerManager& Timers = World->GetTimerManager();

	if (!DungeonDebug::ReadToggle(Args, Timers.IsTimerActive(GridOverlayTimer)))
	{
		StopGridOverlay();
		Ar.Logf(TEXT("Grid overlay off."));

		return;
	}

	// The engine keeps 128 debug strings per actor by default, too few for one number per dug cell.
	if (IConsoleVariable* MaxStrings = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DebugSafeZone.MaxDebugTextStringsPerActor")))
	{
		MaxStrings->Set(0);
	}

	Timers.SetTimer(
		GridOverlayTimer,
		this,
		&UDungeonDebugSubsystem::DrawGridOverlay,
		DungeonDebug::GridOverlayInterval,
		true,
		0.0f
	);

	Ar.Logf(TEXT("Grid overlay on. Green: dug. Blue: core room. Cyan: core cell. Red: breach. Orange: hidden place. Grey: mountain. Numbers: steps in the last path search."));
}

void UDungeonDebugSubsystem::DrawGridOverlay()
{
#if ENABLE_DRAW_DEBUG
	UWorld* World = GetGameInstance()->GetWorld();
	UObject* Target = FindDungeonTarget(World, *GLog);
	const AActor* Grid = Cast<AActor>(Target);

	if (Grid == nullptr)
	{
		StopGridOverlay();

		return;
	}

	TArray<int32> Cells;
	TArray<bool> Mountain;
	TArray<int32> BreachCells;
	TArray<int32> Distances;
	int32 CoreCell = INDEX_NONE;
	float CellSize = 0.0f;
	IDungeonDebugTarget::Execute_DebugGetGridState(Target, Cells, Mountain, BreachCells, Distances, CoreCell, CellSize);

	const int32 Side = IDungeonDebugTarget::Execute_DebugGetGridSide(Target);

	if (Side <= 0 || Cells.Num() != Side * Side)
	{
		return;
	}

	TSet<int32> HiddenCells;
	for (const FDungeonLocation& Location : IDungeonDebugTarget::Execute_DebugGetLocations(Target))
	{
		if (!Location.bRevealed)
		{
			HiddenCells.Append(UDungeonMapLibrary::GetLocationCells(Location, Side));
		}
	}

	const FVector Origin = Grid->GetActorLocation();
	const float HalfSide = (Side - 1) * 0.5f;
	const float Lifetime = DungeonDebug::GridOverlayLifetime;
	const FVector BoxExtent(CellSize * 0.45f, CellSize * 0.45f, 2.0f);

	for (int32 Cell = 0; Cell < Cells.Num(); ++Cell)
	{
		const FVector Center = Origin + FVector((Cell % Side - HalfSide) * CellSize, (Cell / Side - HalfSide) * CellSize, 30.0f);
		const bool bMountain = Mountain.IsValidIndex(Cell) && Mountain[Cell];

		if (Cells[Cell] == 0)
		{
			if (HiddenCells.Contains(Cell))
			{
				DrawDebugBox(World, Center, BoxExtent, FColor::Orange, false, Lifetime, SDPG_Foreground, 3.0f);
			}
			else if (bMountain)
			{
				DrawDebugPoint(World, Center, 4.0f, FColor(130, 130, 130), false, Lifetime, SDPG_Foreground);
			}

			continue;
		}

		FColor Color = (Cells[Cell] == 2) ? FColor(60, 110, 255) : FColor(60, 220, 90);
		if (Cell == CoreCell)
		{
			Color = FColor::Cyan;
		}
		else if (BreachCells.Contains(Cell))
		{
			Color = FColor::Red;
		}

		DrawDebugBox(World, Center, BoxExtent, Color, false, Lifetime, SDPG_Foreground, 3.0f);

		if (Distances.IsValidIndex(Cell) && Distances[Cell] >= 0)
		{
			DrawDebugString(World, Center, FString::FromInt(Distances[Cell]), nullptr, FColor::White, Lifetime, true);
		}
	}
#endif
}

void UDungeonDebugSubsystem::StopGridOverlay()
{
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		World->GetTimerManager().ClearTimer(GridOverlayTimer);
	}
}
