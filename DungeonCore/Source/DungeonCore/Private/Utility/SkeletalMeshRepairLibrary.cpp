#include "Utility/SkeletalMeshRepairLibrary.h"

#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Materials/MaterialInterface.h"

bool USkeletalMeshRepairLibrary::RebindSkeletalMesh(USkeletalMesh* Mesh, USkeleton* Skeleton, UPhysicsAsset* PhysicsAsset, const TArray<UMaterialInterface*>& Materials)
{
	if (!Mesh)
	{
		return false;
	}

	Mesh->Modify();

	if (Skeleton)
	{
		Mesh->SetSkeleton(Skeleton);
	}

	if (PhysicsAsset)
	{
		Mesh->SetPhysicsAsset(PhysicsAsset);
	}

	if (Materials.Num() > 0)
	{
		TArray<FSkeletalMaterial> Slots = Mesh->GetMaterials();
		const int32 SlotCount = FMath::Min(Slots.Num(), Materials.Num());
		for (int32 Index = 0; Index < SlotCount; ++Index)
		{
			Slots[Index].MaterialInterface = Materials[Index];
		}
		Mesh->SetMaterials(Slots);
	}

#if WITH_EDITOR
	Mesh->PostEditChange();
#endif

	return true;
}
