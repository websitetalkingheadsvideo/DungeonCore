// Copyright Epic Games, Inc. All Rights Reserved.

#include "Denizen/DungeonHaunt.h"

#include "Animation/AnimSequence.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DungeonCore.h"
#include "Engine/SkeletalMesh.h"
#include "Map/DungeonMapLibrary.h"

namespace DungeonHauntPrivate
{
	/** Kept between a ghost and the walls. */
	constexpr float WallGap = 80.0f;

	/** Height of the hem above the floor, and how far it bobs. */
	constexpr float Height = 45.0f;
	constexpr float Bob = 14.0f;

	/** Two slow sways that never line up, so the path does not look like a loop. */
	constexpr float SwayX = 0.31f;
	constexpr float SwayY = 0.19f;
	constexpr float SwayZ = 1.3f;

	/** The glow sits at chest height and slowly swells and fades. */
	constexpr float GlowHeight = 95.0f;
	constexpr float GlowPulse = 0.9f;
}

ADungeonHaunt::ADungeonHaunt()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ADungeonHaunt::SetBody(USkeletalMesh* InMesh, UAnimSequence* InAnim, const float InScale, const float InFacingYaw)
{
	if (InMesh == nullptr || InAnim == nullptr)
	{
		UE_LOG(LogDungeonCore, Error, TEXT("Ghosts are missing their mesh or animation"));
		return;
	}

	SetGhostCount(0);
	Mesh = InMesh;
	Anim = InAnim;
	Scale = InScale;
	FacingYaw = InFacingYaw;
}

void ADungeonHaunt::Drift(
	const float Seconds,
	const TArray<FDungeonLocation>& Locations,
	const int32 GridSide,
	const float CellSize,
	const FVector GridCenter
)
{
	using namespace DungeonHauntPrivate;

	if (Mesh == nullptr || GridSide <= 0)
	{
		return;
	}

	Age += Seconds;

	const TArray<FDungeonLocation> Haunted = Locations.FilterByPredicate(&UDungeonMapLibrary::IsHaunted);
	SetGhostCount(Haunted.Num() * GhostsPerPlace);

	for (int32 Index = 0; Index < Ghosts.Num(); ++Index)
	{
		const FDungeonLocation& Location = Haunted[Index / GhostsPerPlace];
		const float Phase = 2.1f * Index;
		const FVector2D Reach(
			FMath::Max(0.0f, Location.SizeX * CellSize * 0.5f - WallGap),
			FMath::Max(0.0f, Location.SizeY * CellSize * 0.5f - WallGap)
		);
		const FVector Middle = GridCenter + FVector(
			(Location.X + Location.SizeX * 0.5f - GridSide * 0.5f) * CellSize,
			(Location.Y + Location.SizeY * 0.5f - GridSide * 0.5f) * CellSize,
			0.0f
		);
		const FVector Offset(
			Reach.X * FMath::Sin(SwayX * Age + Phase),
			Reach.Y * FMath::Sin(SwayY * Age + 1.7f * Phase),
			Height + Bob * FMath::Sin(SwayZ * Age + Phase)
		);
		const FVector2D Heading(
			Reach.X * SwayX * FMath::Cos(SwayX * Age + Phase),
			Reach.Y * SwayY * FMath::Cos(SwayY * Age + 1.7f * Phase)
		);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Heading.Y, Heading.X)) + FacingYaw;

		Ghosts[Index]->SetWorldLocationAndRotation(Middle + Offset, FRotator(0.0f, Yaw, 0.0f));
		Glows[Index]->SetWorldLocation(Middle + Offset + FVector(0.0f, 0.0f, GlowHeight));
		Glows[Index]->SetLightColor(GlowColor);
		Glows[Index]->SetAttenuationRadius(GlowRadius);
		Glows[Index]->SetIntensity(GlowStrength * (0.8f + 0.2f * FMath::Sin(GlowPulse * Age + Phase)));
	}
}

void ADungeonHaunt::SetGhostCount(const int32 Count)
{
	while (Ghosts.Num() > Count)
	{
		Ghosts.Pop()->DestroyComponent();
		Glows.Pop()->DestroyComponent();
	}

	while (Ghosts.Num() < Count)
	{
		USkeletalMeshComponent* Ghost = NewObject<USkeletalMeshComponent>(this);
		Ghost->SetupAttachment(RootComponent);
		Ghost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ghost->SetCastShadow(false);
		Ghost->SetSkeletalMeshAsset(Mesh);
		Ghost->SetRelativeScale3D(FVector(Scale));
		Ghost->RegisterComponent();
		Ghost->PlayAnimation(Anim, true);
		Ghost->SetPosition(Anim->GetPlayLength() * FMath::Frac(0.37f * Ghosts.Num()), false);
		Ghosts.Add(Ghost);

		UPointLightComponent* Glow = NewObject<UPointLightComponent>(this);
		Glow->SetupAttachment(RootComponent);
		Glow->SetMobility(EComponentMobility::Movable);
		Glow->SetIntensityUnits(ELightUnits::Candelas);
		Glow->SetCastShadows(false);
		Glow->RegisterComponent();
		Glows.Add(Glow);
	}
}
