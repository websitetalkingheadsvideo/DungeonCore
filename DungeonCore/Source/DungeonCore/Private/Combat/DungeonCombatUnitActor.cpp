#include "Combat/DungeonCombatUnitActor.h"

#include "Animation/AnimationAsset.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

ADungeonCombatUnitActor::ADungeonCombatUnitActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	SkeletalMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComponent"));
	SkeletalMeshComponent->SetupAttachment(Root);
	SkeletalMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkeletalMeshComponent->SetReceivesDecals(false);

	StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshComponent"));
	StaticMeshComponent->SetupAttachment(Root);
	StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MarkerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MarkerLight"));
	MarkerLight->SetupAttachment(Root);
	MarkerLight->SetIntensity(500.0f);
	MarkerLight->SetAttenuationRadius(280.0f);
	MarkerLight->SetLightColor(FLinearColor(1.0f, 0.18f, 0.12f));
	MarkerLight->SetVisibility(false);
}

void ADungeonCombatUnitActor::ConfigureVisual(
	USkeletalMesh* SkeletalMesh,
	UAnimationAsset* IdleAnimation,
	UStaticMesh* StaticMesh,
	float VisualScale,
	const FLinearColor& Tint,
	const FVector& Offset)
{
	BaseScale = FMath::Max(0.01f, VisualScale);
	BaseOffset = Offset;
	BaseTint = Tint;
	bUsingSkeletal = false;

	if (SkeletalMesh != nullptr)
	{
		SkeletalMeshComponent->SetSkinnedAssetAndUpdate(SkeletalMesh);
		SkeletalMeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		if (IdleAnimation != nullptr)
		{
			SkeletalMeshComponent->SetAnimation(IdleAnimation);
			SkeletalMeshComponent->SetPlayRate(1.0f);
			SkeletalMeshComponent->Play(true);
		}
		SkeletalMeshComponent->SetRelativeLocation(BaseOffset);
		SkeletalMeshComponent->SetRelativeScale3D(FVector(BaseScale));
		SkeletalMeshComponent->SetVisibility(true);
		StaticMeshComponent->SetVisibility(false);
		StaticMeshComponent->SetStaticMesh(nullptr);
		bUsingSkeletal = true;
		CurrentLunge = FVector::ZeroVector;
		CurrentFall = 0.0f;
		MarkerLight->SetVisibility(false);
		return;
	}

	if (StaticMesh == nullptr)
	{
		StaticMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}

	StaticMeshComponent->SetStaticMesh(StaticMesh);
	StaticMeshComponent->SetVisibility(true);
	SkeletalMeshComponent->SetVisibility(false);
	SkeletalMeshComponent->SetSkinnedAssetAndUpdate(nullptr);

	if (StaticMesh != nullptr && StaticMesh->GetName().Contains(TEXT("Cube")) && Tint.Equals(FLinearColor(0.78f, 0.12f, 0.1f, 1.0f)))
	{
		StaticMeshComponent->SetRelativeLocation(BaseOffset + FVector(0.0f, 0.0f, 95.0f * BaseScale));
		StaticMeshComponent->SetRelativeScale3D(FVector(0.45f * BaseScale, 0.45f * BaseScale, 1.05f * BaseScale));
	}
	else
	{
		StaticMeshComponent->SetRelativeLocation(BaseOffset);
		StaticMeshComponent->SetRelativeScale3D(FVector(BaseScale));
	}
	StaticMeshComponent->SetRelativeRotation(FRotator::ZeroRotator);

	if (StaticMesh != nullptr)
	{
		RuntimeMaterial = StaticMeshComponent->CreateAndSetMaterialInstanceDynamic(0);
		if (RuntimeMaterial != nullptr)
		{
			RuntimeMaterial->SetVectorParameterValue(FName(TEXT("Color")), Tint);
		}
	}
}

void ADungeonCombatUnitActor::ConfigureLight(const FLinearColor& Color, float Intensity, float Radius)
{
	bUsingSkeletal = false;
	BaseTint = Color;
	RuntimeMaterial = nullptr;
	SkeletalMeshComponent->SetVisibility(false);
	SkeletalMeshComponent->SetSkinnedAssetAndUpdate(nullptr);
	StaticMeshComponent->SetVisibility(false);
	StaticMeshComponent->SetStaticMesh(nullptr);
	MarkerLight->SetVisibility(true);
	MarkerLight->SetLightColor(Color);
	MarkerLight->SetIntensity(Intensity);
	MarkerLight->SetAttenuationRadius(FMath::Max(50.0f, Radius));
}

void ADungeonCombatUnitActor::SetUnitTint(const FLinearColor& Tint)
{
	BaseTint = Tint;
	if (RuntimeMaterial != nullptr)
	{
		RuntimeMaterial->SetVectorParameterValue(FName(TEXT("Color")), Tint);
	}
}

void ADungeonCombatUnitActor::SetLungeOffset(const FVector& Offset, float Scale)
{
	CurrentLunge = Offset * Scale;
	const FVector Applied = BaseOffset + CurrentLunge - FVector(0.0f, 0.0f, CurrentFall * 55.0f);
	if (bUsingSkeletal)
	{
		SkeletalMeshComponent->SetRelativeLocation(Applied);
	}
	else
	{
		FVector RestLocation = BaseOffset;
		const UStaticMesh* Mesh = StaticMeshComponent->GetStaticMesh();
		if (Mesh != nullptr && Mesh->GetName().Contains(TEXT("Cube")) && BaseTint.Equals(FLinearColor(0.78f, 0.12f, 0.1f, 1.0f)))
		{
			RestLocation += FVector(0.0f, 0.0f, 95.0f * BaseScale);
		}
		StaticMeshComponent->SetRelativeLocation(RestLocation + CurrentLunge - FVector(0.0f, 0.0f, CurrentFall * 55.0f));
	}
}

void ADungeonCombatUnitActor::SetFallProgress(float Progress)
{
	CurrentFall = FMath::Clamp(Progress, 0.0f, 1.0f);
	const FRotator FallRotation(-88.0f * CurrentFall, 0.0f, 0.0f);
	if (bUsingSkeletal)
	{
		SkeletalMeshComponent->SetRelativeRotation(FallRotation);
		SkeletalMeshComponent->SetRelativeLocation(BaseOffset + CurrentLunge - FVector(0.0f, 0.0f, CurrentFall * 65.0f));
	}
	else
	{
		StaticMeshComponent->SetRelativeRotation(FallRotation);
		StaticMeshComponent->SetRelativeLocation(BaseOffset + CurrentLunge - FVector(0.0f, 0.0f, CurrentFall * 65.0f));
	}
}

void ADungeonCombatUnitActor::SetHitFlash(float Flash)
{
	const float Clamped = FMath::Clamp(Flash, 0.0f, 1.0f);
	const float Scale = BaseScale * (1.0f + 0.12f * Clamped);
	if (bUsingSkeletal)
	{
		SkeletalMeshComponent->SetRelativeScale3D(FVector(Scale));
	}
	else
	{
		const float Existing = FMath::Max(0.01f, BaseScale);
		StaticMeshComponent->SetRelativeScale3D(FVector(Existing * (1.0f + 0.12f * Clamped)));
	}
	if (MarkerLight->IsVisible())
	{
		MarkerLight->SetIntensity(500.0f + 900.0f * Clamped);
	}
}

void ADungeonCombatUnitActor::SetMarkerVisible(bool bVisible)
{
	MarkerLight->SetVisibility(bVisible);
}

void ADungeonCombatUnitActor::SetMarkerColor(const FLinearColor& Color)
{
	MarkerLight->SetLightColor(Color);
}
