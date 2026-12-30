#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DungeonCombatUnitActor.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UCLASS()
class DUNGEONCORE_API ADungeonCombatUnitActor : public AActor
{
	GENERATED_BODY()

public:
	ADungeonCombatUnitActor();

	void ConfigureVisual(
		USkeletalMesh* SkeletalMesh,
		UAnimationAsset* IdleAnimation,
		UStaticMesh* StaticMesh,
		float VisualScale,
		const FLinearColor& Tint,
		const FVector& Offset = FVector::ZeroVector);
	void ConfigureLight(const FLinearColor& Color, float Intensity, float Radius);

	void SetUnitTint(const FLinearColor& Tint);
	void SetLungeOffset(const FVector& Offset, float Scale);
	void SetFallProgress(float Progress);
	void SetHitFlash(float Flash);
	void SetMarkerVisible(bool bVisible);
	void SetMarkerColor(const FLinearColor& Color);

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComponent;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> MarkerLight;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RuntimeMaterial;

	bool bUsingSkeletal = false;
	float BaseScale = 1.0f;
	FVector BaseOffset = FVector::ZeroVector;
	FVector CurrentLunge = FVector::ZeroVector;
	float CurrentFall = 0.0f;
	FLinearColor BaseTint = FLinearColor::White;
};
