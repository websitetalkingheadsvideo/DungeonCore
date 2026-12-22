#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SkeletalMeshRepairLibrary.generated.h"

class USkeletalMesh;
class USkeleton;
class UPhysicsAsset;
class UMaterialInterface;

/**
 * Editor-side repair helpers for skeletal meshes.
 * Exists because USkeletalMesh::Skeleton, PhysicsAsset and the material slots are
 * read-only through the Python property API, so a mesh whose references were
 * serialized as null cannot be repaired from script without native code.
 */
UCLASS()
class DUNGEONCORE_API USkeletalMeshRepairLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Reassign a skeletal mesh's skeleton, physics asset and material slots.
	 * Passing nullptr for Skeleton or PhysicsAsset leaves that field untouched.
	 * An empty Materials array leaves the material slots untouched; a shorter array
	 * only rewrites the leading slots.
	 * Returns true when the mesh was modified.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Repair")
	static bool RebindSkeletalMesh(USkeletalMesh* Mesh, USkeleton* Skeleton, UPhysicsAsset* PhysicsAsset, const TArray<UMaterialInterface*>& Materials);
};
