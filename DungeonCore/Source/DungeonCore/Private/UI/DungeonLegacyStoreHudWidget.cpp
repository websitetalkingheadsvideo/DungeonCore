#include "UI/DungeonLegacyStoreHudWidget.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "InputCoreTypes.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Widget.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "UI/DungeonStoreGridDropZone.h"
#include "UI/DungeonStoreItemDragDropOperation.h"

void UDungeonLegacyStoreHudWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetIsFocusable(false);
    EnsureGridDropOverlay();
    WireStoreButtons();
}

void UDungeonLegacyStoreHudWidget::SetDungeonGridActor(AActor* InGrid)
{
    DungeonGridActor = InGrid;
}

void UDungeonLegacyStoreHudWidget::EnsureGridDropOverlay()
{
    if (GridDropOverlay == nullptr)
    {
        return;
    }

    GridDropOverlay->SetOwnerHud(this);
    // Pass LMB/world traces through; still receives drag-over/drop while placing.
    GridDropOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    GridDropOverlay->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.f));
    GridDropOverlay->SetClipping(EWidgetClipping::Inherit);
}

FReply UDungeonLegacyStoreHudWidget::NativeOnPreviewMouseButtonDown(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        const int32 StoreSlot = GetHoveredStoreSlot();
        if (StoreSlot >= 0)
        {
            PendingDragStoreSlot = StoreSlot;
            return UWidgetBlueprintLibrary::DetectDragIfPressed(
                       InMouseEvent, this, EKeys::LeftMouseButton)
                .NativeReply;
        }
    }

    return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UDungeonLegacyStoreHudWidget::NativeOnDragDetected(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent,
    UDragDropOperation*& OutOperation)
{
    Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

    const int32 StoreSlot =
        PendingDragStoreSlot >= 0 ? PendingDragStoreSlot : GetPressedStoreSlot();
    PendingDragStoreSlot = -1;

    if (StoreSlot >= 0)
    {
        OutOperation = CreateStoreDragOperation(StoreSlot);
    }
}

void UDungeonLegacyStoreHudWidget::WireStoreButtons()
{
    StoreButtons.Reset();
    StoreButtons.Append(
        {Btn_0, Btn_1, Btn_2, Btn_3, Btn_4, Btn_5, Btn_6, Btn_7, Btn_8});

    for (int32 SlotIndex = 0; SlotIndex < StoreButtons.Num(); ++SlotIndex)
    {
        UButton* Button = StoreButtons[SlotIndex];
        if (Button == nullptr)
        {
            continue;
        }

        Button->SetClickMethod(EButtonClickMethod::DownAndUp);
    }
}

AActor* UDungeonLegacyStoreHudWidget::ResolveDungeonGrid() const
{
    if (DungeonGridActor.IsValid())
    {
        return DungeonGridActor.Get();
    }

    UWorld* World = GetWorld();
    if (World == nullptr)
    {
        return nullptr;
    }

    TArray<AActor*> Candidates;
    UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), Candidates);
    for (AActor* Actor : Candidates)
    {
        if (Actor != nullptr && Actor->GetClass()->GetName().Contains(TEXT("BP_DungeonGrid")))
        {
            return Actor;
        }
    }

    return nullptr;
}

bool UDungeonLegacyStoreHudWidget::CallGridBoolFunction(const FName FunctionName, const int32 IntArg)
{
    AActor* Grid = ResolveDungeonGrid();
    if (Grid == nullptr)
    {
        return false;
    }

    UFunction* Function = Grid->FindFunction(FunctionName);
    if (Function == nullptr)
    {
        return false;
    }

    struct FArmStoreDragParams
    {
        int32 ItemIndex = -1;
        bool ReturnValue = false;
    };

    FArmStoreDragParams Params;
    Params.ItemIndex = IntArg;
    Grid->ProcessEvent(Function, &Params);
    return Params.ReturnValue;
}

void UDungeonLegacyStoreHudWidget::CallGridVoidFunction(const FName FunctionName)
{
    AActor* Grid = ResolveDungeonGrid();
    if (Grid == nullptr)
    {
        return;
    }

    UFunction* Function = Grid->FindFunction(FunctionName);
    if (Function == nullptr)
    {
        return;
    }

    Grid->ProcessEvent(Function, nullptr);
}

void UDungeonLegacyStoreHudWidget::CallGridVoidFunction(const FName FunctionName, const int32 IntArg)
{
    (void)IntArg;
    CallGridVoidFunction(FunctionName);
}

UDungeonStoreItemDragDropOperation* UDungeonLegacyStoreHudWidget::CreateStoreDragOperation(
    const int32 StoreSlotIndex)
{
    if (!CallGridBoolFunction(FName(TEXT("ArmStoreDrag")), StoreSlotIndex))
    {
        return nullptr;
    }

    UDragDropOperation* BaseOperation =
        UWidgetBlueprintLibrary::CreateDragDropOperation(UDungeonStoreItemDragDropOperation::StaticClass());
    UDungeonStoreItemDragDropOperation* Operation =
        Cast<UDungeonStoreItemDragDropOperation>(BaseOperation);
    if (Operation == nullptr)
    {
        return nullptr;
    }

    Operation->StoreSlotIndex = StoreSlotIndex;
    Operation->SourceHud = this;
    Operation->Pivot = EDragPivot::MouseDown;
    return Operation;
}

bool UDungeonLegacyStoreHudWidget::HandleDragOverStoreItem(
    const UDungeonStoreItemDragDropOperation* Operation)
{
    if (Operation == nullptr)
    {
        return false;
    }

    CallGridVoidFunction(FName(TEXT("PreviewStoreDrag")));
    return true;
}

bool UDungeonLegacyStoreHudWidget::HandleDropStoreItem(const UDungeonStoreItemDragDropOperation* Operation)
{
    if (Operation == nullptr)
    {
        return false;
    }

    struct FCommitParams
    {
        bool ReturnValue = false;
    };

    AActor* Grid = ResolveDungeonGrid();
    if (Grid == nullptr)
    {
        return false;
    }

    UFunction* Function = Grid->FindFunction(FName(TEXT("CommitStoreDrag")));
    if (Function == nullptr)
    {
        return false;
    }

    FCommitParams Params;
    Grid->ProcessEvent(Function, &Params);
    return Params.ReturnValue;
}

void UDungeonLegacyStoreHudWidget::HandleDragLeaveStoreItem()
{
    CallGridVoidFunction(FName(TEXT("CancelStoreDrag")));
}

int32 UDungeonLegacyStoreHudWidget::GetPressedStoreSlot() const
{
    for (int32 SlotIndex = 0; SlotIndex < StoreButtons.Num(); ++SlotIndex)
    {
        const UButton* Button = StoreButtons[SlotIndex];
        if (Button != nullptr && Button->IsPressed())
        {
            return SlotIndex;
        }
    }

    return -1;
}

int32 UDungeonLegacyStoreHudWidget::GetHoveredStoreSlot() const
{
    for (int32 SlotIndex = 0; SlotIndex < StoreButtons.Num(); ++SlotIndex)
    {
        const UButton* Button = StoreButtons[SlotIndex];
        if (Button != nullptr && Button->IsHovered())
        {
            return SlotIndex;
        }
    }

    return -1;
}