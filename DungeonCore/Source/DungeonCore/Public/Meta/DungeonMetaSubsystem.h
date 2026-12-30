#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Meta/DungeonMetaTypes.h"
#include "DungeonMetaSubsystem.generated.h"

class ADungeonCombatUnitActor;
class UDungeonMetaWidget;
class URandomEventSubsystem;
class UDungeonTimeSubsystem;
class UDungeonSettingsSubsystem;
class UCharacterSheetSubsystem;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class AEmitter;
class UObject;
class UAudioComponent;

UCLASS()
class DUNGEONCORE_API UDungeonMetaSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	bool IsOnStartScreen() const { return Phase == EDungeonMetaPhase::StartScreen; }
	bool IsGameOver() const { return Phase == EDungeonMetaPhase::GameOver; }
	bool IsTransitioning() const { return Phase == EDungeonMetaPhase::Transition; }
	bool HasRunningDungeon() const { return bGridBound && Phase != EDungeonMetaPhase::StartScreen; }
	bool IsRaidLocked() const { return RaidPhase != EDungeonRaidPhase::Peace || bGameOver; }
	EDungeonMetaPhase GetPhase() const { return Phase; }
	EDungeonRaidPhase GetRaidPhase() const { return RaidPhase; }

	void HandleAction(FName ActionId);
	void StartNewGame(int32 InTheme, int32 InFamily, int32 InRandomness, int32 InDifficulty, int32 InMapSize, int32 LoadSlot = -1);
	void StartLoadedSlot(int32 SlotIndex);
	void RestartAfterGameOver();
	void ReturnToStartScreen();
	void SaveMeta(int32 SlotIndex);
	void LoadMeta(int32 SlotIndex);

	int32 GetCoreLevel() const { return CoreLevel; }
	float GetCoreXP() const { return CoreXP; }
	float GetCoreXPRequired() const { return CoreXPRequired; }
	float GetCoreHealth() const { return CoreHealth; }
	float GetMaxCoreHealth() const { return MaxCoreHealth; }
	float GetReputation() const { return Reputation; }
	float GetWorkerXP() const { return WorkerXP; }
	int32 GetWorkerLevel() const { return WorkerLevel; }
	float GetMana() const;
	float GetMaxMana() const { return CachedMaxMana; }
	float GetManaRegen() const { return CachedManaRegen; }
	int32 GetRaidNumber() const { return RaidNumber; }
	float GetRaidCountdown() const { return RaidCountdown; }
	float GetRaidWarningTime() const { return RaidWarningTime; }
	float GetRaidTimeLeft() const { return RaidTimeLeft; }
	int32 GetRaidInvaderCount() const;
	int32 GetRaidTotalCount() const { return RaidTotalCount; }
	int32 GetAliveInvaderCount() const;
	int32 GetDefenderCount() const { return DefenderStates.Num(); }
	int32 GetCorpseCount() const;
	int32 GetMetaItemCount() const { return MetaItems.Num(); }
	int32 GetExtraBuildIndex() const { return ExtraBuildIndex; }
	FString GetExtraBuildName() const;
	int32 GetCurrentStratum() const { return CurrentStratum; }
	int32 GetUnlockedStratumCount() const { return 1 + (CoreLevel >= 4 ? 1 : 0) + (CoreLevel >= 7 ? 1 : 0) + (CoreLevel >= 10 ? 1 : 0); }
	int32 GetThemeIndex() const { return SelectedTheme; }
	int32 GetFamilyIndex() const { return SelectedFamily; }
	int32 GetDifficultyIndex() const { return SelectedDifficulty; }
	int32 GetMapSizeIndex() const { return SelectedMapSize; }
	int32 GetRandomnessIndex() const { return SelectedRandomness; }
	int32 GetCoreColorIndex() const { return SelectedCoreColor; }
	int32 GetTutorialStep() const { return TutorialStep; }
	bool IsTutorialActive() const { return bTutorialActive && !bTutorialDone; }
	int32 GetPoweredRoomCount() const { return PoweredRooms.Num(); }
	FString GetNextUnlockText() const;
	FString GetStatusBanner() const { return StatusBanner; }
	FString GetEventBanner() const { return EventBanner; }
	const FDungeonActiveEvent& GetActiveEvent() const { return ActiveEvent; }
	FString GetWillText() const;
	FString GetInspectText() const { return InspectText; }
	bool IsInspectOpen() const { return bInspectOpen; }
	bool IsDebugOpen() const { return bDebugOpen; }
	bool IsOptionsOpen() const { return bOptionsOpen; }
	bool IsLoadPanelOpen() const { return bLoadPanelOpen; }
	bool IsNewGameCardOpen() const { return bNewGameCardOpen; }
	bool IsMessageLogOpen() const { return bMessageLogOpen; }
	bool IsWillIntroOpen() const { return bWillIntroOpen; }
	bool IsWillFaqOpen() const { return bWillFaqOpen; }
	FString GetWillIntroText() const;
	FString GetWillFaqText() const;
	const TArray<FString>& GetMessageLog() const { return MessageLog; }
	const TArray<FDungeonUnitBarView>& GetUnitBars() const { return UnitBars; }
	const TArray<FDungeonFloatingText>& GetFloatingTexts() const { return FloatingTexts; }
	FVector GetEventWorldLocation() const;
	bool HasEventMarker() const { return bEventMarkerActive && ActiveEvent.bActive; }
	float GetTransitionAlpha() const;
	TArray<FString> GetSaveSlotSummaries() const;
	bool HasAnySave() const;

	void DebugAddMana(int32 Amount);
	void DebugLevelUp();
	void DebugStartRaidNow();
	void DebugKillInvaders();
	void DebugSpawnInvader();
	void DebugAddDefender();
	void DebugForceEvent(bool bPlace);
	void DebugAdvanceTutorial();
	void PlayUiClick();
	void ForceCoreDamage(float Amount);
	void ToggleRoomPower();
	void ToggleStratum();
	int32 GetCoreCell() const { return CoreCell; }
	float GetCellSize() const { return CellSize; }
	FVector CellToWorld(int32 Cell) const;
	int32 GetPlacedAtCell(int32 Cell) const;
	int32 GetCellsDug() const;
	FString GetSummaryForLog() const;

protected:
	void TickStartFlow(float DeltaTime);
	void TickRaid(float DeltaTime);
	void TickInvaders(float DeltaTime);
	void TickDefenders(float DeltaTime);
	void TickTraps(float DeltaTime);
	void TickEvents(float DeltaTime);
	void TickSpecialPowers(float DeltaTime);
	void TickHUD(float DeltaTime);

	void BindGrid();
	void UnbindGrid();
	void RefreshGridCache();
	void EnsureOverlayWidget();
	void HideLegacyTitleWidgets(bool bHide);
	void EnsureWillWisp();
	void UpdateCoreLight(float Flash);
	void UpdateUnitBars();
	void ClearTransientCombat();
	void ClearRaidActors();
	void ResetRunState();
	void FreezeWorkers(bool bFreeze);
	void ApplySelectedRunSettings();
	void BeginTransition();
	void AdvanceTutorial();
	void PushLog(const FString& Message);
	void PushFloating(const FVector& WorldLocation, const FString& Text, const FLinearColor& Color);
	void ShowBanner(const FString& Text, float Seconds = 4.0f);
	void ShowEventBanner(const FString& Text, float Seconds = 5.0f);
	void SetWillText(const FString& NewText);

	void AddCoreXP(float Amount);
	void AddMana(float Amount);
	bool SpendMana(float Amount);
	void AbsorbNearestCorpse();
	void SpawnInvader(bool bParagon, int32 StartCell);
	void SpawnRaidWave();
	void EndRaid(bool bVictory);
	void KillInvader(FDungeonInvaderState& Invader);
	void DamageInvader(FDungeonInvaderState& Invader, float Amount, const FVector& FromLocation);
	void DamageCore(float Amount, const FVector& FromLocation);
	void DamageDefender(FDungeonDefenderState& Defender, float Amount);
	void KillDefender(FDungeonDefenderState& Defender);
	void RefreshDefenderList();
	void SpawnMetaItemsFromBP();
	void SpawnMetaItemActor(FDungeonMetaItem& Item);
	void SpawnStoreDeviceActors();
	void DespawnStoreDeviceActors();
	void SpawnTrapDevicesFromBP();
	bool FindPath(int32 StartCell, int32 GoalCell, TArray<int32>& OutPath) const;
	bool FindPathAvoiding(int32 StartCell, int32 GoalCell, const TSet<int32>& AvoidCells, TArray<int32>& OutPath) const;
	bool IsCellWalkable(int32 Cell) const;
	bool IsCellBlockedByDevice(int32 Cell, int32 IgnoreItemCell = -1) const;
	int32 NearestOpenCell(int32 PreferredCell) const;
	int32 PickInvaderStartCell() const;
	int32 ResolveEventCell(bool bPlace) const;
	FString ItemNameForId(int32 ItemId) const;
	FString DeviceMeshPath(int32 ItemId) const;
	void ApplyEventEffect(bool bAccept);
	void FireRandomEvent(bool bPlace);
	void OpenEventChoice(const FDungeonEventDef& Def);
	void LoadEventPool();
	void UpdateStorePreview();
	void UpdatePoweredRoomVisuals();
	void UpdateEventMarkerVisual();
	void UpdateEventVisual();
	void PlaySfx(const TCHAR* AssetPath, float Volume = 1.0f, float Pitch = 1.0f);
	void StartMusic(const FString& AssetPath);
	void UpdateMusic();
	void SellOrRemoveFocusedItem();
	void MoveFocusedItem();
	bool TrySpawnStoreVisual(int32 ItemId, int32 Cell, TWeakObjectPtr<ADungeonCombatUnitActor>& OutActor);
	FString StatsForItem(int32 ItemId) const;

	bool IsGridValid() const;
	int32 CallGridOneInt(const TCHAR* Func, const TCHAR* Param, int32 Value);
	bool CallGridOneIntVoid(const TCHAR* Func, const TCHAR* Param, int32 Value);
	bool CallGridTwoIntsVoid(const TCHAR* Func, const TCHAR* P1, int32 V1, const TCHAR* P2, int32 V2);
	bool CallGridNoArg(const TCHAR* Func);
	int32 ReadInt(FName Name, int32 Default = 0) const;
	float ReadFloat(FName Name, float Default = 0.0f) const;
	bool ReadBool(FName Name, bool Default = false) const;
	void WriteInt(FName Name, int32 Value);
	void WriteFloat(FName Name, float Value);
	void WriteBool(FName Name, bool Value);
	void WriteIntArrayElement(FName Name, int32 Index, int32 Value);
	TArray<int32> ReadIntArray(FName Name) const;
	TArray<float> ReadFloatArray(FName Name) const;
	TArray<bool> ReadBoolArray(FName Name) const;
	void WriteBoolArrayElement(FName Name, int32 Index, bool Value);
	TArray<void*> ReadObjectArrayRaw(FName Name) const;
	USkeletalMeshComponent* GetMonsterComponent(int32 Index) const;
	UObject* GetGridCoreActor() const;
	UObject* FindLiveWidgetByClass(const TCHAR* ClassSubstring) const;

private:
	TWeakObjectPtr<AActor> GridActor;
	TWeakObjectPtr<UObject> CoreActor;
	TWeakObjectPtr<UDungeonMetaWidget> MetaWidget;
	TWeakObjectPtr<URandomEventSubsystem> EventSubsystem;
	TWeakObjectPtr<UDungeonTimeSubsystem> TimeSubsystem;
	TWeakObjectPtr<UDungeonSettingsSubsystem> SettingsSubsystem;
	TWeakObjectPtr<UCharacterSheetSubsystem> SheetSubsystem;
	TWeakObjectPtr<UObject> WillWispActor;
	TWeakObjectPtr<UPointLightComponent> CoreGlowLight;
	TWeakObjectPtr<AActor> CoreGlowOwner;

	EDungeonMetaPhase Phase = EDungeonMetaPhase::StartScreen;
	EDungeonRaidPhase RaidPhase = EDungeonRaidPhase::Peace;
	bool bGridBound = false;
	bool bGameOver = false;
	bool bPendingLoadAfterBind = false;
	int32 PendingLoadSlot = -1;
	float TransitionTime = 0.0f;
	float TransitionDuration = 2.4f;
	float TransitionCoreFlash = 0.0f;

	int32 GridSide = 0;
	int32 CoreCell = -1;
	float CellSize = 300.0f;
	FVector GridLocation = FVector::ZeroVector;
	TArray<int32> Cells;
	TArray<int32> RoomId;
	TArray<int32> Placed;
	TArray<int32> BreachCells;
	TArray<bool> Revealed;
	TArray<int32> MonsterIdx;
	TArray<int32> MonsterCell;
	TArray<bool> MonsterMoving;
	TArray<bool> MonsterManual;
	float CachedMana = 50.0f;
	float CachedMaxMana = 100.0f;
	float CachedManaRegen = 2.0f;
	int32 CachedDigCost = 10;
	float CacheTimer = 0.0f;
	float GridScanTimer = 0.0f;
	TSet<int32> KnownPlacedCells;
	TSet<int32> KnownMetaItemCells;

	int32 SelectedTheme = 0;
	int32 SelectedFamily = 0;
	int32 SelectedRandomness = 1;
	int32 SelectedDifficulty = 1;
	int32 SelectedMapSize = 1;
	int32 SelectedCoreColor = 0;

	int32 CoreLevel = 1;
	float CoreXP = 0.0f;
	float CoreXPRequired = 100.0f;
	float CoreHealth = 120.0f;
	float MaxCoreHealth = 120.0f;
	float Reputation = 50.0f;
	float WorkerXP = 0.0f;
	int32 WorkerLevel = 1;
	TSet<int32> PoweredRooms;
	TArray<FDungeonMetaItem> MetaItems;
	int32 ExtraBuildIndex = 0;
	int32 CurrentStratum = 0;
	bool bTutorialActive = false;
	bool bTutorialDone = false;
	int32 TutorialStep = 0;

	bool bInspectOpen = false;
	bool bDebugOpen = false;
	bool bOptionsOpen = false;
	bool bLoadPanelOpen = false;
	bool bNewGameCardOpen = false;
	bool bMessageLogOpen = false;
	bool bWillIntroOpen = false;
	bool bWillFaqOpen = false;
	FString InspectText;
	FString StatusBanner;
	float StatusBannerTime = 0.0f;
	FString EventBanner;
	float EventBannerTime = 0.0f;
	FString WillText;
	TArray<FString> MessageLog;
	TArray<FDungeonUnitBarView> UnitBars;
	TArray<FDungeonFloatingText> FloatingTexts;
	TArray<FDungeonCombatEffect> CombatEffects;

	int32 RaidNumber = 0;
	int32 RaidTotalCount = 0;
	bool bFirstRaidDone = false;
	float RaidCountdown = 55.0f;
	float RaidWarningTime = 0.0f;
	float RaidTimeLeft = 0.0f;
	float NextInvaderId = 1;
	float ManaBeforeLock = 0.0f;
	float SavedManaRegen = 2.0f;
	bool bManaLocked = false;
	TArray<int32> RaidInvaderIds;
	TArray<FDungeonInvaderState> Invaders;
	TArray<FDungeonDefenderState> DefenderStates;
	TArray<FDungeonCorpse> Corpses;
	TArray<FDungeonTrapRuntime> TrapStates;
	TArray<TWeakObjectPtr<ADungeonCombatUnitActor>> StoreDeviceActors;
	TWeakObjectPtr<ADungeonCombatUnitActor> StorePreviewActor;
	TWeakObjectPtr<UStaticMeshComponent> GhostComponent;
	bool bGhostHiddenByPreview = false;
	int32 PreviewItemId = -1;
	TMap<int32, TWeakObjectPtr<ADungeonCombatUnitActor>> PoweredRoomLights;
	TWeakObjectPtr<ADungeonCombatUnitActor> EventMarkerActor;
	TWeakObjectPtr<AEmitter> EventVfxActor;
	FString EventVfxKey;
	TMap<int32, TWeakObjectPtr<ADungeonCombatUnitActor>> TrapActors;
	TMap<int32, float> TrapCooldowns;
	TMap<int32, float> PlacedItemHealth;
	TSet<int32> TriggeredTrapsThisRaid;
	TSet<int32> ConsumedBaitsThisRaid;
	TSet<int32> BrokenItemsThisRaid;
	bool bWasChasing = false;

	TArray<FDungeonEventDef> EventPool;
	FDungeonActiveEvent ActiveEvent;
	float EventTimer = 24.0f;
	bool bEventMarkerActive = false;
	TSet<int32> LearnedTrapCells;
	TWeakObjectPtr<UAudioComponent> MusicComponent;
	FString MusicAssetPath;
	float MusicBaseVolume = 0.42f;
	int32 LastDugCells = -1;

	float CoreLightBaseIntensity = 0.0f;
	float CoreLightFlash = 0.0f;
	float CoreLightFlashValue = 0.0f;
	float CoreLightTime = 0.0f;
};
