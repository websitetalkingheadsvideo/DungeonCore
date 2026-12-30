#include "Meta/DungeonMetaSubsystem.h"

#include "Animation/AnimationAsset.h"
#include "Algo/Reverse.h"
#include "Blueprint/UserWidget.h"
#include "Character/CharacterSheetLibrary.h"
#include "Character/CharacterSheetStructs.h"
#include "Character/CharacterSheetSubsystem.h"
#include "Character/DungeonCharacterSheetData.h"
#include "Combat/DungeonCombatUnitActor.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/DungeonMetaSaveGame.h"
#include "Particles/ParticleSystem.h"
#include "Particles/Emitter.h"
#include "Particles/ParticleSystemComponent.h"
#include "Run/DungeonDifficultySubsystem.h"
#include "Run/DungeonRunSettingsSubsystem.h"
#include "Run/DungeonTimeSubsystem.h"
#include "Run/RandomEventSubsystem.h"
#include "Save/DungeonSaveSubsystem.h"
#include "Settings/DungeonSettingsSubsystem.h"
#include "Sound/SoundWave.h"
#include "UI/DungeonMetaWidget.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogDungeonCombat, Log, All);

namespace DungeonMetaPrivate
{
	constexpr int32 MaxCoreLevel = 10;
	constexpr int32 ExtraCatalogCount = 8;

	FProperty* FindProp(UObject* Object, const FName Name)
	{
		return Object != nullptr ? Object->GetClass()->FindPropertyByName(Name) : nullptr;
	}

	bool GetIntOnObject(UObject* Object, const FName Name, int32& OutValue)
	{
		FProperty* Prop = FindProp(Object, Name);
		if (Prop == nullptr)
		{
			return false;
		}
		void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Object);
		if (const FNumericProperty* Numeric = CastField<FNumericProperty>(Prop))
		{
			if (Numeric->IsFloatingPoint())
			{
				OutValue = FMath::RoundToInt(Numeric->GetFloatingPointPropertyValue(ValuePtr));
			}
			else
			{
				OutValue = static_cast<int32>(Numeric->GetSignedIntPropertyValue(ValuePtr));
			}
			return true;
		}
		if (const FBoolProperty* Bool = CastField<FBoolProperty>(Prop))
		{
			OutValue = Bool->GetPropertyValue(ValuePtr) ? 1 : 0;
			return true;
		}
		return false;
	}

	bool GetFloatOnObject(UObject* Object, const FName Name, float& OutValue)
	{
		FProperty* Prop = FindProp(Object, Name);
		if (Prop == nullptr)
		{
			return false;
		}
		void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Object);
		if (const FNumericProperty* Numeric = CastField<FNumericProperty>(Prop))
		{
			if (Numeric->IsFloatingPoint())
			{
				OutValue = static_cast<float>(Numeric->GetFloatingPointPropertyValue(ValuePtr));
			}
			else
			{
				OutValue = static_cast<float>(Numeric->GetSignedIntPropertyValue(ValuePtr));
			}
			return true;
		}
		if (const FBoolProperty* Bool = CastField<FBoolProperty>(Prop))
		{
			OutValue = Bool->GetPropertyValue(ValuePtr) ? 1.0f : 0.0f;
			return true;
		}
		return false;
	}

	bool GetBoolOnObject(UObject* Object, const FName Name, bool& OutValue)
	{
		FProperty* Prop = FindProp(Object, Name);
		if (Prop == nullptr)
		{
			return false;
		}
		void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Object);
		if (const FBoolProperty* Bool = CastField<FBoolProperty>(Prop))
		{
			OutValue = Bool->GetPropertyValue(ValuePtr);
			return true;
		}
		if (const FNumericProperty* Numeric = CastField<FNumericProperty>(Prop))
		{
			OutValue = Numeric->GetSignedIntPropertyValue(ValuePtr) != 0;
			return true;
		}
		return false;
	}

	bool SetIntOnObject(UObject* Object, const FName Name, const int32 Value)
	{
		FProperty* Prop = FindProp(Object, Name);
		if (Prop == nullptr)
		{
			return false;
		}
		void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Object);
		if (FNumericProperty* Numeric = CastField<FNumericProperty>(Prop))
		{
			if (Numeric->IsFloatingPoint())
			{
				Numeric->SetFloatingPointPropertyValue(ValuePtr, static_cast<double>(Value));
			}
			else
			{
				Numeric->SetIntPropertyValue(ValuePtr, static_cast<int64>(Value));
			}
			return true;
		}
		if (FBoolProperty* Bool = CastField<FBoolProperty>(Prop))
		{
			Bool->SetPropertyValue(ValuePtr, Value != 0);
			return true;
		}
		return false;
	}

	bool SetFloatOnObject(UObject* Object, const FName Name, const float Value)
	{
		FProperty* Prop = FindProp(Object, Name);
		if (Prop == nullptr)
		{
			return false;
		}
		void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Object);
		if (FNumericProperty* Numeric = CastField<FNumericProperty>(Prop))
		{
			if (Numeric->IsFloatingPoint())
			{
				Numeric->SetFloatingPointPropertyValue(ValuePtr, static_cast<double>(Value));
			}
			else
			{
				Numeric->SetIntPropertyValue(ValuePtr, static_cast<int64>(FMath::RoundToInt(Value)));
			}
			return true;
		}
		if (FBoolProperty* Bool = CastField<FBoolProperty>(Prop))
		{
			Bool->SetPropertyValue(ValuePtr, Value != 0.0f);
			return true;
		}
		return false;
	}

	bool SetBoolOnObject(UObject* Object, const FName Name, const bool bValue)
	{
		FProperty* Prop = FindProp(Object, Name);
		if (Prop == nullptr)
		{
			return false;
		}
		void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Object);
		if (FBoolProperty* Bool = CastField<FBoolProperty>(Prop))
		{
			Bool->SetPropertyValue(ValuePtr, bValue);
			return true;
		}
		if (FNumericProperty* Numeric = CastField<FNumericProperty>(Prop))
		{
			Numeric->SetIntPropertyValue(ValuePtr, static_cast<int64>(bValue ? 1 : 0));
			return true;
		}
		return false;
	}

	bool CallNoArgs(UObject* Object, const FName FuncName)
	{
		if (Object == nullptr)
		{
			return false;
		}
		UFunction* Function = Object->GetClass()->FindFunctionByName(FuncName);
		if (Function == nullptr)
		{
			return false;
		}
		uint8* Buffer = static_cast<uint8*>(FMemory_Alloca(FMath::Max<int32>(Function->ParmsSize, 16)));
		FMemory::Memzero(Buffer, FMath::Max<int32>(Function->ParmsSize, 16));
		Object->ProcessEvent(Function, Buffer);
		return true;
	}

	bool SetIntParam(UFunction* Function, uint8* Buffer, const FName ParamName, const int32 Value)
	{
		if (Function == nullptr || Buffer == nullptr)
		{
			return false;
		}
		FProperty* Prop = Function->FindPropertyByName(ParamName);
		if (Prop == nullptr)
		{
			for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
			{
				if (!(It->PropertyFlags & CPF_ReturnParm) && !(It->PropertyFlags & CPF_OutParm))
				{
					Prop = *It;
					break;
				}
			}
		}
		if (Prop == nullptr)
		{
			return false;
		}
		void* ValuePtr = Buffer + Prop->GetOffset_ForUFunction();
		if (FNumericProperty* Numeric = CastField<FNumericProperty>(Prop))
		{
			if (Numeric->IsFloatingPoint())
			{
				Numeric->SetFloatingPointPropertyValue(ValuePtr, static_cast<double>(Value));
			}
			else
			{
				Numeric->SetIntPropertyValue(ValuePtr, static_cast<int64>(Value));
			}
			return true;
		}
		if (FBoolProperty* Bool = CastField<FBoolProperty>(Prop))
		{
			Bool->SetPropertyValue(ValuePtr, Value != 0);
			return true;
		}
		return false;
	}

	bool CallOneInt(UObject* Object, const FName FuncName, const FName ParamName, const int32 Value)
	{
		if (Object == nullptr)
		{
			return false;
		}
		UFunction* Function = Object->GetClass()->FindFunctionByName(FuncName);
		if (Function == nullptr)
		{
			return false;
		}
		const int32 Size = FMath::Max<int32>(Function->ParmsSize, 16);
		uint8* Buffer = static_cast<uint8*>(FMemory_Alloca(Size));
		FMemory::Memzero(Buffer, Size);
		if (!SetIntParam(Function, Buffer, ParamName, Value))
		{
			return false;
		}
		Object->ProcessEvent(Function, Buffer);
		return true;
	}

	int32 CallOneIntReturnInt(UObject* Object, const FName FuncName, const FName ParamName, const int32 Value, const int32 Default)
	{
		if (Object == nullptr)
		{
			return Default;
		}
		UFunction* Function = Object->GetClass()->FindFunctionByName(FuncName);
		if (Function == nullptr)
		{
			return Default;
		}
		const int32 Size = FMath::Max<int32>(Function->ParmsSize, 16);
		uint8* Buffer = static_cast<uint8*>(FMemory_Alloca(Size));
		FMemory::Memzero(Buffer, Size);
		if (!SetIntParam(Function, Buffer, ParamName, Value))
		{
			return Default;
		}
		Object->ProcessEvent(Function, Buffer);
		FProperty* ReturnProp = Function->GetReturnProperty();
		if (const FNumericProperty* Numeric = CastField<FNumericProperty>(ReturnProp))
		{
			return static_cast<int32>(Numeric->GetSignedIntPropertyValue(Buffer + ReturnProp->GetOffset_ForUFunction()));
		}
		if (const FBoolProperty* Bool = CastField<FBoolProperty>(ReturnProp))
		{
			return Bool->GetPropertyValue(Buffer + ReturnProp->GetOffset_ForUFunction()) ? 1 : 0;
		}
		return Default;
	}

	bool CallTwoInts(UObject* Object, const FName FuncName, const FName P1, const int32 V1, const FName P2, const int32 V2)
	{
		if (Object == nullptr)
		{
			return false;
		}
		UFunction* Function = Object->GetClass()->FindFunctionByName(FuncName);
		if (Function == nullptr)
		{
			return false;
		}
		const int32 Size = FMath::Max<int32>(Function->ParmsSize, 16);
		uint8* Buffer = static_cast<uint8*>(FMemory_Alloca(Size));
		FMemory::Memzero(Buffer, Size);
		if (!SetIntParam(Function, Buffer, P1, V1) || !SetIntParam(Function, Buffer, P2, V2))
		{
			return false;
		}
		Object->ProcessEvent(Function, Buffer);
		return true;
	}

	bool CallOneString(UObject* Object, const FName FuncName, const FString& Value)
	{
		if (Object == nullptr)
		{
			return false;
		}
		UFunction* Function = Object->GetClass()->FindFunctionByName(FuncName);
		if (Function == nullptr)
		{
			return false;
		}
		const int32 Size = FMath::Max<int32>(Function->ParmsSize, 16);
		uint8* Buffer = static_cast<uint8*>(FMemory_Alloca(Size));
		FMemory::Memzero(Buffer, Size);
		FProperty* Prop = nullptr;
		for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
		{
			if (CastField<FStrProperty>(*It) != nullptr)
			{
				Prop = *It;
				break;
			}
		}
		if (Prop == nullptr)
		{
			return false;
		}
		CastField<FStrProperty>(Prop)->SetPropertyValue(Buffer + Prop->GetOffset_ForUFunction(), Value);
		Object->ProcessEvent(Function, Buffer);
		return true;
	}

	TArray<int32> ReadIntArrayFrom(UObject* Object, const FName Name)
	{
		TArray<int32> Out;
		FArrayProperty* ArrayProp = CastField<FArrayProperty>(FindProp(Object, Name));
		if (ArrayProp == nullptr)
		{
			return Out;
		}
		FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(Object));
		Out.Reserve(Helper.Num());
		for (int32 Index = 0; Index < Helper.Num(); ++Index)
		{
			if (const FNumericProperty* Numeric = CastField<FNumericProperty>(ArrayProp->Inner))
			{
				Out.Add(static_cast<int32>(Numeric->GetSignedIntPropertyValue(Helper.GetElementPtr(Index))));
			}
			else
			{
				Out.Add(0);
			}
		}
		return Out;
	}

	TArray<float> ReadFloatArrayFrom(UObject* Object, const FName Name)
	{
		TArray<float> Out;
		FArrayProperty* ArrayProp = CastField<FArrayProperty>(FindProp(Object, Name));
		if (ArrayProp == nullptr)
		{
			return Out;
		}
		FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(Object));
		Out.Reserve(Helper.Num());
		for (int32 Index = 0; Index < Helper.Num(); ++Index)
		{
			if (const FNumericProperty* Numeric = CastField<FNumericProperty>(ArrayProp->Inner))
			{
				if (Numeric->IsFloatingPoint())
				{
					Out.Add(static_cast<float>(Numeric->GetFloatingPointPropertyValue(Helper.GetElementPtr(Index))));
				}
				else
				{
					Out.Add(static_cast<float>(Numeric->GetSignedIntPropertyValue(Helper.GetElementPtr(Index))));
				}
			}
			else
			{
				Out.Add(0.0f);
			}
		}
		return Out;
	}

	TArray<bool> ReadBoolArrayFrom(UObject* Object, const FName Name)
	{
		TArray<bool> Out;
		FArrayProperty* ArrayProp = CastField<FArrayProperty>(FindProp(Object, Name));
		if (ArrayProp == nullptr)
		{
			return Out;
		}
		FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(Object));
		Out.Reserve(Helper.Num());
		for (int32 Index = 0; Index < Helper.Num(); ++Index)
		{
			if (const FBoolProperty* Bool = CastField<FBoolProperty>(ArrayProp->Inner))
			{
				Out.Add(Bool->GetPropertyValue(Helper.GetElementPtr(Index)));
			}
			else if (const FNumericProperty* Numeric = CastField<FNumericProperty>(ArrayProp->Inner))
			{
				Out.Add(Numeric->GetSignedIntPropertyValue(Helper.GetElementPtr(Index)) != 0);
			}
			else
			{
				Out.Add(false);
			}
		}
		return Out;
	}

	void WriteBoolArrayElementOn(UObject* Object, const FName Name, const int32 Index, const bool bValue)
	{
		FArrayProperty* ArrayProp = CastField<FArrayProperty>(FindProp(Object, Name));
		if (ArrayProp == nullptr)
		{
			return;
		}
		FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(Object));
		if (!Helper.IsValidIndex(Index))
		{
			return;
		}
		if (FBoolProperty* Bool = CastField<FBoolProperty>(ArrayProp->Inner))
		{
			Bool->SetPropertyValue(Helper.GetElementPtr(Index), bValue);
		}
		else if (FNumericProperty* Numeric = CastField<FNumericProperty>(ArrayProp->Inner))
		{
			Numeric->SetIntPropertyValue(Helper.GetElementPtr(Index), static_cast<int64>(bValue ? 1 : 0));
		}
	}

	void WriteIntArrayElementOn(UObject* Object, const FName Name, const int32 Index, const int32 Value)
	{
		FArrayProperty* ArrayProp = CastField<FArrayProperty>(FindProp(Object, Name));
		if (ArrayProp == nullptr)
		{
			return;
		}
		FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(Object));
		if (!Helper.IsValidIndex(Index))
		{
			return;
		}
		if (FNumericProperty* Numeric = CastField<FNumericProperty>(ArrayProp->Inner))
		{
			Numeric->SetIntPropertyValue(Helper.GetElementPtr(Index), static_cast<int64>(Value));
		}
	}

	TArray<void*> ReadObjectArrayFrom(UObject* Object, const FName Name)
	{
		TArray<void*> Out;
		FArrayProperty* ArrayProp = CastField<FArrayProperty>(FindProp(Object, Name));
		if (ArrayProp == nullptr)
		{
			return Out;
		}
		FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(Object));
		Out.Reserve(Helper.Num());
		for (int32 Index = 0; Index < Helper.Num(); ++Index)
		{
			if (FObjectPropertyBase* ObjectProp = CastField<FObjectPropertyBase>(ArrayProp->Inner))
			{
				Out.Add(ObjectProp->GetObjectPropertyValue(Helper.GetElementPtr(Index)));
			}
			else
			{
				Out.Add(nullptr);
			}
		}
		return Out;
	}

	float Dist2D(const FVector& A, const FVector& B)
	{
		return FVector2D::Distance(FVector2D(A.X, A.Y), FVector2D(B.X, B.Y));
	}
}

using namespace DungeonMetaPrivate;

void UDungeonMetaSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UDungeonMetaSubsystem::Deinitialize()
{
	ClearTransientCombat();
	Super::Deinitialize();
}

void UDungeonMetaSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.IsGameWorld())
	{
		return;
	}

	if (UGameInstance* GameInstance = InWorld.GetGameInstance())
	{
		EventSubsystem = GameInstance->GetSubsystem<URandomEventSubsystem>();
		TimeSubsystem = GameInstance->GetSubsystem<UDungeonTimeSubsystem>();
		SettingsSubsystem = GameInstance->GetSubsystem<UDungeonSettingsSubsystem>();
		SheetSubsystem = GameInstance->GetSubsystem<UCharacterSheetSubsystem>();
	}

	LoadEventPool();
	Phase = EDungeonMetaPhase::StartScreen;
	EnsureOverlayWidget();
	HideLegacyTitleWidgets(true);
	SetWillText(TEXT("Will: The mountain is yours. Dig deep, set traps, and keep the core alive."));
	UE_LOG(LogDungeonCombat, Log, TEXT("Dungeon meta subsystem ready on the start screen"));
}

TStatId UDungeonMetaSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDungeonMetaSubsystem, STATGROUP_Tickables);
}

void UDungeonMetaSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (World == nullptr || !World->IsGameWorld())
	{
		return;
	}

	UpdateMusic();

	if (!bGridBound)
	{
		BindGrid();
	}

	if (!bGridBound && Phase == EDungeonMetaPhase::StartScreen)
	{
		TickStartFlow(DeltaTime);
		TickHUD(DeltaTime);
		return;
	}

	if (Phase == EDungeonMetaPhase::StartScreen && bGridBound)
	{
		ResetRunState();
		BeginTransition();
	}

	const bool bPaused = TimeSubsystem.IsValid() && TimeSubsystem->IsPaused();
	if (Phase == EDungeonMetaPhase::Transition)
	{
		TransitionTime += DeltaTime;
		if (bGridBound && TransitionTime >= TransitionDuration)
		{
			TransitionTime = 0.0f;
			Phase = EDungeonMetaPhase::Playing;
			TransitionCoreFlash = 0.0f;
			if (!bTutorialDone)
			{
				bTutorialActive = true;
				TutorialStep = 0;
				if (EventSubsystem.IsValid())
				{
					EventSubsystem->SetTutorialActive(true);
				}
			}
			SetWillText(TEXT("Will: You are awake. Good. I am Will - the voice the mountain kept."));
			bWillIntroOpen = true;
			bWillFaqOpen = false;
			PushLog(TEXT("Dungeon awake. First raid warning in 55 seconds."));
		}
		TickHUD(DeltaTime);
		return;
	}

	if (Phase == EDungeonMetaPhase::Playing && !bPaused)
	{
		CacheTimer -= DeltaTime;
		if (CacheTimer <= 0.0f)
		{
			CacheTimer = 0.15f;
			RefreshGridCache();
		}
		GridScanTimer -= DeltaTime;
		if (GridScanTimer <= 0.0f)
		{
			GridScanTimer = 0.6f;
			SpawnTrapDevicesFromBP();
		}

		TickRaid(DeltaTime);
		TickEvents(DeltaTime);
		RefreshDefenderList();
		TickInvaders(DeltaTime);
		TickDefenders(DeltaTime);
		TickTraps(DeltaTime);
		TickSpecialPowers(DeltaTime);

		for (int32 Index = Corpses.Num() - 1; Index >= 0; --Index)
		{
			Corpses[Index].Age += DeltaTime;
			if (Corpses[Index].Age > 90.0f && Corpses[Index].bAbsorbed)
			{
				Corpses.RemoveAt(Index);
			}
		}

		WorkerXP += DeltaTime * (GetDefenderCount() > 0 ? 0.5f : 0.25f);
		const float WorkerReq = 100.0f * WorkerLevel;
		if (WorkerXP >= WorkerReq)
		{
			WorkerXP -= WorkerReq;
			++WorkerLevel;
			ShowBanner(FString::Printf(TEXT("Worker crew reached level %d"), WorkerLevel));
		}
	}
	else if (Phase == EDungeonMetaPhase::Playing && bPaused && TimeSubsystem.IsValid() && TimeSubsystem->IsFastForwarding())
	{
		// Pause is a hard stop; leave the flags to the time subsystem.
	}

	UpdateStorePreview();
	UpdatePoweredRoomVisuals();
	UpdateEventMarkerVisual();
	TickHUD(DeltaTime);
}

bool UDungeonMetaSubsystem::IsGridValid() const
{
	return GridActor.IsValid() && !GridActor->IsActorBeingDestroyed();
}

int32 UDungeonMetaSubsystem::ReadInt(const FName Name, const int32 Default) const
{
	int32 Value = Default;
	return IsGridValid() && GetIntOnObject(GridActor.Get(), Name, Value) ? Value : Default;
}

float UDungeonMetaSubsystem::ReadFloat(const FName Name, const float Default) const
{
	float Value = Default;
	return IsGridValid() && GetFloatOnObject(GridActor.Get(), Name, Value) ? Value : Default;
}

bool UDungeonMetaSubsystem::ReadBool(const FName Name, const bool Default) const
{
	bool bValue = Default;
	return IsGridValid() && GetBoolOnObject(GridActor.Get(), Name, bValue) ? bValue : Default;
}

void UDungeonMetaSubsystem::WriteInt(const FName Name, const int32 Value)
{
	if (IsGridValid())
	{
		SetIntOnObject(GridActor.Get(), Name, Value);
	}
}

void UDungeonMetaSubsystem::WriteFloat(const FName Name, const float Value)
{
	if (IsGridValid())
	{
		SetFloatOnObject(GridActor.Get(), Name, Value);
	}
}

void UDungeonMetaSubsystem::WriteBool(const FName Name, const bool Value)
{
	if (IsGridValid())
	{
		SetBoolOnObject(GridActor.Get(), Name, Value);
	}
}

TArray<int32> UDungeonMetaSubsystem::ReadIntArray(const FName Name) const
{
	return IsGridValid() ? ReadIntArrayFrom(GridActor.Get(), Name) : TArray<int32>();
}

TArray<float> UDungeonMetaSubsystem::ReadFloatArray(const FName Name) const
{
	return IsGridValid() ? ReadFloatArrayFrom(GridActor.Get(), Name) : TArray<float>();
}

TArray<bool> UDungeonMetaSubsystem::ReadBoolArray(const FName Name) const
{
	return IsGridValid() ? ReadBoolArrayFrom(GridActor.Get(), Name) : TArray<bool>();
}

void UDungeonMetaSubsystem::WriteBoolArrayElement(const FName Name, const int32 Index, const bool bValue)
{
	if (IsGridValid())
	{
		WriteBoolArrayElementOn(GridActor.Get(), Name, Index, bValue);
	}
}

void UDungeonMetaSubsystem::WriteIntArrayElement(const FName Name, const int32 Index, const int32 Value)
{
	if (IsGridValid())
	{
		WriteIntArrayElementOn(GridActor.Get(), Name, Index, Value);
	}
}

void UDungeonMetaSubsystem::FreezeWorkers(const bool bFreeze)
{
	if (!IsGridValid())
	{
		return;
	}
	const TArray<int32> Idx = ReadIntArray(TEXT("MonsterIdx"));
	const TArray<int32> Cell = ReadIntArray(TEXT("MonsterCell"));
	const TArray<bool> Manual = ReadBoolArray(TEXT("MonsterManual"));
	for (int32 Index = 0; Index < Idx.Num(); ++Index)
	{
		if ((Idx[Index] % 4) != 0)
		{
			continue;
		}
		if (bFreeze)
		{
			const int32 Current = Cell.IsValidIndex(Index) ? Cell[Index] : 0;
			WriteIntArrayElement(TEXT("MonsterTarget"), Index, Current);
			WriteIntArrayElement(TEXT("MonsterNext"), Index, Current);
			WriteBoolArrayElement(TEXT("MonsterMoving"), Index, true);
			WriteBoolArrayElement(TEXT("MonsterManual"), Index, true);
		}
		else if (Manual.IsValidIndex(Index) && Manual[Index])
		{
			WriteBoolArrayElement(TEXT("MonsterMoving"), Index, false);
			WriteBoolArrayElement(TEXT("MonsterManual"), Index, false);
		}
	}
}

TArray<void*> UDungeonMetaSubsystem::ReadObjectArrayRaw(const FName Name) const
{
	return IsGridValid() ? ReadObjectArrayFrom(GridActor.Get(), Name) : TArray<void*>();
}

int32 UDungeonMetaSubsystem::CallGridOneInt(const TCHAR* Func, const TCHAR* Param, const int32 Value)
{
	return IsGridValid() ? CallOneIntReturnInt(GridActor.Get(), FName(Func), FName(Param), Value, 0) : 0;
}

bool UDungeonMetaSubsystem::CallGridOneIntVoid(const TCHAR* Func, const TCHAR* Param, const int32 Value)
{
	return IsGridValid() && CallOneInt(GridActor.Get(), FName(Func), FName(Param), Value);
}

bool UDungeonMetaSubsystem::CallGridTwoIntsVoid(const TCHAR* Func, const TCHAR* P1, const int32 V1, const TCHAR* P2, const int32 V2)
{
	return IsGridValid() && CallTwoInts(GridActor.Get(), FName(Func), FName(P1), V1, FName(P2), V2);
}

bool UDungeonMetaSubsystem::CallGridNoArg(const TCHAR* Func)
{
	return IsGridValid() && CallNoArgs(GridActor.Get(), FName(Func));
}

USkeletalMeshComponent* UDungeonMetaSubsystem::GetMonsterComponent(const int32 Index) const
{
	const TArray<void*> Comps = ReadObjectArrayRaw(TEXT("MonsterComps"));
	if (!Comps.IsValidIndex(Index))
	{
		return nullptr;
	}
	return Cast<USkeletalMeshComponent>(static_cast<UObject*>(Comps[Index]));
}

UObject* UDungeonMetaSubsystem::GetGridCoreActor() const
{
	if (!IsGridValid())
	{
		return nullptr;
	}
	FObjectPropertyBase* Prop = CastField<FObjectPropertyBase>(FindProp(GridActor.Get(), TEXT("CoreActor")));
	return Prop != nullptr ? Prop->GetObjectPropertyValue_InContainer(GridActor.Get()) : nullptr;
}

UObject* UDungeonMetaSubsystem::FindLiveWidgetByClass(const TCHAR* ClassSubstring) const
{
	for (TObjectIterator<UUserWidget> It; It; ++It)
	{
		UUserWidget* Widget = *It;
		if (Widget != nullptr && Widget->GetWorld() == GetWorld() && Widget->GetClass()->GetName().Contains(ClassSubstring))
		{
			return Widget;
		}
	}
	return nullptr;
}

void UDungeonMetaSubsystem::HideLegacyTitleWidgets(const bool bHide)
{
	for (TObjectIterator<UUserWidget> It; It; ++It)
	{
		UUserWidget* Widget = *It;
		if (Widget != nullptr && Widget->GetWorld() == GetWorld() && Widget->GetClass()->GetName().Contains(TEXT("WBP_NewGame")))
		{
			if (bHide)
			{
				Widget->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
}

void UDungeonMetaSubsystem::EnsureOverlayWidget()
{
	if (MetaWidget.IsValid())
	{
		return;
	}
	UWorld* World = GetWorld();
	APlayerController* PC = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (PC == nullptr)
	{
		return;
	}
	UDungeonMetaWidget* Widget = CreateWidget<UDungeonMetaWidget>(PC, UDungeonMetaWidget::StaticClass());
	if (Widget != nullptr)
	{
		Widget->SetSubsystem(this);
		Widget->AddToViewport(10);
		MetaWidget = Widget;
	}
}

void UDungeonMetaSubsystem::TickStartFlow(const float DeltaTime)
{
	if (Phase == EDungeonMetaPhase::StartScreen)
	{
		HideLegacyTitleWidgets(true);
	}
}

void UDungeonMetaSubsystem::TickHUD(const float DeltaTime)
{
	if (StatusBannerTime > 0.0f)
	{
		StatusBannerTime = FMath::Max(0.0f, StatusBannerTime - DeltaTime);
		if (StatusBannerTime <= 0.0f)
		{
			StatusBanner.Reset();
		}
	}
	if (EventBannerTime > 0.0f)
	{
		EventBannerTime = FMath::Max(0.0f, EventBannerTime - DeltaTime);
		if (EventBannerTime <= 0.0f)
		{
			EventBanner.Reset();
		}
	}
	if (CoreLightFlashValue > 0.0f)
	{
		CoreLightFlashValue = FMath::Max(0.0f, CoreLightFlashValue - DeltaTime * 2.2f);
	}
	UpdateCoreLight(CoreLightFlashValue);

	for (int32 Index = FloatingTexts.Num() - 1; Index >= 0; --Index)
	{
		FloatingTexts[Index].Life -= DeltaTime;
		if (FloatingTexts[Index].Life <= 0.0f)
		{
			FloatingTexts.RemoveAt(Index);
		}
	}
	for (int32 Index = CombatEffects.Num() - 1; Index >= 0; --Index)
	{
		CombatEffects[Index].Life -= DeltaTime;
		if (CombatEffects[Index].Life <= 0.0f)
		{
			CombatEffects.RemoveAt(Index);
		}
	}

	if (Phase == EDungeonMetaPhase::Playing || Phase == EDungeonMetaPhase::Transition)
	{
		UpdateUnitBars();
	}
	else
	{
		UnitBars.Reset();
	}
}

void UDungeonMetaSubsystem::PushFloating(const FVector& WorldLocation, const FString& Text, const FLinearColor& Color)
{
	FDungeonFloatingText& Entry = FloatingTexts.AddDefaulted_GetRef();
	Entry.WorldLocation = WorldLocation;
	Entry.Text = Text;
	Entry.Color = Color;
	Entry.Life = Entry.MaxLife;
	if (FloatingTexts.Num() > 40)
	{
		FloatingTexts.RemoveAt(0, FloatingTexts.Num() - 40);
	}
}

void UDungeonMetaSubsystem::ShowBanner(const FString& Text, const float Seconds)
{
	StatusBanner = Text;
	StatusBannerTime = Seconds;
}

void UDungeonMetaSubsystem::ShowEventBanner(const FString& Text, const float Seconds)
{
	EventBanner = Text;
	EventBannerTime = Seconds;
}

void UDungeonMetaSubsystem::PushLog(const FString& Message)
{
	MessageLog.Add(Message);
	if (MessageLog.Num() > 14)
	{
		MessageLog.RemoveAt(0, MessageLog.Num() - 14);
	}
	UE_LOG(LogDungeonCombat, Log, TEXT("%s"), *Message);
}

void UDungeonMetaSubsystem::SetWillText(const FString& NewText)
{
	WillText = NewText;
	if (UObject* Hud = FindLiveWidgetByClass(TEXT("WBP_DungeonHUD")))
	{
		CallOneString(Hud, FName(TEXT("WillSay")), NewText);
	}
}

FString UDungeonMetaSubsystem::GetWillText() const
{
	return WillText.IsEmpty() ? TEXT("Will: The dungeon is listening.") : WillText;
}

FString UDungeonMetaSubsystem::GetWillIntroText() const
{
	return TEXT("Will: You are awake. Good. I am Will, the voice the mountain kept when your core was set in the stone.\n\n"
		"Will: Raiders will come through the open breaches. They will break your traps, cut down your defenders and strike the core itself. If the core's light goes out, the mountain falls silent.\n\n"
		"Will: Dig rooms, set traps, raise monsters, absorb the fallen and grow the core. Hold the raids back, and the mountain endures a little longer.");
}

FString UDungeonMetaSubsystem::GetWillFaqText() const
{
	return FString::Printf(
		TEXT("Q: What is the core?\nA: The crystal heart of the mountain. Its health is the red bar at the top right. At zero health the run ends; Restart brings the core back at full health.\n\n"
			"Q: How do raids work?\nA: A countdown warns you, then raiders enter through open breaches and walk to the core. Kill them or outlast them. Selling, moving and events are locked while raiders are inside.\n\n"
			"Q: Who are the first raiders?\nA: Raid 1 is always a Common force. Later raids grow with your core level and Difficulty (Sanctuary, Standard, Iron Ley).\n\n"
			"Q: How do I grow stronger?\nA: Absorb the fallen for Mana and core XP. Core levels 1-10 raise max health and raid size, and open deeper strata at levels 4, 7 and 10.\n\n"
			"Q: What is reputation?\nA: %.0f right now. At 70 or more, each raid brings one extra raider. At 25 or less, each raid brings one fewer.\n\n"
			"Q: What do powered rooms do?\nA: Power Room toggles the focused room. A Ley Conduit powers its room when placed, and a powered room puts the Spore Generator's spores to sleep for longer.\n\n"
			"Q: What are events?\nA: Timed discoveries that appear on the map with an Event Here marker - click it to snap the camera. Some ask you to Accept or Decline. Events are paused during the tutorial and during raids.\n\n"
			"Q: How do I go deeper?\nA: At core level 4, 7 and 10 a deeper stratum opens. Place a Stair in a room and press Descend Stair.\n\n"
			"Q: Where are my saves?\nA: Save on the HUD writes slot 1. Load Game on the start screen reads your saved slots."),
		Reputation);
}

void UDungeonMetaSubsystem::ApplySelectedRunSettings()
{
	if (UGameInstance* GameInstance = GetWorld() != nullptr ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDungeonRunSettingsSubsystem* RunSettings = GameInstance->GetSubsystem<UDungeonRunSettingsSubsystem>())
		{
			RunSettings->SetMapSizeFromIndex(SelectedMapSize);
		}
		if (UDungeonDifficultySubsystem* DifficultySubsystem = GameInstance->GetSubsystem<UDungeonDifficultySubsystem>())
		{
			DifficultySubsystem->SetDifficultyFromIndex(SelectedDifficulty);
		}
	}
}

void UDungeonMetaSubsystem::StartNewGame(const int32 InTheme, const int32 InFamily, const int32 InRandomness, const int32 InDifficulty, const int32 InMapSize, const int32 LoadSlot)
{
	SelectedTheme = FMath::Clamp(InTheme, 0, 3);
	SelectedFamily = FMath::Clamp(InFamily, 0, 5);
	SelectedRandomness = FMath::Clamp(InRandomness, 0, 2);
	SelectedDifficulty = FMath::Clamp(InDifficulty, 0, 2);
	SelectedMapSize = FMath::Clamp(InMapSize, 0, 2);
	bNewGameCardOpen = false;
	bLoadPanelOpen = false;
	bOptionsOpen = false;
	Phase = EDungeonMetaPhase::Transition;
	TransitionTime = 0.0f;
	TransitionCoreFlash = 1.0f;
	bPendingLoadAfterBind = LoadSlot >= 0;
	PendingLoadSlot = LoadSlot;
	ResetRunState();
	ApplySelectedRunSettings();

	UWorld* World = GetWorld();
	APlayerController* PC = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	UClass* NewGameClass = StaticLoadClass(UUserWidget::StaticClass(), nullptr, TEXT("/Game/UI/WBP_NewGame.WBP_NewGame_C"));
	UUserWidget* Spawner = NewGameClass != nullptr && PC != nullptr ? CreateWidget<UUserWidget>(PC, NewGameClass) : nullptr;
	if (Spawner != nullptr)
	{
		Spawner->AddToViewport(1);
		SetIntOnObject(Spawner, TEXT("ThemeIndex"), SelectedTheme);
		SetIntOnObject(Spawner, TEXT("MonsterIndex"), SelectedFamily);
		SetIntOnObject(Spawner, TEXT("RandomIndex"), SelectedRandomness);
		SetIntOnObject(Spawner, TEXT("DifficultyIndex"), SelectedDifficulty);
		SetIntOnObject(Spawner, TEXT("MapSizeIndex"), SelectedMapSize);
		CallNoArgs(Spawner, FName(TEXT("StartDungeon")));
		UE_LOG(LogDungeonCombat, Log, TEXT("New game requested through WBP_NewGame (theme %d, family %d, randomness %d, difficulty %d, map %d)"),
			SelectedTheme, SelectedFamily, SelectedRandomness, SelectedDifficulty, SelectedMapSize);
	}
	else
	{
		UClass* GridClass = StaticLoadClass(AActor::StaticClass(), nullptr, TEXT("/Game/Monsters/Core/BP_DungeonGrid.BP_DungeonGrid_C"));
		UWorld* GameWorld = GetWorld();
		if (GridClass != nullptr && GameWorld != nullptr)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AActor* SpawnedGrid = GameWorld->SpawnActor<AActor>(GridClass, FVector(50000.0, 0.0, 0.0), FRotator::ZeroRotator, Params))
			{
				CallOneInt(SpawnedGrid, FName(TEXT("ApplyTheme")), FName(TEXT("Index")), SelectedTheme);
				CallOneInt(SpawnedGrid, FName(TEXT("SetFamily")), FName(TEXT("Index")), SelectedFamily);
				CallOneInt(SpawnedGrid, FName(TEXT("SetRandomness")), FName(TEXT("Index")), SelectedRandomness);
				CallOneInt(SpawnedGrid, FName(TEXT("SetDifficulty")), FName(TEXT("Index")), SelectedDifficulty);
			}
		}
	}
	UE_LOG(LogDungeonCombat, Log, TEXT("Transition started: the mountain wakes and the camera settles on the new dungeon"));
}

void UDungeonMetaSubsystem::StartLoadedSlot(const int32 SlotIndex)
{
	bLoadPanelOpen = false;
	StartNewGame(SelectedTheme, SelectedFamily, SelectedRandomness, SelectedDifficulty, SelectedMapSize, SlotIndex);
}

void UDungeonMetaSubsystem::ResetRunState()
{
	ClearTransientCombat();
	DespawnStoreDeviceActors();
	MetaItems.Reset();
	PoweredRooms.Reset();
	Invaders.Reset();
	DefenderStates.Reset();
	Corpses.Reset();
	TrapStates.Reset();
	TriggeredTrapsThisRaid.Reset();
	ConsumedBaitsThisRaid.Reset();
	BrokenItemsThisRaid.Reset();
	LearnedTrapCells.Reset();
	LastDugCells = -1;
	TrapCooldowns.Reset();
	ActiveEvent = FDungeonActiveEvent();
	bEventMarkerActive = false;
	RaidPhase = EDungeonRaidPhase::Peace;
	RaidNumber = 0;
	RaidTotalCount = 0;
	RaidCountdown = 55.0f;
	RaidWarningTime = 0.0f;
	RaidTimeLeft = 0.0f;
	RaidInvaderIds.Reset();
	NextInvaderId = 1;
	bManaLocked = false;
	ManaBeforeLock = 0.0f;
	SavedManaRegen = 2.0f;
	bFirstRaidDone = false;
	bGameOver = false;
	CoreLevel = 1;
	CoreXP = 0.0f;
	CoreXPRequired = 100.0f;
	MaxCoreHealth = 120.0f;
	CoreHealth = MaxCoreHealth;
	Reputation = 50.0f;
	WorkerXP = 0.0f;
	WorkerLevel = 1;
	ExtraBuildIndex = 0;
	CurrentStratum = 0;
	TutorialStep = 0;
	bTutorialActive = true;
	bTutorialDone = false;
	bInspectOpen = false;
	bDebugOpen = false;
	bOptionsOpen = false;
	bMessageLogOpen = false;
	bWillIntroOpen = false;
	bWillFaqOpen = false;
	InspectText.Reset();
	MessageLog.Reset();
	FloatingTexts.Reset();
	CombatEffects.Reset();
	EventTimer = 24.0f;
	TransitionCoreFlash = 1.0f;
	if (EventSubsystem.IsValid())
	{
		EventSubsystem->SetTutorialActive(true);
		EventSubsystem->SetCoreDefenseActive(false);
		EventSubsystem->SetEventInFlight(false);
	}
}

void UDungeonMetaSubsystem::BeginTransition()
{
	Phase = EDungeonMetaPhase::Transition;
	TransitionTime = 0.0f;
	TransitionDuration = 2.4f;
	TransitionCoreFlash = 1.0f;
}

void UDungeonMetaSubsystem::BindGrid()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor == nullptr || !IsValid(Actor) || Actor->IsActorBeingDestroyed())
		{
			continue;
		}
		if (!Actor->GetClass()->GetName().Contains(TEXT("BP_DungeonGrid")))
		{
			continue;
		}
		const TArray<int32> ProbeCells = ReadIntArrayFrom(Actor, TEXT("Cells"));
		int32 GridSideProbe = 0;
		GetIntOnObject(Actor, TEXT("GridSize"), GridSideProbe);
		if (GridSideProbe <= 0 || ProbeCells.Num() < GridSideProbe * GridSideProbe)
		{
			continue;
		}

		GridActor = Actor;
		bGridBound = true;
		GhostComponent = nullptr;
		bGhostHiddenByPreview = false;
		{
			TArray<UStaticMeshComponent*> GridMeshes;
			Actor->GetComponents<UStaticMeshComponent>(GridMeshes);
			for (UStaticMeshComponent* MeshComp : GridMeshes)
			{
				if (MeshComp != nullptr && MeshComp->GetName().Equals(TEXT("Ghost"), ESearchCase::IgnoreCase))
				{
					GhostComponent = MeshComp;
					break;
				}
			}
		}
		RefreshGridCache();
		CoreActor = GetGridCoreActor();
		if (AActor* CorePtr = Cast<AActor>(CoreActor.Get()))
		{
			TArray<UPointLightComponent*> Lights;
			CorePtr->GetComponents<UPointLightComponent>(Lights);
			UPointLightComponent* Chosen = nullptr;
			for (UPointLightComponent* Light : Lights)
			{
				if (Light != nullptr && Light->GetName().Contains(TEXT("CoreGlow")))
				{
					Chosen = Light;
					break;
				}
			}
			if (Chosen == nullptr && Lights.Num() > 0)
			{
				Chosen = Lights[0];
			}
			CoreGlowLight = Chosen;
			CoreLightBaseIntensity = Chosen != nullptr ? Chosen->Intensity : 0.0f;
			CoreGlowOwner = CorePtr;
		}

		if (Phase == EDungeonMetaPhase::StartScreen)
		{
			ResetRunState();
			BeginTransition();
		}
		if (Phase == EDungeonMetaPhase::Transition)
		{
			TransitionTime = 0.0f;
			TransitionCoreFlash = 1.0f;
		}
		EnsureWillWisp();
		HideLegacyTitleWidgets(true);
		UE_LOG(LogDungeonCombat, Log, TEXT("Bound BP_DungeonGrid: side %d, core cell %d, size %.0f"), GridSide, CoreCell, CellSize);

		if (bPendingLoadAfterBind && PendingLoadSlot >= 0)
		{
			const int32 Slot = PendingLoadSlot;
			bPendingLoadAfterBind = false;
			PendingLoadSlot = -1;
			CallGridOneIntVoid(TEXT("LoadDungeonFromSlot"), TEXT("SlotIndex"), Slot);
			RefreshGridCache();
			LoadMeta(Slot);
			UE_LOG(LogDungeonCombat, Log, TEXT("Loaded slot %d through BP and meta companion save"), Slot);
		}
		return;
	}
}

void UDungeonMetaSubsystem::UnbindGrid()
{
	bGridBound = false;
	GridActor = nullptr;
	CoreActor = nullptr;
	CoreGlowLight = nullptr;
	CoreGlowOwner = nullptr;
	CoreLightBaseIntensity = 0.0f;
}

void UDungeonMetaSubsystem::RefreshGridCache()
{
	if (!IsGridValid())
	{
		bGridBound = false;
		return;
	}
	GridLocation = GridActor->GetActorLocation();
	GridSide = ReadInt(TEXT("GridSize"), 0);
	CellSize = FMath::Max(1.0f, ReadFloat(TEXT("CellSize"), 300.0f));
	CoreCell = ReadInt(TEXT("CoreCell"), -1);
	Cells = ReadIntArray(TEXT("Cells"));
	RoomId = ReadIntArray(TEXT("RoomId"));
	Placed = ReadIntArray(TEXT("Placed"));
	BreachCells = ReadIntArray(TEXT("BreachCells"));
	Revealed = ReadBoolArray(TEXT("Revealed"));
	MonsterIdx = ReadIntArray(TEXT("MonsterIdx"));
	MonsterCell = ReadIntArray(TEXT("MonsterCell"));
	MonsterMoving = ReadBoolArray(TEXT("MonsterMoving"));
	MonsterManual = ReadBoolArray(TEXT("MonsterManual"));
	CachedMana = ReadFloat(TEXT("Mana"), CachedMana);
	CachedMaxMana = ReadFloat(TEXT("MaxMana"), CachedMaxMana);
	CachedManaRegen = ReadFloat(TEXT("ManaRegen"), CachedManaRegen);
	CachedDigCost = ReadInt(TEXT("DigCost"), CachedDigCost);
	const int32 DugNow = GetCellsDug();
	if (LastDugCells >= 0 && DugNow > LastDugCells && Phase == EDungeonMetaPhase::Playing)
	{
		PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Axes/11__1_.11__1_"), 0.3f, FMath::FRandRange(0.78f, 0.95f));
	}
	LastDugCells = DugNow;
	if (CoreCell < 0 && GridSide > 0)
	{
		CoreCell = (GridSide / 2) * GridSide + (GridSide / 2);
	}
}

FVector UDungeonMetaSubsystem::CellToWorld(const int32 Cell) const
{
	if (GridSide <= 0 || Cell < 0)
	{
		return GridLocation;
	}
	const float Half = (GridSide - 1) * 0.5f;
	const int32 CX = Cell % GridSide;
	const int32 CY = Cell / GridSide;
	return GridLocation + FVector((CX - Half) * CellSize, (CY - Half) * CellSize, 0.0f);
}

int32 UDungeonMetaSubsystem::GetPlacedAtCell(const int32 Cell) const
{
	if (Cell < 0 || !Placed.IsValidIndex(Cell))
	{
		return -1;
	}
	return Placed[Cell] > 0 ? Placed[Cell] - 1 : -1;
}

int32 UDungeonMetaSubsystem::GetCellsDug() const
{
	int32 Count = 0;
	for (const int32 Cell : Cells)
	{
		if (Cell != 0)
		{
			++Count;
		}
	}
	return Count;
}

void UDungeonMetaSubsystem::ReturnToStartScreen()
{
	ClearTransientCombat();
	DespawnStoreDeviceActors();
	if (IsGridValid())
	{
		GridActor->Destroy();
	}
	UnbindGrid();
	Phase = EDungeonMetaPhase::StartScreen;
	bGameOver = false;
	ResetRunState();
	if (EventSubsystem.IsValid())
	{
		EventSubsystem->SetCoreDefenseActive(false);
		EventSubsystem->SetTutorialActive(false);
	}
	HideLegacyTitleWidgets(true);
	UE_LOG(LogDungeonCombat, Log, TEXT("Returned to start screen"));
}

void UDungeonMetaSubsystem::RestartAfterGameOver()
{
	ClearTransientCombat();
	DespawnStoreDeviceActors();
	if (IsGridValid())
	{
		GridActor->Destroy();
	}
	UnbindGrid();
	for (TObjectIterator<UUserWidget> It; It; ++It)
	{
		UUserWidget* Widget = *It;
		if (Widget != nullptr && Widget->GetWorld() == GetWorld() && Widget->GetClass()->GetName().Contains(TEXT("WBP_DungeonHUD")))
		{
			Widget->RemoveFromParent();
		}
	}
	Phase = EDungeonMetaPhase::StartScreen;
	bGameOver = false;
	ResetRunState();
	StartNewGame(SelectedTheme, SelectedFamily, SelectedRandomness, SelectedDifficulty, SelectedMapSize, -1);
	UE_LOG(LogDungeonCombat, Log, TEXT("Restarted after game over; new core is at full health"));
}

void UDungeonMetaSubsystem::SaveMeta(const int32 SlotIndex)
{
	if (SlotIndex < 0 || SlotIndex >= UDungeonSaveSubsystem::MaxSlots)
	{
		return;
	}
	UDungeonMetaSaveGame* Save = Cast<UDungeonMetaSaveGame>(UGameplayStatics::CreateSaveGameObject(UDungeonMetaSaveGame::StaticClass()));
	if (Save == nullptr)
	{
		return;
	}
	Save->CoreLevel = CoreLevel;
	Save->CoreXP = CoreXP;
	Save->CoreHealth = CoreHealth;
	Save->Reputation = Reputation;
	Save->WorkerXP = WorkerXP;
	Save->WorkerLevel = WorkerLevel;
	Save->TutorialStep = TutorialStep;
	Save->bTutorialDone = bTutorialDone;
	Save->CurrentStratum = CurrentStratum;
	Save->RaidNumber = RaidNumber;
	Save->bFirstRaidDone = bFirstRaidDone;
	Save->ExtraBuildIndex = ExtraBuildIndex;
	for (const int32 Room : PoweredRooms)
	{
		Save->PoweredRooms.Add(Room);
	}
	for (const FDungeonMetaItem& Item : MetaItems)
	{
		Save->MetaItemIds.Add(Item.ItemId);
		Save->MetaItemCells.Add(Item.Cell);
		Save->MetaItemHealth.Add(Item.Health);
		Save->MetaItemActive.Add(Item.bActive);
	}
	const FString SlotName = FString::Printf(TEXT("DungeonMetaSlot_%d"), SlotIndex);
	UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
	UE_LOG(LogDungeonCombat, Log, TEXT("Meta companion saved to %s (level %d, HP %.0f)"), *SlotName, CoreLevel, CoreHealth);
}

void UDungeonMetaSubsystem::LoadMeta(const int32 SlotIndex)
{
	if (SlotIndex < 0 || SlotIndex >= UDungeonSaveSubsystem::MaxSlots)
	{
		return;
	}
	const FString SlotName = FString::Printf(TEXT("DungeonMetaSlot_%d"), SlotIndex);
	UDungeonMetaSaveGame* Save = Cast<UDungeonMetaSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (Save == nullptr)
	{
		UE_LOG(LogDungeonCombat, Warning, TEXT("No meta companion save in %s; progression starts at level 1"), *SlotName);
		return;
	}
	RefreshGridCache();
	CoreLevel = FMath::Clamp(Save->CoreLevel, 1, MaxCoreLevel);
	CoreXP = FMath::Max(0.0f, Save->CoreXP);
	CoreXPRequired = 100.0f + 60.0f * (CoreLevel - 1);
	MaxCoreHealth = 120.0f + 45.0f * (CoreLevel - 1);
	CoreHealth = FMath::Clamp(Save->CoreHealth, 1.0f, MaxCoreHealth);
	Reputation = FMath::Clamp(Save->Reputation, 0.0f, 100.0f);
	WorkerXP = FMath::Max(0.0f, Save->WorkerXP);
	WorkerLevel = FMath::Max(1, Save->WorkerLevel);
	TutorialStep = FMath::Clamp(Save->TutorialStep, 0, 12);
	bTutorialDone = Save->bTutorialDone;
	bTutorialActive = !bTutorialDone;
	CurrentStratum = FMath::Max(0, Save->CurrentStratum);
	RaidNumber = FMath::Max(0, Save->RaidNumber);
	bFirstRaidDone = Save->bFirstRaidDone;
	ExtraBuildIndex = FMath::Clamp(Save->ExtraBuildIndex, 0, ExtraCatalogCount - 1);
	PoweredRooms.Reset();
	for (const int32 Room : Save->PoweredRooms)
	{
		PoweredRooms.Add(Room);
	}
	for (TWeakObjectPtr<ADungeonCombatUnitActor>& OldActor : StoreDeviceActors)
	{
		if (OldActor.IsValid())
		{
			OldActor->Destroy();
		}
	}
	for (FDungeonMetaItem& OldItem : MetaItems)
	{
		if (OldItem.Actor.IsValid())
		{
			OldItem.Actor->Destroy();
		}
	}
	MetaItems.Reset();
	const int32 Count = FMath::Min(Save->MetaItemIds.Num(), Save->MetaItemCells.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FDungeonMetaItem& Item = MetaItems.AddDefaulted_GetRef();
		Item.ItemId = Save->MetaItemIds[Index];
		Item.Cell = Save->MetaItemCells[Index];
		Item.Name = ItemNameForId(Item.ItemId);
		Item.Health = Save->MetaItemHealth.IsValidIndex(Index) ? Save->MetaItemHealth[Index] : 40.0f;
		Item.MaxHealth = FMath::Max(40.0f, Item.Health);
		Item.bActive = Save->MetaItemActive.IsValidIndex(Index) ? Save->MetaItemActive[Index] : true;
		Item.RoomId = RoomId.IsValidIndex(Item.Cell) ? RoomId[Item.Cell] : 0;
		SpawnMetaItemActor(Item);
	}
	if (EventSubsystem.IsValid())
	{
		EventSubsystem->SetTutorialActive(bTutorialActive && !bTutorialDone);
	}
	UE_LOG(LogDungeonCombat, Log, TEXT("Meta companion loaded from %s (level %d, HP %.0f, powered rooms %d, meta items %d)"),
		*SlotName, CoreLevel, CoreHealth, PoweredRooms.Num(), MetaItems.Num());
}

TArray<FString> UDungeonMetaSubsystem::GetSaveSlotSummaries() const
{
	TArray<FString> Summaries;
	if (UGameInstance* GameInstance = GetWorld() != nullptr ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDungeonSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UDungeonSaveSubsystem>())
		{
			for (int32 Slot = 0; Slot < UDungeonSaveSubsystem::MaxSlots; ++Slot)
			{
				Summaries.Add(SaveSubsystem->GetSlotSummary(Slot));
			}
			return Summaries;
		}
	}
	Summaries.Add(TEXT("Empty"));
	Summaries.Add(TEXT("Empty"));
	Summaries.Add(TEXT("Empty"));
	return Summaries;
}

bool UDungeonMetaSubsystem::HasAnySave() const
{
	if (UGameInstance* GameInstance = GetWorld() != nullptr ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDungeonSaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UDungeonSaveSubsystem>())
		{
			for (int32 Slot = 0; Slot < UDungeonSaveSubsystem::MaxSlots; ++Slot)
			{
				if (SaveSubsystem->DoesSlotExist(Slot))
				{
					return true;
				}
			}
		}
	}
	return false;
}

float UDungeonMetaSubsystem::GetTransitionAlpha() const
{
	if (Phase != EDungeonMetaPhase::Transition)
	{
		return 0.0f;
	}
	return FMath::Clamp(1.0f - (TransitionTime / FMath::Max(0.1f, TransitionDuration)), 0.0f, 1.0f);
}

namespace DungeonMetaPrivate
{
	int32 ExtraCatalogItemId(const int32 Index)
	{
		static const int32 Ids[ExtraCatalogCount] = { 100, 101, 102, 103, 104, 105, 107, 108 };
		return Ids[FMath::Clamp(Index, 0, ExtraCatalogCount - 1)];
	}

	FString ExtraCatalogName(const int32 Index)
	{
		static const TCHAR* Names[ExtraCatalogCount] = {
			TEXT("Mimic"),
			TEXT("Crystal Barricade"),
			TEXT("Alarm Chime"),
			TEXT("Mending Node"),
			TEXT("Scrying Lens"),
			TEXT("Displacement Glyph"),
			TEXT("Mirage Veil"),
			TEXT("Decoy Core")
		};
		return Names[FMath::Clamp(Index, 0, ExtraCatalogCount - 1)];
	}

	int32 ExtraCatalogCost(const int32 Index)
	{
		static const int32 Costs[ExtraCatalogCount] = { 35, 20, 15, 30, 25, 30, 30, 45 };
		return Costs[FMath::Clamp(Index, 0, ExtraCatalogCount - 1)];
	}
}

float UDungeonMetaSubsystem::GetMana() const
{
	return bManaLocked ? ManaBeforeLock : CachedMana;
}

void UDungeonMetaSubsystem::AddMana(const float Amount)
{
	if (bManaLocked)
	{
		ManaBeforeLock = FMath::Clamp(ManaBeforeLock + Amount, 0.0f, CachedMaxMana);
		return;
	}
	CachedMana = FMath::Clamp(CachedMana + Amount, 0.0f, CachedMaxMana);
	WriteFloat(TEXT("Mana"), CachedMana);
}

bool UDungeonMetaSubsystem::SpendMana(const float Amount)
{
	const float Available = bManaLocked ? ManaBeforeLock : CachedMana;
	if (Amount > Available + 0.01f)
	{
		return false;
	}
	if (bManaLocked)
	{
		ManaBeforeLock = FMath::Max(0.0f, ManaBeforeLock - Amount);
	}
	else
	{
		CachedMana = FMath::Max(0.0f, CachedMana - Amount);
		WriteFloat(TEXT("Mana"), CachedMana);
	}
	return true;
}

int32 UDungeonMetaSubsystem::GetAliveInvaderCount() const
{
	int32 Count = 0;
	for (const FDungeonInvaderState& Invader : Invaders)
	{
		if (Invader.bAlive && !Invader.bRetreating)
		{
			++Count;
		}
	}
	return Count;
}

int32 UDungeonMetaSubsystem::GetRaidInvaderCount() const
{
	return RaidPhase == EDungeonRaidPhase::Active ? GetAliveInvaderCount() : 0;
}

int32 UDungeonMetaSubsystem::GetCorpseCount() const
{
	int32 Count = 0;
	for (const FDungeonCorpse& Corpse : Corpses)
	{
		if (!Corpse.bAbsorbed)
		{
			++Count;
		}
	}
	return Count;
}

FString UDungeonMetaSubsystem::GetExtraBuildName() const
{
	return FString::Printf(TEXT("%s (%d mana)"), *ExtraCatalogName(ExtraBuildIndex), ExtraCatalogCost(ExtraBuildIndex));
}

FString UDungeonMetaSubsystem::GetNextUnlockText() const
{
	if (CoreLevel < 4)
	{
		return FString::Printf(TEXT("Next unlock: Core Level 4 - deeper stratum (%d XP to go)"), FMath::Max(0, FMath::RoundToInt(CoreXPRequired - CoreXP)));
	}
	if (CoreLevel < 7)
	{
		return FString::Printf(TEXT("Next unlock: Core Level 7 - third stratum (%d XP to go)"), FMath::Max(0, FMath::RoundToInt(CoreXPRequired - CoreXP)));
	}
	if (CoreLevel < 10)
	{
		return FString::Printf(TEXT("Next unlock: Core Level 10 - final stratum (%d XP to go)"), FMath::Max(0, FMath::RoundToInt(CoreXPRequired - CoreXP)));
	}
	return TEXT("All core unlocks reached - the run is endless");
}

FVector UDungeonMetaSubsystem::GetEventWorldLocation() const
{
	return ActiveEvent.Cell >= 0 ? CellToWorld(ActiveEvent.Cell) : FVector::ZeroVector;
}

FString UDungeonMetaSubsystem::GetSummaryForLog() const
{
	return FString::Printf(TEXT("Lv %d HP %.0f/%.0f XP %.0f/%.0f Mana %.0f/%.0f Rep %.0f Raid %d %s Invaders %d Defenders %d"),
		CoreLevel, CoreHealth, MaxCoreHealth, CoreXP, CoreXPRequired, GetMana(), CachedMaxMana, Reputation,
		RaidNumber, RaidPhase == EDungeonRaidPhase::Active ? TEXT("ACTIVE") : (RaidPhase == EDungeonRaidPhase::Warning ? TEXT("WARNING") : TEXT("PEACE")),
		GetAliveInvaderCount(), GetDefenderCount());
}

void UDungeonMetaSubsystem::PlaySfx(const TCHAR* AssetPath, const float Volume, const float Pitch)
{
	if (GetWorld() == nullptr || AssetPath == nullptr)
	{
		return;
	}
	USoundWave* Wave = LoadObject<USoundWave>(nullptr, AssetPath);
	if (Wave == nullptr)
	{
		return;
	}
	float Scale = Volume;
	if (SettingsSubsystem.IsValid())
	{
		Scale *= FMath::Clamp(SettingsSubsystem->GetEffectsVolume(), 0.0f, 1.0f);
	}
	if (Scale <= 0.001f)
	{
		return;
	}
	UGameplayStatics::PlaySound2D(GetWorld(), Wave, Scale, FMath::Clamp(Pitch, 0.4f, 2.0f), 0.0f, nullptr, nullptr, true);
}

void UDungeonMetaSubsystem::PlayUiClick()
{
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Inventory/1.1"), 0.18f, 1.25f);
}

void UDungeonMetaSubsystem::StartMusic(const FString& AssetPath)
{
	if (UAudioComponent* Old = MusicComponent.Get())
	{
		Old->Stop();
		Old->DestroyComponent();
	}
	MusicComponent = nullptr;
	MusicAssetPath = AssetPath;
	if (AssetPath.IsEmpty() || GetWorld() == nullptr)
	{
		return;
	}
	USoundWave* Wave = LoadObject<USoundWave>(nullptr, *AssetPath);
	if (Wave == nullptr)
	{
		UE_LOG(LogDungeonCombat, Warning, TEXT("Music track not found: %s"), *AssetPath);
		return;
	}
	Wave->bLooping = true;
	if (UAudioComponent* Comp = UGameplayStatics::CreateSound2D(GetWorld(), Wave, 1.0f, 1.0f, 0.0f, nullptr, false, false))
	{
		Comp->bIsUISound = true;
		MusicComponent = Comp;
		Comp->Play();
		UE_LOG(LogDungeonCombat, Log, TEXT("Music started: %s"), *AssetPath);
	}
}

void UDungeonMetaSubsystem::UpdateMusic()
{
	FString Desired;
	if (Phase == EDungeonMetaPhase::StartScreen)
	{
		Desired = TEXT("/Game/Environments/CavesAndDungeons/WAV/WAV_The_Labyrinth_Loop_A.WAV_The_Labyrinth_Loop_A");
	}
	else if (Phase == EDungeonMetaPhase::Transition || Phase == EDungeonMetaPhase::Playing)
	{
		Desired = TEXT("/Game/Environments/CavesAndDungeons/WAV/WAV_Call_of_the_Depths_Loop_A.WAV_Call_of_the_Depths_Loop_A");
	}
	if (Desired != MusicAssetPath)
	{
		StartMusic(Desired);
	}
	if (UAudioComponent* Comp = MusicComponent.Get())
	{
		float Volume = MusicBaseVolume;
		if (SettingsSubsystem.IsValid())
		{
			Volume *= FMath::Clamp(SettingsSubsystem->GetMasterVolume(), 0.0f, 1.0f) * FMath::Clamp(SettingsSubsystem->GetMusicVolume(), 0.0f, 1.0f);
		}
		Comp->SetVolumeMultiplier(FMath::Max(0.0f, Volume));
	}
}

void UDungeonMetaSubsystem::UpdateStorePreview()
{
	int32 Selected = -1;
	if (IsGridValid())
	{
		GetIntOnObject(GridActor.Get(), TEXT("SelectedItem"), Selected);
	}
	const FString MeshPath = (IsGridValid() && Phase == EDungeonMetaPhase::Playing && Selected >= 0 && Selected <= 16) ? DeviceMeshPath(Selected) : FString();
	if (MeshPath.IsEmpty())
	{
		if (StorePreviewActor.IsValid())
		{
			StorePreviewActor->Destroy();
		}
		StorePreviewActor = nullptr;
		PreviewItemId = -1;
		if (bGhostHiddenByPreview && GhostComponent.IsValid())
		{
			GhostComponent->SetVisibility(true);
		}
		bGhostHiddenByPreview = false;
		return;
	}

	int32 CursorX = -1;
	int32 CursorY = -1;
	int32 CursorOk = 0;
	GetIntOnObject(GridActor.Get(), TEXT("CursorX"), CursorX);
	GetIntOnObject(GridActor.Get(), TEXT("CursorY"), CursorY);
	GetIntOnObject(GridActor.Get(), TEXT("CursorOk"), CursorOk);
	int32 Cell = (GridSide > 0 && CursorX >= 0 && CursorY >= 0 && CursorX < GridSide && CursorY < GridSide) ? (CursorY * GridSide + CursorX) : CoreCell;
	if (Cell < 0)
	{
		Cell = CoreCell;
	}
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath);
	if (Mesh == nullptr)
	{
		return;
	}
	const float PreviewScale = Selected == 16 ? 2.188f : 1.0f;
	if (!StorePreviewActor.IsValid() || PreviewItemId != Selected)
	{
		if (StorePreviewActor.IsValid())
		{
			StorePreviewActor->Destroy();
		}
		UWorld* World = GetWorld();
		if (World == nullptr)
		{
			return;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ADungeonCombatUnitActor* Preview = World->SpawnActor<ADungeonCombatUnitActor>(ADungeonCombatUnitActor::StaticClass(), CellToWorld(Cell), FRotator::ZeroRotator, Params);
		if (Preview == nullptr)
		{
			return;
		}
		Preview->ConfigureVisual(nullptr, nullptr, Mesh, PreviewScale, FLinearColor::White, FVector::ZeroVector);
		StorePreviewActor = Preview;
		PreviewItemId = Selected;
	}
	if (StorePreviewActor.IsValid())
	{
		const FVector Loc = CellToWorld(Cell) + FVector(0.0f, 0.0f, CursorOk != 0 ? 6.0f : 6.0f);
		StorePreviewActor->SetActorLocation(Loc);
		StorePreviewActor->SetActorRotation(FRotator::ZeroRotator);
		StorePreviewActor->SetActorHiddenInGame(false);
	}
	if (GhostComponent.IsValid())
	{
		GhostComponent->SetVisibility(false);
		bGhostHiddenByPreview = true;
	}
}

void UDungeonMetaSubsystem::UpdatePoweredRoomVisuals()
{
	if (!IsGridValid() || Phase != EDungeonMetaPhase::Playing)
	{
		for (TPair<int32, TWeakObjectPtr<ADungeonCombatUnitActor>>& Pair : PoweredRoomLights)
		{
			if (Pair.Value.IsValid())
			{
				Pair.Value->Destroy();
			}
		}
		PoweredRoomLights.Reset();
		return;
	}
	for (auto It = PoweredRoomLights.CreateIterator(); It; ++It)
	{
		if (!PoweredRooms.Contains(It.Key()) || !It.Value().IsValid() || It.Value()->IsActorBeingDestroyed())
		{
			if (It.Value().IsValid())
			{
				It.Value()->Destroy();
			}
			It.RemoveCurrent();
		}
	}
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	for (const int32 Room : PoweredRooms)
	{
		if (Room <= 0 || PoweredRoomLights.Contains(Room))
		{
			continue;
		}
		FVector Sum = FVector::ZeroVector;
		int32 Count = 0;
		for (int32 Cell = 0; Cell < RoomId.Num() && Cell < Cells.Num(); ++Cell)
		{
			if (RoomId[Cell] == Room && Cells[Cell] != 0)
			{
				Sum += CellToWorld(Cell);
				++Count;
			}
		}
		if (Count == 0)
		{
			continue;
		}
		FVector Center = Sum / static_cast<float>(Count);
		Center.Z += 70.0f;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ADungeonCombatUnitActor* LightActor = World->SpawnActor<ADungeonCombatUnitActor>(ADungeonCombatUnitActor::StaticClass(), Center, FRotator::ZeroRotator, Params);
		if (LightActor == nullptr)
		{
			continue;
		}
		LightActor->ConfigureLight(FLinearColor(0.12f, 0.8f, 1.0f, 1.0f), 1900.0f, FMath::Max(700.0f, CellSize * 3.4f));
		LightActor->SetActorLocation(Center);
		PoweredRoomLights.Add(Room, LightActor);
	}
}

void UDungeonMetaSubsystem::UpdateEventMarkerVisual()
{
	UWorld* World = GetWorld();
	if (World == nullptr || !IsGridValid() || Phase != EDungeonMetaPhase::Playing || !ActiveEvent.bActive || ActiveEvent.Cell < 0)
	{
		if (EventMarkerActor.IsValid())
		{
			EventMarkerActor->Destroy();
		}
		EventMarkerActor = nullptr;
		if (EventVfxActor.IsValid())
		{
			EventVfxActor->Destroy();
		}
		EventVfxActor = nullptr;
		EventVfxKey.Reset();
		return;
	}
	const FLinearColor Color = ActiveEvent.bPlaceEvent ? FLinearColor(1.0f, 0.68f, 0.2f, 1.0f) : FLinearColor(0.25f, 0.85f, 1.0f, 1.0f);
	const float Time = World->GetTimeSeconds();
	const FVector Loc = CellToWorld(ActiveEvent.Cell) + FVector(0.0f, 0.0f, 175.0f + FMath::Sin(Time * 3.0f) * 18.0f);
	if (!EventMarkerActor.IsValid())
	{
		UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ADungeonCombatUnitActor* Marker = World->SpawnActor<ADungeonCombatUnitActor>(ADungeonCombatUnitActor::StaticClass(), Loc, FRotator::ZeroRotator, Params);
		if (Marker == nullptr)
		{
			return;
		}
		Marker->ConfigureVisual(nullptr, nullptr, Sphere, 0.3f, Color, FVector::ZeroVector);
		Marker->SetMarkerVisible(true);
		Marker->SetMarkerColor(Color);
		EventMarkerActor = Marker;
	}
	if (EventMarkerActor.IsValid())
	{
		EventMarkerActor->SetActorLocation(Loc);
		EventMarkerActor->SetMarkerColor(Color);
	}
	UpdateEventVisual();
}

namespace DungeonMetaEventVisual
{
	struct FEventVisualSpec
	{
		const TCHAR* ParticlePath = nullptr;
		float Scale = 1.0f;
	};

	FEventVisualSpec ResolveEventVisual(const FString& Key)
	{
		if (Key.Contains(TEXT("Spore")) || Key.Contains(TEXT("Mushroom")) || Key.Contains(TEXT("Fungus")) || Key.Contains(TEXT("Infested")))
		{
			return { TEXT("/Game/Environments/SoulCave/Effects/Particles/Snow/P_Mist_Unlit_Still2.P_Mist_Unlit_Still2"), 0.9f };
		}
		if (Key.Contains(TEXT("Ghost")) || Key.Contains(TEXT("Restless")) || Key.Contains(TEXT("Whisper")) || Key.Contains(TEXT("Frost")) || Key.Contains(TEXT("Ice")))
		{
			return { TEXT("/Game/Environments/SoulCave/Effects/Particles/Snow/P_Mist_Lit_Still.P_Mist_Lit_Still"), 1.25f };
		}
		if (Key.Contains(TEXT("Water")) || Key.Contains(TEXT("Sunken")) || Key.Contains(TEXT("Drowned")) || Key.Contains(TEXT("Flood")) || Key.Contains(TEXT("Bridge")))
		{
			return { TEXT("/Game/Environments/SoulCave/EffectsMobile/Water/ParticleSystems/P_FallingWater.P_FallingWater"), 0.75f };
		}
		if (Key.Contains(TEXT("Gas")) || Key.Contains(TEXT("Toxic")) || Key.Contains(TEXT("Smoke")) || Key.Contains(TEXT("CaveIn")) || Key.Contains(TEXT("Tremor")))
		{
			return { TEXT("/Game/Environments/SoulCave/Effects/Particles/Snow/P_Mist_Lit_Still.P_Mist_Lit_Still"), 1.45f };
		}
		if (Key.Contains(TEXT("Fire")) || Key.Contains(TEXT("Ember")) || Key.Contains(TEXT("Forge")) || Key.Contains(TEXT("AncientDoor")))
		{
			return { TEXT("/Game/Environments/Cave_Camp/Fx/P_Fire.P_Fire"), 0.8f };
		}
		if (Key.Contains(TEXT("Collapsed")) || Key.Contains(TEXT("Tunnel")) || Key.Contains(TEXT("Ore")) || Key.Contains(TEXT("Crystal")))
		{
			return { TEXT("/Game/Environments/SoulCave/Effects/Particles/Dust/P_DustFlow.P_DustFlow"), 0.9f };
		}
		return {};
	}
}

void UDungeonMetaSubsystem::UpdateEventVisual()
{
	UWorld* World = GetWorld();
	if (World == nullptr || !ActiveEvent.bActive || ActiveEvent.Cell < 0)
	{
		return;
	}
	const DungeonMetaEventVisual::FEventVisualSpec Spec = DungeonMetaEventVisual::ResolveEventVisual(ActiveEvent.Key.ToString());
	if (Spec.ParticlePath == nullptr)
	{
		if (EventVfxActor.IsValid())
		{
			EventVfxActor->Destroy();
		}
		EventVfxActor = nullptr;
		EventVfxKey.Reset();
		return;
	}
	const FString Desired(Spec.ParticlePath);
	const FVector Loc = CellToWorld(ActiveEvent.Cell) + FVector(0.0f, 0.0f, 24.0f);
	if (EventVfxActor.IsValid() && EventVfxKey == Desired)
	{
		EventVfxActor->SetActorLocation(Loc);
		return;
	}
	if (EventVfxActor.IsValid())
	{
		EventVfxActor->Destroy();
	}
	EventVfxActor = nullptr;
	EventVfxKey = Desired;
	UParticleSystem* System = LoadObject<UParticleSystem>(nullptr, *Desired);
	if (System == nullptr)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEmitter* Emitter = World->SpawnActor<AEmitter>(AEmitter::StaticClass(), Loc, FRotator::ZeroRotator, Params);
	if (Emitter == nullptr)
	{
		return;
	}
	Emitter->bDestroyOnSystemFinish = false;
	Emitter->SetActorScale3D(FVector(Spec.Scale));
	if (UParticleSystemComponent* PSC = Emitter->GetParticleSystemComponent())
	{
		PSC->bAutoDestroy = false;
		PSC->SetTemplate(System);
		PSC->SetActive(true, true);
	}
	EventVfxActor = Emitter;
}

void UDungeonMetaSubsystem::SellOrRemoveFocusedItem()
{
	if (!bGridBound)
	{
		return;
	}
	if (RaidPhase != EDungeonRaidPhase::Peace)
	{
		ShowBanner(TEXT("Raid lock: items cannot be sold or removed during a raid"), 3.5f);
		return;
	}
	const int32 Focus = ReadInt(TEXT("FocusCell"), -1);
	int32 MetaIndex = -1;
	if (Focus >= 0)
	{
		MetaIndex = MetaItems.IndexOfByPredicate([Focus](const FDungeonMetaItem& Item) { return Item.Cell == Focus; });
	}
	if (MetaIndex < 0 && MetaItems.Num() > 0)
	{
		const FVector Anchor = CellToWorld(Focus >= 0 ? Focus : CoreCell);
		float BestDist = 3.0f * CellSize;
		for (int32 Index = 0; Index < MetaItems.Num(); ++Index)
		{
			const float Dist = Dist2D(CellToWorld(MetaItems[Index].Cell), Anchor);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				MetaIndex = Index;
			}
		}
	}
	if (MetaIndex >= 0 && MetaItems.IsValidIndex(MetaIndex))
	{
		const FDungeonMetaItem Item = MetaItems[MetaIndex];
		int32 Refund = 10;
		for (int32 Catalog = 0; Catalog < ExtraCatalogCount; ++Catalog)
		{
			if (ExtraCatalogItemId(Catalog) == Item.ItemId)
			{
				Refund = FMath::Max(5, ExtraCatalogCost(Catalog) / 2);
				break;
			}
		}
		if (Item.Actor.IsValid())
		{
			Item.Actor->Destroy();
		}
		MetaItems.RemoveAt(MetaIndex);
		AddMana(static_cast<float>(Refund));
		ShowBanner(FString::Printf(TEXT("Sold %s for +%d Mana"), *Item.Name, Refund), 3.5f);
		PushLog(FString::Printf(TEXT("Sold %s at cell %d for %d Mana"), *Item.Name, Item.Cell, Refund));
		PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Inventory/1.1"), 0.7f);
		return;
	}
	if (Focus >= 0 && Placed.IsValidIndex(Focus) && Placed[Focus] > 0)
	{
		const int32 ItemIndex = Placed[Focus] - 1;
		const TArray<float> Costs = ReadFloatArray(TEXT("ItemCosts"));
		const int32 Refund = Costs.IsValidIndex(ItemIndex) ? FMath::Max(5, FMath::RoundToInt(Costs[ItemIndex] * 0.5f)) : 10;
		CallGridOneIntVoid(TEXT("RemoveItemAt"), TEXT("Cell"), Focus);
		RefreshGridCache();
		AddMana(static_cast<float>(Refund));
		ShowBanner(FString::Printf(TEXT("Removed %s for +%d Mana"), *ItemNameForId(ItemIndex), Refund), 3.5f);
		PushLog(FString::Printf(TEXT("Removed %s at cell %d for %d Mana"), *ItemNameForId(ItemIndex), Focus, Refund));
		PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Inventory/1.1"), 0.7f);
		return;
	}
	ShowBanner(TEXT("No placed item near the focus cell to sell or remove"), 3.5f);
}

void UDungeonMetaSubsystem::MoveFocusedItem()
{
	if (!bGridBound)
	{
		return;
	}
	if (RaidPhase != EDungeonRaidPhase::Peace)
	{
		ShowBanner(TEXT("Raid lock: items cannot be moved during a raid"), 3.5f);
		return;
	}
	if (MetaItems.Num() == 0)
	{
		ShowBanner(TEXT("No catalog item to move yet"), 3.0f);
		return;
	}
	const int32 Focus = ReadInt(TEXT("FocusCell"), -1);
	const FVector Anchor = CellToWorld(Focus >= 0 ? Focus : CoreCell);
	int32 MetaIndex = -1;
	float BestDist = 3.0f * CellSize;
	for (int32 Index = 0; Index < MetaItems.Num(); ++Index)
	{
		const float Dist = Dist2D(CellToWorld(MetaItems[Index].Cell), Anchor);
		if (Dist < BestDist)
		{
			BestDist = Dist;
			MetaIndex = Index;
		}
	}
	if (MetaIndex < 0)
	{
		ShowBanner(TEXT("Select a catalog item cell to move it"), 3.0f);
		return;
	}
	FDungeonMetaItem& Item = MetaItems[MetaIndex];
	auto IsFree = [this, &Item](const int32 Cell)
	{
		if (Cell < 0 || Cell == Item.Cell || Cell == CoreCell || !Cells.IsValidIndex(Cell) || Cells[Cell] == 0 || !RoomId.IsValidIndex(Cell) || RoomId[Cell] <= 0)
		{
			return false;
		}
		if (Placed.IsValidIndex(Cell) && Placed[Cell] != 0)
		{
			return false;
		}
		if (MonsterCell.Contains(Cell))
		{
			return false;
		}
		for (const FDungeonMetaItem& Other : MetaItems)
		{
			if (Other.Cell == Cell)
			{
				return false;
			}
		}
		return true;
	};
	int32 TargetCell = IsFree(Focus) ? Focus : -1;
	if (TargetCell < 0)
	{
		float BestFree = TNumericLimits<float>::Max();
		const FVector ItemLoc = CellToWorld(Item.Cell);
		for (int32 Probe = 0; Probe < Cells.Num(); ++Probe)
		{
			if (!IsFree(Probe))
			{
				continue;
			}
			const float Dist = Dist2D(CellToWorld(Probe), ItemLoc);
			if (Dist < BestFree)
			{
				BestFree = Dist;
				TargetCell = Probe;
			}
		}
	}
	if (TargetCell < 0)
	{
		ShowBanner(TEXT("No free room cell to move that item to"), 3.0f);
		return;
	}
	const int32 OldCell = Item.Cell;
	Item.Cell = TargetCell;
	Item.RoomId = RoomId[TargetCell];
	if (Item.Actor.IsValid())
	{
		Item.Actor->SetActorLocation(CellToWorld(TargetCell));
	}
	ShowBanner(FString::Printf(TEXT("Moved %s to cell %d"), *Item.Name, TargetCell), 3.0f);
	PushLog(FString::Printf(TEXT("Moved %s from cell %d to cell %d"), *Item.Name, OldCell, TargetCell));
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Inventory/1.1"), 0.6f);
}

void UDungeonMetaSubsystem::TickSpecialPowers(const float DeltaTime)
{
	if (!bGridBound || RaidPhase != EDungeonRaidPhase::Active)
	{
		return;
	}
	static const TCHAR* PowerNames[6] = { TEXT("War Cry"), TEXT("Cheap Shot"), TEXT("Life Drain"), TEXT("Pounce"), TEXT("Hex"), TEXT("Fey Blink") };
	const float AttackRange = FMath::Max(125.0f, CellSize * 0.58f);
	for (FDungeonDefenderState& Defender : DefenderStates)
	{
		if (Defender.bDead)
		{
			continue;
		}
		Defender.SpecialCooldown = FMath::Max(0.0f, Defender.SpecialCooldown - DeltaTime);
		if (Defender.SpecialCooldown > 0.0f || Defender.State != EDungeonDefenderState::Chase || Defender.bFallingBack)
		{
			continue;
		}
		FDungeonInvaderState* Target = Invaders.FindByPredicate([&Defender](const FDungeonInvaderState& Candidate) { return Candidate.Id == Defender.TargetInvaderId; });
		if (Target == nullptr || !Target->bAlive || Target->bRetreating)
		{
			continue;
		}
		const float Dist = Dist2D(Defender.Location, Target->Location);
		if (Dist > FMath::Max(210.0f, CellSize * 0.9f))
		{
			continue;
		}
		const int32 Family = FMath::Clamp(Defender.Family, 0, 5);
		const FVector Loc = Defender.Location;
		const float PowerDamage = 10.0f + Defender.Tier * 5.0f;
		float Cooldown = 8.0f;
		switch (Family)
		{
		case 0:
			for (FDungeonInvaderState& Invader : Invaders)
			{
				if (Invader.bAlive && !Invader.bRetreating && Dist2D(Invader.Location, Loc) <= 2.5f * CellSize)
				{
					Invader.StunTime = FMath::Max(Invader.StunTime, 0.7f);
					DamageInvader(Invader, PowerDamage, Loc);
				}
			}
			PushFloating(Loc + FVector(0.0f, 0.0f, 230.0f), TEXT("War Cry!"), FLinearColor(1.0f, 0.7f, 0.2f));
			Cooldown = 9.0f;
			break;
		case 1:
			DamageInvader(*Target, PowerDamage * 1.6f, Loc);
			if (Target->bAlive)
			{
				Target->SlowTime = FMath::Max(Target->SlowTime, 2.5f);
				Target->SlowFactor = 0.65f;
			}
			PushFloating(Target->Location + FVector(0.0f, 0.0f, 190.0f), TEXT("Cheap Shot!"), FLinearColor(1.0f, 0.85f, 0.3f));
			Cooldown = 7.5f;
			break;
		case 2:
			DamageInvader(*Target, PowerDamage * 1.2f, Loc);
			Defender.Health = FMath::Min(Defender.MaxHealth, Defender.Health + PowerDamage * 0.6f);
			PushFloating(Loc + FVector(0.0f, 0.0f, 230.0f), TEXT("Life Drain"), FLinearColor(0.35f, 1.0f, 0.5f));
			Cooldown = 8.0f;
			break;
		case 3:
			{
				FVector Dir = Loc - Target->Location;
				Dir.Z = 0.0f;
				if (Dir.Normalize())
				{
					Defender.Location = Target->Location + Dir * (CellSize * 0.45f);
				}
				DamageInvader(*Target, PowerDamage * 1.4f, Defender.Location);
				PushFloating(Loc + FVector(0.0f, 0.0f, 230.0f), TEXT("Pounce!"), FLinearColor(1.0f, 0.55f, 0.25f));
				Cooldown = 8.0f;
			}
			break;
		case 4:
			Target->StunTime = FMath::Max(Target->StunTime, 1.2f);
			DamageInvader(*Target, PowerDamage, Loc);
			PushFloating(Target->Location + FVector(0.0f, 0.0f, 190.0f), TEXT("Hex!"), FLinearColor(0.75f, 0.35f, 1.0f));
			Cooldown = 10.0f;
			break;
		default:
			{
				FVector Dir = Loc - Target->Location;
				Dir.Z = 0.0f;
				if (Dir.Normalize())
				{
					Defender.Location = Target->Location + Dir * (CellSize * 0.5f);
				}
				DamageInvader(*Target, PowerDamage * 1.3f, Defender.Location);
				PushFloating(Loc + FVector(0.0f, 0.0f, 230.0f), TEXT("Fey Blink!"), FLinearColor(0.7f, 0.45f, 1.0f));
				Cooldown = 8.5f;
			}
			break;
		}
		Defender.SpecialCooldown = Cooldown;
		Defender.LungeTime = FMath::Max(Defender.LungeTime, 0.2f);
		const FString PowerName = PowerNames[Family];
		ShowBanner(FString::Printf(TEXT("%s uses %s!"), *Defender.Name, *PowerName), 3.0f);
		PushLog(FString::Printf(TEXT("%s uses %s"), *Defender.Name, *PowerName));
		SetWillText(FString::Printf(TEXT("Will: %s's %s turns the fight."), *Defender.Name, *PowerName));
		PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Spell/8__1_.8__1_"), 0.55f);
		break;
	}

	for (FDungeonInvaderState& Invader : Invaders)
	{
		if (!Invader.bAlive || Invader.bRetreating)
		{
			continue;
		}
		Invader.SpecialCooldown = FMath::Max(0.0f, Invader.SpecialCooldown - DeltaTime);
		if (!Invader.bParagon || Invader.SpecialCooldown > 0.0f || Invader.StunTime > 0.0f)
		{
			continue;
		}
		bool bNearTarget = false;
		if (Invader.AttackTargetKind == 0)
		{
			bNearTarget = Dist2D(Invader.Location, CellToWorld(CoreCell)) <= AttackRange * 1.3f;
		}
		else if (Invader.AttackTargetKind == 2 && DefenderStates.IsValidIndex(Invader.TargetCell))
		{
			bNearTarget = Dist2D(Invader.Location, DefenderStates[Invader.TargetCell].Location) <= AttackRange * 1.3f;
		}
		if (!bNearTarget)
		{
			continue;
		}
		Invader.SpecialCooldown = 7.0f;
		for (FDungeonDefenderState& Defender : DefenderStates)
		{
			if (!Defender.bDead && Dist2D(Defender.Location, Invader.Location) <= 2.6f * CellSize)
			{
				DamageDefender(Defender, Invader.Damage * 1.4f + 6.0f);
			}
		}
		if (Invader.AttackTargetKind == 0)
		{
			DamageCore(Invader.Damage * 0.8f, Invader.Location);
		}
		else if (DefenderStates.IsValidIndex(Invader.TargetCell) && !DefenderStates[Invader.TargetCell].bDead)
		{
			DamageDefender(DefenderStates[Invader.TargetCell], Invader.Damage * 0.6f);
		}
		PushFloating(Invader.Location + FVector(0.0f, 0.0f, 220.0f), TEXT("Doom Slam!"), FLinearColor(0.85f, 0.25f, 1.0f));
		ShowBanner(TEXT("Paragon Cleric unleashes a Doom Slam!"), 3.0f);
		PushLog(FString::Printf(TEXT("%s uses Doom Slam"), *Invader.Name));
		PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Dark/1__1_.1__1_"), 0.8f);
		break;
	}
}

void UDungeonMetaSubsystem::AddCoreXP(const float Amount)
{
	if (Amount <= 0.0f || CoreLevel >= MaxCoreLevel)
	{
		return;
	}
	CoreXP += Amount;
	TArray<int32> UnlockedNow;
	while (CoreXP >= CoreXPRequired && CoreLevel < MaxCoreLevel)
	{
		CoreXP -= CoreXPRequired;
		++CoreLevel;
		CoreXPRequired = 100.0f + 60.0f * (CoreLevel - 1);
		const float NewMax = 120.0f + 45.0f * (CoreLevel - 1);
		const float Heal = NewMax - MaxCoreHealth;
		MaxCoreHealth = NewMax;
		CoreHealth = FMath::Min(MaxCoreHealth, CoreHealth + FMath::Max(25.0f, Heal));
		UnlockedNow.Add(CoreLevel);
	}
	if (CoreLevel >= MaxCoreLevel)
	{
		CoreXP = FMath::Min(CoreXP, CoreXPRequired);
	}
	for (const int32 Level : UnlockedNow)
	{
		PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Enchantment/1__1_.1__1_"), 0.85f);
		if (Level == 4)
		{
			ShowBanner(TEXT("Core Level 4: deeper stratum unlocked - place a Stair and descend"), 6.0f);
			PushLog(TEXT("Core reached level 4. The second stratum is now open."));
		}
		else if (Level == 7)
		{
			ShowBanner(TEXT("Core Level 7: third stratum unlocked"), 6.0f);
			PushLog(TEXT("Core reached level 7. The third stratum is now open."));
		}
		else if (Level == 10)
		{
			ShowBanner(TEXT("Core Level 10: final stratum unlocked"), 6.0f);
			PushLog(TEXT("Core reached level 10. The final stratum is now open."));
		}
		else
		{
			ShowBanner(FString::Printf(TEXT("Core reached level %d! Max health and raid power increased."), Level), 5.0f);
			PushLog(FString::Printf(TEXT("Core leveled up to %d."), Level));
		}
	}
}

void UDungeonMetaSubsystem::AdvanceTutorial()
{
	if (bTutorialDone)
	{
		return;
	}
	++TutorialStep;
	if (TutorialStep >= 13)
	{
		TutorialStep = 12;
		bTutorialDone = true;
		bTutorialActive = false;
		if (EventSubsystem.IsValid())
		{
			EventSubsystem->SetTutorialActive(false);
		}
		ShowBanner(TEXT("Tutorial complete - Will steps back and the dungeon is yours"), 5.0f);
		PushLog(TEXT("Tutorial complete. Random events are now live between raids."));
		SetWillText(TEXT("Will: You know the shape of it now. Build, defend, absorb, and grow."));
	}
}

void UDungeonMetaSubsystem::AbsorbNearestCorpse()
{
	int32 Best = -1;
	float BestDist = TNumericLimits<float>::Max();
	const FVector CoreLoc = CellToWorld(CoreCell);
	for (int32 Index = 0; Index < Corpses.Num(); ++Index)
	{
		if (Corpses[Index].bAbsorbed)
		{
			continue;
		}
		const float Dist = Dist2D(Corpses[Index].Location, CoreLoc);
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = Index;
		}
	}
	if (Best < 0)
	{
		ShowBanner(TEXT("No dead invaders to absorb"));
		return;
	}
	FDungeonCorpse& Corpse = Corpses[Best];
	Corpse.bAbsorbed = true;
	AddMana(Corpse.ManaValue);
	AddCoreXP(Corpse.XpValue * 0.5f);
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Healing/7__1_.7__1_"), 0.8f);
	PushFloating(Corpse.Location + FVector(0.0f, 0.0f, 160.0f), FString::Printf(TEXT("+%.0f Mana"), Corpse.ManaValue), FLinearColor(0.25f, 0.8f, 1.0f));
	ShowBanner(FString::Printf(TEXT("Absorbed %s: +%.0f Mana"), *Corpse.Name, Corpse.ManaValue), 3.5f);
	PushLog(FString::Printf(TEXT("Absorbed %s for +%.0f Mana and a little core XP"), *Corpse.Name, Corpse.ManaValue));
	SetWillText(TEXT("Will: Their strength is yours now. Spend it before the next raid finds you."));
	if (bTutorialActive && TutorialStep <= 6)
	{
		TutorialStep = 7;
	}
}

void UDungeonMetaSubsystem::DebugAddMana(const int32 Amount)
{
	AddMana(static_cast<float>(Amount));
	RefreshGridCache();
	ShowBanner(FString::Printf(TEXT("Mana %+d (now %.0f)"), Amount, GetMana()));
}

void UDungeonMetaSubsystem::DebugLevelUp()
{
	if (CoreLevel >= MaxCoreLevel)
	{
		ShowBanner(TEXT("Core is already level 10"));
		return;
	}
	AddCoreXP(CoreXPRequired - CoreXP + 1.0f);
	ShowBanner(FString::Printf(TEXT("Debug: Core level %d"), CoreLevel));
}

void UDungeonMetaSubsystem::DebugStartRaidNow()
{
	if (Phase != EDungeonMetaPhase::Playing || bGameOver)
	{
		return;
	}
	if (RaidPhase == EDungeonRaidPhase::Peace)
	{
		RaidCountdown = 0.05f;
		ShowBanner(TEXT("Raid warning incoming..."), 3.0f);
		AdvanceTutorial();
	}
}

void UDungeonMetaSubsystem::DebugKillInvaders()
{
	for (FDungeonInvaderState& Invader : Invaders)
	{
		if (Invader.bAlive && !Invader.bRetreating)
		{
			DamageInvader(Invader, 99999.0f, CellToWorld(CoreCell));
		}
	}
	ShowBanner(TEXT("Debug: all invaders defeated"));
}

void UDungeonMetaSubsystem::DebugSpawnInvader()
{
	if (!bGridBound || Phase != EDungeonMetaPhase::Playing)
	{
		return;
	}
	if (RaidPhase == EDungeonRaidPhase::Peace)
	{
		RaidPhase = EDungeonRaidPhase::Active;
		RaidNumber = FMath::Max(1, RaidNumber);
		RaidTotalCount = FMath::Max(1, RaidTotalCount);
		RaidTimeLeft = 60.0f;
		if (EventSubsystem.IsValid())
		{
			EventSubsystem->SetCoreDefenseActive(true);
			if (EventSubsystem->GetWorld() != nullptr)
			{
				// no-op: the event subsystem exposes its gate through SetCoreDefenseActive
			}
		}
		if (TimeSubsystem.IsValid())
		{
			TimeSubsystem->SetFastForwarding(false);
		}
	}
	SpawnInvader(false, PickInvaderStartCell());
	ShowBanner(TEXT("Debug: test invader spawned"));
	PushLog(TEXT("Debug invader spawned at an open entrance cell"));
}

void UDungeonMetaSubsystem::DebugAddDefender()
{
	if (!bGridBound)
	{
		return;
	}
	const bool bCalled = CallGridOneIntVoid(TEXT("SpawnMonster"), TEXT("Tier"), 1);
	if (!bCalled)
	{
		AddMana(60.0f);
		CallGridOneIntVoid(TEXT("BuyMonster"), TEXT("Tier"), 1);
	}
	RefreshGridCache();
	RefreshDefenderList();
	ShowBanner(TEXT("Debug: Minion defender added"));
	PushLog(TEXT("Debug Minion defender added to the grid"));
}

void UDungeonMetaSubsystem::DebugForceEvent(const bool bPlace)
{
	if (bTutorialActive && !bTutorialDone)
	{
		ShowEventBanner(TEXT("Events are blocked during the tutorial - skip it first"), 4.0f);
		PushLog(TEXT("Event force blocked: tutorial active"));
		return;
	}
	if (RaidPhase != EDungeonRaidPhase::Peace)
	{
		ShowEventBanner(TEXT("Events are blocked during a raid"), 4.0f);
		PushLog(TEXT("Event force blocked: raid active"));
		return;
	}
	FireRandomEvent(bPlace);
}

void UDungeonMetaSubsystem::DebugAdvanceTutorial()
{
	AdvanceTutorial();
}

void UDungeonMetaSubsystem::ToggleRoomPower()
{
	TArray<int32> Distinct;
	for (const int32 Room : RoomId)
	{
		if (Room > 0 && !Distinct.Contains(Room))
		{
			Distinct.Add(Room);
		}
	}
	if (Distinct.Num() == 0)
	{
		ShowBanner(TEXT("No rooms to power yet"));
		return;
	}
	int32 CoreRoom = RoomId.IsValidIndex(CoreCell) ? RoomId[CoreCell] : Distinct[0];
	if (CoreRoom <= 0)
	{
		CoreRoom = Distinct[0];
	}
	if (PoweredRooms.Num() == 0)
	{
		PoweredRooms.Add(CoreRoom);
		ShowBanner(FString::Printf(TEXT("Room %d powered - ley lines glow"), CoreRoom), 4.0f);
	}
	else
	{
		bool bAdded = false;
		for (const int32 Room : Distinct)
		{
			if (!PoweredRooms.Contains(Room))
			{
				PoweredRooms.Add(Room);
				bAdded = true;
				ShowBanner(FString::Printf(TEXT("Room %d powered - ley lines glow"), Room), 4.0f);
				break;
			}
		}
		if (!bAdded)
		{
			PoweredRooms.Reset();
			ShowBanner(TEXT("All powered rooms switched off"), 4.0f);
		}
	}
	CoreLightFlashValue = 0.8f;
	PushLog(FString::Printf(TEXT("Powered rooms: %d"), PoweredRooms.Num()));
	if (bTutorialActive && TutorialStep <= 7)
	{
		TutorialStep = 8;
	}
}

void UDungeonMetaSubsystem::ToggleStratum()
{
	bool bHasStair = false;
	for (const int32 Value : Placed)
	{
		if (Value == 17)
		{
			bHasStair = true;
			break;
		}
	}
	if (!bHasStair)
	{
		ShowBanner(TEXT("Place a Stair before trying to descend"), 4.0f);
		return;
	}
	const int32 Unlocked = GetUnlockedStratumCount();
	if (CurrentStratum + 1 >= Unlocked)
	{
		ShowBanner(FString::Printf(TEXT("Core Level %d unlocks the next stratum"), CoreLevel < 4 ? 4 : (CoreLevel < 7 ? 7 : 10)), 4.5f);
		return;
	}
	++CurrentStratum;
	WriteBool(TEXT("bDungeonBuilt"), false);
	CallGridNoArg(TEXT("ClearDungeonVisuals"));
	const bool bInit = CallGridNoArg(TEXT("InitGrid"));
	if (!bInit)
	{
		--CurrentStratum;
		ShowBanner(TEXT("The stair is sealed - the next stratum could not be reached"), 4.0f);
		return;
	}
	CallGridOneIntVoid(TEXT("ApplyTheme"), TEXT("Index"), FMath::Clamp(SelectedTheme + CurrentStratum, 0, 3));
	ClearTransientCombat();
	MetaItems.Reset();
	PoweredRooms.Reset();
	bGridBound = false;
	bPendingLoadAfterBind = false;
	Phase = EDungeonMetaPhase::Transition;
	TransitionTime = 0.0f;
	TransitionDuration = 1.6f;
	TransitionCoreFlash = 1.0f;
	ShowBanner(FString::Printf(TEXT("Descended to stratum %d - a fresh level awaits"), CurrentStratum + 1), 5.0f);
	PushLog(FString::Printf(TEXT("Descended via Stair to stratum %d"), CurrentStratum + 1));
	SetWillText(TEXT("Will: Deeper rock, older things. Dig carefully."));
}

void UDungeonMetaSubsystem::HandleAction(const FName ActionId)
{
	const FString Action = ActionId.ToString();
	if (Action == TEXT("start_new"))
	{
		bNewGameCardOpen = true;
		bLoadPanelOpen = false;
		bOptionsOpen = false;
		return;
	}
	if (Action == TEXT("start_load"))
	{
		bLoadPanelOpen = true;
		bNewGameCardOpen = false;
		bOptionsOpen = false;
		return;
	}
	if (Action == TEXT("start_options"))
	{
		bOptionsOpen = true;
		bLoadPanelOpen = false;
		bNewGameCardOpen = false;
		return;
	}
	if (Action == TEXT("start_continue"))
	{
		for (int32 Slot = UDungeonSaveSubsystem::MaxSlots - 1; Slot >= 0; --Slot)
		{
			if (UGameInstance* GameInstance = GetWorld() != nullptr ? GetWorld()->GetGameInstance() : nullptr)
			{
				UDungeonSaveSubsystem* Saves = GameInstance->GetSubsystem<UDungeonSaveSubsystem>();
				if (Saves != nullptr && Saves->DoesSlotExist(Slot))
				{
					StartLoadedSlot(Slot);
					return;
				}
			}
		}
		ShowBanner(TEXT("No saved dungeon yet - start a New Game"));
		return;
	}
	if (Action == TEXT("panel_back") || Action == TEXT("card_back"))
	{
		bNewGameCardOpen = false;
		bLoadPanelOpen = false;
		bOptionsOpen = false;
		return;
	}
	if (Action == TEXT("card_start"))
	{
		StartNewGame(SelectedTheme, SelectedFamily, SelectedRandomness, SelectedDifficulty, SelectedMapSize, -1);
		return;
	}
	if (Action == TEXT("card_theme_prev")) { SelectedTheme = (SelectedTheme + 3) % 4; return; }
	if (Action == TEXT("card_theme_next")) { SelectedTheme = (SelectedTheme + 1) % 4; return; }
	if (Action == TEXT("card_family_prev")) { SelectedFamily = (SelectedFamily + 5) % 6; return; }
	if (Action == TEXT("card_family_next")) { SelectedFamily = (SelectedFamily + 1) % 6; return; }
	if (Action == TEXT("card_random_prev")) { SelectedRandomness = (SelectedRandomness + 2) % 3; return; }
	if (Action == TEXT("card_random_next")) { SelectedRandomness = (SelectedRandomness + 1) % 3; return; }
	if (Action == TEXT("card_difficulty_prev")) { SelectedDifficulty = (SelectedDifficulty + 2) % 3; return; }
	if (Action == TEXT("card_difficulty_next")) { SelectedDifficulty = (SelectedDifficulty + 1) % 3; return; }
	if (Action == TEXT("card_map_prev")) { SelectedMapSize = (SelectedMapSize + 2) % 3; return; }
	if (Action == TEXT("card_map_next")) { SelectedMapSize = (SelectedMapSize + 1) % 3; return; }
	if (Action == TEXT("card_corecolor_prev")) { SelectedCoreColor = (SelectedCoreColor + 3) % 4; return; }
	if (Action == TEXT("card_corecolor_next")) { SelectedCoreColor = (SelectedCoreColor + 1) % 4; return; }
	if (Action.StartsWith(TEXT("load_slot_")))
	{
		const int32 Slot = FCString::Atoi(*Action.RightChop(10));
		StartLoadedSlot(Slot);
		return;
	}
	if (Action == TEXT("options_master_down") || Action == TEXT("options_master_up"))
	{
		if (SettingsSubsystem.IsValid())
		{
			const float Delta = Action.EndsWith(TEXT("_up")) ? 0.1f : -0.1f;
			SettingsSubsystem->SetMasterVolume(FMath::Clamp(SettingsSubsystem->GetMasterVolume() + Delta, 0.0f, 1.0f));
		}
		return;
	}
	if (Action == TEXT("options_music_down") || Action == TEXT("options_music_up"))
	{
		if (SettingsSubsystem.IsValid())
		{
			const float Delta = Action.EndsWith(TEXT("_up")) ? 0.1f : -0.1f;
			SettingsSubsystem->SetMusicVolume(FMath::Clamp(SettingsSubsystem->GetMusicVolume() + Delta, 0.0f, 1.0f));
		}
		return;
	}
	if (Action == TEXT("options_effects_down") || Action == TEXT("options_effects_up"))
	{
		if (SettingsSubsystem.IsValid())
		{
			const float Delta = Action.EndsWith(TEXT("_up")) ? 0.1f : -0.1f;
			SettingsSubsystem->SetEffectsVolume(FMath::Clamp(SettingsSubsystem->GetEffectsVolume() + Delta, 0.0f, 1.0f));
		}
		return;
	}
	if (Action == TEXT("raid_now"))
	{
		DebugStartRaidNow();
		return;
	}
	if (Action == TEXT("absorb"))
	{
		AbsorbNearestCorpse();
		return;
	}
	if (Action == TEXT("toggle_power"))
	{
		ToggleRoomPower();
		return;
	}
	if (Action == TEXT("stair"))
	{
		ToggleStratum();
		return;
	}
	if (Action == TEXT("sell_item"))
	{
		SellOrRemoveFocusedItem();
		return;
	}
	if (Action == TEXT("move_item"))
	{
		MoveFocusedItem();
		return;
	}
	if (Action == TEXT("extra_next"))
	{
		ExtraBuildIndex = (ExtraBuildIndex + 1) % ExtraCatalogCount;
		ShowBanner(FString::Printf(TEXT("Selected build item: %s"), *ExtraCatalogName(ExtraBuildIndex)), 3.0f);
		return;
	}
	if (Action == TEXT("extra_place"))
	{
		const int32 Cost = ExtraCatalogCost(ExtraBuildIndex);
		if (!SpendMana(static_cast<float>(Cost)))
		{
			ShowBanner(FString::Printf(TEXT("Need %d Mana to place %s"), Cost, *ExtraCatalogName(ExtraBuildIndex)), 3.5f);
			return;
		}
		auto IsCellFree = [this](const int32 Cell, const int32 IgnoreA = -1, const int32 IgnoreB = -1)
		{
			if (Cell < 0 || !Cells.IsValidIndex(Cell) || Cells[Cell] == 0 || !RoomId.IsValidIndex(Cell) || RoomId[Cell] <= 0)
			{
				return false;
			}
			if (Cell == CoreCell || (Placed.IsValidIndex(Cell) && Placed[Cell] != 0))
			{
				return false;
			}
			if (MonsterCell.Contains(Cell))
			{
				return false;
			}
			for (const FDungeonMetaItem& Existing : MetaItems)
			{
				if (Existing.Cell == Cell && Cell != IgnoreA && Cell != IgnoreB)
				{
					return false;
				}
			}
			return true;
		};
		const int32 Focus = ReadInt(TEXT("FocusCell"), -1);
		int32 Cell = IsCellFree(Focus) ? Focus : -1;
		if (Cell < 0)
		{
			float BestDist = TNumericLimits<float>::Max();
			const FVector Anchor = CellToWorld(Focus >= 0 ? Focus : CoreCell);
			for (int32 Probe = 0; Probe < Cells.Num(); ++Probe)
			{
				if (!IsCellFree(Probe))
				{
					continue;
				}
				const float Dist = Dist2D(CellToWorld(Probe), Anchor);
				if (Dist < BestDist)
				{
					BestDist = Dist;
					Cell = Probe;
				}
			}
		}
		if (Cell < 0)
		{
			AddMana(static_cast<float>(Cost));
			ShowBanner(TEXT("No free room cell to build on - dig a room first"), 4.0f);
			return;
		}
		const int32 ItemId = ExtraCatalogItemId(ExtraBuildIndex);
		FDungeonMetaItem& NewItem = MetaItems.AddDefaulted_GetRef();
		NewItem.ItemId = ItemId;
		NewItem.Cell = Cell;
		NewItem.RoomId = RoomId[Cell];
		NewItem.Name = ItemNameForId(ItemId);
		NewItem.Health = 45.0f;
		NewItem.MaxHealth = 45.0f;
		NewItem.bActive = true;
		SpawnMetaItemActor(NewItem);
		if (ExtraBuildIndex == 5)
		{
			int32 ExitCell = -1;
			float BestDist = TNumericLimits<float>::Max();
			const FVector Anchor = CellToWorld(Cell);
			for (int32 Probe = 0; Probe < Cells.Num(); ++Probe)
			{
				if (!IsCellFree(Probe, Cell))
				{
					continue;
				}
				const float Dist = Dist2D(CellToWorld(Probe), Anchor);
				if (Dist > 1.0f && Dist < BestDist)
				{
					BestDist = Dist;
					ExitCell = Probe;
				}
			}
			if (ExitCell >= 0)
			{
				FDungeonMetaItem& ExitItem = MetaItems.AddDefaulted_GetRef();
				ExitItem.ItemId = 106;
				ExitItem.Cell = ExitCell;
				ExitItem.RoomId = RoomId[ExitCell];
				ExitItem.Name = ItemNameForId(106);
				ExitItem.Health = 45.0f;
				ExitItem.MaxHealth = 45.0f;
				SpawnMetaItemActor(ExitItem);
			}
		}
		ShowBanner(FString::Printf(TEXT("Placed %s (-%d Mana)"), *ItemNameForId(ItemId), Cost), 4.0f);
		PushLog(FString::Printf(TEXT("Built %s on cell %d for %d Mana"), *ItemNameForId(ItemId), Cell, Cost));
		PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Inventory/1.1"), 0.7f);
		if (bTutorialActive && TutorialStep <= 1)
		{
			TutorialStep = 2;
		}
		return;
	}
	if (Action == TEXT("inspect"))
	{
		InspectText = FString::Printf(TEXT("DUNGEON INSPECT SHEET\n\nCore Level %d  |  HP %.0f / %.0f  |  XP %.0f / %.0f\nMana %.0f / %.0f  (+%.1f/s)  |  Reputation %.0f\nRaid %d  |  Invaders %d  |  Defenders %d  |  Powered rooms %d\nStratum %d of %d\n\nDefenders:\n"),
			CoreLevel, CoreHealth, MaxCoreHealth, CoreXP, CoreXPRequired, GetMana(), CachedMaxMana, CachedManaRegen, Reputation,
			RaidNumber, GetAliveInvaderCount(), GetDefenderCount(), PoweredRooms.Num(), CurrentStratum + 1, GetUnlockedStratumCount());
		if (DefenderStates.Num() == 0)
		{
			InspectText += TEXT("  (none yet - buy a Minion from the Monster Generator)\n");
		}
		for (const FDungeonDefenderState& Defender : DefenderStates)
		{
			InspectText += FString::Printf(TEXT("  %s  Lv/Tier %d  HP %.0f / %.0f  DMG %.0f  %s\n"), *Defender.Name, Defender.Tier, Defender.Health, Defender.MaxHealth, Defender.Damage,
				Defender.State == EDungeonDefenderState::Chase ? TEXT("chasing") : (Defender.State == EDungeonDefenderState::Guard ? TEXT("guarding") : TEXT("returning")));
		}
		InspectText += TEXT("\nInvaders:\n");
		if (Invaders.Num() == 0)
		{
			InspectText += TEXT("  (no active invaders)\n");
		}
		for (const FDungeonInvaderState& Invader : Invaders)
		{
			InspectText += FString::Printf(TEXT("  %s  HP %.0f / %.0f  DMG %.0f  %s\n"), *Invader.Name, Invader.Health, Invader.MaxHealth, Invader.Damage, *Invader.Status);
		}
		if (SheetSubsystem.IsValid())
		{
			const UDungeonCharacterSheetData* Sheet = SheetSubsystem->GetSheetById(FName(TEXT("Orcs_Minion")));
			if (Sheet == nullptr)
			{
				Sheet = SheetSubsystem->GetSheetById(FName(TEXT("Orcs_Worker")));
			}
			if (Sheet != nullptr)
			{
				InspectText += TEXT("\n--- Character Sheet ---\n");
				InspectText += UCharacterSheetLibrary::FormatInspectPanelText(Sheet).ToString();
			}
		}
		bInspectOpen = true;
		bWillFaqOpen = false;
		if (bTutorialActive && TutorialStep <= 11)
		{
			TutorialStep = 12;
		}
		return;
	}
	if (Action == TEXT("close_inspect")) { bInspectOpen = false; return; }
	if (Action == TEXT("message_log")) { bMessageLogOpen = !bMessageLogOpen; if (bMessageLogOpen) { bWillFaqOpen = false; } return; }
	if (Action == TEXT("close_log")) { bMessageLogOpen = false; return; }
	if (Action == TEXT("debug_toggle")) { bDebugOpen = !bDebugOpen; if (bDebugOpen) { bWillFaqOpen = false; } return; }
	if (Action == TEXT("debug_close")) { bDebugOpen = false; return; }
	if (Action == TEXT("will_intro_close"))
	{
		bWillIntroOpen = false;
		SetWillText(TEXT("Will: A raid is coming. Build defences, and the core will endure."));
		PushLog(TEXT("Will: Find your feet. The first raid warning is counting down."));
		return;
	}
	if (Action == TEXT("will_faq"))
	{
		bWillFaqOpen = !bWillFaqOpen;
		if (bWillFaqOpen)
		{
			bMessageLogOpen = false;
			bInspectOpen = false;
			bDebugOpen = false;
		}
		return;
	}
	if (Action == TEXT("close_faq")) { bWillFaqOpen = false; return; }
	if (Action == TEXT("debug_mana")) { DebugAddMana(100); return; }
	if (Action == TEXT("debug_level")) { DebugLevelUp(); return; }
	if (Action == TEXT("debug_raid")) { DebugStartRaidNow(); return; }
	if (Action == TEXT("debug_kill")) { DebugKillInvaders(); return; }
	if (Action == TEXT("debug_spawn")) { DebugSpawnInvader(); return; }
	if (Action == TEXT("debug_defender")) { DebugAddDefender(); return; }
	if (Action == TEXT("debug_event_general")) { DebugForceEvent(false); return; }
	if (Action == TEXT("debug_event_place")) { DebugForceEvent(true); return; }
	if (Action == TEXT("debug_save")) { HandleAction(FName(TEXT("save_0"))); return; }
	if (Action == TEXT("debug_load")) { HandleAction(FName(TEXT("load_0"))); return; }
	if (Action == TEXT("debug_heal_core")) { CoreHealth = MaxCoreHealth; ShowBanner(TEXT("Core fully healed")); return; }
	if (Action == TEXT("tutorial_next")) { AdvanceTutorial(); return; }
	if (Action == TEXT("tutorial_skip"))
	{
		bTutorialDone = true;
		bTutorialActive = false;
		TutorialStep = 12;
		if (EventSubsystem.IsValid())
		{
			EventSubsystem->SetTutorialActive(false);
		}
		ShowBanner(TEXT("Tutorial skipped - events now live outside raids"), 4.0f);
		PushLog(TEXT("Tutorial skipped"));
		return;
	}
	if (Action == TEXT("event_accept"))
	{
		if (ActiveEvent.bActive && ActiveEvent.bChoiceOpen)
		{
			ApplyEventEffect(true);
		}
		return;
	}
	if (Action == TEXT("event_decline"))
	{
		if (ActiveEvent.bActive && ActiveEvent.bChoiceOpen)
		{
			ApplyEventEffect(false);
		}
		return;
	}
	if (Action == TEXT("event_marker"))
	{
		if (ActiveEvent.bActive && ActiveEvent.Cell >= 0)
		{
			CallGridOneIntVoid(TEXT("ApplyFocusCell"), TEXT("InCell"), ActiveEvent.Cell);
			ShowEventBanner(TEXT("Camera snapped to the event marker"), 3.0f);
			if (bTutorialActive && TutorialStep <= 10)
			{
				TutorialStep = 11;
			}
		}
		return;
	}
	if (Action.StartsWith(TEXT("save_")) || Action.StartsWith(TEXT("load_")))
	{
		const bool bSave = Action.StartsWith(TEXT("save_"));
		const int32 Slot = FMath::Clamp(FCString::Atoi(*Action.RightChop(5)), 0, UDungeonSaveSubsystem::MaxSlots - 1);
		if (bSave)
		{
			CallGridOneIntVoid(TEXT("SaveDungeonToSlot"), TEXT("SlotIndex"), Slot);
			SaveMeta(Slot);
			ShowBanner(FString::Printf(TEXT("Saved dungeon and core progress to slot %d"), Slot + 1), 4.0f);
			PushLog(FString::Printf(TEXT("Saved slot %d (BP snapshot + meta companion)"), Slot));
			if (bTutorialActive && TutorialStep <= 8)
			{
				TutorialStep = 9;
			}
		}
		else
		{
			CallGridOneIntVoid(TEXT("LoadDungeonFromSlot"), TEXT("SlotIndex"), Slot);
			RefreshGridCache();
			LoadMeta(Slot);
			ShowBanner(FString::Printf(TEXT("Loaded slot %d"), Slot + 1), 4.0f);
			PushLog(FString::Printf(TEXT("Loaded slot %d"), Slot));
		}
		return;
	}
	if (Action == TEXT("restart")) { RestartAfterGameOver(); return; }
	if (Action == TEXT("main_menu")) { ReturnToStartScreen(); return; }
}

FString UDungeonMetaSubsystem::ItemNameForId(const int32 ItemId) const
{
	switch (ItemId)
	{
	case 0: return TEXT("Monster Generator");
	case 1: return TEXT("Mana Generator");
	case 2: return TEXT("Prism Beam Trap");
	case 3: return TEXT("Resonance Plate Trap");
	case 4: return TEXT("Gravity Well Trap");
	case 5: return TEXT("Runaway Cart Trap");
	case 6: return TEXT("Loot Bait");
	case 7: return TEXT("Unshackled Golem");
	case 8: return TEXT("Shard Sentinel");
	case 9: return TEXT("Spore Generator");
	case 10: return TEXT("Map Table");
	case 11: return TEXT("Ley Conduit");
	case 12: return TEXT("Mana Reservoir");
	case 13: return TEXT("Siphon Font");
	case 14: return TEXT("Mirror Pillar");
	case 15: return TEXT("Drag Lattice");
	case 16: return TEXT("Stair");
	case 17: return TEXT("Entrance");
	case 100: return TEXT("Mimic");
	case 101: return TEXT("Crystal Barricade");
	case 102: return TEXT("Alarm Chime");
	case 103: return TEXT("Mending Node");
	case 104: return TEXT("Scrying Lens");
	case 105: return TEXT("Displacement Glyph");
	case 106: return TEXT("Displacement Glyph Exit");
	case 107: return TEXT("Mirage Veil");
	case 108: return TEXT("Decoy Core");
	default: return TEXT("Store Item");
	}
}

FString UDungeonMetaSubsystem::DeviceMeshPath(const int32 ItemId) const
{
	switch (ItemId)
	{
	case 2: return TEXT("/Game/Props/StoreItems/Staging/Prism_Beam_Trap/StaticMeshes/Prism_Beam_Trap.Prism_Beam_Trap");
	case 3: return TEXT("/Game/Props/StoreItems/Staging/Resonance_Plate_Trap/StaticMeshes/Resonance_Plate_Trap.Resonance_Plate_Trap");
	case 4: return TEXT("/Game/Props/StoreItems/Staging/Gravity_Well_Trap/StaticMeshes/Gravity_Well_Trap.Gravity_Well_Trap");
	case 5: return TEXT("/Game/Props/StoreItems/runaway_cart_trap/Runaway_Cart_Trap/StaticMeshes/Runaway_Cart_Trap.Runaway_Cart_Trap");
	case 6: return TEXT("/Game/Props/StoreItems/Staging/Loot_Bait/StaticMeshes/Loot_Bait.Loot_Bait");
	case 7: return TEXT("/Game/Props/StoreItems/unshackled_golem/Unshackled_Golem/StaticMeshes/Unshackled_Golem.Unshackled_Golem");
	case 8: return TEXT("/Game/Props/StoreItems/shard_sentinel/Shard_Sentinal/StaticMeshes/Shard_Sentinal.Shard_Sentinal");
	case 9: return TEXT("/Game/Props/StoreItems/Staging/Spore_Generator/StaticMeshes/Spore_Generator.Spore_Generator");
	case 11: return TEXT("/Game/Props/StoreItems/Staging/Ley_Conduit/StaticMeshes/Ley_Conduit.Ley_Conduit");
	case 12: return TEXT("/Game/Props/StoreItems/Staging/Mana_Reservoir/StaticMeshes/Mana_Reservoir.Mana_Reservoir");
	case 13: return TEXT("/Game/Props/StoreItems/Staging/Siphon_Font/StaticMeshes/Siphon_Font.Siphon_Font");
	case 14: return TEXT("/Game/Props/StoreItems/Staging/Mirror_Pillar/StaticMeshes/Mirror_Pillar.Mirror_Pillar");
	case 15: return TEXT("/Game/Props/StoreItems/Staging/Drag_Lattice/StaticMeshes/Drag_Lattice.Drag_Lattice");
	case 16: return TEXT("/Game/Props/StoreItems/stair/stair_SM.stair_SM");
	case 17: return TEXT("/Game/Props/StoreItems/Staging/Entrance/StaticMeshes/Entrance_Door.Entrance_Door");
	case 100: return TEXT("/Game/Props/StoreItems/Staging/Mimic/StaticMeshes/Mimic.Mimic");
	case 101: return TEXT("/Game/Props/StoreItems/Staging/Crystal_Barricade/StaticMeshes/Crystal_Barricade.Crystal_Barricade");
	case 102: return TEXT("/Game/Props/StoreItems/Staging/Alarm_Chime/StaticMeshes/Alarm_Chime.Alarm_Chime");
	case 103: return TEXT("/Game/Props/StoreItems/Staging/Mending_Node/StaticMeshes/Mending_Node.Mending_Node");
	case 104: return TEXT("/Game/Props/StoreItems/Staging/Scrying_Lens/StaticMeshes/Scrying_Lens.Scrying_Lens");
	case 105: return TEXT("/Game/Props/StoreItems/Staging/Displacement_Glyph_Enter/StaticMeshes/Displacement_Glyph_Enter.Displacement_Glyph_Enter");
	case 106: return TEXT("/Game/Props/StoreItems/Staging/Displacement_Glyph_Exit/StaticMeshes/Displacement_Glyph_Exit.Displacement_Glyph_Exit");
	case 107: return TEXT("/Game/Props/StoreItems/Staging/Mirage_Veil/StaticMeshes/Mirage_Veil.Mirage_Veil");
	case 108: return TEXT("/Game/Props/StoreItems/Staging/Decoy_Core/StaticMeshes/Decoy_Core.Decoy_Core");
	default: return FString();
	}
}

FString UDungeonMetaSubsystem::StatsForItem(const int32 ItemId) const
{
	switch (ItemId)
	{
	case 2: return TEXT("Fires a prism beam; bends at a Mirror Pillar to hit a second invader.");
	case 3: return TEXT("Pulses once per raid: area damage and a short stun. Resets after the raid.");
	case 4: return TEXT("Pulls invaders inward and grinds them for steady damage.");
	case 5: return TEXT("Charges along the lane every few seconds for heavy damage.");
	case 6: return TEXT("Lures nearby invaders away from the core until consumed.");
	case 7: return TEXT("One-off guardian restored after each raid; hits hard in melee.");
	case 8: return TEXT("One-off ranged guardian restored after each raid; fires at range.");
	case 9: return TEXT("Releases sleep spores in a radius around the generator.");
	case 11: return TEXT("Powers its room and lights the ley lines.");
	case 12: return TEXT("Stores mana; when broken it spills +40 Mana to the dungeon.");
	case 13: return TEXT("Drains nearby invaders and trickles Mana to the core.");
	case 14: return TEXT("Bends Prism Beam hits toward a second target.");
	case 15: return TEXT("Slows invaders caught on the lattice.");
	case 16: return TEXT("Travels to the next stratum once the core unlocks it (levels 4, 7, 10).");
	case 100: return TEXT("A disguised mimic that bites invaders that come close.");
	case 101: return TEXT("A crystal wall that slows invaders passing nearby.");
	case 102: return TEXT("Rings at raid start, quickening your defenders.");
	case 103: return TEXT("Mends the core and nearby defenders while the raid runs.");
	case 104: return TEXT("Sharpens the core's sight, adding bonus XP from kills.");
	case 105: return TEXT("Teleports an invader from the entry glyph to its exit pair.");
	case 107: return TEXT("Draws invaders toward a false target and breaks their attention.");
	case 108: return TEXT("A decoy core that pulls invaders in and staggers them when broken.");
	default: return TEXT("Placed in a room cell.");
	}
}

bool UDungeonMetaSubsystem::IsCellWalkable(const int32 Cell) const
{
	return Cells.IsValidIndex(Cell) && Cells[Cell] != 0;
}

bool UDungeonMetaSubsystem::IsCellBlockedByDevice(const int32 Cell, const int32 IgnoreItemCell) const
{
	for (const FDungeonMetaItem& Item : MetaItems)
	{
		if (Item.Cell == Cell && Cell != IgnoreItemCell && Item.bActive && !Item.bBroken && Item.ItemId == 101)
		{
			return true;
		}
	}
	return false;
}

bool UDungeonMetaSubsystem::FindPath(const int32 StartCell, const int32 GoalCell, TArray<int32>& OutPath) const
{
	OutPath.Reset();
	if (!Cells.IsValidIndex(StartCell) || !Cells.IsValidIndex(GoalCell) || GridSide <= 0)
	{
		return false;
	}
	if (StartCell == GoalCell)
	{
		OutPath.Add(StartCell);
		return true;
	}
	const int32 Total = GridSide * GridSide;
	TArray<int32> Queue;
	Queue.Reserve(Total);
	TArray<int32> Parent;
	Parent.Init(-1, Total);
	TArray<bool> Visited;
	Visited.Init(false, Total);
	Visited[StartCell] = true;
	Queue.Add(StartCell);
	int32 Head = 0;
	static const int32 DX[4] = { 1, -1, 0, 0 };
	static const int32 DY[4] = { 0, 0, 1, -1 };
	bool bFound = false;
	while (Head < Queue.Num())
	{
		const int32 Current = Queue[Head++];
		if (Current == GoalCell)
		{
			bFound = true;
			break;
		}
		const int32 CX = Current % GridSide;
		const int32 CY = Current / GridSide;
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const int32 NX = CX + DX[Dir];
			const int32 NY = CY + DY[Dir];
			if (NX < 0 || NY < 0 || NX >= GridSide || NY >= GridSide)
			{
				continue;
			}
			const int32 Next = NY * GridSide + NX;
			if (Visited[Next] || !IsCellWalkable(Next) || Next == StartCell)
			{
				continue;
			}
			Visited[Next] = true;
			Parent[Next] = Current;
			Queue.Add(Next);
		}
	}
	if (!bFound)
	{
		return false;
	}
	int32 Step = GoalCell;
	while (Step != -1)
	{
		OutPath.Add(Step);
		if (Step == StartCell)
		{
			break;
		}
		Step = Parent[Step];
	}
	Algo::Reverse(OutPath);
	return OutPath.Num() > 0 && OutPath[0] == StartCell;
}

bool UDungeonMetaSubsystem::FindPathAvoiding(const int32 StartCell, const int32 GoalCell, const TSet<int32>& AvoidCells, TArray<int32>& OutPath) const
{
	OutPath.Reset();
	if (!Cells.IsValidIndex(StartCell) || !Cells.IsValidIndex(GoalCell) || GridSide <= 0)
	{
		return false;
	}
	if (StartCell == GoalCell)
	{
		OutPath.Add(StartCell);
		return true;
	}
	const int32 Total = GridSide * GridSide;
	TArray<int32> Queue;
	Queue.Reserve(Total);
	TArray<int32> Parent;
	Parent.Init(-1, Total);
	TArray<bool> Visited;
	Visited.Init(false, Total);
	Visited[StartCell] = true;
	Queue.Add(StartCell);
	int32 Head = 0;
	static const int32 DX[4] = { 1, -1, 0, 0 };
	static const int32 DY[4] = { 0, 0, 1, -1 };
	bool bFound = false;
	while (Head < Queue.Num())
	{
		const int32 Current = Queue[Head++];
		if (Current == GoalCell)
		{
			bFound = true;
			break;
		}
		const int32 CX = Current % GridSide;
		const int32 CY = Current / GridSide;
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const int32 NX = CX + DX[Dir];
			const int32 NY = CY + DY[Dir];
			if (NX < 0 || NY < 0 || NX >= GridSide || NY >= GridSide)
			{
				continue;
			}
			const int32 Next = NY * GridSide + NX;
			if (Visited[Next] || !IsCellWalkable(Next) || Next == StartCell || (Next != GoalCell && AvoidCells.Contains(Next)))
			{
				continue;
			}
			Visited[Next] = true;
			Parent[Next] = Current;
			Queue.Add(Next);
		}
	}
	if (!bFound)
	{
		return false;
	}
	int32 Step = GoalCell;
	while (Step != -1)
	{
		OutPath.Add(Step);
		if (Step == StartCell)
		{
			break;
		}
		Step = Parent[Step];
	}
	Algo::Reverse(OutPath);
	return OutPath.Num() > 0 && OutPath[0] == StartCell;
}

int32 UDungeonMetaSubsystem::NearestOpenCell(const int32 PreferredCell) const
{
	if (PreferredCell >= 0 && Cells.IsValidIndex(PreferredCell) && Cells[PreferredCell] != 0)
	{
		return PreferredCell;
	}
	if (Cells.IsValidIndex(CoreCell) && Cells[CoreCell] != 0)
	{
		return CoreCell;
	}
	for (int32 Probe = 0; Probe < Cells.Num(); ++Probe)
	{
		if (Cells[Probe] != 0)
		{
			return Probe;
		}
	}
	return -1;
}

int32 UDungeonMetaSubsystem::PickInvaderStartCell() const
{
	if (GridSide <= 0 || Cells.Num() == 0)
	{
		return -1;
	}
	int32 Candidate = -1;
	for (int32 Index = BreachCells.Num() - 1; Index >= 0; --Index)
	{
		const int32 Cell = BreachCells[Index];
		if (!Cells.IsValidIndex(Cell) || Cells[Cell] == 0)
		{
			continue;
		}
		const int32 PlacedValue = Placed.IsValidIndex(Cell) ? Placed[Cell] : 0;
		bool bOpen = true;
		if (PlacedValue == 18)
		{
			// Entrance door: open when its yaw is 4 or higher.
			TArray<FTransform> Transforms;
			FArrayProperty* ArrayProp = CastField<FArrayProperty>(FindProp(GridActor.Get(), TEXT("ItemInst")));
			if (ArrayProp != nullptr)
			{
				FScriptArrayHelper Helper(ArrayProp, ArrayProp->ContainerPtrToValuePtr<void>(GridActor.Get()));
				if (Helper.IsValidIndex(Cell) && ArrayProp->Inner->IsA<FStructProperty>())
				{
					FTransform Entry;
					CastField<FStructProperty>(ArrayProp->Inner)->Struct->CopyScriptStruct(&Entry, Helper.GetElementPtr(Cell));
					bOpen = Entry.GetRotation().Rotator().Yaw >= 90.0f;
				}
			}
		}
		if (bOpen)
		{
			TArray<int32> ProbePath;
			if (FindPath(Cell, CoreCell, ProbePath))
			{
				Candidate = Cell;
				break;
			}
		}
	}
	if (Candidate >= 0)
	{
		return Candidate;
	}
	// Fallback: the reachable open cell farthest from the core, so a first raid can never soft-lock.
	float BestDist = -1.0f;
	const FVector CoreLoc = CellToWorld(CoreCell);
	for (int32 Cell = 0; Cell < Cells.Num(); ++Cell)
	{
		if (Cells[Cell] == 0 || Cell == CoreCell)
		{
			continue;
		}
		TArray<int32> ProbePath;
		if (!FindPath(Cell, CoreCell, ProbePath))
		{
			continue;
		}
		const float Dist = Dist2D(CellToWorld(Cell), CoreLoc);
		if (Dist > BestDist)
		{
			BestDist = Dist;
			Candidate = Cell;
		}
	}
	if (Candidate < 0)
	{
		Candidate = NearestOpenCell(CoreCell);
	}
	return Candidate;
}

int32 UDungeonMetaSubsystem::ResolveEventCell(const bool bPlace) const
{
	if (!bPlace)
	{
		return CoreCell;
	}
	// Prefer a dug room cell a few pillars away from the core.
	int32 Best = CoreCell;
	float BestScore = -1.0f;
	const FVector CoreLoc = CellToWorld(CoreCell);
	for (int32 Cell = 0; Cell < Cells.Num(); ++Cell)
	{
		if (Cells[Cell] == 0 || Cell == CoreCell)
		{
			continue;
		}
		const float Dist = Dist2D(CellToWorld(Cell), CoreLoc);
		if (Dist > 300.0f && Dist < 1800.0f)
		{
			const float Score = Dist + FMath::FRandRange(0.0f, 200.0f);
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = Cell;
			}
		}
	}
	return Best;
}

bool UDungeonMetaSubsystem::TrySpawnStoreVisual(const int32 ItemId, const int32 Cell, TWeakObjectPtr<ADungeonCombatUnitActor>& OutActor)
{
	UWorld* World = GetWorld();
	if (World == nullptr || GridSide <= 0)
	{
		return false;
	}
	const FString Path = DeviceMeshPath(ItemId);
	if (Path.IsEmpty())
	{
		return false;
	}
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
	if (Mesh == nullptr && ItemId == 8)
	{
		Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Props/StoreItems/Shard_Sentinel/Shard_Sentinal/StaticMeshes/Shard_Sentinal.Shard_Sentinal"));
	}
	if (Mesh == nullptr)
	{
		return false;
	}
	FLinearColor Tint = FLinearColor::White;
	switch (ItemId)
	{
	case 7: Tint = FLinearColor(1.0f, 0.55f, 0.15f, 1.0f); break;
	case 8: Tint = FLinearColor(0.2f, 0.7f, 1.0f, 1.0f); break;
	case 5: Tint = FLinearColor(0.8f, 0.55f, 0.25f, 1.0f); break;
	case 100: Tint = FLinearColor(0.7f, 0.35f, 0.9f, 1.0f); break;
	case 101: Tint = FLinearColor(0.35f, 0.85f, 1.0f, 1.0f); break;
	case 102: Tint = FLinearColor(1.0f, 0.8f, 0.2f, 1.0f); break;
	case 103: Tint = FLinearColor(0.3f, 1.0f, 0.5f, 1.0f); break;
	case 104: Tint = FLinearColor(0.4f, 0.5f, 1.0f, 1.0f); break;
	case 105: Tint = FLinearColor(0.75f, 0.3f, 1.0f, 1.0f); break;
	case 106: Tint = FLinearColor(1.0f, 0.4f, 0.85f, 1.0f); break;
	case 107: Tint = FLinearColor(1.0f, 0.55f, 0.8f, 1.0f); break;
	case 108: Tint = FLinearColor(1.0f, 0.25f, 0.3f, 1.0f); break;
	default: break;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADungeonCombatUnitActor* Actor = World->SpawnActor<ADungeonCombatUnitActor>(ADungeonCombatUnitActor::StaticClass(), CellToWorld(Cell), FRotator::ZeroRotator, Params);
	if (Actor == nullptr)
	{
		return false;
	}
	Actor->ConfigureVisual(nullptr, nullptr, Mesh, 1.0f, Tint, FVector::ZeroVector);
	Actor->SetActorLocation(CellToWorld(Cell));
	OutActor = Actor;
	return true;
}

void UDungeonMetaSubsystem::SpawnMetaItemActor(FDungeonMetaItem& Item)
{
	if (Item.Actor.IsValid())
	{
		Item.Actor->SetActorLocation(CellToWorld(Item.Cell));
		return;
	}
	TWeakObjectPtr<ADungeonCombatUnitActor> Actor;
	if (TrySpawnStoreVisual(Item.ItemId, Item.Cell, Actor))
	{
		Item.Actor = Actor;
	}
	else
	{
		UE_LOG(LogDungeonCombat, Warning, TEXT("Meta item %s could not load a visual mesh at %s"), *Item.Name, *DeviceMeshPath(Item.ItemId));
	}
}

void UDungeonMetaSubsystem::SpawnMetaItemsFromBP()
{
	for (FDungeonMetaItem& Item : MetaItems)
	{
		SpawnMetaItemActor(Item);
	}
}

void UDungeonMetaSubsystem::DespawnStoreDeviceActors()
{
	for (TWeakObjectPtr<ADungeonCombatUnitActor>& Actor : StoreDeviceActors)
	{
		if (Actor.IsValid())
		{
			Actor->Destroy();
		}
	}
	StoreDeviceActors.Reset();
	TrapActors.Reset();
}

void UDungeonMetaSubsystem::SpawnStoreDeviceActors()
{
	// Kept for save/load and level transitions; SpawnTrapDevicesFromBP incrementally adds missing visuals.
	SpawnTrapDevicesFromBP();
}

void UDungeonMetaSubsystem::SpawnTrapDevicesFromBP()
{
	if (!bGridBound)
	{
		return;
	}
	for (int32 Cell = 0; Cell < Placed.Num(); ++Cell)
	{
		const int32 ItemId = Placed[Cell] > 0 ? Placed[Cell] - 1 : -1;
		if (ItemId != 5 && ItemId != 7 && ItemId != 8)
		{
			continue;
		}
		if (!TrapActors.Contains(Cell) || !TrapActors[Cell].IsValid())
		{
			TWeakObjectPtr<ADungeonCombatUnitActor> Actor;
			if (TrySpawnStoreVisual(ItemId, Cell, Actor))
			{
				TrapActors.Add(Cell, Actor);
				StoreDeviceActors.Add(Actor);
			}
		}
		if (TWeakObjectPtr<ADungeonCombatUnitActor>* Existing = TrapActors.Find(Cell))
		{
			if (Existing->IsValid())
			{
				(*Existing)->SetActorHiddenInGame(BrokenItemsThisRaid.Contains(Cell));
			}
		}
	}
	for (FDungeonMetaItem& Item : MetaItems)
	{
		if (!Item.Actor.IsValid())
		{
			SpawnMetaItemActor(Item);
		}
		else
		{
			Item.Actor->SetActorHiddenInGame(Item.bBroken || !Item.bActive);
		}
	}
	for (const int32 Room : PoweredRooms)
	{
		for (int32 Cell = 0; Cell < RoomId.Num(); ++Cell)
		{
			if (RoomId[Cell] == Room && Cells.IsValidIndex(Cell) && Cells[Cell] != 0)
			{
				DrawDebugBox(GetWorld(), CellToWorld(Cell) + FVector(0.0f, 0.0f, 12.0f), FVector(CellSize * 0.42f, CellSize * 0.42f, 8.0f), FColor(40, 220, 255), false, 0.65f, 0, 3.0f);
			}
		}
	}
}

void UDungeonMetaSubsystem::EnsureWillWisp()
{
	if (WillWispActor.IsValid())
	{
		return;
	}
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADungeonCombatUnitActor* Wisp = World->SpawnActor<ADungeonCombatUnitActor>(ADungeonCombatUnitActor::StaticClass(), CellToWorld(CoreCell) + FVector(0.0f, 0.0f, 240.0f), FRotator::ZeroRotator, Params);
	if (Wisp != nullptr)
	{
		Wisp->ConfigureVisual(nullptr, nullptr, Sphere, 0.24f, FLinearColor(0.25f, 1.0f, 0.95f, 1.0f), FVector::ZeroVector);
		Wisp->SetMarkerVisible(true);
		Wisp->SetMarkerColor(FLinearColor(0.25f, 1.0f, 0.95f, 1.0f));
		WillWispActor = Wisp;
	}
}

void UDungeonMetaSubsystem::UpdateCoreLight(const float Flash)
{
	static const FLinearColor Palette[4] = {
		FLinearColor(0.25f, 0.85f, 1.0f, 1.0f),
		FLinearColor(0.72f, 0.35f, 1.0f, 1.0f),
		FLinearColor(1.0f, 0.68f, 0.2f, 1.0f),
		FLinearColor(0.25f, 1.0f, 0.5f, 1.0f)
	};
	const FLinearColor CoreColor = Palette[FMath::Clamp(SelectedCoreColor, 0, 3)];
	if (CoreGlowLight.IsValid())
	{
		if (Phase == EDungeonMetaPhase::GameOver)
		{
			CoreGlowLight->SetIntensity(0.0f);
		}
		else
		{
			const int32 CoreRoom = RoomId.IsValidIndex(CoreCell) ? RoomId[CoreCell] : 0;
			const float PowerBonus = CoreRoom > 0 && PoweredRooms.Contains(CoreRoom) ? 650.0f : 0.0f;
			CoreGlowLight->SetIntensity(CoreLightBaseIntensity + PowerBonus + Flash * 950.0f);
			CoreGlowLight->SetLightColor(CoreColor);
		}
	}
	if (AActor* Wisp = Cast<AActor>(WillWispActor.Get()))
	{
		const float Time = GetWorld() != nullptr ? GetWorld()->GetTimeSeconds() : 0.0f;
		const FVector CoreLoc = CellToWorld(CoreCell);
		Wisp->SetActorLocation(CoreLoc + FVector(FMath::Cos(Time * 1.2f) * 85.0f, FMath::Sin(Time * 1.2f) * 85.0f, 235.0f + FMath::Sin(Time * 2.4f) * 18.0f));
	}
}

void UDungeonMetaSubsystem::UpdateUnitBars()
{
	UnitBars.Reset();
	const FVector WorldUp(0.0f, 0.0f, 210.0f);
	for (const FDungeonInvaderState& Invader : Invaders)
	{
		if (Invader.Actor.IsValid())
		{
			FDungeonUnitBarView& Bar = UnitBars.AddDefaulted_GetRef();
			Bar.Id = Invader.Id;
			Bar.bInvader = true;
			Bar.bDead = !Invader.bAlive;
			Bar.WorldLocation = Invader.Location + WorldUp;
			Bar.Health = Invader.Health;
			Bar.MaxHealth = FMath::Max(1.0f, Invader.MaxHealth);
			Bar.Label = Invader.Name;
			Bar.Color = Invader.bParagon ? FLinearColor(0.85f, 0.25f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.2f);
		}
	}
	int32 DefenderIndex = 0;
	for (const FDungeonDefenderState& Defender : DefenderStates)
	{
		++DefenderIndex;
		if (Defender.bDead)
		{
			continue;
		}
		FDungeonUnitBarView& Bar = UnitBars.AddDefaulted_GetRef();
		Bar.Id = DefenderIndex;
		Bar.bInvader = false;
		Bar.bDead = false;
		Bar.WorldLocation = Defender.Location + WorldUp;
		Bar.Health = Defender.Health;
		Bar.MaxHealth = FMath::Max(1.0f, Defender.MaxHealth);
		Bar.Label = Defender.Name;
		Bar.Color = Defender.State == EDungeonDefenderState::Chase ? FLinearColor(1.0f, 0.85f, 0.2f) : FLinearColor(0.25f, 0.85f, 1.0f);
	}
}

void UDungeonMetaSubsystem::ClearRaidActors()
{
	for (FDungeonInvaderState& Invader : Invaders)
	{
		if (Invader.Actor.IsValid())
		{
			Invader.Actor->Destroy();
		}
	}
	Invaders.Reset();
	RaidInvaderIds.Reset();
	UnitBars.Reset();
}

void UDungeonMetaSubsystem::ClearTransientCombat()
{
	ClearRaidActors();
	if (StorePreviewActor.IsValid())
	{
		StorePreviewActor->Destroy();
	}
	StorePreviewActor = nullptr;
	if (bGhostHiddenByPreview && GhostComponent.IsValid())
	{
		GhostComponent->SetVisibility(true);
	}
	bGhostHiddenByPreview = false;
	if (EventMarkerActor.IsValid())
	{
		EventMarkerActor->Destroy();
	}
	EventMarkerActor = nullptr;
	for (TPair<int32, TWeakObjectPtr<ADungeonCombatUnitActor>>& Pair : PoweredRoomLights)
	{
		if (Pair.Value.IsValid())
		{
			Pair.Value->Destroy();
		}
	}
	PoweredRoomLights.Reset();
	for (FDungeonMetaItem& Item : MetaItems)
	{
		if (Item.Actor.IsValid())
		{
			Item.Actor->Destroy();
		}
	}
	if (WillWispActor.IsValid())
	{
		if (AActor* Wisp = Cast<AActor>(WillWispActor.Get()))
		{
			Wisp->Destroy();
		}
		WillWispActor = nullptr;
	}
	Corpses.Reset();
	DefenderStates.Reset();
	FloatingTexts.Reset();
	CombatEffects.Reset();
	UnitBars.Reset();
	ActiveEvent = FDungeonActiveEvent();
	bEventMarkerActive = false;
}

void UDungeonMetaSubsystem::TickRaid(const float DeltaTime)
{
	if (bGameOver)
	{
		return;
	}
	if (RaidPhase == EDungeonRaidPhase::Peace)
	{
		if (Invaders.Num() == 0)
		{
			RaidCountdown -= DeltaTime;
		}
		if (RaidCountdown <= 0.0f)
		{
			RaidPhase = EDungeonRaidPhase::Warning;
			RaidWarningTime = 8.0f;
			const bool bWillBeParagon = false;
			ShowBanner(FString::Printf(TEXT("Raid %d warning: a %s force approaches in 8 seconds!"), RaidNumber + 1, bWillBeParagon ? TEXT("Paragon") : TEXT("Common")), 6.0f);
			PushLog(FString::Printf(TEXT("Raid %d warning started (8s). First raid is always Common."), RaidNumber + 1));
			SetWillText(TEXT("Will: The mountain shivers. Something is coming through the breach."));
			if (EventSubsystem.IsValid())
			{
				EventSubsystem->SetCoreDefenseActive(true);
			}
			if (TimeSubsystem.IsValid())
			{
				TimeSubsystem->SetFastForwarding(false);
			}
			CoreLightFlashValue = 0.6f;
			PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Dark/1__1_.1__1_"), 0.9f);
		}
	}
	else if (RaidPhase == EDungeonRaidPhase::Warning)
	{
		RaidWarningTime -= DeltaTime;
		if (TimeSubsystem.IsValid() && TimeSubsystem->IsFastForwarding())
		{
			TimeSubsystem->SetFastForwarding(false);
		}
		if (RaidWarningTime <= 0.0f)
		{
			RaidPhase = EDungeonRaidPhase::Active;
			SpawnRaidWave();
			RaidTimeLeft = 42.0f + 10.0f * RaidTotalCount;
			ManaBeforeLock = CachedMana;
			SavedManaRegen = CachedManaRegen;
			bManaLocked = true;
			WriteFloat(TEXT("Mana"), 0.0f);
			WriteFloat(TEXT("ManaRegen"), 0.0f);
			ShowBanner(FString::Printf(TEXT("RAID %d HAS BEGUN: %d invader%s inside - building locked!"), RaidNumber, RaidTotalCount, RaidTotalCount == 1 ? TEXT("") : TEXT("s")), 5.5f);
			PushLog(FString::Printf(TEXT("Raid %d started: %d invaders, %.0fs to hold. Fast-forward disabled and build/store/worker actions locked."), RaidNumber, RaidTotalCount, RaidTimeLeft));
			SetWillText(TEXT("Will: Raid lock is on. No digging or building until the last invader is gone."));
			PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Doors/1__1_.1__1_"), 0.95f);
			if (bTutorialActive && TutorialStep <= 5)
			{
				TutorialStep = 6;
			}
		}
	}
	else if (RaidPhase == EDungeonRaidPhase::Active)
	{
		FreezeWorkers(true);
		if (TimeSubsystem.IsValid() && TimeSubsystem->IsFastForwarding())
		{
			TimeSubsystem->SetFastForwarding(false);
		}
		RaidTimeLeft = FMath::Max(0.0f, RaidTimeLeft - DeltaTime);
		if (GetAliveInvaderCount() <= 0 && Invaders.Num() == 0)
		{
			EndRaid(true);
		}
		else if (GetAliveInvaderCount() <= 0)
		{
			EndRaid(true);
		}
		else if (RaidTimeLeft <= 0.0f)
		{
			EndRaid(false);
		}
	}
}

void UDungeonMetaSubsystem::SpawnRaidWave()
{
	++RaidNumber;
	float DiffMult = SelectedDifficulty == 0 ? 0.75f : (SelectedDifficulty == 2 ? 1.35f : 1.0f);
	if (UGameInstance* GameInstance = GetWorld() != nullptr ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDungeonDifficultySubsystem* DifficultySubsystem = GameInstance->GetSubsystem<UDungeonDifficultySubsystem>())
		{
			double TableMult = 1.0;
			if (DifficultySubsystem->GetOutcomeValueForTier(FName(TEXT("RaidSizeMultiplier")), static_cast<EDungeonRunDifficulty>(SelectedDifficulty), TableMult))
			{
				DiffMult = static_cast<float>(FMath::Clamp(TableMult, 0.25, 3.0));
			}
		}
	}
	int32 BaseCount = 1 + (CoreLevel - 1) / 2 + RaidNumber / 3;
	if (Reputation >= 70.0f)
	{
		++BaseCount;
	}
	else if (Reputation <= 25.0f)
	{
		BaseCount = FMath::Max(1, BaseCount - 1);
	}
	int32 Count = RaidNumber == 1 ? 1 : FMath::Clamp(FMath::RoundToInt(static_cast<float>(BaseCount) * DiffMult), 1, 8);
	RaidTotalCount = Count;
	TriggeredTrapsThisRaid.Reset();
	ConsumedBaitsThisRaid.Reset();
	BrokenItemsThisRaid.Reset();
	TrapCooldowns.Reset();
	PlacedItemHealth.Reset();
	for (FDungeonMetaItem& Item : MetaItems)
	{
		if (Item.bBroken || !Item.bActive)
		{
			Item.bBroken = false;
			Item.bActive = true;
			Item.Health = Item.MaxHealth;
		}
	}
	const int32 StartCell = PickInvaderStartCell();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const bool bParagon = RaidNumber > 1 && CoreLevel >= 3 && FMath::FRand() < FMath::Clamp(0.08f + 0.03f * static_cast<float>(CoreLevel - 2), 0.0f, 0.4f);
		SpawnInvader(bParagon, StartCell);
		if (Index > 0)
		{
			FVector Spread = FVector(FMath::FRandRange(-80.0f, 80.0f), FMath::FRandRange(-80.0f, 80.0f), 0.0f);
			if (Invaders.Num() > 0)
			{
				Invaders.Last().Location += Spread;
				if (Invaders.Last().Actor.IsValid())
				{
					Invaders.Last().Actor->SetActorLocation(Invaders.Last().Location);
				}
			}
		}
	}
	bool bHasChime = false;
	for (const FDungeonMetaItem& Item : MetaItems)
	{
		if (Item.ItemId == 102 && Item.bActive && !Item.bBroken)
		{
			bHasChime = true;
			break;
		}
	}
	if (bHasChime)
	{
		ShowBanner(TEXT("Alarm Chime rings: defenders move 15% faster this raid"), 4.0f);
	}
	UE_LOG(LogDungeonCombat, Log, TEXT("Spawned raid %d wave: %d invaders from cell %d"), RaidNumber, Count, StartCell);
}

void UDungeonMetaSubsystem::SpawnInvader(const bool bParagon, const int32 StartCell)
{
	UWorld* World = GetWorld();
	if (World == nullptr || GridSide <= 0)
	{
		return;
	}
	const int32 Cell = NearestOpenCell(StartCell);
	if (Cell < 0)
	{
		return;
	}
	float MaxHealth = bParagon ? 165.0f + 14.0f * (CoreLevel - 1) : 68.0f + 6.0f * (CoreLevel - 1);
	float Damage = bParagon ? 20.0f + 1.8f * (CoreLevel - 1) : 11.0f + 0.8f * (CoreLevel - 1);
	float AttackInterval = bParagon ? 1.0f : 1.15f;
	float MoveSpeed = bParagon ? 175.0f : 188.0f;
	if (SheetSubsystem.IsValid())
	{
		FCharacterSpawnPayload Payload;
		Payload.InvaderLine = bParagon ? ECharacterInvaderLine::Paragon : ECharacterInvaderLine::Common;
		const FName SheetIds[2] = { bParagon ? FName(TEXT("Cleric_Paragon")) : FName(TEXT("Cleric_Common")), FName(TEXT("Cleric")) };
		for (const FName SheetId : SheetIds)
		{
			const FCharacterCombatSnapshot Snapshot = SheetSubsystem->BuildSnapshotForSheet(SheetId, Payload);
			if (Snapshot.Vitals.MaxHealth > 0.0f)
			{
				MaxHealth = Snapshot.Vitals.MaxHealth;
				Damage = Snapshot.Vitals.BasicDamage > 0.0f ? Snapshot.Vitals.BasicDamage : Damage;
				AttackInterval = Snapshot.Vitals.AttackPeriod > 0.0f ? Snapshot.Vitals.AttackPeriod : AttackInterval;
				MoveSpeed = Snapshot.Vitals.MoveSpeed > 0.0f ? Snapshot.Vitals.MoveSpeed : MoveSpeed;
				break;
			}
		}
	}
	if (SelectedDifficulty == 0)
	{
		Damage *= 0.82f;
		MaxHealth *= 0.9f;
	}
	else if (SelectedDifficulty == 2)
	{
		Damage *= 1.28f;
		MaxHealth *= 1.2f;
	}

	FVector SpawnLoc = CellToWorld(Cell) + FVector(FMath::FRandRange(-35.0f, 35.0f), FMath::FRandRange(-35.0f, 35.0f), 0.0f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADungeonCombatUnitActor* Actor = World->SpawnActor<ADungeonCombatUnitActor>(ADungeonCombatUnitActor::StaticClass(), SpawnLoc, FRotator::ZeroRotator, Params);
	const FLinearColor Tint = bParagon ? FLinearColor(0.7f, 0.2f, 0.9f, 1.0f) : FLinearColor(0.78f, 0.12f, 0.1f, 1.0f);
	if (Actor != nullptr)
	{
		USkeletalMesh* ClericMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Invaders/Cleric/Cleric.Cleric"));
		UAnimationAsset* IdleAnim = LoadObject<UAnimationAsset>(nullptr, TEXT("/Game/Invaders/Cleric/Motion/anim_Idle_Cleric.anim_Idle_Cleric"));
		if (ClericMesh != nullptr)
		{
			Actor->ConfigureVisual(ClericMesh, IdleAnim, nullptr, 1.0f, Tint, FVector::ZeroVector);
		}
		else
		{
			Actor->ConfigureVisual(nullptr, nullptr, nullptr, 1.0f, Tint, FVector(0.0f, 0.0f, 0.0f));
		}
		Actor->SetMarkerVisible(true);
		Actor->SetMarkerColor(bParagon ? FLinearColor(0.75f, 0.25f, 1.0f) : FLinearColor(1.0f, 0.18f, 0.1f));
		Actor->SetActorLocation(SpawnLoc);
	}

	FDungeonInvaderState& State = Invaders.AddDefaulted_GetRef();
	State.Id = static_cast<int32>(NextInvaderId++);
	State.Name = bParagon ? TEXT("Paragon Cleric") : TEXT("Common Cleric");
	State.bParagon = bParagon;
	State.MaxHealth = MaxHealth;
	State.Health = MaxHealth;
	State.Damage = Damage;
	State.AttackInterval = AttackInterval;
	State.AttackTimer = 0.6f;
	State.MoveSpeed = MoveSpeed;
	State.Location = SpawnLoc;
	State.Cell = Cell;
	State.LastCell = Cell;
	State.Actor = Actor;
	State.Status = TEXT("Advancing to the core");
	State.AttackTargetKind = 0;
	State.TargetCell = CoreCell;
	State.Path = TArray<int32>();
	if (LearnedTrapCells.Num() == 0 || !FindPathAvoiding(Cell, CoreCell, LearnedTrapCells, State.Path))
	{
		FindPath(Cell, CoreCell, State.Path);
	}
	State.PathIndex = State.Path.Num() > 1 ? 1 : 0;
	RaidInvaderIds.Add(State.Id);
	PushLog(FString::Printf(TEXT("%s entered the dungeon at cell %d"), *State.Name, Cell));
}

void UDungeonMetaSubsystem::DamageCore(const float Amount, const FVector& FromLocation)
{
	if (Amount <= 0.0f || bGameOver)
	{
		return;
	}
	CoreHealth = FMath::Max(0.0f, CoreHealth - Amount);
	CoreLightFlashValue = 1.0f;
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Weapon/4__1_.4__1_"), 0.85f);
	const FVector CoreLoc = CellToWorld(CoreCell);
	PushFloating(CoreLoc + FVector(0.0f, 0.0f, 260.0f), FString::Printf(TEXT("Core -%.0f"), Amount), FLinearColor(1.0f, 0.3f, 0.25f));
	if (StatusBanner.IsEmpty() || !StatusBanner.Contains(TEXT("Core under attack")))
	{
		ShowBanner(FString::Printf(TEXT("Core under attack! HP %.0f / %.0f"), CoreHealth, MaxCoreHealth), 3.0f);
		PushLog(FString::Printf(TEXT("Core hit for %.0f damage (%.0f / %.0f HP left)"), Amount, CoreHealth, MaxCoreHealth));
		SetWillText(TEXT("Will: They are striking the core! Send defenders or end the raid fast."));
	}
	Reputation = FMath::Clamp(Reputation - Amount * 0.04f, 0.0f, 100.0f);
	if (CoreHealth <= 0.0f)
	{
		CoreHealth = 0.0f;
		bGameOver = true;
		EndRaid(false);
		Phase = EDungeonMetaPhase::GameOver;
		ShowBanner(TEXT("The core has fallen."), 999.0f);
		PushLog(TEXT("GAME OVER: the dungeon core reached 0 health."));
		SetWillText(TEXT("Will: The light is gone... but the mountain remembers. Try again."));
		if (EventSubsystem.IsValid())
		{
			EventSubsystem->SetCoreDefenseActive(false);
		}
		UE_LOG(LogDungeonCombat, Log, TEXT("Core destroyed: game over at raid %d, level %d"), RaidNumber, CoreLevel);
	}
}

void UDungeonMetaSubsystem::KillInvader(FDungeonInvaderState& Invader)
{
	if (!Invader.bAlive)
	{
		return;
	}
	Invader.bAlive = false;
	Invader.Health = 0.0f;
	Invader.DeathTime = 0.0f;
	Invader.Status = TEXT("Slain");
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Enchantment/1__1_.1__1_"), 0.6f);
	const bool bLens = MetaItems.ContainsByPredicate([](const FDungeonMetaItem& Item) { return Item.ItemId == 104 && Item.bActive && !Item.bBroken; });
	const float Xp = (Invader.bParagon ? 60.0f : 25.0f) * (bLens ? 1.2f : 1.0f);
	AddCoreXP(Xp);
	Reputation = FMath::Clamp(Reputation + (Invader.bParagon ? 2.0f : 0.7f), 0.0f, 100.0f);
	FDungeonCorpse& Corpse = Corpses.AddDefaulted_GetRef();
	Corpse.Location = Invader.Location;
	Corpse.Cell = Invader.Cell;
	Corpse.ManaValue = Invader.bParagon ? 20.0f : 10.0f;
	Corpse.XpValue = Xp * 0.5f;
	Corpse.Name = Invader.Name;
	if (Invader.Actor.IsValid())
	{
		Invader.Actor->SetMarkerVisible(false);
		Invader.Actor->SetFallProgress(0.0f);
	}
	PushFloating(Invader.Location + FVector(0.0f, 0.0f, 190.0f), FString::Printf(TEXT("+%.0f XP"), Xp), FLinearColor(1.0f, 0.9f, 0.3f));
	PushLog(FString::Printf(TEXT("%s slain (+%.0f XP). Corpse ready to absorb for %.0f Mana."), *Invader.Name, Xp, Corpse.ManaValue));
	if (bTutorialActive && TutorialStep <= 6)
	{
		TutorialStep = 7;
	}
}

void UDungeonMetaSubsystem::DamageInvader(FDungeonInvaderState& Invader, const float Amount, const FVector& FromLocation)
{
	if (!Invader.bAlive || Amount <= 0.0f)
	{
		return;
	}
	Invader.Health = FMath::Max(0.0f, Invader.Health - Amount);
	Invader.HitFlash = 1.0f;
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Daggers/6__3_.6__3_"), 0.22f, FMath::FRandRange(0.92f, 1.12f));
	PushFloating(Invader.Location + FVector(0.0f, 0.0f, 175.0f), FString::Printf(TEXT("-%.0f"), Amount), FLinearColor(1.0f, 0.85f, 0.25f));
	if (Invader.Actor.IsValid())
	{
		Invader.Actor->SetHitFlash(1.0f);
	}
	if (Invader.Health <= 0.0f)
	{
		KillInvader(Invader);
	}
}

void UDungeonMetaSubsystem::EndRaid(const bool bVictory)
{
	if (RaidPhase == EDungeonRaidPhase::Peace && Invaders.Num() == 0 && !bManaLocked)
	{
		return;
	}
	for (FDungeonInvaderState& Invader : Invaders)
	{
		if (Invader.bAlive && !Invader.bRetreating)
		{
			Invader.bRetreating = true;
			Invader.RaidAge = 0.0f;
			Invader.Status = TEXT("Retreating");
		}
	}
	RaidPhase = EDungeonRaidPhase::Peace;
	FreezeWorkers(false);
	RaidCountdown = 45.0f + FMath::Min(RaidNumber * 3.0f, 20.0f);
	RaidWarningTime = 0.0f;
	RaidTimeLeft = 0.0f;
	if (bManaLocked)
	{
		bManaLocked = false;
		CachedMana = FMath::Clamp(ManaBeforeLock, 0.0f, CachedMaxMana);
		CachedManaRegen = SavedManaRegen;
		WriteFloat(TEXT("Mana"), CachedMana);
		WriteFloat(TEXT("ManaRegen"), SavedManaRegen);
	}
	if (EventSubsystem.IsValid())
	{
		EventSubsystem->SetCoreDefenseActive(false);
	}
	TriggeredTrapsThisRaid.Reset();
	ConsumedBaitsThisRaid.Reset();
	BrokenItemsThisRaid.Reset();
	TrapCooldowns.Reset();
	PlacedItemHealth.Reset();
	for (FDungeonMetaItem& Item : MetaItems)
	{
		if (Item.bBroken || !Item.bActive)
		{
			Item.bBroken = false;
			Item.bActive = true;
			Item.Health = Item.MaxHealth;
		}
	}
	Reputation = FMath::Clamp(Reputation + (bVictory ? 3.0f : -2.0f), 0.0f, 100.0f);
	if (!bGameOver && bVictory)
	{
		AddCoreXP(20.0f + RaidNumber * 4.0f);
	}
	bFirstRaidDone = true;
	ShowBanner(bVictory ? FString::Printf(TEXT("Raid %d repelled! Controls unlocked and traps reset."), RaidNumber) : FString::Printf(TEXT("Raid %d ended - survivors retreat. Controls unlocked."), RaidNumber), 5.0f);
	PushLog(FString::Printf(TEXT("Raid %d ended (%s). Raid lock off, traps reset, guardians restored, next raid in %.0fs."), RaidNumber, bVictory ? TEXT("victory") : TEXT("timeout"), RaidCountdown));
	SetWillText(bVictory ? TEXT("Will: The last one fell. Absorb the dead and build for the next wave.") : TEXT("Will: They are pulling back. Take the breathing room while you have it."));
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Doors/1__1_.1__1_"), 0.75f);
}

void UDungeonMetaSubsystem::RefreshDefenderList()
{
	if (!bGridBound)
	{
		return;
	}
	MonsterIdx = ReadIntArray(TEXT("MonsterIdx"));
	MonsterCell = ReadIntArray(TEXT("MonsterCell"));
	const TArray<void*> Comps = ReadObjectArrayRaw(TEXT("MonsterComps"));
	TSet<USkeletalMeshComponent*> LiveComps;
	for (void* Raw : Comps)
	{
		if (USkeletalMeshComponent* Comp = Cast<USkeletalMeshComponent>(static_cast<UObject*>(Raw)))
		{
			LiveComps.Add(Comp);
		}
	}
	for (int32 Index = DefenderStates.Num() - 1; Index >= 0; --Index)
	{
		USkeletalMeshComponent* Comp = DefenderStates[Index].Component.Get();
		if (Comp == nullptr || !LiveComps.Contains(Comp))
		{
			DefenderStates.RemoveAt(Index);
		}
	}

	static const TCHAR* FamilyNames[7] = { TEXT("Orcs"), TEXT("Undead"), TEXT("EvilFairies"), TEXT("Goblins"), TEXT("Fungal"), TEXT("Spiders"), TEXT("Mutants") };
	static const TCHAR* TierNames[4] = { TEXT("Worker"), TEXT("Minion"), TEXT("Elite"), TEXT("Boss") };
	const int32 Family = FMath::Clamp(SelectedFamily, 0, 6);
	for (int32 Index = 0; Index < Comps.Num(); ++Index)
	{
		USkeletalMeshComponent* Comp = Cast<USkeletalMeshComponent>(static_cast<UObject*>(Comps[Index]));
		if (Comp == nullptr || !MonsterIdx.IsValidIndex(Index))
		{
			continue;
		}
		const int32 Planned = MonsterIdx[Index];
		const int32 Tier = Planned % 4;
		if (Tier == 0)
		{
			continue;
		}
		WriteBoolArrayElement(TEXT("MonsterMoving"), Index, false);
		WriteBoolArrayElement(TEXT("MonsterManual"), Index, true);

		FDungeonDefenderState* Existing = DefenderStates.FindByPredicate([Comp](const FDungeonDefenderState& Candidate) { return Candidate.Component.Get() == Comp; });
		if (Existing != nullptr)
		{
			continue;
		}
		FDungeonDefenderState& State = DefenderStates.AddDefaulted_GetRef();
		State.Component = Comp;
		State.Tier = Tier;
		State.Family = FMath::Clamp(Planned / 4, 0, 6);
		State.Name = Tier == 1 ? TEXT("Minion") : (Tier == 2 ? TEXT("Elite") : TEXT("Boss"));
		State.MaxHealth = Tier == 1 ? 95.0f : (Tier == 2 ? 170.0f : 330.0f);
		State.Health = State.MaxHealth;
		State.Damage = Tier == 1 ? 12.0f : (Tier == 2 ? 22.0f : 38.0f);
		State.AttackInterval = Tier == 1 ? 1.05f : (Tier == 2 ? 0.95f : 1.15f);
		State.MoveSpeed = Tier == 1 ? 260.0f : (Tier == 2 ? 245.0f : 200.0f);
		if (SheetSubsystem.IsValid())
		{
			const FName SheetId(*FString::Printf(TEXT("%s_%s"), FamilyNames[Family], TierNames[FMath::Clamp(Tier, 0, 3)]));
			FCharacterSpawnPayload Payload;
			Payload.SpawnPowerScalar = 1.0f;
			const FCharacterCombatSnapshot Snapshot = SheetSubsystem->BuildSnapshotForSheet(SheetId, Payload);
			if (Snapshot.Vitals.MaxHealth > 0.0f)
			{
				State.MaxHealth = Snapshot.Vitals.MaxHealth;
				State.Health = State.MaxHealth;
				State.Damage = Snapshot.Vitals.BasicDamage > 0.0f ? Snapshot.Vitals.BasicDamage : State.Damage;
				State.AttackInterval = Snapshot.Vitals.AttackPeriod > 0.0f ? Snapshot.Vitals.AttackPeriod : State.AttackInterval;
				State.MoveSpeed = Snapshot.Vitals.MoveSpeed > 0.0f ? Snapshot.Vitals.MoveSpeed : State.MoveSpeed;
			}
		}
		State.GuardCell = MonsterCell.IsValidIndex(Index) ? MonsterCell[Index] : CoreCell;
		State.CurrentCell = State.GuardCell;
		State.HomeLocation = CellToWorld(State.GuardCell);
		State.Location = State.HomeLocation;
		State.State = EDungeonDefenderState::Guard;
		State.TargetInvaderId = -1;
		State.AttackTimer = 0.0f;
		State.SpecialCooldown = 0.0f;
		State.bFallingBack = false;
		UE_LOG(LogDungeonCombat, Log, TEXT("Defender synced: %s on cell %d (HP %.0f DMG %.0f)"), *State.Name, State.GuardCell, State.MaxHealth, State.Damage);
	}
}

void UDungeonMetaSubsystem::DamageDefender(FDungeonDefenderState& Defender, const float Amount)
{
	if (Defender.bDead || Amount <= 0.0f)
	{
		return;
	}
	Defender.Health = FMath::Max(0.0f, Defender.Health - Amount);
	Defender.HitFlash = 1.0f;
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Shields/10__2_.10__2_"), 0.3f, FMath::FRandRange(0.9f, 1.08f));
	PushFloating(Defender.Location + FVector(0.0f, 0.0f, 190.0f), FString::Printf(TEXT("-%.0f"), Amount), FLinearColor(1.0f, 0.45f, 0.25f));
	if (Defender.Health <= 0.0f)
	{
		KillDefender(Defender);
	}
}

void UDungeonMetaSubsystem::KillDefender(FDungeonDefenderState& Defender)
{
	if (Defender.bDead)
	{
		return;
	}
	Defender.bDead = true;
	Defender.State = EDungeonDefenderState::Dead;
	Defender.DeathTimer = 1.0f;
	Defender.TargetInvaderId = -1;
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Creature/1__2_.1__2_"), 0.55f, 0.85f);
	ShowBanner(FString::Printf(TEXT("%s has fallen!"), *Defender.Name), 3.5f);
	PushLog(FString::Printf(TEXT("%s died defending the core."), *Defender.Name));
	SetWillText(TEXT("Will: A defender has fallen. The core remembers their name."));
}

void UDungeonMetaSubsystem::TickDefenders(const float DeltaTime)
{
	UWorld* World = GetWorld();
	if (World == nullptr || DefenderStates.Num() == 0)
	{
		return;
	}
	const float AttackRange = FMath::Max(150.0f, CellSize * 0.56f);
	bool bHasChime = false;
	for (const FDungeonMetaItem& Item : MetaItems)
	{
		if (Item.ItemId == 102 && Item.bActive && !Item.bBroken)
		{
			bHasChime = true;
			break;
		}
	}

	auto CellFromLocation = [this](const FVector& Location)
	{
		if (GridSide <= 0)
		{
			return -1;
		}
		const float Half = (GridSide - 1) * 0.5f;
		const int32 CX = FMath::RoundToInt((Location.X - GridLocation.X) / CellSize + Half);
		const int32 CY = FMath::RoundToInt((Location.Y - GridLocation.Y) / CellSize + Half);
		if (CX < 0 || CY < 0 || CX >= GridSide || CY >= GridSide)
		{
			return -1;
		}
		return CY * GridSide + CX;
	};

	TArray<int32> RemoveStates;
	for (int32 DefenderIndex = 0; DefenderIndex < DefenderStates.Num(); ++DefenderIndex)
	{
		FDungeonDefenderState& Defender = DefenderStates[DefenderIndex];
		USkeletalMeshComponent* Comp = Defender.Component.Get();
		float Yaw = Defender.Location != Defender.HomeLocation ? (Defender.HomeLocation - Defender.Location).Rotation().Yaw : 0.0f;
		if (Comp != nullptr)
		{
			Yaw = Comp->GetComponentRotation().Yaw;
		}
		Defender.LungeTime = FMath::Max(0.0f, Defender.LungeTime - DeltaTime);
		Defender.HitFlash = FMath::Max(0.0f, Defender.HitFlash - DeltaTime * 3.3f);
		Defender.AttackTimer = FMath::Max(0.0f, Defender.AttackTimer - DeltaTime);
		if (Defender.bFallingBack)
		{
			Defender.Health = FMath::Min(Defender.MaxHealth, Defender.Health + 4.0f * DeltaTime);
			if (Defender.Health >= Defender.MaxHealth * 0.6f)
			{
				Defender.bFallingBack = false;
			}
		}

		if (Defender.bDead)
		{
			Defender.DeathTimer -= DeltaTime;
			if (Comp != nullptr)
			{
				const float Fall = 1.0f - FMath::Clamp(Defender.DeathTimer, 0.0f, 1.0f);
				Comp->SetWorldRotation(FRotator(-82.0f * Fall, Yaw, 0.0f));
				Comp->SetWorldLocation(Defender.Location - FVector(0.0f, 0.0f, Fall * 55.0f));
			}
			if (Defender.DeathTimer <= 0.0f)
			{
				RemoveStates.Add(DefenderIndex);
			}
			continue;
		}

		const int32 Cell = CellFromLocation(Defender.Location);
		if (Cell >= 0)
		{
			Defender.CurrentCell = Cell;
		}

		bool bAnyInvader = false;
		for (const FDungeonInvaderState& Invader : Invaders)
		{
			if (Invader.bAlive && !Invader.bRetreating)
			{
				bAnyInvader = true;
				break;
			}
		}
		if (!bAnyInvader)
		{
			if (Defender.State == EDungeonDefenderState::Chase)
			{
				Defender.State = EDungeonDefenderState::ReturnHome;
				Defender.TargetInvaderId = -1;
				Defender.Path.Reset();
				Defender.PathIndex = 0;
			}
			else if (Defender.State == EDungeonDefenderState::Guard)
			{
				Defender.Location = Defender.HomeLocation;
			}
		}

		if (bAnyInvader && Defender.State != EDungeonDefenderState::Chase && !Defender.bFallingBack)
		{
			const float NoticeRange = (5.2f + Defender.Tier * 1.1f) * CellSize;
			int32 BestInvader = -1;
			float BestDistance = NoticeRange;
			for (int32 InvaderIdx = 0; InvaderIdx < Invaders.Num(); ++InvaderIdx)
			{
				const FDungeonInvaderState& Candidate = Invaders[InvaderIdx];
				if (!Candidate.bAlive || Candidate.bRetreating)
				{
					continue;
				}
				const float Dist = Dist2D(Candidate.Location, Defender.Location);
				if (Dist >= BestDistance)
				{
					continue;
				}
				TArray<int32> ProbePath;
				const int32 InvaderCell = CellFromLocation(Candidate.Location);
				const bool bReachable = Dist <= AttackRange * 1.4f || (Defender.CurrentCell >= 0 && InvaderCell >= 0 && FindPath(Defender.CurrentCell, InvaderCell, ProbePath));
				if (bReachable)
				{
					BestDistance = Dist;
					BestInvader = InvaderIdx;
				}
			}
			if (BestInvader >= 0)
			{
				Defender.State = EDungeonDefenderState::Chase;
				Defender.TargetInvaderId = Invaders[BestInvader].Id;
				Defender.LostTargetTime = 0.0f;
				Defender.OutOfLeashTime = 0.0f;
				Defender.Path.Reset();
				Defender.PathIndex = 0;
				Defender.FlankAngle = (DefenderIndex % 3 == 1) ? 35.0f : ((DefenderIndex % 3 == 2) ? -35.0f : 0.0f);
				PushFloating(Defender.Location + FVector(0.0f, 0.0f, 220.0f), TEXT("!"), FLinearColor(1.0f, 0.9f, 0.2f));
				PushLog(FString::Printf(TEXT("%s notices %s and gives chase."), *Defender.Name, *Invaders[BestInvader].Name));
				SetWillText(TEXT("Will: A defender has spotted the intruders."));
			}
		}

		float Speed = Defender.MoveSpeed * (bHasChime ? 1.15f : 1.0f);
		if (Defender.State == EDungeonDefenderState::Chase)
		{
			FDungeonInvaderState* Target = Invaders.FindByPredicate([&Defender](const FDungeonInvaderState& Candidate) { return Candidate.Id == Defender.TargetInvaderId; });
			if (Target == nullptr || !Target->bAlive || Target->bRetreating)
			{
				Defender.LostTargetTime += DeltaTime;
				if (Defender.LostTargetTime >= 1.0f)
				{
					Defender.State = EDungeonDefenderState::ReturnHome;
					Defender.TargetInvaderId = -1;
					Defender.Path.Reset();
					Defender.PathIndex = 0;
				}
			}
			else if (Defender.Health < Defender.MaxHealth * 0.3f)
			{
				Defender.bFallingBack = true;
				Defender.State = EDungeonDefenderState::ReturnHome;
				Defender.TargetInvaderId = -1;
				Defender.Path.Reset();
				Defender.PathIndex = 0;
				PushFloating(Defender.Location + FVector(0.0f, 0.0f, 220.0f), TEXT("Falling back!"), FLinearColor(1.0f, 0.5f, 0.3f));
				PushLog(FString::Printf(TEXT("%s is badly hurt and falls back to recover."), *Defender.Name));
				SetWillText(TEXT("Will: A defender is hurt and pulling back to recover."));
			}
			else
			{
				Defender.LostTargetTime = 0.0f;
				const float DistHome = Dist2D(Defender.Location, Defender.HomeLocation);
				if (Dist2D(Target->Location, Defender.HomeLocation) > (7.0f * CellSize + Defender.Tier * CellSize) || DistHome > 9.0f * CellSize)
				{
					Defender.OutOfLeashTime += DeltaTime;
				}
				else
				{
					Defender.OutOfLeashTime = 0.0f;
				}
				if (Defender.OutOfLeashTime > 7.0f)
				{
					Defender.State = EDungeonDefenderState::ReturnHome;
					Defender.TargetInvaderId = -1;
					Defender.Path.Reset();
					Defender.PathIndex = 0;
					PushLog(FString::Printf(TEXT("%s gives up the chase and returns to guard."), *Defender.Name));
				}
				else
				{
					const FVector ToTarget = Target->Location - Defender.Location;
					const float Dist = Dist2D(Defender.Location, Target->Location);
					Yaw = ToTarget.Rotation().Yaw;
					if (Dist <= AttackRange)
					{
						if (Defender.AttackTimer <= 0.0f)
						{
							Defender.AttackTimer = Defender.AttackInterval;
							Defender.LungeTime = 0.18f;
							PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Combat/5__1_.5__1_"), 0.32f, FMath::FRandRange(0.9f, 1.15f));
							DamageInvader(*Target, Defender.Damage, Defender.Location);
							if (!Target->bAlive)
							{
								Defender.TargetInvaderId = -1;
								Defender.State = EDungeonDefenderState::ReturnHome;
								Defender.Path.Reset();
								Defender.PathIndex = 0;
							}
						}
					}
					else
					{
						const int32 TargetCell = CellFromLocation(Target->Location);
						if (TargetCell >= 0 && (Defender.Path.Num() == 0 || Defender.Path.Last() != TargetCell || Defender.PathIndex >= Defender.Path.Num()))
						{
							TArray<int32> NewPath;
							if (Defender.CurrentCell >= 0 && FindPath(Defender.CurrentCell, TargetCell, NewPath))
							{
								Defender.Path = MoveTemp(NewPath);
								Defender.PathIndex = Defender.Path.Num() > 1 ? 1 : 0;
							}
						}
						FVector MoveTarget = Target->Location;
						if (Defender.FlankAngle != 0.0f && Dist > AttackRange * 1.5f)
						{
							FVector FromTarget = Defender.Location - Target->Location;
							FromTarget.Z = 0.0f;
							MoveTarget = Target->Location + FromTarget.RotateAngleAxis(Defender.FlankAngle, FVector::UpVector);
						}
						if (Defender.Path.IsValidIndex(Defender.PathIndex) && Dist > 2.0f * CellSize)
						{
							MoveTarget = CellToWorld(Defender.Path[Defender.PathIndex]);
							if (Dist2D(Defender.Location, MoveTarget) <= 22.0f)
							{
								++Defender.PathIndex;
								if (Defender.Path.IsValidIndex(Defender.PathIndex))
								{
									MoveTarget = CellToWorld(Defender.Path[Defender.PathIndex]);
								}
							}
						}
						FVector StepDir = MoveTarget - Defender.Location;
						StepDir.Z = 0.0f;
						if (StepDir.Normalize())
						{
							Defender.Location += StepDir * Speed * DeltaTime;
							Yaw = StepDir.Rotation().Yaw;
						}
					}
				}
			}
		}

		if (Defender.State == EDungeonDefenderState::ReturnHome)
		{
			const float DistHome = Dist2D(Defender.Location, Defender.HomeLocation);
			if (DistHome <= 60.0f)
			{
				Defender.Location = Defender.HomeLocation;
				Defender.Path.Reset();
				Defender.PathIndex = 0;
				if (!Defender.bFallingBack || Defender.Health >= Defender.MaxHealth * 0.6f)
				{
					Defender.bFallingBack = false;
					Defender.State = EDungeonDefenderState::Guard;
				}
			}
			else
			{
				if (Defender.Path.Num() == 0 || Defender.Path.Last() != Defender.GuardCell || Defender.PathIndex >= Defender.Path.Num())
				{
					TArray<int32> NewPath;
					if (Defender.CurrentCell >= 0 && FindPath(Defender.CurrentCell, Defender.GuardCell, NewPath))
					{
						Defender.Path = MoveTemp(NewPath);
						Defender.PathIndex = Defender.Path.Num() > 1 ? 1 : 0;
					}
				}
				FVector MoveTarget = Defender.HomeLocation;
				if (Defender.Path.IsValidIndex(Defender.PathIndex))
				{
					MoveTarget = CellToWorld(Defender.Path[Defender.PathIndex]);
					if (Dist2D(Defender.Location, MoveTarget) <= 22.0f)
					{
						++Defender.PathIndex;
						if (Defender.Path.IsValidIndex(Defender.PathIndex))
						{
							MoveTarget = CellToWorld(Defender.Path[Defender.PathIndex]);
						}
					}
				}
				FVector StepDir = MoveTarget - Defender.Location;
				StepDir.Z = 0.0f;
				if (StepDir.Normalize())
				{
					Defender.Location += StepDir * Speed * DeltaTime;
					Yaw = StepDir.Rotation().Yaw;
				}
			}
		}
		else if (Defender.State == EDungeonDefenderState::Guard)
		{
			Defender.Location = Defender.HomeLocation;
			if (Defender.Health < Defender.MaxHealth)
			{
				Defender.Health = FMath::Min(Defender.MaxHealth, Defender.Health + 0.8f * DeltaTime);
			}
		}

		if (Comp != nullptr)
		{
			const float Lunge = Defender.LungeTime > 0.0f ? FMath::Sin((0.18f - Defender.LungeTime) / 0.18f * PI) * 42.0f : 0.0f;
			const FVector Forward = FRotationMatrix(FRotator(0.0f, Yaw, 0.0f)).GetUnitAxis(EAxis::X);
			const float Time = World->GetTimeSeconds();
			const FVector Bob(0.0f, 0.0f, FMath::Sin(Time * 2.0f + DefenderIndex) * 2.5f);
			Comp->SetWorldLocation(Defender.Location + Forward * Lunge + Bob);
			Comp->SetWorldRotation(FRotator(Defender.HitFlash * 9.0f, Yaw, 0.0f));
		}
	}

	for (int32 RemoveIdx = RemoveStates.Num() - 1; RemoveIdx >= 0; --RemoveIdx)
	{
		const int32 StateIndex = RemoveStates[RemoveIdx];
		if (!DefenderStates.IsValidIndex(StateIndex))
		{
			continue;
		}
		USkeletalMeshComponent* Comp = DefenderStates[StateIndex].Component.Get();
		const TArray<void*> Comps = ReadObjectArrayRaw(TEXT("MonsterComps"));
		for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
		{
			if (static_cast<UObject*>(Comps[CompIndex]) == Comp)
			{
				CallGridOneIntVoid(TEXT("RemoveMonsterAt"), TEXT("Index"), CompIndex);
				break;
			}
		}
		DefenderStates.RemoveAt(StateIndex);
	}
}

void UDungeonMetaSubsystem::TickTraps(const float DeltaTime)
{
	UWorld* World = GetWorld();
	if (World == nullptr || !bGridBound)
	{
		return;
	}
	for (TPair<int32, float>& Pair : TrapCooldowns)
	{
		Pair.Value = FMath::Max(0.0f, Pair.Value - DeltaTime);
	}
	TArray<int32> LiveInvaders;
	for (int32 Index = 0; Index < Invaders.Num(); ++Index)
	{
		if (Invaders[Index].bAlive && !Invaders[Index].bRetreating && Invaders[Index].StunTime <= 0.0f)
		{
			LiveInvaders.Add(Index);
		}
	}
	auto NearestInvader = [this, &LiveInvaders](const FVector& From, const float MaxDistance)
	{
		int32 Best = -1;
		float BestDist = MaxDistance;
		for (const int32 Index : LiveInvaders)
		{
			const float Dist = Dist2D(Invaders[Index].Location, From);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				Best = Index;
			}
		}
		return Best;
	};
	auto DamageRoom = [this, World](const FVector& Center, const float Radius, const float Damage, const float Stun, const FLinearColor& Color)
	{
		for (FDungeonInvaderState& Invader : Invaders)
		{
			if (!Invader.bAlive || Invader.bRetreating)
			{
				continue;
			}
			if (Dist2D(Invader.Location, Center) <= Radius)
			{
				if (Stun > 0.0f)
				{
					Invader.StunTime = FMath::Max(Invader.StunTime, Stun);
					Invader.Status = TEXT("Stunned");
				}
				DamageInvader(Invader, Damage, Center);
			}
		}
		DrawDebugSphere(World, Center + FVector(0.0f, 0.0f, 60.0f), Radius, 18, Color.ToFColor(true), false, 0.35f, 0, 3.0f);
	};

	for (int32 Cell = 0; Cell < Placed.Num(); ++Cell)
	{
		const int32 ItemId = Placed[Cell] > 0 ? Placed[Cell] - 1 : -1;
		if (ItemId < 0 || BrokenItemsThisRaid.Contains(Cell))
		{
			continue;
		}
		const FVector Loc = CellToWorld(Cell);
		const int32 Room = RoomId.IsValidIndex(Cell) ? RoomId[Cell] : 0;
		if (ItemId == 11 && Room > 0 && !PoweredRooms.Contains(Room))
		{
			PoweredRooms.Add(Room);
			ShowBanner(FString::Printf(TEXT("Ley Conduit powers room %d"), Room), 3.5f);
			PushLog(FString::Printf(TEXT("Ley Conduit activated room %d"), Room));
		}
		if (LiveInvaders.Num() == 0)
		{
			continue;
		}
		const int32 Nearest = NearestInvader(Loc, 7.5f * CellSize);
		if (Nearest < 0)
		{
			continue;
		}
		FDungeonInvaderState& Target = Invaders[Nearest];
		if (ItemId == 3)
		{
			if (!TriggeredTrapsThisRaid.Contains(Cell) && Dist2D(Target.Location, Loc) <= 1.5f * CellSize)
			{
				TriggeredTrapsThisRaid.Add(Cell);
				LearnedTrapCells.Add(Cell);
				PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Elemental/2__1_.2__1_"), 0.75f);
				DamageRoom(Loc, 2.2f * CellSize, 22.0f + CoreLevel * 1.5f, 1.2f, FLinearColor(0.3f, 0.9f, 1.0f));
				ShowBanner(TEXT("Resonance Plate triggered - pulse stuns nearby invaders!"), 3.5f);
				PushLog(FString::Printf(TEXT("Resonance Plate at cell %d triggered"), Cell));
				SetWillText(TEXT("Will: The plate sang, and the raiders stumbled."));
				if (bTutorialActive && TutorialStep <= 5) { TutorialStep = 6; }
			}
		}
		else if (ItemId == 15)
		{
			for (FDungeonInvaderState& Invader : Invaders)
			{
				if (Invader.bAlive && !Invader.bRetreating && Dist2D(Invader.Location, Loc) <= 1.7f * CellSize)
				{
					Invader.SlowTime = FMath::Max(Invader.SlowTime, 2.5f);
					Invader.SlowFactor = 0.42f;
					LearnedTrapCells.Add(Cell);
					if (Invader.Status != TEXT("Slowed by Drag Lattice"))
					{
						Invader.Status = TEXT("Slowed by Drag Lattice");
					}
				}
			}
			DrawDebugSphere(World, Loc + FVector(0.0f, 0.0f, 30.0f), 1.7f * CellSize, 14, FColor(80, 160, 255), false, 0.12f, 0, 2.0f);
		}
		else if (ItemId == 4)
		{
			for (FDungeonInvaderState& Invader : Invaders)
			{
				if (!Invader.bAlive || Invader.bRetreating)
				{
					continue;
				}
				const float Dist = Dist2D(Invader.Location, Loc);
				if (Dist <= 4.2f * CellSize && Dist > 1.0f)
				{
					FVector Pull = Loc - Invader.Location;
					Pull.Z = 0.0f;
					Pull.Normalize();
					Invader.Location += Pull * 185.0f * DeltaTime;
					Invader.Health = FMath::Max(0.0f, Invader.Health - 6.0f * DeltaTime);
					Invader.HitFlash = FMath::Max(Invader.HitFlash, 0.4f);
					LearnedTrapCells.Add(Cell);
					Invader.Status = TEXT("Pulled by Gravity Well");
					if (Invader.Health <= 0.0f)
					{
						KillInvader(Invader);
					}
				}
			}
			DrawDebugSphere(World, Loc + FVector(0.0f, 0.0f, 35.0f), 4.2f * CellSize, 16, FColor(150, 60, 255), false, 0.08f, 0, 2.0f);
		}
		else if (ItemId == 2)
		{
			float& Cooldown = TrapCooldowns.FindOrAdd(Cell, 0.0f);
			if (Cooldown <= 0.0f)
			{
				const int32 BeamTarget = NearestInvader(Loc, 7.0f * CellSize);
				if (BeamTarget >= 0)
				{
					const FVector HitPoint = Invaders[BeamTarget].Location + FVector(0.0f, 0.0f, 110.0f);
					FVector MirrorLoc = FVector::ZeroVector;
					bool bHasMirror = false;
					for (int32 Probe = 0; Probe < Placed.Num(); ++Probe)
					{
						if (Probe != Cell && Placed[Probe] == 15 && Dist2D(CellToWorld(Probe), Loc) <= 4.0f * CellSize && Dist2D(CellToWorld(Probe), HitPoint) <= 6.0f * CellSize)
						{
							MirrorLoc = CellToWorld(Probe) + FVector(0.0f, 0.0f, 110.0f);
							bHasMirror = true;
							break;
						}
					}
					Cooldown = 1.6f;
					LearnedTrapCells.Add(Cell);
					PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Elemental/2__1_.2__1_"), 0.55f);
					DrawDebugLine(World, Loc + FVector(0.0f, 0.0f, 110.0f), bHasMirror ? MirrorLoc : HitPoint, FColor(80, 210, 255), false, 0.22f, 0, 6.0f);
					DamageInvader(Invaders[BeamTarget], 14.0f, Loc);
					if (bHasMirror)
					{
						int32 Second = -1;
						float BestSecond = 5.0f * CellSize;
						for (int32 Probe = 0; Probe < LiveInvaders.Num(); ++Probe)
						{
							const int32 Idx = LiveInvaders[Probe];
							if (Idx == BeamTarget || !Invaders[Idx].bAlive)
							{
								continue;
							}
							const float Dist = Dist2D(Invaders[Idx].Location, MirrorLoc);
							if (Dist < BestSecond)
							{
								BestSecond = Dist;
								Second = Idx;
							}
						}
						if (Second >= 0)
						{
							const FVector SecondPoint = Invaders[Second].Location + FVector(0.0f, 0.0f, 110.0f);
							DrawDebugLine(World, MirrorLoc, SecondPoint, FColor(160, 220, 255), false, 0.22f, 0, 5.0f);
							DamageInvader(Invaders[Second], 10.0f, MirrorLoc);
							PushFloating(MirrorLoc + FVector(0.0f, 0.0f, 80.0f), TEXT("Beam bent!"), FLinearColor(0.4f, 0.9f, 1.0f));
							PushLog(FString::Printf(TEXT("Prism Beam bent at Mirror Pillar and hit %s"), *Invaders[Second].Name));
						}
					}
					PushLog(FString::Printf(TEXT("Prism Beam hit %s for 14"), *Invaders[BeamTarget].Name));
				}
			}
		}
		else if (ItemId == 5)
		{
			float& Cooldown = TrapCooldowns.FindOrAdd(Cell, 0.0f);
			if (Cooldown <= 0.0f && Dist2D(Target.Location, Loc) <= 5.5f * CellSize)
			{
				Cooldown = 3.6f;
				LearnedTrapCells.Add(Cell);
				DamageInvader(Target, 24.0f, Loc);
				DrawDebugLine(World, Loc + FVector(0.0f, 0.0f, 80.0f), Target.Location + FVector(0.0f, 0.0f, 80.0f), FColor(255, 170, 60), false, 0.25f, 0, 8.0f);
				PushLog(FString::Printf(TEXT("Runaway Cart slams %s for 24"), *Target.Name));
			}
		}
		else if (ItemId == 9)
		{
			float& Cooldown = TrapCooldowns.FindOrAdd(Cell, 0.0f);
			const bool bPowered = Room > 0 && PoweredRooms.Contains(Room);
			if (Cooldown <= 0.0f)
			{
				const float Radius = 3.6f * CellSize;
				bool bAny = false;
				for (FDungeonInvaderState& Invader : Invaders)
				{
					if (Invader.bAlive && !Invader.bRetreating && Dist2D(Invader.Location, Loc) <= Radius)
					{
						Invader.StunTime = FMath::Max(Invader.StunTime, bPowered ? 4.5f : 3.0f);
						Invader.Status = TEXT("Asleep (Spores)");
						bAny = true;
					}
				}
				if (bAny)
				{
					LearnedTrapCells.Add(Cell);
					Cooldown = bPowered ? 4.8f : 6.5f;
					PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Elemental/2__1_.2__1_"), 0.55f);
					DrawDebugSphere(World, Loc + FVector(0.0f, 0.0f, 70.0f), Radius, 18, FColor(100, 230, 120), false, 0.4f, 0, 2.0f);
					ShowBanner(TEXT("Spore Generator releases sleeping spores!"), 3.5f);
					PushLog(FString::Printf(TEXT("Spore Generator put nearby invaders to sleep for %.1fs"), bPowered ? 4.5f : 3.0f));
				}
			}
		}
		else if (ItemId == 13)
		{
			for (FDungeonInvaderState& Invader : Invaders)
			{
				if (Invader.bAlive && !Invader.bRetreating && Dist2D(Invader.Location, Loc) <= 3.6f * CellSize)
				{
					Invader.Health = FMath::Max(0.0f, Invader.Health - 5.0f * DeltaTime);
					Invader.Status = TEXT("Drained by Siphon Font");
					LearnedTrapCells.Add(Cell);
					AddMana(1.2f * DeltaTime);
					if (Invader.Health <= 0.0f)
					{
						KillInvader(Invader);
					}
				}
			}
			DrawDebugSphere(World, Loc + FVector(0.0f, 0.0f, 50.0f), 3.6f * CellSize, 12, FColor(200, 70, 255), false, 0.08f, 0, 2.0f);
		}
		else if (ItemId == 7 || ItemId == 8)
		{
			float& Cooldown = TrapCooldowns.FindOrAdd(Cell, 0.0f);
			const bool bSentinel = ItemId == 8;
			if (Cooldown <= 0.0f)
			{
				const int32 TargetIdx = NearestInvader(Loc, (bSentinel ? 6.5f : 3.2f) * CellSize);
				if (TargetIdx >= 0)
				{
					Cooldown = bSentinel ? 1.2f : 1.5f;
					LearnedTrapCells.Add(Cell);
					const float Dmg = bSentinel ? 12.0f : 18.0f;
					DamageInvader(Invaders[TargetIdx], Dmg, Loc);
					DrawDebugLine(World, Loc + FVector(0.0f, 0.0f, 110.0f), Invaders[TargetIdx].Location + FVector(0.0f, 0.0f, 110.0f), bSentinel ? FColor(80, 180, 255) : FColor(255, 150, 50), false, 0.18f, 0, 5.0f);
					PushLog(FString::Printf(TEXT("%s strikes %s for %.0f"), bSentinel ? TEXT("Shard Sentinel") : TEXT("Unshackled Golem"), *Invaders[TargetIdx].Name, Dmg));
				}
			}
		}
	}

	// Meta items from the staging catalog.
	int32 ExitCell = -1;
	for (const FDungeonMetaItem& Item : MetaItems)
	{
		if (Item.ItemId == 106 && Item.bActive && !Item.bBroken)
		{
			ExitCell = Item.Cell;
			break;
		}
	}
	for (FDungeonMetaItem& Item : MetaItems)
	{
		if (!Item.bActive || Item.bBroken)
		{
			continue;
		}
		const FVector Loc = CellToWorld(Item.Cell);
		if (Item.ItemId == 103)
		{
			if (RaidPhase == EDungeonRaidPhase::Active)
			{
				CoreHealth = FMath::Min(MaxCoreHealth, CoreHealth + 1.5f * DeltaTime);
				for (FDungeonDefenderState& Defender : DefenderStates)
				{
					if (!Defender.bDead && Dist2D(Defender.Location, Loc) <= 4.5f * CellSize)
					{
						Defender.Health = FMath::Min(Defender.MaxHealth, Defender.Health + 2.5f * DeltaTime);
					}
				}
				DrawDebugSphere(World, Loc + FVector(0.0f, 0.0f, 50.0f), 90.0f, 12, FColor(90, 255, 140), false, 0.08f, 0, 2.0f);
			}
		}
		else if (LiveInvaders.Num() == 0)
		{
			continue;
		}
		else if (Item.ItemId == 100)
		{
			float& Cooldown = TrapCooldowns.FindOrAdd(Item.Cell + 10000, 0.0f);
			if (Cooldown <= 0.0f)
			{
				const int32 TargetIdx = NearestInvader(Loc, 1.5f * CellSize);
				if (TargetIdx >= 0)
				{
					Cooldown = 1.9f;
					LearnedTrapCells.Add(Item.Cell);
					DamageInvader(Invaders[TargetIdx], 25.0f, Loc);
					DrawDebugLine(World, Loc + FVector(0.0f, 0.0f, 80.0f), Invaders[TargetIdx].Location + FVector(0.0f, 0.0f, 100.0f), FColor(190, 90, 255), false, 0.2f, 0, 6.0f);
					PushLog(FString::Printf(TEXT("Mimic bites %s for 25"), *Invaders[TargetIdx].Name));
				}
			}
		}
		else if (Item.ItemId == 105 && ExitCell >= 0)
		{
			float& Cooldown = TrapCooldowns.FindOrAdd(Item.Cell + 10000, 0.0f);
			if (Cooldown <= 0.0f)
			{
				const int32 TargetIdx = NearestInvader(Loc, 1.4f * CellSize);
				if (TargetIdx >= 0)
				{
					Cooldown = 3.0f;
					LearnedTrapCells.Add(Item.Cell);
					FDungeonInvaderState& Inv = Invaders[TargetIdx];
					Inv.Location = CellToWorld(ExitCell);
					Inv.Cell = ExitCell;
					Inv.Path.Reset();
					Inv.PathIndex = 0;
					Inv.StunTime = FMath::Max(Inv.StunTime, 1.2f);
					Inv.Status = TEXT("Teleported by Displacement Glyph");
					DrawDebugLine(World, Loc + FVector(0.0f, 0.0f, 70.0f), CellToWorld(ExitCell) + FVector(0.0f, 0.0f, 70.0f), FColor(220, 80, 255), false, 0.3f, 0, 8.0f);
					ShowBanner(TEXT("Displacement Glyph relocates an invader!"), 3.0f);
					PushLog(FString::Printf(TEXT("Displacement Glyph moved %s to cell %d"), *Inv.Name, ExitCell));
				}
			}
		}
	}
}

void UDungeonMetaSubsystem::TickInvaders(const float DeltaTime)
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	const float AttackRange = FMath::Max(125.0f, CellSize * 0.58f);
	auto CellFromLocation = [this](const FVector& Location)
	{
		if (GridSide <= 0)
		{
			return -1;
		}
		const float Half = (GridSide - 1) * 0.5f;
		const int32 CX = FMath::RoundToInt((Location.X - GridLocation.X) / CellSize + Half);
		const int32 CY = FMath::RoundToInt((Location.Y - GridLocation.Y) / CellSize + Half);
		if (CX < 0 || CY < 0 || CX >= GridSide || CY >= GridSide)
		{
			return -1;
		}
		return CY * GridSide + CX;
	};

	FVector PartyCenter = FVector::ZeroVector;
	int32 PartyCount = 0;
	for (const FDungeonInvaderState& Other : Invaders)
	{
		if (Other.bAlive && !Other.bRetreating)
		{
			PartyCenter += Other.Location;
			++PartyCount;
		}
	}
	if (PartyCount > 0)
	{
		PartyCenter /= static_cast<float>(PartyCount);
	}
	const FVector CoreLoc = CellToWorld(CoreCell);

	for (int32 Index = 0; Index < Invaders.Num(); ++Index)
	{
		FDungeonInvaderState& Inv = Invaders[Index];
		Inv.LungeTime = FMath::Max(0.0f, Inv.LungeTime - DeltaTime);
		Inv.HitFlash = FMath::Max(0.0f, Inv.HitFlash - DeltaTime * 3.2f);

		if (!Inv.bAlive)
		{
			Inv.DeathTime += DeltaTime;
			if (Inv.Actor.IsValid())
			{
				Inv.Actor->SetFallProgress(FMath::Clamp(Inv.DeathTime / 0.45f, 0.0f, 1.0f));
				Inv.Actor->SetHitFlash(FMath::Max(0.0f, 1.0f - Inv.DeathTime * 2.0f));
			}
			continue;
		}
		if (Inv.bRetreating)
		{
			Inv.RaidAge += DeltaTime;
			const FVector RetreatFromCore = CellToWorld(CoreCell);
			FVector Away = Inv.Location - RetreatFromCore;
			Away.Z = 0.0f;
			if (!Away.Normalize())
			{
				Away = FVector(1.0f, 0.0f, 0.0f);
			}
			Inv.Location += Away * Inv.MoveSpeed * 0.85f * DeltaTime;
			if (Inv.Actor.IsValid())
			{
				Inv.Actor->SetActorLocation(Inv.Location);
				Inv.Actor->SetActorRotation(Away.Rotation());
				Inv.Actor->SetLungeOffset(Away, 0.0f);
				Inv.Actor->SetHitFlash(FMath::Max(0.0f, 1.0f - Inv.RaidAge * 2.0f));
			}
			continue;
		}

		Inv.RaidAge += DeltaTime;
		Inv.AttackTimer = FMath::Max(0.0f, Inv.AttackTimer - DeltaTime);
		if (Inv.StunTime > 0.0f)
		{
			Inv.StunTime = FMath::Max(0.0f, Inv.StunTime - DeltaTime);
			Inv.Status = TEXT("Asleep / stunned");
			if (Inv.Actor.IsValid())
			{
				Inv.Actor->SetActorLocation(Inv.Location);
				Inv.Actor->SetLungeOffset(FVector::ZeroVector, 0.0f);
				Inv.Actor->SetHitFlash(Inv.HitFlash);
			}
			continue;
		}
		if (Inv.SlowTime > 0.0f)
		{
			Inv.SlowTime = FMath::Max(0.0f, Inv.SlowTime - DeltaTime);
			if (Inv.SlowTime <= 0.0f)
			{
				Inv.SlowFactor = 1.0f;
			}
		}

		const int32 NewCell = CellFromLocation(Inv.Location);
		if (NewCell >= 0 && NewCell != Inv.Cell)
		{
			Inv.LastCell = Inv.Cell;
			Inv.Cell = NewCell;
			Inv.Path.Reset();
			Inv.PathIndex = 0;
		}

		bool bNeedTarget = true;
		if (Inv.AttackTargetKind == 2)
		{
			if (DefenderStates.IsValidIndex(Inv.TargetCell) && !DefenderStates[Inv.TargetCell].bDead)
			{
				bNeedTarget = false;
			}
			else
			{
				Inv.AttackTargetKind = 0;
				Inv.TargetCell = CoreCell;
				Inv.Path.Reset();
				Inv.PathIndex = 0;
			}
		}
		else if (Inv.AttackTargetKind == 1)
		{
			const int32 DeviceId = Placed.IsValidIndex(Inv.TargetCell) && Placed[Inv.TargetCell] > 0 ? Placed[Inv.TargetCell] - 1 : -1;
			if ((DeviceId == 7 || DeviceId == 8 || DeviceId == 12) && !BrokenItemsThisRaid.Contains(Inv.TargetCell))
			{
				bNeedTarget = false;
			}
			else
			{
				Inv.AttackTargetKind = 0;
				Inv.TargetCell = CoreCell;
				Inv.Path.Reset();
				Inv.PathIndex = 0;
			}
		}
		else if (Inv.AttackTargetKind == 3)
		{
			if (Placed.IsValidIndex(Inv.TargetCell) && Placed[Inv.TargetCell] == 7 && !ConsumedBaitsThisRaid.Contains(Inv.TargetCell))
			{
				bNeedTarget = false;
			}
			else
			{
				Inv.AttackTargetKind = 0;
				Inv.TargetCell = CoreCell;
				Inv.Path.Reset();
				Inv.PathIndex = 0;
			}
		}
		else if (Inv.AttackTargetKind == 4)
		{
			const FDungeonMetaItem* Lure = MetaItems.FindByPredicate([&Inv](const FDungeonMetaItem& Item) { return Item.Cell == Inv.TargetCell && (Item.ItemId == 107 || Item.ItemId == 108) && Item.bActive && !Item.bBroken; });
			if (Lure == nullptr)
			{
				Inv.AttackTargetKind = 0;
				Inv.TargetCell = CoreCell;
				Inv.Path.Reset();
				Inv.PathIndex = 0;
			}
			else
			{
				bNeedTarget = false;
			}
		}

		if (bNeedTarget)
		{
			int32 LureCell = -1;
			int32 LureKind = 0;
			float BestLure = TNumericLimits<float>::Max();
			for (int32 Cell = 0; Cell < Placed.Num(); ++Cell)
			{
				if (Placed[Cell] == 7 && !ConsumedBaitsThisRaid.Contains(Cell))
				{
					const float Dist = Dist2D(Inv.Location, CellToWorld(Cell));
					if (Dist <= 4.5f * CellSize && Dist < BestLure)
					{
						BestLure = Dist;
						LureCell = Cell;
						LureKind = 3;
					}
				}
			}
			for (const FDungeonMetaItem& Item : MetaItems)
			{
				if (Item.ItemId == 107 || Item.ItemId == 108)
				{
					if (!Item.bActive || Item.bBroken)
					{
						continue;
					}
					const float Range = (Item.ItemId == 108 ? 8.0f : 5.5f) * CellSize;
					const float Dist = Dist2D(Inv.Location, CellToWorld(Item.Cell));
					if (Dist <= Range && Dist < BestLure)
					{
						BestLure = Dist;
						LureCell = Item.Cell;
						LureKind = 4;
					}
				}
			}
			if (LureCell >= 0)
			{
				Inv.AttackTargetKind = LureKind;
				Inv.TargetCell = LureCell;
				Inv.Path.Reset();
				Inv.PathIndex = 0;
			}
			else
			{
				int32 BestDefender = -1;
				float BestDefenderDist = AttackRange * 1.35f;
				for (int32 DefenderIdx = 0; DefenderIdx < DefenderStates.Num(); ++DefenderIdx)
				{
					const FDungeonDefenderState& Defender = DefenderStates[DefenderIdx];
					if (Defender.bDead)
					{
						continue;
					}
					const float Dist = Dist2D(Defender.Location, Inv.Location);
					if (Dist < BestDefenderDist)
					{
						BestDefenderDist = Dist;
						BestDefender = DefenderIdx;
					}
				}
				if (BestDefender >= 0)
				{
					Inv.AttackTargetKind = 2;
					Inv.TargetCell = BestDefender;
				}
				else
				{
					int32 DeviceCell = -1;
					float BestDevice = 2.8f * CellSize;
					for (int32 Cell = 0; Cell < Placed.Num(); ++Cell)
					{
						const int32 DeviceId = Placed[Cell] > 0 ? Placed[Cell] - 1 : -1;
						if ((DeviceId == 7 || DeviceId == 8 || DeviceId == 12) && !BrokenItemsThisRaid.Contains(Cell))
						{
							const float Dist = Dist2D(CellToWorld(Cell), Inv.Location);
							if (Dist < BestDevice)
							{
								BestDevice = Dist;
								DeviceCell = Cell;
							}
						}
					}
					if (DeviceCell >= 0)
					{
						Inv.AttackTargetKind = 1;
						Inv.TargetCell = DeviceCell;
					}
					else
					{
						Inv.AttackTargetKind = 0;
						Inv.TargetCell = CoreCell;
					}
				}
			}
		}

		int32 GoalCell = CoreCell;
		FVector GoalLoc = CellToWorld(CoreCell);
		FString DesiredStatus = TEXT("Advancing to the core");
		if (Inv.AttackTargetKind == 1)
		{
			GoalCell = Inv.TargetCell;
			GoalLoc = CellToWorld(GoalCell);
			DesiredStatus = FString::Printf(TEXT("Breaking %s"), *ItemNameForId(Placed.IsValidIndex(GoalCell) && Placed[GoalCell] > 0 ? Placed[GoalCell] - 1 : -1));
		}
		else if (Inv.AttackTargetKind == 2)
		{
			if (DefenderStates.IsValidIndex(Inv.TargetCell))
			{
				GoalLoc = DefenderStates[Inv.TargetCell].Location;
				GoalCell = CellFromLocation(GoalLoc);
				DesiredStatus = FString::Printf(TEXT("Fighting %s"), *DefenderStates[Inv.TargetCell].Name);
			}
			else
			{
				Inv.AttackTargetKind = 0;
				Inv.TargetCell = CoreCell;
			}
		}
		else if (Inv.AttackTargetKind == 3)
		{
			GoalCell = Inv.TargetCell;
			GoalLoc = CellToWorld(GoalCell);
			DesiredStatus = TEXT("Lured by Loot Bait");
		}
		else if (Inv.AttackTargetKind == 4)
		{
			GoalCell = Inv.TargetCell;
			GoalLoc = CellToWorld(GoalCell);
			DesiredStatus = TEXT("Chasing a mirage");
		}

		float Speed = Inv.MoveSpeed * (Inv.SlowTime > 0.0f ? Inv.SlowFactor : 1.0f);
		for (const FDungeonMetaItem& Item : MetaItems)
		{
			if (Item.ItemId == 101 && Item.bActive && !Item.bBroken && Dist2D(Inv.Location, CellToWorld(Item.Cell)) <= 1.6f * CellSize)
			{
				Speed *= 0.55f;
				break;
			}
		}
		if (PartyCount > 1 && Inv.AttackTargetKind == 0)
		{
			const float MyDist = Dist2D(Inv.Location, CoreLoc);
			const float CenterDist = Dist2D(PartyCenter, CoreLoc);
			if (MyDist < CenterDist - 2.2f * CellSize)
			{
				Speed = 0.0f;
				DesiredStatus = TEXT("Holding formation with the party");
			}
			else if (MyDist > CenterDist + 2.2f * CellSize)
			{
				Speed *= 1.15f;
				DesiredStatus = TEXT("Catching up with the party");
			}
		}
		float FacingYaw = Inv.Actor.IsValid() ? Inv.Actor->GetActorRotation().Yaw : 0.0f;
		const float DistGoal = Dist2D(Inv.Location, GoalLoc);

		if (Inv.AttackTargetKind == 2)
		{
			FVector Dir = GoalLoc - Inv.Location;
			Dir.Z = 0.0f;
			const float Len = Dir.Size();
			if (Len > 1.0f)
			{
				Dir /= Len;
				FacingYaw = Dir.Rotation().Yaw;
				if (Len > AttackRange * 0.88f)
				{
					Inv.Location += Dir * Speed * DeltaTime;
				}
			}
		}
		else
		{
			if (Inv.Path.Num() == 0 || Inv.Path.Last() != GoalCell || Inv.PathIndex >= Inv.Path.Num())
			{
				TArray<int32> NewPath;
				bool bFoundPath = false;
				const bool bAllowAvoid = (Inv.AttackTargetKind == 0 || Inv.AttackTargetKind == 1) && LearnedTrapCells.Num() > 0;
				if (bAllowAvoid)
				{
					bFoundPath = FindPathAvoiding(Inv.Cell, GoalCell, LearnedTrapCells, NewPath);
				}
				if (!bFoundPath)
				{
					bFoundPath = FindPath(Inv.Cell, GoalCell, NewPath);
				}
				if (bFoundPath)
				{
					Inv.Path = MoveTemp(NewPath);
					Inv.PathIndex = Inv.Path.Num() > 1 ? 1 : 0;
					if (bAllowAvoid)
					{
						DesiredStatus = TEXT("Routing around a known trap");
					}
				}
				else if (GoalCell != CoreCell)
				{
					TArray<int32> CorePath;
					if (FindPath(Inv.Cell, CoreCell, CorePath))
					{
						Inv.Path = MoveTemp(CorePath);
						Inv.PathIndex = Inv.Path.Num() > 1 ? 1 : 0;
						GoalCell = CoreCell;
						GoalLoc = CellToWorld(CoreCell);
						DesiredStatus = TEXT("Advancing to the core");
						Inv.AttackTargetKind = 0;
						Inv.TargetCell = CoreCell;
					}
					else
					{
						Inv.Path.Reset();
						Inv.PathIndex = 0;
					}
				}
				else
				{
					Inv.Path.Reset();
					Inv.PathIndex = 0;
				}
			}
			const bool bLureGoal = Inv.AttackTargetKind == 3 || Inv.AttackTargetKind == 4;
			const float StopDistance = bLureGoal ? AttackRange * 0.85f : AttackRange;
			if (Dist2D(Inv.Location, GoalLoc) > StopDistance)
			{
				FVector MoveTarget = GoalLoc;
				if (Inv.Path.IsValidIndex(Inv.PathIndex))
				{
					MoveTarget = CellToWorld(Inv.Path[Inv.PathIndex]);
					if (Dist2D(Inv.Location, MoveTarget) <= 20.0f)
					{
						++Inv.PathIndex;
						if (Inv.Path.IsValidIndex(Inv.PathIndex))
						{
							MoveTarget = CellToWorld(Inv.Path[Inv.PathIndex]);
						}
					}
				}
				FVector Dir = MoveTarget - Inv.Location;
				Dir.Z = 0.0f;
				if (Dir.Normalize())
				{
					Inv.Location += Dir * Speed * DeltaTime;
					FacingYaw = Dir.Rotation().Yaw;
				}
			}
		}

		const float UpdatedDist = Dist2D(Inv.Location, GoalLoc);
		if (Inv.AttackTargetKind == 3)
		{
			if (UpdatedDist <= AttackRange)
			{
				ConsumedBaitsThisRaid.Add(Inv.TargetCell);
				ShowBanner(FString::Printf(TEXT("%s is lured into the Loot Bait and consumes it!"), *Inv.Name), 3.5f);
				PushLog(FString::Printf(TEXT("%s consumed Loot Bait at cell %d"), *Inv.Name, Inv.TargetCell));
				PushFloating(GoalLoc + FVector(0.0f, 0.0f, 130.0f), TEXT("Bait consumed!"), FLinearColor(1.0f, 0.8f, 0.2f));
				Inv.AttackTargetKind = 0;
				Inv.TargetCell = CoreCell;
				Inv.Path.Reset();
				Inv.PathIndex = 0;
			}
		}
		else if (Inv.AttackTargetKind == 4)
		{
			if (UpdatedDist <= AttackRange)
			{
				for (FDungeonMetaItem& Item : MetaItems)
				{
					if (Item.Cell == Inv.TargetCell && (Item.ItemId == 107 || Item.ItemId == 108) && Item.bActive && !Item.bBroken)
					{
						Item.bActive = false;
						Item.bBroken = true;
						if (Item.ItemId == 108)
						{
							Inv.StunTime = 2.0f;
							ShowBanner(TEXT("Decoy Core shattered - nearby attention staggers!"), 3.5f);
							PushFloating(GoalLoc + FVector(0.0f, 0.0f, 130.0f), TEXT("Decoy shattered!"), FLinearColor(1.0f, 0.35f, 0.4f));
						}
						else
						{
							ShowBanner(TEXT("Mirage Veil broken - the lure fades!"), 3.5f);
							PushFloating(GoalLoc + FVector(0.0f, 0.0f, 130.0f), TEXT("Veil broken!"), FLinearColor(1.0f, 0.55f, 0.85f));
						}
						PushLog(FString::Printf(TEXT("%s broke %s at cell %d"), *Inv.Name, *ItemNameForId(Item.ItemId), Item.Cell));
						break;
					}
				}
				Inv.AttackTargetKind = 0;
				Inv.TargetCell = CoreCell;
				Inv.Path.Reset();
				Inv.PathIndex = 0;
			}
		}
		else if (UpdatedDist <= AttackRange)
		{
			Inv.Status = DesiredStatus;
			if (Inv.AttackTimer <= 0.0f)
			{
				Inv.AttackTimer = Inv.AttackInterval;
				Inv.LungeTime = 0.18f;
				PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Weapon/4__1_.4__1_"), 0.3f, FMath::FRandRange(0.85f, 1.05f));
				if (Inv.AttackTargetKind == 0)
				{
					Inv.Status = TEXT("Attacking core");
					DamageCore(Inv.Damage, Inv.Location);
				}
				else if (Inv.AttackTargetKind == 1)
				{
					const int32 ItemCell = Inv.TargetCell;
					const int32 ItemId = Placed.IsValidIndex(ItemCell) && Placed[ItemCell] > 0 ? Placed[ItemCell] - 1 : -1;
					float& Health = PlacedItemHealth.FindOrAdd(ItemCell, 45.0f);
					Health -= Inv.Damage;
					PushFloating(GoalLoc + FVector(0.0f, 0.0f, 120.0f), FString::Printf(TEXT("%s -%.0f"), *ItemNameForId(ItemId), Inv.Damage), FLinearColor(1.0f, 0.55f, 0.25f));
					if (Health <= 0.0f)
					{
						BrokenItemsThisRaid.Add(ItemCell);
						if (ItemId == 12)
						{
							AddMana(40.0f);
							CallGridOneIntVoid(TEXT("RemoveItemAt"), TEXT("Cell"), ItemCell);
							ShowBanner(TEXT("Mana Reservoir shattered - it spills +40 Mana!"), 4.5f);
							PushLog(FString::Printf(TEXT("Mana Reservoir at cell %d broken: +40 Mana spilled"), ItemCell));
							SetWillText(TEXT("Will: The reservoir broke, and its mana floods back into your core."));
						}
						else if (ItemId == 7 || ItemId == 8)
						{
							if (TWeakObjectPtr<ADungeonCombatUnitActor>* Actor = TrapActors.Find(ItemCell))
							{
								if (Actor->IsValid())
								{
									(*Actor)->SetActorHiddenInGame(true);
								}
							}
							ShowBanner(FString::Printf(TEXT("%s destroyed - restored after the raid"), *ItemNameForId(ItemId)), 4.0f);
							PushLog(FString::Printf(TEXT("%s at cell %d destroyed for this raid (one-off purchase, restored after raid)"), *ItemNameForId(ItemId), ItemCell));
						}
						Inv.AttackTargetKind = 0;
						Inv.TargetCell = CoreCell;
						Inv.Path.Reset();
						Inv.PathIndex = 0;
					}
				}
				else if (Inv.AttackTargetKind == 2)
				{
					if (DefenderStates.IsValidIndex(Inv.TargetCell))
					{
						DamageDefender(DefenderStates[Inv.TargetCell], Inv.Damage);
						if (DefenderStates[Inv.TargetCell].bDead)
						{
							Inv.AttackTargetKind = 0;
							Inv.TargetCell = CoreCell;
							Inv.Path.Reset();
							Inv.PathIndex = 0;
						}
					}
				}
			}
		}
		else
		{
			Inv.Status = DesiredStatus;
		}

		if (Inv.Actor.IsValid())
		{
			Inv.Actor->SetActorLocation(Inv.Location);
			Inv.Actor->SetActorRotation(FRotator(0.0f, FacingYaw, 0.0f));
			const FVector Forward = FRotationMatrix(FRotator(0.0f, FacingYaw, 0.0f)).GetUnitAxis(EAxis::X);
			const float Lunge = Inv.LungeTime > 0.0f ? FMath::Sin((0.18f - Inv.LungeTime) / 0.18f * PI) * 38.0f : 0.0f;
			Inv.Actor->SetLungeOffset(Forward, Lunge);
			Inv.Actor->SetHitFlash(Inv.HitFlash);
		}
	}

	for (int32 Index = Invaders.Num() - 1; Index >= 0; --Index)
	{
		const bool bDeadDone = !Invaders[Index].bAlive && Invaders[Index].DeathTime > 1.3f;
		const bool bRetreatDone = Invaders[Index].bRetreating && Invaders[Index].RaidAge > 2.2f;
		if (bDeadDone || bRetreatDone)
		{
			if (Invaders[Index].Actor.IsValid())
			{
				Invaders[Index].Actor->Destroy();
			}
			Invaders.RemoveAt(Index);
		}
	}
}

void UDungeonMetaSubsystem::LoadEventPool()
{
	EventPool.Reset();
	auto Add = [this](const TCHAR* Key, const TCHAR* Title, const TCHAR* Desc, const TCHAR* Accept, const TCHAR* Decline, const bool bPlace, const int32 Tier, const bool bBane)
	{
		FDungeonEventDef& Def = EventPool.AddDefaulted_GetRef();
		Def.Key = FName(Key);
		Def.Title = Title;
		Def.Description = Desc;
		Def.ChoiceAccept = Accept;
		Def.ChoiceDecline = Decline;
		Def.bPlaceEvent = bPlace;
		Def.DungeonTier = Tier;
		Def.bBane = bBane;
		Def.Weight = 1.0f;
	};

	// 36 general events.
	Add(TEXT("ManaSurge"), TEXT("Mana Surge"), TEXT("A warm current swells through the stone and pools near the core."), TEXT("Channel it into the core"), TEXT("Let it dissipate"), false, 0, false);
	Add(TEXT("TaxCollector"), TEXT("The Tax Collector"), TEXT("A ledger-keeper from the mountain road demands a toll."), TEXT("Pay the tithe (-Mana, +Reputation)"), TEXT("Refuse (-Reputation)"), false, 0, true);
	Add(TEXT("WanderingHero"), TEXT("Wandering Hero"), TEXT("A lone champion tests the mountain's gate."), TEXT("Meet the challenge (-Core HP, +XP)"), TEXT("Bar the gate"), false, 1, true);
	Add(TEXT("MerchantCaravan"), TEXT("Merchant Caravan"), TEXT("Traders offer rare goods in exchange for safe passage."), TEXT("Welcome them (+Mana, +Reputation)"), TEXT("Wave them on"), false, 0, false);
	Add(TEXT("Tremor"), TEXT("Tremor"), TEXT("The rock groans; dust falls from the ceiling."), TEXT("Brace the walls (-Core HP, +XP)"), TEXT("Spend mana on supports"), false, 0, true);
	Add(TEXT("LostExpedition"), TEXT("Lost Expedition"), TEXT("A map dropped by a vanished party points to a small cache."), TEXT("Follow the map (+XP)"), TEXT("Leave it"), false, 1, false);
	Add(TEXT("LeyRipple"), TEXT("Ley Ripple"), TEXT("A pulse of ley energy runs through the rooms."), TEXT("Tap the ripple (toggle a powered room, +XP)"), TEXT("Let it pass"), false, 1, false);
	Add(TEXT("MysteriousPatron"), TEXT("Mysterious Patron"), TEXT("A hooded stranger leaves a gift and asks nothing in return."), TEXT("Accept (+Mana, +Reputation)"), TEXT("Decline"), false, 1, false);
	Add(TEXT("RatsInTheGrain"), TEXT("Rats in the Grain"), TEXT("Something small is chewing at the stores."), TEXT("Hunt them (+XP)"), TEXT("Ignore it"), false, 0, false);
	Add(TEXT("RestlessSpirits"), TEXT("Restless Spirits"), TEXT("Cold whispers drift through the tunnels."), TEXT("Walk among them (-Core HP, +XP)"), TEXT("Stay clear"), false, 2, true);
	Add(TEXT("DarkOmen"), TEXT("Dark Omen"), TEXT("A black feather curls at the core's threshold."), TEXT("Study it (-Core HP, +XP)"), TEXT("Burn it"), false, 1, true);
	Add(TEXT("StrayWind"), TEXT("Stray Wind"), TEXT("Fresh air slips in from an unknown crack."), TEXT("Follow the breeze (+Mana)"), TEXT("Seal the crack"), false, 0, false);
	Add(TEXT("ForgottenCache"), TEXT("Forgotten Cache"), TEXT("A dusty chest sits where the old miners left it."), TEXT("Open it (+Mana, +XP)"), TEXT("Leave it for later"), false, 0, false);
	Add(TEXT("GoblinScouts"), TEXT("Goblin Scouts"), TEXT("Small footfalls circle the outer wall."), TEXT("Lay a snare (+Mana)"), TEXT("Let them scout"), false, 1, true);
	Add(TEXT("ShrineDream"), TEXT("Shrine Dream"), TEXT("The core dreams of an old shrine and wakes stronger."), TEXT("Take the omen (+XP)"), TEXT("Ignore the dream"), false, 1, false);
	Add(TEXT("IronTithe"), TEXT("Iron Tithe"), TEXT("An armored envoy demands iron or coin."), TEXT("Pay (-Mana, +Reputation)"), TEXT("Refuse (-Reputation)"), false, 2, true);
	Add(TEXT("Starfall"), TEXT("Starfall"), TEXT("A bright shard cuts through the dark above the mountain."), TEXT("Recover it (+Mana, +XP)"), TEXT("Leave it buried"), false, 1, false);
	Add(TEXT("CracksInTheWall"), TEXT("Cracks in the Wall"), TEXT("A seam opens in the old stone."), TEXT("Study the seam (+XP)"), TEXT("Patch it (-Mana)"), false, 0, false);
	Add(TEXT("BardSong"), TEXT("Bard's Song"), TEXT("A distant tune lifts the spirits of the dungeon."), TEXT("Listen (+Reputation)"), TEXT("Silence it"), false, 0, false);
	Add(TEXT("GamblersCoin"), TEXT("Gambler's Coin"), TEXT("A coin spins on its edge and refuses to fall."), TEXT("Call it (+Mana or -Mana)"), TEXT("Walk away"), false, 0, false);
	Add(TEXT("OldFriends"), TEXT("Old Friends"), TEXT("A pair of travelers ask for shelter."), TEXT("Shelter them (+Reputation, +Mana)"), TEXT("Turn them away"), false, 1, false);
	Add(TEXT("HungryShadows"), TEXT("Hungry Shadows"), TEXT("The dark near the core grows teeth."), TEXT("Chase them off (-Core HP, +XP)"), TEXT("Feed them mana (-Mana)"), false, 2, true);
	Add(TEXT("CrystalBloom"), TEXT("Crystal Bloom"), TEXT("A cluster of crystal blooms overnight."), TEXT("Harvest it (+Mana)"), TEXT("Leave it to grow"), false, 1, false);
	Add(TEXT("NightMarket"), TEXT("Night Market"), TEXT("Lanterns glow where no lanterns stood."), TEXT("Trade (+Mana, +Reputation)"), TEXT("Pass by"), false, 2, false);
	Add(TEXT("BrokenIdol"), TEXT("Broken Idol"), TEXT("A small idol lies split in two."), TEXT("Repair it (-Mana, +XP)"), TEXT("Leave it"), false, 1, false);
	Add(TEXT("SilentBell"), TEXT("Silent Bell"), TEXT("A bell swings without a sound."), TEXT("Ring it (+XP)"), TEXT("Leave it still"), false, 1, false);
	Add(TEXT("EchoingHalls"), TEXT("Echoing Halls"), TEXT("Your footsteps answer a moment too late."), TEXT("Listen carefully (+XP)"), TEXT("Ignore the echo"), false, 0, false);
	Add(TEXT("SpilledMana"), TEXT("Spilled Mana"), TEXT("A ruptured vein leaks raw mana into the floor."), TEXT("Gather it (+Mana)"), TEXT("Let it sink"), false, 0, false);
	Add(TEXT("RestlessMiners"), TEXT("Restless Miners"), TEXT("Old picks scratch at the walls from the far side."), TEXT("Dig toward them (+XP, -Mana)"), TEXT("Leave the rock alone"), false, 1, false);
	Add(TEXT("RivalSmith"), TEXT("Rival Smith"), TEXT("A smith offers to sharpen your traps."), TEXT("Accept (+Reputation, +XP)"), TEXT("Decline"), false, 1, false);
	Add(TEXT("WhisperingWell"), TEXT("Whispering Well"), TEXT("A well breathes cold air and distant voices."), TEXT("Draw from it (+Mana, -Core HP)"), TEXT("Cap the well"), false, 2, true);
	Add(TEXT("MoonlitTruce"), TEXT("Moonlit Truce"), TEXT("For one night, the mountain's raiders hold their breath."), TEXT("Take the truce (+Reputation)"), TEXT("Prepare instead (+XP)"), false, 1, false);
	Add(TEXT("RogueAdept"), TEXT("Rogue Adept"), TEXT("A spellcaster probes the wards around the core."), TEXT("Confront them (-Core HP, +XP)"), TEXT("Let them pass"), false, 2, true);
	Add(TEXT("CaravanWreck"), TEXT("Caravan Wreck"), TEXT("A broken cart lies at the edge of the rock."), TEXT("Salvage it (+Mana)"), TEXT("Leave it"), false, 0, false);
	Add(TEXT("OathStone"), TEXT("Oath Stone"), TEXT("An old oath is carved into a standing stone."), TEXT("Swear it (+Reputation)"), TEXT("Ignore it"), false, 1, false);
	Add(TEXT("FinalWhisper"), TEXT("Final Whisper"), TEXT("The mountain speaks your name once."), TEXT("Answer it (-Core HP, +XP)"), TEXT("Stay silent"), false, 3, true);

	// 22 place events.
	Add(TEXT("CollapsedTunnel"), TEXT("Collapsed Tunnel"), TEXT("A cave-in blocks an old passage nearby."), TEXT("Clear the rubble (+XP, -Mana)"), TEXT("Leave it blocked"), true, 0, true);
	Add(TEXT("ForgottenHoard"), TEXT("Forgotten Hoard"), TEXT("A stash glitters in a newly opened pocket."), TEXT("Take the hoard (+Mana, +XP)"), TEXT("Seal the pocket"), true, 0, false);
	Add(TEXT("SporeBloom"), TEXT("Spore Bloom"), TEXT("Mushrooms burst from the walls in a hidden chamber."), TEXT("Harvest spores (+Core HP, +Mana)"), TEXT("Burn them"), true, 0, false);
	Add(TEXT("CaveIn"), TEXT("Cave In"), TEXT("The roof above a room is cracking."), TEXT("Shore it up (-Mana)"), TEXT("Risk it (-Core HP)"), true, 1, true);
	Add(TEXT("LeyRift"), TEXT("Ley Rift"), TEXT("A ley line splits the floor with blue light."), TEXT("Redirect it (toggle room power, +XP)"), TEXT("Cap it"), true, 1, false);
	Add(TEXT("GhostChoir"), TEXT("Ghost Choir"), TEXT("Voices rise from a cold chapel in the rock."), TEXT("Listen (+XP)"), TEXT("Seal the chapel"), true, 2, true);
	Add(TEXT("BanditCache"), TEXT("Bandit Cache"), TEXT("A bandit stash sits close to the wall."), TEXT("Steal it (+Mana)"), TEXT("Leave it"), true, 0, false);
	Add(TEXT("InfestedEgg"), TEXT("Infested Egg"), TEXT("A clutch of eggs pulses in a warm recess."), TEXT("Destroy them (+XP)"), TEXT("Leave them alone"), true, 1, true);
	Add(TEXT("SunkenChest"), TEXT("Sunken Chest"), TEXT("A chest lies half-buried in a wet pocket."), TEXT("Open it (+Mana, +XP)"), TEXT("Leave it submerged"), true, 1, false);
	Add(TEXT("OreSeam"), TEXT("Ore Seam"), TEXT("A rich seam catches the torchlight."), TEXT("Mine it (+Mana)"), TEXT("Mark it for workers"), true, 0, false);
	Add(TEXT("WaterfallMist"), TEXT("Waterfall Mist"), TEXT("A hidden fall fills the pocket with cool mist."), TEXT("Breathe it in (+Core HP)"), TEXT("Stay dry"), true, 0, false);
	Add(TEXT("MushroomRing"), TEXT("Mushroom Ring"), TEXT("A ring of pale caps glows in the dark."), TEXT("Study the ring (+XP, +Mana)"), TEXT("Leave the ring"), true, 0, false);
	Add(TEXT("CrystalSpire"), TEXT("Crystal Spire"), TEXT("A crystal spire rises from the rock."), TEXT("Harvest it (+Mana)"), TEXT("Leave it standing"), true, 1, false);
	Add(TEXT("OldShrine"), TEXT("Old Shrine"), TEXT("A forgotten shrine hums with old power."), TEXT("Kneel (+Reputation, +XP)"), TEXT("Pass by"), true, 1, false);
	Add(TEXT("MossyAltar"), TEXT("Mossy Altar"), TEXT("A moss-covered altar waits in a quiet room."), TEXT("Offer a little mana (+Reputation)"), TEXT("Leave it"), true, 0, false);
	Add(TEXT("BrokenBridge"), TEXT("Broken Bridge"), TEXT("An old bridge across a fissure has collapsed."), TEXT("Rebuild it (-Mana, +XP)"), TEXT("Leave it broken"), true, 1, true);
	Add(TEXT("DrownedBell"), TEXT("Drowned Bell"), TEXT("A bell rings under shallow black water."), TEXT("Pull it out (+Mana, +XP)"), TEXT("Leave it drowned"), true, 2, false);
	Add(TEXT("GlowingFungus"), TEXT("Glowing Fungus"), TEXT("Bright fungus pulses to some slow rhythm."), TEXT("Harvest it (+Mana)"), TEXT("Let it spread"), true, 0, false);
	Add(TEXT("AmberVein"), TEXT("Amber Vein"), TEXT("Warm amber runs through the wall."), TEXT("Tap the vein (+Mana, +XP)"), TEXT("Leave it"), true, 1, false);
	Add(TEXT("RuneStone"), TEXT("Rune Stone"), TEXT("A rune-covered stone turns beneath the dust."), TEXT("Trace the runes (+XP)"), TEXT("Cover it"), true, 2, false);
	Add(TEXT("AncientDoor"), TEXT("Ancient Door"), TEXT("A sealed door waits in the deep rock."), TEXT("Open it (+Mana, -Core HP)"), TEXT("Leave it sealed"), true, 2, true);
	Add(TEXT("SleepingGolem"), TEXT("Sleeping Golem"), TEXT("A stone guardian sleeps in a niche."), TEXT("Wake it (+XP, +Mana)"), TEXT("Let it sleep"), true, 3, false);

	UE_LOG(LogDungeonCombat, Log, TEXT("Event pool ready: %d rows (36 general + 22 place)"), EventPool.Num());
}

void UDungeonMetaSubsystem::FireRandomEvent(const bool bPlace)
{
	if (ActiveEvent.bActive || EventPool.Num() == 0)
	{
		return;
	}
	TArray<const FDungeonEventDef*> Candidates;
	const int32 TierCap = FMath::Max(1, CoreLevel / 2 + RaidNumber / 3);
	for (const FDungeonEventDef& Def : EventPool)
	{
		if (Def.bPlaceEvent == bPlace && Def.DungeonTier <= TierCap)
		{
			Candidates.Add(&Def);
		}
	}
	if (Candidates.Num() == 0)
	{
		for (const FDungeonEventDef& Def : EventPool)
		{
			if (Def.bPlaceEvent == bPlace)
			{
				Candidates.Add(&Def);
			}
		}
	}
	if (Candidates.Num() == 0)
	{
		return;
	}
	const FDungeonEventDef* Picked = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	OpenEventChoice(*Picked);
}

void UDungeonMetaSubsystem::OpenEventChoice(const FDungeonEventDef& Def)
{
	ActiveEvent = FDungeonActiveEvent();
	ActiveEvent.bActive = true;
	ActiveEvent.bChoiceOpen = true;
	ActiveEvent.Key = Def.Key;
	ActiveEvent.Title = Def.Title;
	ActiveEvent.Description = Def.Description;
	ActiveEvent.ChoiceAccept = Def.ChoiceAccept;
	ActiveEvent.ChoiceDecline = Def.ChoiceDecline;
	ActiveEvent.bPlaceEvent = Def.bPlaceEvent;
	ActiveEvent.Cell = ResolveEventCell(Def.bPlaceEvent);
	bEventMarkerActive = true;
	PlaySfx(TEXT("/Game/SFX/RPG_Fantasy_SFX/Spell/8__1_.8__1_"), 0.8f);
	ShowEventBanner(FString::Printf(TEXT("Event: %s"), *Def.Title), 6.0f);
	PushLog(FString::Printf(TEXT("Event fired: %s (%s) at cell %d - choice window open"), *Def.Title, Def.bPlaceEvent ? TEXT("place") : TEXT("general"), ActiveEvent.Cell));
	SetWillText(FString::Printf(TEXT("Will: %s %s"), *Def.Title, *Def.Description));
	if (EventSubsystem.IsValid())
	{
		EventSubsystem->SetEventInFlight(true);
	}
	if (bLoadPanelOpen || bOptionsOpen || bNewGameCardOpen)
	{
		bLoadPanelOpen = bOptionsOpen = bNewGameCardOpen = false;
	}
}

void UDungeonMetaSubsystem::ApplyEventEffect(const bool bAccept)
{
	if (!ActiveEvent.bActive)
	{
		return;
	}
	const FDungeonActiveEvent Resolved = ActiveEvent;
	const FString Key = Resolved.Key.ToString();
	const FVector EventLoc = CellToWorld(Resolved.Cell);
	FString Result;

	if (Key.Contains(TEXT("ManaSurge")) || Key.Contains(TEXT("SpilledMana")) || Key.Contains(TEXT("ForgottenCache")) || Key.Contains(TEXT("ForgottenHoard")) || Key.Contains(TEXT("SunkenChest")) || Key.Contains(TEXT("AmberVein")) || Key.Contains(TEXT("MerchantCaravan")) || Key.Contains(TEXT("NightMarket")) || Key.Contains(TEXT("OldFriends")) || Key.Contains(TEXT("MysteriousPatron")) || Key.Contains(TEXT("CrystalBloom")) || Key.Contains(TEXT("CrystalSpire")) || Key.Contains(TEXT("OreSeam")) || Key.Contains(TEXT("CaravanWreck")) || Key.Contains(TEXT("BanditCache")) || Key.Contains(TEXT("GlowingFungus")))
	{
		if (bAccept)
		{
			const float Gain = (Key.Contains(TEXT("Hoard")) || Key.Contains(TEXT("Cache")) || Key.Contains(TEXT("SunkenChest"))) ? 45.0f : 30.0f;
			AddMana(Gain);
			if (Key.Contains(TEXT("Caravan")) || Key.Contains(TEXT("Market")) || Key.Contains(TEXT("Friends")))
			{
				Reputation = FMath::Clamp(Reputation + 3.0f, 0.0f, 100.0f);
			}
			Result = FString::Printf(TEXT("Accepted: +%.0f Mana%s"), Gain, (Key.Contains(TEXT("Caravan")) || Key.Contains(TEXT("Market"))) ? TEXT(", +3 Reputation") : TEXT(""));
		}
		else
		{
			Result = TEXT("Declined: the opportunity is gone.");
		}
	}
	else if (Key.Contains(TEXT("TaxCollector")) || Key.Contains(TEXT("IronTithe")))
	{
		if (bAccept)
		{
			const float Paid = FMath::Min(20.0f, GetMana());
			AddMana(-Paid);
			Reputation = FMath::Clamp(Reputation + 2.0f, 0.0f, 100.0f);
			Result = FString::Printf(TEXT("Paid %.0f Mana and gained +2 Reputation."), Paid);
		}
		else
		{
			Reputation = FMath::Clamp(Reputation - 4.0f, 0.0f, 100.0f);
			Result = TEXT("Refused: -4 Reputation.");
		}
	}
	else if (Key.Contains(TEXT("Tremor")) || Key.Contains(TEXT("CaveIn")))
	{
		if (bAccept)
		{
			DamageCore(8.0f, EventLoc);
			AddCoreXP(18.0f);
			Result = TEXT("Braced the stone: -8 core HP, +18 XP.");
		}
		else
		{
			AddMana(-FMath::Min(5.0f, GetMana()));
			Result = TEXT("Spent up to 5 Mana on supports and avoided the cave-in.");
		}
	}
	else if (Key.Contains(TEXT("LeyRift")) || Key.Contains(TEXT("LeyRipple")) || Key.Contains(TEXT("RuneStone")) || Key.Contains(TEXT("OldShrine")))
	{
		if (bAccept)
		{
			ToggleRoomPower();
			AddCoreXP(16.0f);
			Result = TEXT("Ley energy moved: room power toggled and +16 XP earned.");
		}
		else
		{
			Result = TEXT("Declined: the ley hum fades.");
		}
	}
	else if (Key.Contains(TEXT("SporeBloom")) || Key.Contains(TEXT("MushroomRing")) || Key.Contains(TEXT("WaterfallMist")) || Key.Contains(TEXT("GlowingFungus")))
	{
		if (bAccept)
		{
			CoreHealth = FMath::Min(MaxCoreHealth, CoreHealth + 10.0f);
			AddMana(12.0f);
			Result = TEXT("Restorative spores: +10 core HP and +12 Mana.");
		}
		else
		{
			Result = TEXT("Declined: the bloom remains untouched.");
		}
	}
	else if (Key.Contains(TEXT("Ley")) || Key.Contains(TEXT("Shrine")) || Key.Contains(TEXT("Idol")) || Key.Contains(TEXT("Bell")) || Key.Contains(TEXT("Rune")) || Key.Contains(TEXT("Oath")) || Key.Contains(TEXT("Echo")) || Key.Contains(TEXT("Dream")) || Key.Contains(TEXT("Whisper")))
	{
		if (bAccept)
		{
			AddCoreXP(18.0f);
			if (Key.Contains(TEXT("Oath")) || Key.Contains(TEXT("Shrine")))
			{
				Reputation = FMath::Clamp(Reputation + 2.0f, 0.0f, 100.0f);
			}
			Result = TEXT("Accepted: +18 XP and a quiet sense of purpose.");
		}
		else
		{
			Result = TEXT("Declined: you move on.");
		}
	}
	else if (Key.Contains(TEXT("Hero")) || Key.Contains(TEXT("DarkOmen")) || Key.Contains(TEXT("Rogue")) || Key.Contains(TEXT("AncientDoor")) || Key.Contains(TEXT("Golem")))
	{
		if (bAccept)
		{
			DamageCore(6.0f, EventLoc);
			AddCoreXP(22.0f);
			AddMana(8.0f);
			Result = TEXT("Accepted: -6 core HP, +22 XP, +8 Mana.");
		}
		else
		{
			Result = TEXT("Declined: the threat passes by.");
		}
	}
	else
	{
		if (bAccept)
		{
			if (Resolved.bPlaceEvent)
			{
				AddMana(22.0f);
				AddCoreXP(14.0f);
				Result = TEXT("Place event resolved: +22 Mana, +14 XP.");
			}
			else
			{
				AddMana(16.0f);
				Reputation = FMath::Clamp(Reputation + 2.0f, 0.0f, 100.0f);
				Result = TEXT("Event resolved: +16 Mana, +2 Reputation.");
			}
		}
		else
		{
			Result = TEXT("Declined: nothing changes.");
		}
	}

	if (bAccept && ActiveEvent.Cell >= 0)
	{
		const DungeonMetaEventVisual::FEventVisualSpec BurstSpec = DungeonMetaEventVisual::ResolveEventVisual(Key);
		if (BurstSpec.ParticlePath != nullptr)
		{
			if (UParticleSystem* Burst = LoadObject<UParticleSystem>(nullptr, BurstSpec.ParticlePath))
			{
				UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), Burst, EventLoc + FVector(0.0f, 0.0f, 60.0f), FRotator::ZeroRotator, FVector(BurstSpec.Scale * 1.2f), true);
			}
		}
		DrawDebugSphere(GetWorld(), EventLoc + FVector(0.0f, 0.0f, 60.0f), 150.0f, 18, FColor(90, 220, 255), false, 1.4f, 0, 4.0f);
		PushFloating(EventLoc + FVector(0.0f, 0.0f, 170.0f), Resolved.Title, FLinearColor(0.4f, 0.9f, 1.0f));
	}
	ActiveEvent = FDungeonActiveEvent();
	bEventMarkerActive = false;
	if (EventSubsystem.IsValid())
	{
		EventSubsystem->SetEventInFlight(false);
	}
	ShowEventBanner(FString::Printf(TEXT("Resolved: %s"), *Resolved.Title), 5.0f);
	PushLog(FString::Printf(TEXT("Event resolved (%s): %s"), *Resolved.Title, *Result));
	SetWillText(FString::Printf(TEXT("Will: %s"), *Result));
	if (bTutorialActive && TutorialStep <= 10)
	{
		TutorialStep = 11;
	}
}

void UDungeonMetaSubsystem::TickEvents(const float DeltaTime)
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	APlayerController* PC = World->GetFirstPlayerController();
	if (PC != nullptr && PC->WasInputKeyJustPressed(EKeys::C))
	{
		if (ActiveEvent.bActive && ActiveEvent.Cell >= 0)
		{
			CallGridOneIntVoid(TEXT("ApplyFocusCell"), TEXT("InCell"), ActiveEvent.Cell);
			ShowEventBanner(TEXT("Camera snapped to the event marker"), 3.0f);
			if (bTutorialActive && TutorialStep <= 10)
			{
				TutorialStep = 11;
			}
		}
		else if (bGridBound)
		{
			CallGridOneIntVoid(TEXT("ApplyFocusCell"), TEXT("InCell"), CoreCell);
		}
	}
	if (Phase != EDungeonMetaPhase::Playing || bGameOver || ActiveEvent.bActive)
	{
		return;
	}
	if ((bTutorialActive && !bTutorialDone) || RaidPhase != EDungeonRaidPhase::Peace)
	{
		EventTimer = FMath::Max(EventTimer, 12.0f);
		return;
	}
	EventTimer -= DeltaTime;
	if (EventTimer <= 0.0f)
	{
		EventTimer = FMath::FRandRange(38.0f, 62.0f);
		FireRandomEvent(FMath::FRand() < 0.35f);
	}
}

void UDungeonMetaSubsystem::ForceCoreDamage(const float Amount)
{
	DamageCore(Amount, CellToWorld(CoreCell));
}
