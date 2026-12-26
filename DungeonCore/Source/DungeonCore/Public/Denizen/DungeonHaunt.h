// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Map/DungeonMapTypes.h"
#include "DungeonHaunt.generated.h"

class UAnimSequence;
class UPointLightComponent;
class USkeletalMesh;
class USkeletalMeshComponent;

/**
 * Every ghost in the dungeon: a few drift about each haunted place. Only for show; whether a place
 * is haunted is worked out in UDungeonMapLibrary.
 *
 * It has no tick of its own. BP_DungeonGrid calls Drift with its live list of places, so the ghosts
 * stop with the dungeon, and come and go by themselves when a place is cleansed or a save is loaded.
 */
UCLASS()
class DUNGEONCORE_API ADungeonHaunt : public AActor
{
	GENERATED_BODY()

public:
	ADungeonHaunt();

	/** What a ghost looks like. FacingYaw turns the mesh so it looks the way it drifts. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	void SetBody(USkeletalMesh* InMesh, UAnimSequence* InAnim, float InScale, float InFacingYaw);

	/** Moves the ghosts on by Seconds. GridCenter is the world location of the middle square. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	void Drift(float Seconds, const TArray<FDungeonLocation>& Locations, int32 GridSide, float CellSize, FVector GridCenter);

	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	int32 GetGhostCount() const { return Ghosts.Num(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Haunt")
	int32 GhostsPerPlace = 3;

	/** The pale light each ghost carries, so it can be seen from far off. Kept clear of the reserved colors in Design/General.md. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Haunt")
	FLinearColor GlowColor = FLinearColor(0.62f, 0.76f, 1.0f);

	/** In candelas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Haunt")
	float GlowStrength = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Haunt")
	float GlowRadius = 350.0f;

private:
	/** Adds or removes bodies until there are Count of them. */
	void SetGhostCount(int32 Count);

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMeshComponent>> Ghosts;

	/** One for each entry in Ghosts. */
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Glows;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Anim;

	float Scale = 1.0f;
	float FacingYaw = 0.0f;
	float Age = 0.0f;
};
