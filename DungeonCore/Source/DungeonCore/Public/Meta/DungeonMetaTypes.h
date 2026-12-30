#pragma once

#include "CoreMinimal.h"

class ADungeonCombatUnitActor;
class USkeletalMeshComponent;

enum class EDungeonMetaPhase : uint8
{
	StartScreen,
	Transition,
	Playing,
	GameOver
};

enum class EDungeonRaidPhase : uint8
{
	Peace,
	Warning,
	Active
};

enum class EDungeonDefenderState : uint8
{
	Guard,
	Chase,
	ReturnHome,
	Dead
};

struct FDungeonInvaderState
{
	int32 Id = -1;
	FString Name;
	bool bParagon = false;
	bool bAlive = true;
	bool bRetreating = false;
	float SpecialCooldown = 0.0f;
	float MaxHealth = 60.0f;
	float Health = 60.0f;
	float Damage = 12.0f;
	float AttackInterval = 1.1f;
	float AttackTimer = 0.0f;
	float MoveSpeed = 190.0f;
	float StunTime = 0.0f;
	float SlowTime = 0.0f;
	float SlowFactor = 1.0f;
	float LungeTime = 0.0f;
	float HitFlash = 0.0f;
	float DeathTime = 0.0f;
	float RaidAge = 0.0f;
	int32 Cell = -1;
	int32 LastCell = -1;
	int32 AttackTargetKind = 0;
	int32 TargetCell = -1;
	FVector Location = FVector::ZeroVector;
	TArray<int32> Path;
	int32 PathIndex = 0;
	FString Status;
	TWeakObjectPtr<ADungeonCombatUnitActor> Actor;
};

struct FDungeonDefenderState
{
	TWeakObjectPtr<USkeletalMeshComponent> Component;
	FString Name;
	int32 Tier = 1;
	int32 Family = 0;
	int32 GuardCell = -1;
	int32 CurrentCell = -1;
	int32 TargetInvaderId = -1;
	float SpecialCooldown = 0.0f;
	float FlankAngle = 0.0f;
	bool bFallingBack = false;
	float MaxHealth = 80.0f;
	float Health = 80.0f;
	float Damage = 12.0f;
	float AttackInterval = 1.0f;
	float AttackTimer = 0.0f;
	float MoveSpeed = 250.0f;
	float LungeTime = 0.0f;
	float HitFlash = 0.0f;
	float DeathTimer = 0.0f;
	float OutOfLeashTime = 0.0f;
	float LostTargetTime = 0.0f;
	FVector Location = FVector::ZeroVector;
	FVector HomeLocation = FVector::ZeroVector;
	TArray<int32> Path;
	int32 PathIndex = 0;
	EDungeonDefenderState State = EDungeonDefenderState::Guard;
	bool bDead = false;
};

struct FDungeonCorpse
{
	FVector Location = FVector::ZeroVector;
	int32 Cell = -1;
	float ManaValue = 8.0f;
	float XpValue = 18.0f;
	float Age = 0.0f;
	bool bAbsorbed = false;
	FString Name;
};

struct FDungeonMetaItem
{
	int32 ItemId = 0;
	int32 Cell = -1;
	int32 RoomId = 0;
	FString Name;
	float Health = 40.0f;
	float MaxHealth = 40.0f;
	bool bActive = true;
	bool bBroken = false;
	TWeakObjectPtr<ADungeonCombatUnitActor> Actor;
};

struct FDungeonTrapRuntime
{
	int32 ItemId = 0;
	int32 Cell = -1;
	FVector Location = FVector::ZeroVector;
	bool bTriggered = false;
	bool bDisabled = false;
	float Cooldown = 0.0f;
	float Health = 50.0f;
	float MaxHealth = 50.0f;
	float Pulse = 0.0f;
};

struct FDungeonEventDef
{
	FName Key;
	FString Title;
	FString Description;
	FString ChoiceAccept;
	FString ChoiceDecline;
	bool bPlaceEvent = false;
	int32 DungeonTier = 0;
	bool bBane = false;
	float Weight = 1.0f;
};

struct FDungeonActiveEvent
{
	bool bActive = false;
	bool bChoiceOpen = false;
	FName Key;
	FString Title;
	FString Description;
	FString ChoiceAccept;
	FString ChoiceDecline;
	int32 Cell = -1;
	bool bPlaceEvent = false;
};

struct FDungeonCombatEffect
{
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	float Life = 0.0f;
	float MaxLife = 0.15f;
	FLinearColor Color = FLinearColor::White;
	float Radius = 0.0f;
};

struct FDungeonFloatingText
{
	FVector WorldLocation = FVector::ZeroVector;
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float Life = 0.0f;
	float MaxLife = 1.4f;
};

struct FDungeonUnitBarView
{
	int32 Id = -1;
	bool bInvader = false;
	bool bDead = false;
	FVector WorldLocation = FVector::ZeroVector;
	float Health = 0.0f;
	float MaxHealth = 1.0f;
	FString Label;
	FLinearColor Color = FLinearColor::Red;
};

struct FDungeonMetaSaveData
{
	int32 CoreLevel = 1;
	float CoreXP = 0.0f;
	float CoreHealth = 120.0f;
	float Reputation = 50.0f;
	float WorkerXP = 0.0f;
	int32 WorkerLevel = 1;
	int32 TutorialStep = 0;
	bool bTutorialDone = false;
	int32 CurrentStratum = 0;
	int32 RaidNumber = 0;
	bool bFirstRaidDone = false;
	int32 ExtraBuildIndex = 0;
	TArray<int32> PoweredRooms;
	TArray<int32> MetaItemIds;
	TArray<int32> MetaItemCells;
	TArray<float> MetaItemHealth;
	TArray<bool> MetaItemActive;
};
