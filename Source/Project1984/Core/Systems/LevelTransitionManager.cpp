#include "LevelTransitionManager.h"
#include "NarrativeManager.h"
#include "SurveillanceSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

ULevelTransitionManager::ULevelTransitionManager()
{
	CurrentLevel       = EGameLevel::MainMenu;
	PendingDestination = EGameLevel::MainMenu;
}

void ULevelTransitionManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UE_LOG(LogTemp, Log, TEXT("LevelTransitionManager: Initialized. Ready for map travel."));
}

FString ULevelTransitionManager::GetMapNameForLevel(EGameLevel Level)
{
	switch (Level)
	{
	case EGameLevel::MainMenu:          return TEXT("MainMenu");
	case EGameLevel::VictoryMansions:   return TEXT("VictoryMansions");
	case EGameLevel::MinistryOfTruth:   return TEXT("MinistryOfTruth");
	case EGameLevel::ProleDistricts:    return TEXT("ProleDistricts");
	case EGameLevel::RoomOneOhOne:      return TEXT("RoomOneOhOne");
	case EGameLevel::ChestnutTreeCafe:  return TEXT("ChestnutTreeCafe");
	}
	return TEXT("MainMenu");
}

bool ULevelTransitionManager::IsLevelAccessible(EGameLevel Level) const
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return false;

	UNarrativeManager* NM = GI->GetSubsystem<UNarrativeManager>();
	if (!NM) return (Level == EGameLevel::MainMenu);

	const ENarrativeAct Act = NM->CurrentAct;

	switch (Level)
	{
	case EGameLevel::MainMenu:
		return true; // Always accessible

	case EGameLevel::VictoryMansions:
		return true; // Winston's flat — available from Act I

	case EGameLevel::MinistryOfTruth:
		return (Act >= ENarrativeAct::OrdinaryLife); // Winston's workplace

	case EGameLevel::ProleDistricts:
		return (Act >= ENarrativeAct::GrowingDoubt); // Unlocks when doubt grows

	case EGameLevel::RoomOneOhOne:
		return (Act >= ENarrativeAct::CaptureConditioning); // Only after arrest

	case EGameLevel::ChestnutTreeCafe:
		return (Act >= ENarrativeAct::Resolution); // Act V finale

	default:
		return false;
	}
}

void ULevelTransitionManager::TravelToLevel(EGameLevel TargetLevel)
{
	if (TargetLevel == CurrentLevel)
	{
		UE_LOG(LogTemp, Verbose,
			TEXT("LevelTransitionManager: Already in %s — ignoring."),
			*GetMapNameForLevel(TargetLevel));
		return;
	}

	if (!IsLevelAccessible(TargetLevel))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("LevelTransitionManager: %s not accessible at current narrative act."),
			*GetMapNameForLevel(TargetLevel));
		return;
	}

	PendingDestination = TargetLevel;
	OnLevelTransitionStarted.Broadcast(CurrentLevel, TargetLevel);

	UE_LOG(LogTemp, Log,
		TEXT("LevelTransitionManager: Transition %s → %s initiated. Fading..."),
		*GetMapNameForLevel(CurrentLevel), *GetMapNameForLevel(TargetLevel));

	// VR-safe fade-to-black before map change (prevents motion-sickness)
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (World)
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (APlayerCameraManager* CM = PC->PlayerCameraManager)
			{
				CM->StartCameraFade(0.0f, 1.0f, 0.5f, FLinearColor::Black, false, true);
			}
		}

		// Execute actual map travel after the fade completes
		World->GetTimerManager().SetTimer(
			FadeTimerHandle, [this]() { ExecuteTravel(PendingDestination); },
			0.6f, false);
	}
	else
	{
		ExecuteTravel(TargetLevel);
	}
}

void ULevelTransitionManager::ExecuteTravel(EGameLevel TargetLevel)
{
	const FString MapName = GetMapNameForLevel(TargetLevel);
	CurrentLevel = TargetLevel;

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World) return;

	UGameplayStatics::OpenLevel(World, FName(*MapName));

	UE_LOG(LogTemp, Log,
		TEXT("LevelTransitionManager: Travelling to %s (map: %s)."),
		*UEnum::GetValueAsString(TargetLevel), *MapName);
}
