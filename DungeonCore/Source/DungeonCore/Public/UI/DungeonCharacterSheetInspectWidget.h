#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "DungeonCharacterSheetInspectWidget.generated.h"

class AActor;
class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UDungeonCharacterSheetData;
class UHorizontalBox;
class UImage;
class USizeBox;
class UTextBlock;
class UVerticalBox;
class SWidget;

/** Compact gallery / inspect card docked beside a selected exhibit in screen space. */
UCLASS()
class DUNGEONCORE_API UDungeonCharacterSheetInspectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	virtual void NativeConstruct() override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Character|Gallery")
	void OpenForSheet(const UDungeonCharacterSheetData* Sheet, AActor* AnchorActor);

	UFUNCTION(BlueprintCallable, Category = "Character|Gallery")
	void ClosePanel();

protected:
	void BuildPanel();

	void RefreshCard(const UDungeonCharacterSheetData* Sheet);

	void UpdateAnchorScreenPosition();

	UTextBlock* CreateText(
		const FName WidgetName,
		const FName Typeface,
		const int32 Size,
		const int32 LetterSpacing,
		const FLinearColor& Color);

	UWidget* CreateDivider(const FName WidgetName);

	UTextBlock* CreateSectionKicker(const FName WidgetName, const FText& Label);

	UBorder* CreateChip(const FText& Label, const FText& Value);

	UWidget* CreateRatingRow(const FText& Label, const int32 Rating);

	UWidget* CreateAbilityRow(const FText& SlotLabel, const FText& AbilityName, const FText& Meta);

	bool bPanelBuilt = false;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY()
	TObjectPtr<UBorder> PanelBorder;

	UPROPERTY()
	TObjectPtr<USizeBox> PanelSizeBox;

	UPROPERTY()
	TObjectPtr<UVerticalBox> ContentBox;

	UPROPERTY()
	TObjectPtr<UImage> PortraitImage;

	UPROPERTY()
	TObjectPtr<UBorder> PortraitBorder;

	UPROPERTY()
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY()
	TObjectPtr<UTextBlock> BadgeText;

	UPROPERTY()
	TObjectPtr<UTextBlock> IdText;

	UPROPERTY()
	TObjectPtr<UTextBlock> TaglineText;

	UPROPERTY()
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY()
	TObjectPtr<UHorizontalBox> VitalsRow;

	UPROPERTY()
	TObjectPtr<UVerticalBox> RatingsBox;

	UPROPERTY()
	TObjectPtr<UVerticalBox> AbilitiesBox;

	UPROPERTY()
	TObjectPtr<UBorder> KnowledgesSection;

	UPROPERTY()
	TObjectPtr<UTextBlock> KnowledgesText;

	UPROPERTY()
	TObjectPtr<UCanvasPanelSlot> PanelSlot;

	UPROPERTY()
	TWeakObjectPtr<AActor> AnchorActorWeak;
};
