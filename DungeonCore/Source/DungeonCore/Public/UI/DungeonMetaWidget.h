#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Meta/DungeonMetaTypes.h"
#include "DungeonMetaWidget.generated.h"

class UCanvasPanel;
class UBorder;
class UTextBlock;
class UButton;
class UProgressBar;
class UDungeonMetaSubsystem;
class UDungeonMetaButtonProxy;

UCLASS()
class DUNGEONCORE_API UDungeonMetaWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetSubsystem(UDungeonMetaSubsystem* InSubsystem);
	void RefreshFromSubsystem();
	UDungeonMetaSubsystem* GetSubsystem() const { return Subsystem; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void BuildTree();
	UBorder* AddPanel(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, const FLinearColor& Color, const FAnchors& Anchors = FAnchors(0.0f, 0.0f));
	UTextBlock* AddText(UCanvasPanel* Parent, const FString& Text, const FVector2D& Pos, const FVector2D& Size, int32 FontSize, const FLinearColor& Color, const FAnchors& Anchors = FAnchors(0.0f, 0.0f), bool bCenter = false);
	UButton* AddButton(UCanvasPanel* Parent, FName ActionId, const FString& Label, const FVector2D& Pos, const FVector2D& Size, const FAnchors& Anchors = FAnchors(0.0f, 0.0f), const FLinearColor& Tint = FLinearColor(0.12f, 0.16f, 0.24f, 1.0f));
	void SetButtonLabel(UButton* Button, const FString& Label);
	void SetVisibilitySafe(UWidget* Widget, bool bShown, bool bHitTest = false);
	void RebuildUnitBars();
	void RebuildWorldOverlay();
	UDungeonMetaButtonProxy* MakeProxy();

	UPROPERTY(Transient)
	TObjectPtr<UDungeonMetaSubsystem> Subsystem;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UDungeonMetaButtonProxy>> Proxies;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> StartScreenRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> NewGameCardRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> LoadPanelRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> OptionsPanelRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> TransitionRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> GameOverRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> EventPanelRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> TutorialRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> InspectRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> DebugRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> MessageLogRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> FaqRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> WillIntroRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> HudRoot;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> WorldRoot;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> WorldDynamicWidgets;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CardSummaryText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> OptionsText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TransitionText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GameOverText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EventTitleText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EventDescText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TutorialText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InspectTextBlock;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MessageLogText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FaqTextBlock;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WillIntroTextBlock;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EventBannerText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CoreText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RaidText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StateText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatsText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WillTextBlock;
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> CoreBar;
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> XPBar;
	UPROPERTY(Transient)
	TObjectPtr<UButton> EventMarkerButton;
	UPROPERTY(Transient)
	TObjectPtr<UButton> EventAcceptButton;
	UPROPERTY(Transient)
	TObjectPtr<UButton> EventDeclineButton;

	TMap<FName, TObjectPtr<UButton>> Buttons;
	TMap<FName, TObjectPtr<UTextBlock>> ButtonLabels;
	float OverlayRefreshTimer = 0.0f;
};

UCLASS()
class UDungeonMetaButtonProxy : public UObject
{
	GENERATED_BODY()

public:
	TWeakObjectPtr<UDungeonMetaWidget> OwnerWidget;
	FName ActionId;

	UFUNCTION()
	void HandleClicked();
};
