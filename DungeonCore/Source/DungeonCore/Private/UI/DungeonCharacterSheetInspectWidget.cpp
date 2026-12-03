#include "UI/DungeonCharacterSheetInspectWidget.h"

#include "Character/CharacterSheetLibrary.h"
#include "Character/DungeonCharacterSheetData.h"
#include "UI/DungeonStoreStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"

namespace DungeonInspectCardPrivate
{
	constexpr float PanelWidth = 420.0f;
	constexpr float RatingTrackWidth = 168.0f;
	constexpr float PortraitSize = 96.0f;

	const TCHAR* FamilyLabel(const ECharacterFamilyId FamilyId)
	{
		switch (FamilyId)
		{
		case ECharacterFamilyId::Orcs:
			return TEXT("ORCS");
		case ECharacterFamilyId::Undead:
			return TEXT("UNDEAD");
		case ECharacterFamilyId::EvilFairies:
			return TEXT("FAE");
		case ECharacterFamilyId::Goblins:
			return TEXT("GOBLINS");
		case ECharacterFamilyId::Fungal:
			return TEXT("FUNGAL");
		case ECharacterFamilyId::Spiders:
			return TEXT("SPIDERS");
		case ECharacterFamilyId::Mutants:
			return TEXT("MUTANTS");
		default:
			return TEXT("DEFENDER");
		}
	}

	const TCHAR* TierLabel(const EDefenderTier Tier)
	{
		switch (Tier)
		{
		case EDefenderTier::Worker:
			return TEXT("WORKER");
		case EDefenderTier::Minion:
			return TEXT("MINION");
		case EDefenderTier::Elite:
			return TEXT("ELITE");
		case EDefenderTier::Boss:
			return TEXT("BOSS");
		case EDefenderTier::Hero:
			return TEXT("HERO");
		default:
			return TEXT("UNIT");
		}
	}

	const TCHAR* FamilyAssetToken(const ECharacterFamilyId FamilyId)
	{
		switch (FamilyId)
		{
		case ECharacterFamilyId::Orcs:
			return TEXT("Orcs");
		case ECharacterFamilyId::Undead:
			return TEXT("Undead");
		case ECharacterFamilyId::EvilFairies:
			return TEXT("EvilFairies");
		case ECharacterFamilyId::Goblins:
			return TEXT("Goblins");
		case ECharacterFamilyId::Fungal:
			return TEXT("Fungal");
		case ECharacterFamilyId::Spiders:
			return TEXT("Spiders");
		case ECharacterFamilyId::Mutants:
			return TEXT("Mutants");
		default:
			return TEXT("");
		}
	}

	const TCHAR* TierAssetToken(const EDefenderTier Tier)
	{
		switch (Tier)
		{
		case EDefenderTier::Worker:
			return TEXT("Worker");
		case EDefenderTier::Minion:
			return TEXT("Minion");
		case EDefenderTier::Elite:
			return TEXT("Elite");
		case EDefenderTier::Boss:
			return TEXT("Boss");
		case EDefenderTier::Hero:
			return TEXT("Hero");
		default:
			return TEXT("");
		}
	}

	UTexture2D* LoadHeadshotTexture(const ECharacterFamilyId FamilyId, const EDefenderTier Tier)
	{
		const TCHAR* FamilyToken = FamilyAssetToken(FamilyId);
		const TCHAR* TierToken = TierAssetToken(Tier);
		if (FamilyToken[0] == TEXT('\0') || TierToken[0] == TEXT('\0'))
		{
			return nullptr;
		}

		const FString AssetPath = FString::Printf(
			TEXT("/Game/UI/Icons/Headshots/%s_%s.%s_%s"),
			FamilyToken,
			TierToken,
			FamilyToken,
			TierToken);
		return LoadObject<UTexture2D>(nullptr, *AssetPath);
	}

	const TCHAR* AbilitySlotLabel(const ECharacterAbilitySlot Slot)
	{
		switch (Slot)
		{
		case ECharacterAbilitySlot::Passive:
			return TEXT("PASSIVE");
		case ECharacterAbilitySlot::Secondary:
			return TEXT("SECONDARY");
		case ECharacterAbilitySlot::Ultimate:
			return TEXT("ULTIMATE");
		case ECharacterAbilitySlot::Primary:
		default:
			return TEXT("PRIMARY");
		}
	}

	void ClearBox(UPanelWidget* Box)
	{
		if (Box != nullptr)
		{
			Box->ClearChildren();
		}
	}
}

TSharedRef<SWidget> UDungeonCharacterSheetInspectWidget::RebuildWidget()
{
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	}
	BuildPanel();
	return Super::RebuildWidget();
}

void UDungeonCharacterSheetInspectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BuildPanel();
}

void UDungeonCharacterSheetInspectWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (IsVisible())
	{
		UpdateAnchorScreenPosition();
	}
}

void UDungeonCharacterSheetInspectWidget::OpenForSheet(
	const UDungeonCharacterSheetData* Sheet,
	AActor* AnchorActor)
{
	BuildPanel();
	AnchorActorWeak = AnchorActor;
	RefreshCard(Sheet);
	SetVisibility(ESlateVisibility::HitTestInvisible);
	UpdateAnchorScreenPosition();
}

void UDungeonCharacterSheetInspectWidget::ClosePanel()
{
	AnchorActorWeak.Reset();
	SetVisibility(ESlateVisibility::Collapsed);
}

UTextBlock* UDungeonCharacterSheetInspectWidget::CreateText(
	const FName WidgetName,
	const FName Typeface,
	const int32 Size,
	const int32 LetterSpacing,
	const FLinearColor& Color)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), WidgetName);
	TextBlock->SetFont(DungeonStoreStyle::MakeFantasyFont(Typeface, Size, LetterSpacing));
	TextBlock->SetColorAndOpacity(FSlateColor(Color));
	return TextBlock;
}

UWidget* UDungeonCharacterSheetInspectWidget::CreateDivider(const FName WidgetName)
{
	USizeBox* RuleBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), WidgetName);
	RuleBox->SetHeightOverride(1.5f);
	UBorder* Rule = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Rule->SetBrush(DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::GoldDim(),
		DungeonStoreStyle::GoldDim(),
		0.0f,
		0.0f));
	RuleBox->AddChild(Rule);
	return RuleBox;
}

UTextBlock* UDungeonCharacterSheetInspectWidget::CreateSectionKicker(const FName WidgetName, const FText& Label)
{
	UTextBlock* Kicker = CreateText(
		WidgetName,
		DungeonStoreStyle::FantasyPanelBold(),
		11,
		320,
		DungeonStoreStyle::Gold());
	Kicker->SetText(Label);
	return Kicker;
}

UBorder* UDungeonCharacterSheetInspectWidget::CreateChip(const FText& Label, const FText& Value)
{
	UBorder* Chip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Chip->SetPadding(FMargin(8.0f, 5.0f));
	Chip->SetBrush(DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::ObsidianRaised(),
		DungeonStoreStyle::GoldDim(),
		6.0f,
		1.0f));

	UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* LabelText = CreateText(
		NAME_None,
		DungeonStoreStyle::FantasyPanelBold(),
		9,
		240,
		DungeonStoreStyle::Muted());
	LabelText->SetText(Label);

	UTextBlock* ValueText = CreateText(
		NAME_None,
		DungeonStoreStyle::FantasyTelemetryBold(),
		13,
		40,
		DungeonStoreStyle::Ivory());
	ValueText->SetText(Value);

	Stack->AddChildToVerticalBox(LabelText);
	UVerticalBoxSlot* ValueSlot = Stack->AddChildToVerticalBox(ValueText);
	ValueSlot->SetPadding(FMargin(0.0f, 1.0f, 0.0f, 0.0f));
	Chip->SetContent(Stack);
	return Chip;
}

UWidget* UDungeonCharacterSheetInspectWidget::CreateRatingRow(const FText& Label, const int32 Rating)
{
	const int32 Clamped = FMath::Clamp(Rating, 0, 10);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	UTextBlock* LabelText = CreateText(
		NAME_None,
		DungeonStoreStyle::FantasyPanel(),
		12,
		40,
		DungeonStoreStyle::Muted());
	LabelText->SetText(Label);
	LabelText->SetMinDesiredWidth(92.0f);
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText);
	LabelSlot->SetVerticalAlignment(VAlign_Center);
	LabelSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

	USizeBox* TrackSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	TrackSize->SetWidthOverride(DungeonInspectCardPrivate::RatingTrackWidth);
	TrackSize->SetHeightOverride(10.0f);

	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	FProgressBarStyle BarStyle;
	BarStyle.BackgroundImage = DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::ObsidianRaised(),
		DungeonStoreStyle::GoldDim(),
		4.0f,
		1.0f);
	BarStyle.FillImage = DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::Gold(),
		DungeonStoreStyle::Gold(),
		4.0f,
		0.0f);
	BarStyle.MarqueeImage = BarStyle.FillImage;
	Bar->SetWidgetStyle(BarStyle);
	Bar->SetPercent(static_cast<float>(Clamped) / 10.0f);
	Bar->SetFillColorAndOpacity(DungeonStoreStyle::Gold());
	TrackSize->AddChild(Bar);

	UHorizontalBoxSlot* TrackSlot = Row->AddChildToHorizontalBox(TrackSize);
	TrackSlot->SetVerticalAlignment(VAlign_Center);
	TrackSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	TrackSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UTextBlock* ValueText = CreateText(
		NAME_None,
		DungeonStoreStyle::FantasyTelemetryBold(),
		12,
		40,
		DungeonStoreStyle::Ivory());
	ValueText->SetText(FText::AsNumber(Clamped));
	ValueText->SetMinDesiredWidth(22.0f);
	UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueText);
	ValueSlot->SetVerticalAlignment(VAlign_Center);
	ValueSlot->SetHorizontalAlignment(HAlign_Right);

	return Row;
}

UWidget* UDungeonCharacterSheetInspectWidget::CreateAbilityRow(
	const FText& SlotLabel,
	const FText& AbilityName,
	const FText& Meta)
{
	UBorder* RowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	RowBorder->SetPadding(FMargin(8.0f, 6.0f));
	RowBorder->SetBrush(DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::ObsidianRaised(),
		DungeonStoreStyle::GoldDim(),
		6.0f,
		1.0f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	UTextBlock* SlotText = CreateText(
		NAME_None,
		DungeonStoreStyle::FantasyPanelBold(),
		10,
		280,
		DungeonStoreStyle::Gold());
	SlotText->SetText(SlotLabel);
	SlotText->SetMinDesiredWidth(78.0f);
	UHorizontalBoxSlot* SlotBox = Row->AddChildToHorizontalBox(SlotText);
	SlotBox->SetVerticalAlignment(VAlign_Center);
	SlotBox->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

	UVerticalBox* NameStack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* NameText = CreateText(
		NAME_None,
		DungeonStoreStyle::FantasyPanelBold(),
		13,
		40,
		DungeonStoreStyle::Ivory());
	NameText->SetText(AbilityName);

	UTextBlock* MetaText = CreateText(
		NAME_None,
		DungeonStoreStyle::FantasyTelemetry(),
		10,
		20,
		DungeonStoreStyle::Muted());
	MetaText->SetText(Meta);

	NameStack->AddChildToVerticalBox(NameText);
	UVerticalBoxSlot* MetaSlot = NameStack->AddChildToVerticalBox(MetaText);
	MetaSlot->SetPadding(FMargin(0.0f, 1.0f, 0.0f, 0.0f));

	UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(NameStack);
	NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	NameSlot->SetVerticalAlignment(VAlign_Center);

	RowBorder->SetContent(Row);
	return RowBorder;
}

void UDungeonCharacterSheetInspectWidget::BuildPanel()
{
	if (bPanelBuilt || WidgetTree == nullptr)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("InspectRoot"));
	WidgetTree->RootWidget = RootCanvas;

	PanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectBorder"));
	PanelBorder->SetPadding(FMargin(1.5f));
	PanelBorder->SetBrush(DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::Obsidian(),
		DungeonStoreStyle::Gold(),
		12.0f,
		1.5f));

	UBorder* InnerFill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InspectInner"));
	InnerFill->SetPadding(FMargin(14.0f, 12.0f));
	InnerFill->SetBrush(DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::Obsidian(),
		DungeonStoreStyle::GoldDim(),
		10.0f,
		1.0f));

	PanelSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("InspectSize"));
	PanelSizeBox->SetWidthOverride(DungeonInspectCardPrivate::PanelWidth);

	ContentBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InspectContent"));

	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HeaderRow"));

	USizeBox* PortraitSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PortraitSize"));
	PortraitSize->SetWidthOverride(DungeonInspectCardPrivate::PortraitSize);
	PortraitSize->SetHeightOverride(DungeonInspectCardPrivate::PortraitSize);

	PortraitBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PortraitBorder"));
	PortraitBorder->SetPadding(FMargin(2.0f));
	PortraitBorder->SetBrush(DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::ObsidianRaised(),
		DungeonStoreStyle::Gold(),
		8.0f,
		1.5f));

	PortraitImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PortraitImage"));
	PortraitImage->SetBrushTintColor(FSlateColor(FLinearColor::White));
	PortraitBorder->SetContent(PortraitImage);
	PortraitSize->AddChild(PortraitBorder);

	UHorizontalBoxSlot* PortraitSlot = HeaderRow->AddChildToHorizontalBox(PortraitSize);
	PortraitSlot->SetVerticalAlignment(VAlign_Top);
	PortraitSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));

	UVerticalBox* HeaderTextStack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HeaderTextStack"));

	UHorizontalBox* TitleBadgeRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TitleBadgeRow"));
	TitleText = CreateText(
		TEXT("TitleText"),
		DungeonStoreStyle::FantasyBold(),
		20,
		40,
		DungeonStoreStyle::Ivory());
	TitleText->SetAutoWrapText(true);
	UHorizontalBoxSlot* TitleSlot = TitleBadgeRow->AddChildToHorizontalBox(TitleText);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

	BadgeText = CreateText(
		TEXT("BadgeText"),
		DungeonStoreStyle::FantasyPanelBold(),
		10,
		280,
		DungeonStoreStyle::Gold());
	UBorder* BadgeBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BadgeBorder"));
	BadgeBorder->SetPadding(FMargin(8.0f, 4.0f));
	BadgeBorder->SetBrush(DungeonStoreStyle::MakeRoundedBrush(
		DungeonStoreStyle::ObsidianRaised(),
		DungeonStoreStyle::Gold(),
		6.0f,
		1.0f));
	BadgeBorder->SetContent(BadgeText);
	UHorizontalBoxSlot* BadgeSlot = TitleBadgeRow->AddChildToHorizontalBox(BadgeBorder);
	BadgeSlot->SetVerticalAlignment(VAlign_Center);
	BadgeSlot->SetHorizontalAlignment(HAlign_Right);

	IdText = CreateText(
		TEXT("IdText"),
		DungeonStoreStyle::FantasyPanel(),
		11,
		80,
		DungeonStoreStyle::Muted());

	TaglineText = CreateText(
		TEXT("TaglineText"),
		DungeonStoreStyle::FantasyBodyItalic(),
		14,
		20,
		DungeonStoreStyle::Gold());
	TaglineText->SetAutoWrapText(true);

	HeaderTextStack->AddChildToVerticalBox(TitleBadgeRow);
	UVerticalBoxSlot* IdSlot = HeaderTextStack->AddChildToVerticalBox(IdText);
	IdSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	UVerticalBoxSlot* TagSlot = HeaderTextStack->AddChildToVerticalBox(TaglineText);
	TagSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));

	UHorizontalBoxSlot* HeaderTextSlot = HeaderRow->AddChildToHorizontalBox(HeaderTextStack);
	HeaderTextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	HeaderTextSlot->SetVerticalAlignment(VAlign_Top);

	DescriptionText = CreateText(
		TEXT("DescriptionText"),
		DungeonStoreStyle::FantasyBody(),
		14,
		0,
		DungeonStoreStyle::Ivory());
	DescriptionText->SetAutoWrapText(true);

	VitalsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("VitalsRow"));
	RatingsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RatingsBox"));
	AbilitiesBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("AbilitiesBox"));

	KnowledgesSection = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("KnowledgesSection"));
	KnowledgesSection->SetPadding(FMargin(0.0f));
	KnowledgesSection->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	UVerticalBox* KnowledgeStack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("KnowledgeStack"));
	KnowledgeStack->AddChildToVerticalBox(CreateSectionKicker(TEXT("KnowledgesKicker"), FText::FromString(TEXT("KNOWLEDGES"))));
	KnowledgesText = CreateText(
		TEXT("KnowledgesText"),
		DungeonStoreStyle::FantasyPanel(),
		12,
		20,
		DungeonStoreStyle::Ivory());
	KnowledgesText->SetAutoWrapText(true);
	UVerticalBoxSlot* KnowledgeBodySlot = KnowledgeStack->AddChildToVerticalBox(KnowledgesText);
	KnowledgeBodySlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	KnowledgesSection->SetContent(KnowledgeStack);

	ContentBox->AddChildToVerticalBox(HeaderRow);
	UVerticalBoxSlot* Div1 = ContentBox->AddChildToVerticalBox(CreateDivider(TEXT("DivAfterTagline")));
	Div1->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 8.0f));
	ContentBox->AddChildToVerticalBox(DescriptionText);

	UVerticalBoxSlot* VitalKickerSlot = ContentBox->AddChildToVerticalBox(
		CreateSectionKicker(TEXT("VitalsKicker"), FText::FromString(TEXT("VITALS"))));
	VitalKickerSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 4.0f));
	ContentBox->AddChildToVerticalBox(VitalsRow);

	UVerticalBoxSlot* RatingKickerSlot = ContentBox->AddChildToVerticalBox(
		CreateSectionKicker(TEXT("RatingsKicker"), FText::FromString(TEXT("RATINGS"))));
	RatingKickerSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 4.0f));
	ContentBox->AddChildToVerticalBox(RatingsBox);

	UVerticalBoxSlot* AbilityKickerSlot = ContentBox->AddChildToVerticalBox(
		CreateSectionKicker(TEXT("AbilitiesKicker"), FText::FromString(TEXT("ABILITIES"))));
	AbilityKickerSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 4.0f));
	ContentBox->AddChildToVerticalBox(AbilitiesBox);

	UVerticalBoxSlot* KnowledgeSectionSlot = ContentBox->AddChildToVerticalBox(KnowledgesSection);
	KnowledgeSectionSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));

	PanelSizeBox->AddChild(ContentBox);
	InnerFill->SetContent(PanelSizeBox);
	PanelBorder->SetContent(InnerFill);

	PanelSlot = RootCanvas->AddChildToCanvas(PanelBorder);
	PanelSlot->SetAutoSize(true);
	PanelSlot->SetAnchors(FAnchors(0.0f, 0.0f));
	PanelSlot->SetAlignment(FVector2D(0.0f, 0.0f));
	PanelSlot->SetPosition(FVector2D(40.0f, 80.0f));

	bPanelBuilt = true;
}

void UDungeonCharacterSheetInspectWidget::RefreshCard(const UDungeonCharacterSheetData* Sheet)
{
	if (TitleText == nullptr || Sheet == nullptr)
	{
		return;
	}

	const FText Display = Sheet->DisplayName.IsEmpty()
		? FText::FromName(Sheet->SheetId)
		: Sheet->DisplayName;
	TitleText->SetText(Display);

	if (PortraitImage != nullptr && PortraitBorder != nullptr)
	{
		UTexture2D* Headshot = nullptr;
		if (Sheet->EntityKind == ECharacterEntityKind::Defender)
		{
			Headshot = DungeonInspectCardPrivate::LoadHeadshotTexture(
				Sheet->DefenderFamilyId,
				Sheet->DefenderTier);
		}

		if (Headshot != nullptr)
		{
			PortraitImage->SetBrushFromTexture(Headshot, true);
			PortraitBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			PortraitImage->SetBrushFromTexture(nullptr);
			PortraitBorder->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Sheet->EntityKind == ECharacterEntityKind::Defender)
	{
		BadgeText->SetText(FText::FromString(FString::Printf(
			TEXT("%s · %s"),
			DungeonInspectCardPrivate::FamilyLabel(Sheet->DefenderFamilyId),
			DungeonInspectCardPrivate::TierLabel(Sheet->DefenderTier))));
		BadgeText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		BadgeText->SetText(FText::FromString(TEXT("INVADER")));
		BadgeText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	IdText->SetText(FText::FromString(FString::Printf(
		TEXT("%s  ·  %s"),
		*Sheet->SheetId.ToString(),
		*UCharacterSheetLibrary::ArchetypeIdToString(Sheet->ArchetypeId))));

	if (Sheet->Tagline.IsEmpty())
	{
		TaglineText->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		TaglineText->SetText(FText::FromString(FString::Printf(TEXT("“%s”"), *Sheet->Tagline.ToString())));
		TaglineText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (Sheet->ShortDescription.IsEmpty())
	{
		DescriptionText->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		DescriptionText->SetText(Sheet->ShortDescription);
		DescriptionText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	DungeonInspectCardPrivate::ClearBox(VitalsRow);
	const auto AddChip = [this](const TCHAR* Label, const FString& Value) -> void
	{
		UBorder* Chip = CreateChip(FText::FromString(Label), FText::FromString(Value));
		UHorizontalBoxSlot* ChipSlot = VitalsRow->AddChildToHorizontalBox(Chip);
		ChipSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
		ChipSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	};
	AddChip(TEXT("HP"), FString::Printf(TEXT("%.0f"), Sheet->Vitals.MaxHealth));
	AddChip(TEXT("REGEN"), FString::Printf(TEXT("%.1f"), Sheet->Vitals.HealthRegenPerSec));
	AddChip(TEXT("MOVE"), FString::Printf(TEXT("%.0f"), Sheet->Vitals.MoveSpeed));
	AddChip(TEXT("BASIC"), FString::Printf(TEXT("%.0f"), Sheet->Vitals.BasicDamage));

	DungeonInspectCardPrivate::ClearBox(RatingsBox);
	const auto AddRating = [this](const TCHAR* Label, const int32 Value) -> void
	{
		UWidget* Row = CreateRatingRow(FText::FromString(Label), Value);
		UVerticalBoxSlot* RowSlot = RatingsBox->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
	};
	AddRating(TEXT("Basic"), Sheet->Ratings.BasicDamage);
	AddRating(TEXT("Ability"), Sheet->Ratings.AbilityDamage);
	AddRating(TEXT("Durability"), Sheet->Ratings.Durability);
	AddRating(TEXT("Mobility"), Sheet->Ratings.Mobility);
	AddRating(TEXT("Int"), Sheet->Ratings.Intelligence);
	AddRating(TEXT("Wis"), Sheet->Ratings.Wisdom);

	DungeonInspectCardPrivate::ClearBox(AbilitiesBox);
	if (Sheet->Abilities.Num() == 0)
	{
		UTextBlock* Empty = CreateText(
			NAME_None,
			DungeonStoreStyle::FantasyPanel(),
			12,
			20,
			DungeonStoreStyle::Muted());
		Empty->SetText(FText::FromString(TEXT("—")));
		AbilitiesBox->AddChildToVerticalBox(Empty);
	}
	else
	{
		for (const FDungeonCharacterAbilityDefinition& Ability : Sheet->Abilities)
		{
			const FText Meta = FText::FromString(FString::Printf(
				TEXT("CD %.1fs · Rng %.0f"),
				Ability.CooldownSec,
				Ability.RangeUU));
			UWidget* Row = CreateAbilityRow(
				FText::FromString(DungeonInspectCardPrivate::AbilitySlotLabel(Ability.Slot)),
				Ability.DisplayName,
				Meta);
			UVerticalBoxSlot* RowSlot = AbilitiesBox->AddChildToVerticalBox(Row);
			RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
		}
	}

	if (Sheet->StartingKnowledgeTags.Num() == 0)
	{
		KnowledgesSection->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		TArray<FString> Names;
		for (const FName& Tag : Sheet->StartingKnowledgeTags)
		{
			Names.Add(Tag.ToString());
		}
		KnowledgesText->SetText(FText::FromString(FString::Join(Names, TEXT(" · "))));
		KnowledgesSection->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UDungeonCharacterSheetInspectWidget::UpdateAnchorScreenPosition()
{
	if (PanelSlot == nullptr)
	{
		return;
	}

	APlayerController* PlayerController = GetOwningPlayer();
	AActor* AnchorActor = AnchorActorWeak.Get();
	if (PlayerController == nullptr || AnchorActor == nullptr)
	{
		return;
	}

	FVector Origin = FVector::ZeroVector;
	FVector Extent = FVector::ZeroVector;
	AnchorActor->GetActorBounds(false, Origin, Extent);

	const FVector AnchorWorld = Origin + FVector(0.0f, 0.0f, Extent.Z * 0.35f);
	FVector2D ScreenPosition = FVector2D::ZeroVector;
	if (!PlayerController->ProjectWorldLocationToScreen(AnchorWorld, ScreenPosition, true))
	{
		return;
	}

	const float PanelOffsetX = FMath::Max(Extent.X, Extent.Y) > 0.0f ? 28.0f : 24.0f;
	FVector2D DesiredPosition(ScreenPosition.X + PanelOffsetX + 36.0f, ScreenPosition.Y - 40.0f);

	// Keep the full card on-screen: dock beside the actor, then raise/shift if it would clip.
	constexpr float EdgePad = 16.0f;
	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	PlayerController->GetViewportSize(ViewportSizeX, ViewportSizeY);

	if (PanelBorder != nullptr && ViewportSizeX > 0 && ViewportSizeY > 0)
	{
		PanelBorder->ForceLayoutPrepass();
		FVector2D PanelSize = PanelBorder->GetDesiredSize();
		if (PanelSize.X <= KINDA_SMALL_NUMBER || PanelSize.Y <= KINDA_SMALL_NUMBER)
		{
			PanelSize = PanelBorder->GetCachedGeometry().GetLocalSize();
		}

		if (PanelSize.X > KINDA_SMALL_NUMBER && PanelSize.Y > KINDA_SMALL_NUMBER)
		{
			const float MaxX = FMath::Max(EdgePad, static_cast<float>(ViewportSizeX) - PanelSize.X - EdgePad);
			const float MaxY = FMath::Max(EdgePad, static_cast<float>(ViewportSizeY) - PanelSize.Y - EdgePad);
			DesiredPosition.X = FMath::Clamp(DesiredPosition.X, EdgePad, MaxX);
			DesiredPosition.Y = FMath::Clamp(DesiredPosition.Y, EdgePad, MaxY);
		}
	}

	PanelSlot->SetPosition(DesiredPosition);
}
