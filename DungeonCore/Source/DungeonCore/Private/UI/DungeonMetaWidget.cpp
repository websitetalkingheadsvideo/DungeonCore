#include "UI/DungeonMetaWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/DungeonMetaSubsystem.h"
#include "Settings/DungeonSettingsSubsystem.h"

namespace
{
	const FLinearColor PanelInk(0.035f, 0.028f, 0.045f, 0.94f);
	const FLinearColor PanelInkSoft(0.06f, 0.05f, 0.08f, 0.9f);
	const FLinearColor GoldInk(0.92f, 0.78f, 0.45f, 1.0f);
	const FLinearColor BoneInk(0.93f, 0.9f, 0.84f, 1.0f);
	const FLinearColor MutedInk(0.68f, 0.66f, 0.72f, 1.0f);
	const FLinearColor ButtonInk(0.15f, 0.12f, 0.2f, 1.0f);
	const FLinearColor ButtonDanger(0.42f, 0.14f, 0.14f, 1.0f);
	const FLinearColor ButtonGood(0.16f, 0.32f, 0.22f, 1.0f);

	FVector2D ComputeAlignment(const FAnchors& Anchors)
	{
		FVector2D Alignment(0.0f, 0.0f);
		if (Anchors.Minimum.X >= 0.5f && Anchors.Maximum.X <= 0.5f)
		{
			Alignment.X = 0.5f;
		}
		if (Anchors.Minimum.Y >= 0.99f)
		{
			Alignment.Y = 1.0f;
		}
		else if (Anchors.Minimum.Y >= 0.5f && Anchors.Maximum.Y <= 0.5f)
		{
			Alignment.Y = 0.5f;
		}
		return Alignment;
	}

	void PlaceOnCanvas(UCanvasPanel* Parent, UWidget* Widget, const FVector2D& Pos, const FVector2D& Size, const FAnchors& Anchors)
	{
		if (Parent == nullptr || Widget == nullptr)
		{
			return;
		}
		UCanvasPanelSlot* Slot = Parent->AddChildToCanvas(Widget);
		if (Slot == nullptr)
		{
			return;
		}
		Slot->SetAnchors(Anchors);
		const bool bStretch = !FMath::IsNearlyEqual(Anchors.Minimum.X, Anchors.Maximum.X) || !FMath::IsNearlyEqual(Anchors.Minimum.Y, Anchors.Maximum.Y);
		if (bStretch)
		{
			Slot->SetOffsets(FMargin(Pos.X, Pos.Y, Size.X, Size.Y));
		}
		else
		{
			Slot->SetAlignment(ComputeAlignment(Anchors));
			Slot->SetAutoSize(false);
			Slot->SetPosition(Pos);
			Slot->SetSize(Size);
		}
	}

	void ApplyFont(UTextBlock* Text, int32 FontSize, bool bCenter)
	{
		if (Text == nullptr)
		{
			return;
		}
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = FontSize;
		Text->SetFont(Font);
		if (bCenter)
		{
			Text->SetJustification(ETextJustify::Center);
		}
	}
}

void UDungeonMetaWidget::SetSubsystem(UDungeonMetaSubsystem* InSubsystem)
{
	Subsystem = InSubsystem;
	BuildTree();
	RefreshFromSubsystem();
}

void UDungeonMetaWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildTree();
}

void UDungeonMetaWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BuildTree();
}

void UDungeonMetaWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshFromSubsystem();
	OverlayRefreshTimer -= InDeltaTime;
	if (OverlayRefreshTimer <= 0.0f)
	{
		OverlayRefreshTimer = 0.08f;
		RebuildWorldOverlay();
	}
}

UDungeonMetaButtonProxy* UDungeonMetaWidget::MakeProxy()
{
	UDungeonMetaButtonProxy* Proxy = NewObject<UDungeonMetaButtonProxy>(this);
	Proxies.Add(Proxy);
	return Proxy;
}

UBorder* UDungeonMetaWidget::AddPanel(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, const FLinearColor& Color, const FAnchors& Anchors)
{
	if (Parent == nullptr || WidgetTree == nullptr)
	{
		return nullptr;
	}
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Border->SetBrushColor(Color);
	Border->SetPadding(FMargin(10.0f));
	PlaceOnCanvas(Parent, Border, Pos, Size, Anchors);
	return Border;
}

UTextBlock* UDungeonMetaWidget::AddText(UCanvasPanel* Parent, const FString& Text, const FVector2D& Pos, const FVector2D& Size, int32 FontSize, const FLinearColor& Color, const FAnchors& Anchors, bool bCenter)
{
	if (Parent == nullptr || WidgetTree == nullptr)
	{
		return nullptr;
	}
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	TextBlock->SetText(FText::FromString(Text));
	TextBlock->SetColorAndOpacity(FSlateColor(Color));
	ApplyFont(TextBlock, FontSize, bCenter);
	if (Size.X > 120.0f)
	{
		TextBlock->SetAutoWrapText(true);
	}
	PlaceOnCanvas(Parent, TextBlock, Pos, Size, Anchors);
	return TextBlock;
}

UButton* UDungeonMetaWidget::AddButton(UCanvasPanel* Parent, FName ActionId, const FString& Label, const FVector2D& Pos, const FVector2D& Size, const FAnchors& Anchors, const FLinearColor& Tint)
{
	if (Parent == nullptr || WidgetTree == nullptr)
	{
		return nullptr;
	}
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(Tint);
	UTextBlock* LabelBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelBlock->SetText(FText::FromString(Label));
	LabelBlock->SetColorAndOpacity(FSlateColor(BoneInk));
	ApplyFont(LabelBlock, 16, true);
	Button->AddChild(LabelBlock);
	PlaceOnCanvas(Parent, Button, Pos, Size, Anchors);

	UDungeonMetaButtonProxy* Proxy = MakeProxy();
	if (Proxy != nullptr)
	{
		Proxy->OwnerWidget = this;
		Proxy->ActionId = ActionId;
		Button->OnClicked.AddDynamic(Proxy, &UDungeonMetaButtonProxy::HandleClicked);
	}
	Buttons.Add(ActionId, Button);
	ButtonLabels.Add(ActionId, LabelBlock);
	return Button;
}

void UDungeonMetaWidget::SetButtonLabel(UButton* Button, const FString& Label)
{
	if (Button == nullptr)
	{
		return;
	}
	if (UTextBlock* Text = Cast<UTextBlock>(Button->GetContent()))
	{
		Text->SetText(FText::FromString(Label));
	}
}

void UDungeonMetaWidget::SetVisibilitySafe(UWidget* Widget, bool bShown, bool bHitTest)
{
	if (Widget == nullptr)
	{
		return;
	}
	if (!bShown)
	{
		Widget->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		Widget->SetVisibility(bHitTest ? ESlateVisibility::Visible : ESlateVisibility::SelfHitTestInvisible);
	}
}

void UDungeonMetaWidget::BuildTree()
{
	if (RootCanvas != nullptr)
	{
		return;
	}
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	}
	if (WidgetTree == nullptr)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MetaRootCanvas"));
	WidgetTree->RootWidget = RootCanvas;
	RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	auto MakeLayer = [this](const TCHAR* Name, int32 ZOrder) -> UCanvasPanel*
	{
		UCanvasPanel* Panel = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Name);
		if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(Panel))
		{
			Slot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			Slot->SetOffsets(FMargin(0.0f));
			Slot->SetZOrder(ZOrder);
		}
		Panel->SetVisibility(ESlateVisibility::Collapsed);
		return Panel;
	};

	WorldRoot = MakeLayer(TEXT("WorldLayer"), 0);
	HudRoot = MakeLayer(TEXT("HudLayer"), 1);
	MessageLogRoot = MakeLayer(TEXT("MessageLogLayer"), 2);
	FaqRoot = MakeLayer(TEXT("FaqLayer"), 2);
	InspectRoot = MakeLayer(TEXT("InspectLayer"), 3);
	DebugRoot = MakeLayer(TEXT("DebugLayer"), 4);
	TutorialRoot = MakeLayer(TEXT("TutorialLayer"), 5);
	EventPanelRoot = MakeLayer(TEXT("EventLayer"), 6);
	TransitionRoot = MakeLayer(TEXT("TransitionLayer"), 7);
	WillIntroRoot = MakeLayer(TEXT("WillIntroLayer"), 7);
	GameOverRoot = MakeLayer(TEXT("GameOverLayer"), 8);
	OptionsPanelRoot = MakeLayer(TEXT("OptionsLayer"), 9);
	LoadPanelRoot = MakeLayer(TEXT("LoadLayer"), 10);
	NewGameCardRoot = MakeLayer(TEXT("NewGameCardLayer"), 11);
	StartScreenRoot = MakeLayer(TEXT("StartScreenLayer"), 12);

	const FAnchors Center(0.5f, 0.5f);

	// ---------------- Start screen ----------------
	AddPanel(StartScreenRoot, FVector2D(0.0f, 0.0f), FVector2D(0.0f, 0.0f), FLinearColor(0.02f, 0.015f, 0.03f, 0.92f), FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	TitleText = AddText(StartScreenRoot, TEXT("DUNGEON CORE"), FVector2D(0.0f, -230.0f), FVector2D(1000.0f, 80.0f), 54, GoldInk, Center, true);
	AddText(StartScreenRoot, TEXT("Dig deep. Build the traps. Keep the core alive."), FVector2D(0.0f, -150.0f), FVector2D(900.0f, 36.0f), 20, MutedInk, Center, true);
	AddButton(StartScreenRoot, TEXT("start_continue"), TEXT("Continue"), FVector2D(0.0f, -70.0f), FVector2D(340.0f, 52.0f), Center, ButtonGood);
	AddButton(StartScreenRoot, TEXT("start_new"), TEXT("New Game"), FVector2D(0.0f, -8.0f), FVector2D(340.0f, 52.0f), Center);
	AddButton(StartScreenRoot, TEXT("start_load"), TEXT("Load Game"), FVector2D(0.0f, 54.0f), FVector2D(340.0f, 52.0f), Center);
	AddButton(StartScreenRoot, TEXT("start_options"), TEXT("Options"), FVector2D(0.0f, 116.0f), FVector2D(340.0f, 52.0f), Center);

	// ---------------- New Game card ----------------
	AddPanel(NewGameCardRoot, FVector2D(0.0f, 0.0f), FVector2D(820.0f, 600.0f), PanelInk, Center);
	AddText(NewGameCardRoot, TEXT("NEW GAME"), FVector2D(0.0f, -260.0f), FVector2D(700.0f, 44.0f), 32, GoldInk, Center, true);
	CardSummaryText = AddText(NewGameCardRoot, TEXT(""), FVector2D(0.0f, -212.0f), FVector2D(720.0f, 36.0f), 18, BoneInk, Center, true);

	const TCHAR* CardRows[] = { TEXT("Theme"), TEXT("Family"), TEXT("Randomness"), TEXT("Difficulty"), TEXT("Map Size"), TEXT("Core Color") };
	const TCHAR* CardActions[] = { TEXT("card_theme"), TEXT("card_family"), TEXT("card_random"), TEXT("card_difficulty"), TEXT("card_map"), TEXT("card_corecolor") };
	for (int32 Row = 0; Row < 6; ++Row)
	{
		const float Y = -150.0f + Row * 58.0f;
		AddText(NewGameCardRoot, CardRows[Row], FVector2D(-330.0f, Y), FVector2D(240.0f, 36.0f), 20, BoneInk, Center, false);
		AddButton(NewGameCardRoot, FName(*FString::Printf(TEXT("%s_prev"), CardActions[Row])), TEXT("<"), FVector2D(-30.0f, Y), FVector2D(64.0f, 42.0f), Center);
		AddButton(NewGameCardRoot, FName(*FString::Printf(TEXT("%s_next"), CardActions[Row])), TEXT(">"), FVector2D(50.0f, Y), FVector2D(64.0f, 42.0f), Center);
	}
	AddButton(NewGameCardRoot, TEXT("card_start"), TEXT("Enter the Dungeon"), FVector2D(-130.0f, 210.0f), FVector2D(260.0f, 52.0f), Center, ButtonGood);
	AddButton(NewGameCardRoot, TEXT("card_back"), TEXT("Back"), FVector2D(130.0f, 210.0f), FVector2D(180.0f, 52.0f), Center);

	// ---------------- Load panel ----------------
	AddPanel(LoadPanelRoot, FVector2D(0.0f, 0.0f), FVector2D(620.0f, 460.0f), PanelInk, Center);
	AddText(LoadPanelRoot, TEXT("LOAD GAME"), FVector2D(0.0f, -190.0f), FVector2D(520.0f, 40.0f), 30, GoldInk, Center, true);
	AddButton(LoadPanelRoot, TEXT("load_slot_0"), TEXT("Slot 1"), FVector2D(0.0f, -90.0f), FVector2D(480.0f, 52.0f), Center);
	AddButton(LoadPanelRoot, TEXT("load_slot_1"), TEXT("Slot 2"), FVector2D(0.0f, -24.0f), FVector2D(480.0f, 52.0f), Center);
	AddButton(LoadPanelRoot, TEXT("load_slot_2"), TEXT("Slot 3"), FVector2D(0.0f, 42.0f), FVector2D(480.0f, 52.0f), Center);
	AddButton(LoadPanelRoot, TEXT("panel_back"), TEXT("Back"), FVector2D(0.0f, 140.0f), FVector2D(200.0f, 46.0f), Center);

	// ---------------- Options panel ----------------
	AddPanel(OptionsPanelRoot, FVector2D(0.0f, 0.0f), FVector2D(620.0f, 480.0f), PanelInk, Center);
	AddText(OptionsPanelRoot, TEXT("AUDIO OPTIONS"), FVector2D(0.0f, -200.0f), FVector2D(520.0f, 40.0f), 30, GoldInk, Center, true);
	OptionsText = AddText(OptionsPanelRoot, TEXT(""), FVector2D(0.0f, -140.0f), FVector2D(520.0f, 100.0f), 20, BoneInk, Center, true);
	AddButton(OptionsPanelRoot, TEXT("options_master_down"), TEXT("Master -"), FVector2D(-130.0f, -40.0f), FVector2D(180.0f, 46.0f), Center);
	AddButton(OptionsPanelRoot, TEXT("options_master_up"), TEXT("Master +"), FVector2D(130.0f, -40.0f), FVector2D(180.0f, 46.0f), Center);
	AddButton(OptionsPanelRoot, TEXT("options_music_down"), TEXT("Music -"), FVector2D(-130.0f, 20.0f), FVector2D(180.0f, 46.0f), Center);
	AddButton(OptionsPanelRoot, TEXT("options_music_up"), TEXT("Music +"), FVector2D(130.0f, 20.0f), FVector2D(180.0f, 46.0f), Center);
	AddButton(OptionsPanelRoot, TEXT("options_effects_down"), TEXT("Effects -"), FVector2D(-130.0f, 80.0f), FVector2D(180.0f, 46.0f), Center);
	AddButton(OptionsPanelRoot, TEXT("options_effects_up"), TEXT("Effects +"), FVector2D(130.0f, 80.0f), FVector2D(180.0f, 46.0f), Center);
	AddButton(OptionsPanelRoot, TEXT("panel_back"), TEXT("Back"), FVector2D(0.0f, 160.0f), FVector2D(200.0f, 46.0f), Center);

	// ---------------- Transition overlay ----------------
	AddPanel(TransitionRoot, FVector2D(0.0f, 0.0f), FVector2D(0.0f, 0.0f), FLinearColor(0.0f, 0.0f, 0.0f, 0.95f), FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	TransitionText = AddText(TransitionRoot, TEXT("The mountain wakes..."), FVector2D(0.0f, 0.0f), FVector2D(900.0f, 60.0f), 36, GoldInk, Center, true);

	// ---------------- Game over ----------------
	AddPanel(GameOverRoot, FVector2D(0.0f, 0.0f), FVector2D(0.0f, 0.0f), FLinearColor(0.05f, 0.0f, 0.0f, 0.9f), FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	GameOverText = AddText(GameOverRoot, TEXT("THE CORE HAS FALLEN"), FVector2D(0.0f, -110.0f), FVector2D(900.0f, 140.0f), 40, FLinearColor(1.0f, 0.45f, 0.35f), Center, true);
	AddButton(GameOverRoot, TEXT("restart"), TEXT("Restart"), FVector2D(0.0f, 50.0f), FVector2D(260.0f, 52.0f), Center, ButtonGood);
	AddButton(GameOverRoot, TEXT("main_menu"), TEXT("Main Menu"), FVector2D(0.0f, 114.0f), FVector2D(260.0f, 52.0f), Center);

	// ---------------- Event choice ----------------
	AddPanel(EventPanelRoot, FVector2D(0.0f, 0.0f), FVector2D(760.0f, 360.0f), PanelInk, Center);
	EventTitleText = AddText(EventPanelRoot, TEXT("Event"), FVector2D(0.0f, -130.0f), FVector2D(680.0f, 44.0f), 28, GoldInk, Center, true);
	EventDescText = AddText(EventPanelRoot, TEXT(""), FVector2D(0.0f, -10.0f), FVector2D(680.0f, 160.0f), 18, BoneInk, Center, true);
	EventAcceptButton = AddButton(EventPanelRoot, TEXT("event_accept"), TEXT("Accept"), FVector2D(-220.0f, 120.0f), FVector2D(190.0f, 48.0f), Center, ButtonGood);
	EventDeclineButton = AddButton(EventPanelRoot, TEXT("event_decline"), TEXT("Decline"), FVector2D(0.0f, 120.0f), FVector2D(190.0f, 48.0f), Center);
	AddButton(EventPanelRoot, TEXT("event_marker"), TEXT("Go to Marker"), FVector2D(220.0f, 120.0f), FVector2D(190.0f, 48.0f), Center);

	// ---------------- Tutorial ----------------
	AddPanel(TutorialRoot, FVector2D(0.0f, 320.0f), FVector2D(760.0f, 130.0f), PanelInkSoft, Center);
	TutorialText = AddText(TutorialRoot, TEXT(""), FVector2D(0.0f, 290.0f), FVector2D(700.0f, 80.0f), 17, BoneInk, Center, false);
	AddButton(TutorialRoot, TEXT("tutorial_next"), TEXT("Next Hint"), FVector2D(-120.0f, 360.0f), FVector2D(180.0f, 38.0f), Center);
	AddButton(TutorialRoot, TEXT("tutorial_skip"), TEXT("Skip Tutorial"), FVector2D(120.0f, 360.0f), FVector2D(180.0f, 38.0f), Center);

	// ---------------- Inspect sheet ----------------
	AddPanel(InspectRoot, FVector2D(0.0f, 0.0f), FVector2D(860.0f, 680.0f), PanelInk, Center);
	InspectTextBlock = AddText(InspectRoot, TEXT(""), FVector2D(0.0f, -20.0f), FVector2D(800.0f, 560.0f), 14, BoneInk, Center, false);
	AddButton(InspectRoot, TEXT("close_inspect"), TEXT("Close"), FVector2D(0.0f, 300.0f), FVector2D(200.0f, 46.0f), Center);

	// ---------------- Message log ----------------
	AddPanel(MessageLogRoot, FVector2D(0.0f, 0.0f), FVector2D(760.0f, 480.0f), PanelInk, Center);
	MessageLogText = AddText(MessageLogRoot, TEXT(""), FVector2D(0.0f, -20.0f), FVector2D(700.0f, 380.0f), 14, BoneInk, Center, false);
	AddButton(MessageLogRoot, TEXT("close_log"), TEXT("Close"), FVector2D(0.0f, 205.0f), FVector2D(200.0f, 42.0f), Center);

	// ---------------- Will FAQ ----------------
	AddPanel(FaqRoot, FVector2D(0.0f, 0.0f), FVector2D(940.0f, 660.0f), PanelInk, Center);
	AddText(FaqRoot, TEXT("ASK WILL"), FVector2D(0.0f, -300.0f), FVector2D(860.0f, 40.0f), 30, GoldInk, Center, true);
	FaqTextBlock = AddText(FaqRoot, TEXT(""), FVector2D(0.0f, -10.0f), FVector2D(880.0f, 540.0f), 14, BoneInk, Center, false);
	AddButton(FaqRoot, TEXT("close_faq"), TEXT("Close"), FVector2D(0.0f, 296.0f), FVector2D(200.0f, 42.0f), Center);

	// ---------------- Will intro ----------------
	AddPanel(WillIntroRoot, FVector2D(0.0f, 0.0f), FVector2D(820.0f, 420.0f), PanelInk, Center);
	AddText(WillIntroRoot, TEXT("WILL"), FVector2D(0.0f, -170.0f), FVector2D(760.0f, 40.0f), 32, GoldInk, Center, true);
	WillIntroTextBlock = AddText(WillIntroRoot, TEXT(""), FVector2D(0.0f, -70.0f), FVector2D(730.0f, 230.0f), 18, BoneInk, Center, false);
	AddButton(WillIntroRoot, TEXT("will_intro_close"), TEXT("I am ready"), FVector2D(0.0f, 148.0f), FVector2D(240.0f, 48.0f), Center, ButtonGood);

	// ---------------- Debug console ----------------
	AddPanel(DebugRoot, FVector2D(0.0f, 0.0f), FVector2D(760.0f, 540.0f), PanelInk, Center);
	AddText(DebugRoot, TEXT("DEBUG CONSOLE"), FVector2D(0.0f, -235.0f), FVector2D(680.0f, 40.0f), 28, GoldInk, Center, true);
	const TCHAR* DebugActions[][2] = {
		{ TEXT("debug_mana"), TEXT("Add 100 Mana") },
		{ TEXT("debug_level"), TEXT("Level Up Core") },
		{ TEXT("debug_raid"), TEXT("Start Raid Now") },
		{ TEXT("debug_kill"), TEXT("Kill Invaders") },
		{ TEXT("debug_spawn"), TEXT("Spawn Invader") },
		{ TEXT("debug_defender"), TEXT("Add Defender") },
		{ TEXT("debug_event_general"), TEXT("Force General Event") },
		{ TEXT("debug_event_place"), TEXT("Force Place Event") },
		{ TEXT("debug_save"), TEXT("Save Slot 1") },
		{ TEXT("debug_load"), TEXT("Load Slot 1") },
		{ TEXT("debug_heal_core"), TEXT("Heal Core") },
		{ TEXT("debug_close"), TEXT("Close") }
	};
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const int32 Col = Index % 3;
		const int32 Row = Index / 3;
		AddButton(DebugRoot, FName(DebugActions[Index][0]), DebugActions[Index][1], FVector2D(-240.0f + Col * 240.0f, -170.0f + Row * 96.0f), FVector2D(220.0f, 52.0f), Center);
	}

	// ---------------- HUD ----------------
	const FAnchors TopRight(1.0f, 0.0f);
	const FAnchors TopCenter(0.5f, 0.0f);
	EventBannerText = AddText(HudRoot, TEXT(""), FVector2D(0.0f, 96.0f), FVector2D(900.0f, 32.0f), 20, GoldInk, TopCenter, true);
	StatusText = AddText(HudRoot, TEXT(""), FVector2D(0.0f, 130.0f), FVector2D(900.0f, 26.0f), 15, MutedInk, TopCenter, true);
	CoreText = AddText(HudRoot, TEXT(""), FVector2D(-420.0f, 92.0f), FVector2D(380.0f, 26.0f), 16, BoneInk, TopRight, false);
	CoreBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	CoreBar->SetFillColorAndOpacity(FLinearColor(0.75f, 0.16f, 0.14f, 1.0f));
	PlaceOnCanvas(HudRoot, CoreBar, FVector2D(-420.0f, 122.0f), FVector2D(380.0f, 16.0f), TopRight);
	XPBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	XPBar->SetFillColorAndOpacity(FLinearColor(0.25f, 0.62f, 0.9f, 1.0f));
	PlaceOnCanvas(HudRoot, XPBar, FVector2D(-420.0f, 144.0f), FVector2D(380.0f, 10.0f), TopRight);
	RaidText = AddText(HudRoot, TEXT(""), FVector2D(-420.0f, 162.0f), FVector2D(380.0f, 26.0f), 17, FLinearColor(1.0f, 0.6f, 0.35f), TopRight, false);
	StateText = AddText(HudRoot, TEXT(""), FVector2D(-420.0f, 194.0f), FVector2D(380.0f, 46.0f), 14, MutedInk, TopRight, false);
	StatsText = AddText(HudRoot, TEXT(""), FVector2D(-420.0f, 244.0f), FVector2D(380.0f, 80.0f), 14, BoneInk, TopRight, false);
	WillTextBlock = AddText(HudRoot, TEXT(""), FVector2D(0.0f, -150.0f), FVector2D(900.0f, 44.0f), 17, GoldInk, FAnchors(0.5f, 1.0f), true);

	const TCHAR* HudActions[][2] = {
		{ TEXT("raid_now"), TEXT("Start Raid") },
		{ TEXT("absorb"), TEXT("Absorb Dead") },
		{ TEXT("toggle_power"), TEXT("Power Room") },
		{ TEXT("stair"), TEXT("Descend Stair") },
		{ TEXT("extra_next"), TEXT("Next Item") },
		{ TEXT("extra_place"), TEXT("Place Item") },
		{ TEXT("sell_item"), TEXT("Sell Item") },
		{ TEXT("move_item"), TEXT("Move Item") },
		{ TEXT("inspect"), TEXT("Inspect Sheet") },
		{ TEXT("message_log"), TEXT("Log") },
		{ TEXT("save_0"), TEXT("Save") },
		{ TEXT("debug_toggle"), TEXT("Debug") },
		{ TEXT("main_menu"), TEXT("Main Menu") },
		{ TEXT("will_faq"), TEXT("Will FAQ") }
	};
	for (int32 Index = 0; Index < 14; ++Index)
	{
		const int32 Col = Index % 4;
		const int32 Row = Index / 4;
		AddButton(HudRoot, FName(HudActions[Index][0]), HudActions[Index][1], FVector2D(-420.0f + Col * 98.0f, 340.0f + Row * 44.0f), FVector2D(93.0f, 38.0f), TopRight, ButtonInk);
	}

	EventMarkerButton = AddButton(HudRoot, TEXT("event_marker"), TEXT("Event Here"), FVector2D(0.0f, 0.0f), FVector2D(150.0f, 34.0f), FAnchors(0.0f, 0.0f), ButtonGood);
	EventMarkerButton->SetVisibility(ESlateVisibility::Collapsed);
}

void UDungeonMetaWidget::RefreshFromSubsystem()
{
	if (Subsystem == nullptr)
	{
		return;
	}
	if (RootCanvas == nullptr)
	{
		BuildTree();
	}

	const EDungeonMetaPhase Phase = Subsystem->GetPhase();
	const bool bStart = Phase == EDungeonMetaPhase::StartScreen;
	const bool bPlaying = Phase == EDungeonMetaPhase::Playing;
	const bool bTransition = Phase == EDungeonMetaPhase::Transition;
	const bool bGameOver = Phase == EDungeonMetaPhase::GameOver;
	const FDungeonActiveEvent& ActiveEvent = Subsystem->GetActiveEvent();
	const bool bEventChoice = ActiveEvent.bActive && ActiveEvent.bChoiceOpen && !bStart && !bGameOver;

	SetVisibilitySafe(StartScreenRoot, bStart, true);
	SetVisibilitySafe(NewGameCardRoot, bStart && Subsystem->IsNewGameCardOpen(), true);
	SetVisibilitySafe(LoadPanelRoot, bStart && Subsystem->IsLoadPanelOpen(), true);
	SetVisibilitySafe(OptionsPanelRoot, bStart && Subsystem->IsOptionsOpen(), true);
	SetVisibilitySafe(TransitionRoot, bTransition, false);
	SetVisibilitySafe(GameOverRoot, bGameOver, true);
	SetVisibilitySafe(EventPanelRoot, bEventChoice, true);
	SetVisibilitySafe(TutorialRoot, Subsystem->IsTutorialActive() && bPlaying && !bEventChoice && !Subsystem->IsWillIntroOpen() && !Subsystem->IsWillFaqOpen(), true);
	SetVisibilitySafe(InspectRoot, Subsystem->IsInspectOpen() && !bStart, true);
	SetVisibilitySafe(DebugRoot, Subsystem->IsDebugOpen() && !bStart, true);
	SetVisibilitySafe(MessageLogRoot, Subsystem->IsMessageLogOpen() && !bStart, true);
	SetVisibilitySafe(FaqRoot, Subsystem->IsWillFaqOpen() && !bStart, true);
	SetVisibilitySafe(WillIntroRoot, Subsystem->IsWillIntroOpen() && bPlaying, true);
	SetVisibilitySafe(HudRoot, bPlaying || bTransition, false);
	SetVisibilitySafe(WorldRoot, bPlaying, false);

	if (bTransition && TransitionRoot != nullptr)
	{
		TransitionRoot->SetRenderOpacity(FMath::Clamp(Subsystem->GetTransitionAlpha(), 0.0f, 1.0f));
		if (TransitionText != nullptr)
		{
			TransitionText->SetText(FText::FromString(FString::Printf(TEXT("Entering the dungeon - core level %d"), Subsystem->GetCoreLevel())));
		}
	}

	if (bStart && CardSummaryText != nullptr)
	{
		static const TCHAR* Themes[] = { TEXT("Stone Halls"), TEXT("Mossy Crypt"), TEXT("Ember Depths"), TEXT("Frozen Vault") };
		static const TCHAR* Families[] = { TEXT("Orcs"), TEXT("Goblins"), TEXT("Undead"), TEXT("Beasts"), TEXT("Cultists"), TEXT("Fey") };
		static const TCHAR* RandomNames[] = { TEXT("Low"), TEXT("Medium"), TEXT("High") };
		static const TCHAR* Difficulties[] = { TEXT("Sanctuary"), TEXT("Standard"), TEXT("Iron Ley") };
		static const TCHAR* MapSizes[] = { TEXT("Small"), TEXT("Medium"), TEXT("Large") };
		static const TCHAR* CoreColors[] = { TEXT("Azure"), TEXT("Violet"), TEXT("Amber"), TEXT("Verdant") };
		CardSummaryText->SetText(FText::FromString(FString::Printf(TEXT("%s  |  %s  |  %s  |  %s  |  %s  |  %s"),
			Themes[FMath::Clamp(Subsystem->GetThemeIndex(), 0, 3)],
			Families[FMath::Clamp(Subsystem->GetFamilyIndex(), 0, 5)],
			RandomNames[FMath::Clamp(Subsystem->GetRandomnessIndex(), 0, 2)],
			Difficulties[FMath::Clamp(Subsystem->GetDifficultyIndex(), 0, 2)],
			MapSizes[FMath::Clamp(Subsystem->GetMapSizeIndex(), 0, 2)],
			CoreColors[FMath::Clamp(Subsystem->GetCoreColorIndex(), 0, 3)])));
	}

	if (bStart && Subsystem->IsLoadPanelOpen())
	{
		const TArray<FString> Summaries = Subsystem->GetSaveSlotSummaries();
		for (int32 SlotIndex = 0; SlotIndex < 3; ++SlotIndex)
		{
			UButton* Button = Buttons.FindRef(FName(*FString::Printf(TEXT("load_slot_%d"), SlotIndex)));
			const FString Summary = Summaries.IsValidIndex(SlotIndex) && !Summaries[SlotIndex].IsEmpty() ? Summaries[SlotIndex] : TEXT("Empty");
			SetButtonLabel(Button, FString::Printf(TEXT("Slot %d: %s"), SlotIndex + 1, *Summary));
		}
	}

	if (bStart && Subsystem->IsOptionsOpen() && OptionsText != nullptr)
	{
		const UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this);
		if (Settings != nullptr)
		{
			OptionsText->SetText(FText::FromString(FString::Printf(TEXT("Master Volume: %d%%\nMusic Volume: %d%%\nEffects Volume: %d%%"),
				FMath::RoundToInt(Settings->GetMasterVolume() * 100.0f),
				FMath::RoundToInt(Settings->GetMusicVolume() * 100.0f),
				FMath::RoundToInt(Settings->GetEffectsVolume() * 100.0f))));
		}
	}

	if (bGameOver && GameOverText != nullptr)
	{
		GameOverText->SetText(FText::FromString(FString::Printf(TEXT("THE CORE HAS FALLEN\n\nCore Level %d  |  Raid %d  |  Stratum %d"), Subsystem->GetCoreLevel(), Subsystem->GetRaidNumber(), Subsystem->GetCurrentStratum() + 1)));
	}

	if (bEventChoice)
	{
		if (EventTitleText != nullptr)
		{
			EventTitleText->SetText(FText::FromString(ActiveEvent.Title));
		}
		if (EventDescText != nullptr)
		{
			EventDescText->SetText(FText::FromString(FString::Printf(TEXT("%s\n\nAccept: %s\nDecline: %s"), *ActiveEvent.Description, *ActiveEvent.ChoiceAccept, *ActiveEvent.ChoiceDecline)));
		}
	}

	if (Subsystem->IsTutorialActive() && TutorialText != nullptr)
	{
		static const TCHAR* Steps[] = {
			TEXT("Welcome to the mountain. Look at your core and the HUD on the right."),
			TEXT("Dig a room by clicking a rock cell around the core."),
			TEXT("Open the store or pick a build item to place a trap in a room."),
			TEXT("Buy a defender from the Monster Generator."),
			TEXT("The first raid will always be a Common force. Watch the timer."),
			TEXT("When the raid begins the dungeon locks: no digging, building or jobs."),
			TEXT("Defenders notice invaders and chase them. Keep the core alive."),
			TEXT("When an invader falls, use Absorb Dead to claim Mana and XP."),
			TEXT("Save your dungeon and core progress from the HUD."),
			TEXT("Earn XP to level the core. Levels open deeper strata and bosses."),
			TEXT("Watch the map for event markers; click Event Here to snap the camera."),
			TEXT("Press Inspect Sheet to read your core, defenders and invaders."),
			TEXT("Tutorial complete. The mountain is yours to shape.")
		};
		const int32 Step = FMath::Clamp(Subsystem->GetTutorialStep(), 0, 12);
		TutorialText->SetText(FText::FromString(FString::Printf(TEXT("Tutorial %d / 13: %s"), Step + 1, Steps[Step])));
	}

	if (Subsystem->IsInspectOpen() && InspectTextBlock != nullptr)
	{
		InspectTextBlock->SetText(FText::FromString(Subsystem->GetInspectText()));
	}

	if (Subsystem->IsMessageLogOpen() && MessageLogText != nullptr)
	{
		const TArray<FString>& Log = Subsystem->GetMessageLog();
		FString Joined;
		const int32 StartIndex = FMath::Max(0, Log.Num() - 16);
		for (int32 Index = StartIndex; Index < Log.Num(); ++Index)
		{
			Joined += Log[Index];
			Joined += TEXT("\n");
		}
		MessageLogText->SetText(FText::FromString(Joined));
	}

	if (Subsystem->IsWillIntroOpen() && WillIntroTextBlock != nullptr)
	{
		WillIntroTextBlock->SetText(FText::FromString(Subsystem->GetWillIntroText()));
	}

	if (Subsystem->IsWillFaqOpen() && FaqTextBlock != nullptr)
	{
		FaqTextBlock->SetText(FText::FromString(Subsystem->GetWillFaqText()));
	}

	if ((bPlaying || bTransition) && HudRoot != nullptr)
	{
		if (CoreText != nullptr)
		{
			CoreText->SetText(FText::FromString(FString::Printf(TEXT("Core Lv %d   HP %.0f / %.0f   Rep %.0f"), Subsystem->GetCoreLevel(), Subsystem->GetCoreHealth(), Subsystem->GetMaxCoreHealth(), Subsystem->GetReputation())));
		}
		if (CoreBar != nullptr)
		{
			CoreBar->SetPercent(FMath::Clamp(Subsystem->GetCoreHealth() / FMath::Max(1.0f, Subsystem->GetMaxCoreHealth()), 0.0f, 1.0f));
		}
		if (XPBar != nullptr)
		{
			XPBar->SetPercent(FMath::Clamp(Subsystem->GetCoreXP() / FMath::Max(1.0f, Subsystem->GetCoreXPRequired()), 0.0f, 1.0f));
		}
		if (RaidText != nullptr)
		{
			if (Subsystem->GetRaidPhase() == EDungeonRaidPhase::Active)
			{
				RaidText->SetText(FText::FromString(FString::Printf(TEXT("RAID %d ACTIVE   %.0fs left   Invaders %d / %d"), Subsystem->GetRaidNumber(), Subsystem->GetRaidTimeLeft(), Subsystem->GetAliveInvaderCount(), Subsystem->GetRaidTotalCount())));
			}
			else if (Subsystem->GetRaidPhase() == EDungeonRaidPhase::Warning)
			{
				RaidText->SetText(FText::FromString(FString::Printf(TEXT("RAID WARNING   %.0fs until raid %d"), Subsystem->GetRaidWarningTime(), Subsystem->GetRaidNumber() + 1)));
			}
			else
			{
				RaidText->SetText(FText::FromString(FString::Printf(TEXT("Next raid in %.0fs (Raid %d)"), Subsystem->GetRaidCountdown(), Subsystem->GetRaidNumber() + 1)));
			}
		}
		if (StateText != nullptr)
		{
			StateText->SetText(FText::FromString(FString::Printf(TEXT("Stratum %d / %d   |   Tutorial %s   |   Raid lock %s\n%s"),
				Subsystem->GetCurrentStratum() + 1, Subsystem->GetUnlockedStratumCount(),
				Subsystem->IsTutorialActive() ? TEXT("active") : TEXT("done"),
				Subsystem->IsRaidLocked() ? TEXT("ON") : TEXT("off"),
				*Subsystem->GetNextUnlockText())));
		}
		if (StatsText != nullptr)
		{
			StatsText->SetText(FText::FromString(FString::Printf(TEXT("Mana %.0f / %.0f (+%.1f/s)   Defenders %d   Powered rooms %d\nCorpses %d   Worker Lv %d (XP %.0f)\nBuild item: %s"),
				Subsystem->GetMana(), Subsystem->GetMaxMana(), Subsystem->GetManaRegen(), Subsystem->GetDefenderCount(), Subsystem->GetPoweredRoomCount(),
				Subsystem->GetCorpseCount(), Subsystem->GetWorkerLevel(), Subsystem->GetWorkerXP(), *Subsystem->GetExtraBuildName())));
		}
		if (StatusText != nullptr)
		{
			StatusText->SetText(FText::FromString(Subsystem->GetStatusBanner()));
		}
		if (EventBannerText != nullptr)
		{
			EventBannerText->SetText(FText::FromString(Subsystem->GetEventBanner()));
		}
		if (WillTextBlock != nullptr)
		{
			WillTextBlock->SetText(FText::FromString(Subsystem->GetWillText()));
		}
		UButton* ExtraButton = Buttons.FindRef(TEXT("extra_next"));
		SetButtonLabel(ExtraButton, FString::Printf(TEXT("Next: %s"), *Subsystem->GetExtraBuildName()));
	}

	if (EventMarkerButton != nullptr)
	{
		const bool bShowMarker = bPlaying && Subsystem->HasEventMarker();
		EventMarkerButton->SetVisibility(bShowMarker ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShowMarker)
		{
			APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			FVector2D ScreenPos = FVector2D::ZeroVector;
			if (PC != nullptr && UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Subsystem->GetEventWorldLocation(), ScreenPos, false))
			{
				if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(EventMarkerButton->Slot))
				{
					CanvasSlot->SetPosition(ScreenPos - FVector2D(75.0f, 17.0f));
				}
			}
		}
	}
}

void UDungeonMetaWidget::RebuildUnitBars()
{
	RebuildWorldOverlay();
}

void UDungeonMetaWidget::RebuildWorldOverlay()
{
	if (WorldRoot == nullptr || WidgetTree == nullptr || Subsystem == nullptr)
	{
		return;
	}
	WorldRoot->ClearChildren();
	WorldDynamicWidgets.Reset();
	if (Subsystem->GetPhase() != EDungeonMetaPhase::Playing)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC == nullptr)
	{
		return;
	}

	const FAnchors TopLeft(0.0f, 0.0f);
	for (const FDungeonUnitBarView& Bar : Subsystem->GetUnitBars())
	{
		FVector2D ScreenPos = FVector2D::ZeroVector;
		if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Bar.WorldLocation, ScreenPos, false))
		{
			continue;
		}
		UProgressBar* HealthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		HealthBar->SetPercent(FMath::Clamp(Bar.Health / FMath::Max(1.0f, Bar.MaxHealth), 0.0f, 1.0f));
		HealthBar->SetFillColorAndOpacity(Bar.Color);
		PlaceOnCanvas(WorldRoot, HealthBar, FVector2D(ScreenPos.X - 36.0f, ScreenPos.Y - 22.0f), FVector2D(72.0f, 8.0f), TopLeft);
		WorldDynamicWidgets.Add(HealthBar);

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Label->SetText(FText::FromString(Bar.Label));
		Label->SetColorAndOpacity(FSlateColor(BoneInk));
		ApplyFont(Label, 11, true);
		PlaceOnCanvas(WorldRoot, Label, FVector2D(ScreenPos.X - 90.0f, ScreenPos.Y - 40.0f), FVector2D(180.0f, 16.0f), TopLeft);
		WorldDynamicWidgets.Add(Label);
	}

	for (const FDungeonFloatingText& Floating : Subsystem->GetFloatingTexts())
	{
		FVector2D ScreenPos = FVector2D::ZeroVector;
		if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Floating.WorldLocation, ScreenPos, false))
		{
			continue;
		}
		const float Alpha = FMath::Clamp(Floating.Life / FMath::Max(0.05f, Floating.MaxLife), 0.0f, 1.0f);
		FLinearColor Color = Floating.Color;
		Color.A = Alpha;
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(Floating.Text));
		Text->SetColorAndOpacity(FSlateColor(Color));
		ApplyFont(Text, 16, true);
		PlaceOnCanvas(WorldRoot, Text, FVector2D(ScreenPos.X - 120.0f, ScreenPos.Y - 60.0f - (1.0f - Alpha) * 40.0f), FVector2D(240.0f, 22.0f), TopLeft);
		WorldDynamicWidgets.Add(Text);
	}
}

void UDungeonMetaButtonProxy::HandleClicked()
{
	if (UDungeonMetaWidget* Widget = OwnerWidget.Get())
	{
		if (UDungeonMetaSubsystem* Meta = Widget->GetSubsystem())
		{
			Meta->PlayUiClick();
			Meta->HandleAction(ActionId);
		}
	}
}
