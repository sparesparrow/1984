#include "Project1984GameMode.h"
#include "Project1984/VR/VRPawnBase.h"
#include "Project1984/Core/Systems/SurveillanceSystem.h"
#include "Project1984/Core/Systems/NarrativeManager.h"
#include "Project1984/Core/Systems/Project1984SaveGame.h"
#include "Project1984/Core/GameMode/Project1984GameState.h"
#include "Project1984/Audio/SurveillanceAudioManager.h"
#include "Kismet/GameplayStatics.h"

AProject1984GameMode::AProject1984GameMode()
{
	DefaultPawnClass    = AVRPawnBase::StaticClass();
	CurrentAct          = 1;
	bPlayerCaptured     = false;
	SurveillanceSystem  = nullptr;
	NarrativeManager    = nullptr;
}

void AProject1984GameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	InitializeSubsystems();

	// Attempt to restore from saved game.
	LoadGame();

	UE_LOG(LogTemp, Log,
		TEXT("Project1984GameMode: InitGame — Map='%s' Act=%d SS=%s NM=%s"),
		*MapName, CurrentAct,
		SurveillanceSystem ? TEXT("OK") : TEXT("null"),
		NarrativeManager   ? TEXT("OK") : TEXT("null"));
}

void AProject1984GameMode::StartPlay()
{
	Super::StartPlay();

	// Bind to NarrativeManager act-transition delegate so GameMode stays in sync
	if (NarrativeManager)
	{
		NarrativeManager->OnActChanged.AddDynamic(
			this, &AProject1984GameMode::OnNarrativeActChanged);

		// Sync CurrentAct in case a saved game was already applied to NarrativeManager
		CurrentAct = static_cast<int32>(NarrativeManager->CurrentAct) + 1;
	}

	if (SurveillanceSystem)
	{
		UE_LOG(LogTemp, Log,
			TEXT("Project1984GameMode: StartPlay — surveillance active. Act %d begins."),
			CurrentAct);
	}

	// Play opening telescreen morning broadcast via audio subsystem
	if (UGameInstance* GI = GetGameInstance())
	{
		if (USurveillanceAudioManager* Audio = GI->GetSubsystem<USurveillanceAudioManager>())
		{
			Audio->PlayTelescreenAudio(FVector::ZeroVector, TEXT("MorningBroadcast"));
		}
	}

	UE_LOG(LogTemp, Log,
		TEXT("Project1984GameMode: StartPlay complete — Act %d. Big Brother is watching."),
		CurrentAct);
}

int32 AProject1984GameMode::GetCurrentAct() const
{
	return CurrentAct;
}

void AProject1984GameMode::AdvanceAct()
{
	if (!NarrativeManager)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Project1984GameMode: AdvanceAct called but NarrativeManager is null."));
		return;
	}

	if (!NarrativeManager->CanAdvanceAct())
	{
		UE_LOG(LogTemp, Log,
			TEXT("Project1984GameMode: AdvanceAct — conditions not met for Act %d → %d. "
			     "Check NarrativeManager completion flags."),
			CurrentAct, CurrentAct + 1);
		return;
	}

	const ENarrativeAct PreviousAct = NarrativeManager->CurrentAct;
	NarrativeManager->AdvanceAct();
	CurrentAct = static_cast<int32>(NarrativeManager->CurrentAct) + 1;

	if (NarrativeManager->CurrentAct == ENarrativeAct::CaptureConditioning)
	{
		bPlayerCaptured = true;
		UE_LOG(LogTemp, Warning,
			TEXT("Project1984GameMode: Player captured — Act IV (Capture & Conditioning) begins."));
	}

	UE_LOG(LogTemp, Log,
		TEXT("Project1984GameMode: AdvanceAct — %d → Act %d"),
		static_cast<int32>(PreviousAct) + 1, CurrentAct);
}

bool AProject1984GameMode::IsPlayerCaptured() const
{
	return bPlayerCaptured;
}

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

void AProject1984GameMode::InitializeSubsystems()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Project1984GameMode: InitializeSubsystems — no GameInstance!"));
		return;
	}

	SurveillanceSystem = GI->GetSubsystem<USurveillanceSystem>();
	NarrativeManager   = GI->GetSubsystem<UNarrativeManager>();

	if (!SurveillanceSystem)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Project1984GameMode: SurveillanceSystem subsystem not found!"));
	}

	if (!NarrativeManager)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Project1984GameMode: NarrativeManager subsystem not found!"));
	}

	if (NarrativeManager)
	{
		CurrentAct = static_cast<int32>(NarrativeManager->CurrentAct) + 1;
	}

	UE_LOG(LogTemp, Log,
		TEXT("Project1984GameMode: Subsystems initialized — SS=%s NM=%s Act=%d"),
		SurveillanceSystem ? TEXT("OK") : TEXT("null"),
		NarrativeManager   ? TEXT("OK") : TEXT("null"),
		CurrentAct);
}

void AProject1984GameMode::OnNarrativeActChanged(ENarrativeAct NewAct, ENarrativeAct PreviousAct)
{
	CurrentAct = static_cast<int32>(NewAct) + 1;

	if (NewAct == ENarrativeAct::CaptureConditioning)
	{
		bPlayerCaptured = true;
	}

	UE_LOG(LogTemp, Log,
		TEXT("Project1984GameMode: Act transition — Act %d → Act %d"),
		static_cast<int32>(PreviousAct) + 1,
		CurrentAct);
}

// ---------------------------------------------------------------------------
// Save / Load
// ---------------------------------------------------------------------------

bool AProject1984GameMode::SaveGame()
{
	UProject1984SaveGame* SaveObj = Cast<UProject1984SaveGame>(
		UGameplayStatics::CreateSaveGameObject(UProject1984SaveGame::StaticClass()));
	if (!SaveObj) return false;

	// Narrative state
	if (NarrativeManager)
	{
		SaveObj->SavedAct        = NarrativeManager->CurrentAct;
		SaveObj->bDiaryAcquired  = NarrativeManager->bDiaryAcquired;
		SaveObj->bJuliaMet       = NarrativeManager->bJuliaMet;
		SaveObj->bOBrienContacted = NarrativeManager->bOBrienContacted;
	}

	// Suspicion state
	if (SurveillanceSystem)
	{
		SaveObj->SavedSuspicion  = SurveillanceSystem->GlobalSuspicion;
		SaveObj->DecisionHistory = SurveillanceSystem->DecisionHistory;
	}

	// GameState decision log
	if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
	{
		SaveObj->ThoughtcrimeCount = GS->ThoughtcrimeCount;
	}

	// Player transform
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APawn* PlayerPawn = PC->GetPawn())
		{
			SaveObj->PlayerLocation = PlayerPawn->GetActorLocation();
			SaveObj->PlayerRotation = PlayerPawn->GetActorRotation();
		}
	}

	SaveObj->LastMapName    = GetWorld()->GetMapName();
	SaveObj->SaveTimestamp  = FDateTime::Now();

	const bool bSuccess = UGameplayStatics::SaveGameToSlot(
		SaveObj, UProject1984SaveGame::DefaultSlotName, 0);

	UE_LOG(LogTemp, Log,
		TEXT("Project1984GameMode: SaveGame %s — Act=%d Suspicion=%.2f."),
		bSuccess ? TEXT("SUCCESS") : TEXT("FAILED"),
		static_cast<int32>(SaveObj->SavedAct) + 1, SaveObj->SavedSuspicion);

	return bSuccess;
}

bool AProject1984GameMode::LoadGame()
{
	if (!UGameplayStatics::DoesSaveGameExist(UProject1984SaveGame::DefaultSlotName, 0))
	{
		UE_LOG(LogTemp, Log, TEXT("Project1984GameMode: No saved game found — starting fresh."));
		return false;
	}

	UProject1984SaveGame* SaveObj = Cast<UProject1984SaveGame>(
		UGameplayStatics::LoadGameFromSlot(UProject1984SaveGame::DefaultSlotName, 0));

	if (!SaveObj)
	{
		UE_LOG(LogTemp, Warning, TEXT("Project1984GameMode: Failed to load save data."));
		return false;
	}

	ApplySaveData(SaveObj);
	return true;
}

void AProject1984GameMode::DeleteSave()
{
	if (UGameplayStatics::DoesSaveGameExist(UProject1984SaveGame::DefaultSlotName, 0))
	{
		UGameplayStatics::DeleteGameInSlot(UProject1984SaveGame::DefaultSlotName, 0);
		UE_LOG(LogTemp, Log, TEXT("Project1984GameMode: Save deleted."));
	}
}

void AProject1984GameMode::ApplySaveData(const UProject1984SaveGame* SaveData)
{
	if (!SaveData) return;

	// Restore narrative state
	if (NarrativeManager)
	{
		while (NarrativeManager->CurrentAct < SaveData->SavedAct)
		{
			NarrativeManager->AdvanceAct();
		}
		NarrativeManager->bDiaryAcquired  = SaveData->bDiaryAcquired;
		NarrativeManager->bJuliaMet       = SaveData->bJuliaMet;
		NarrativeManager->bOBrienContacted = SaveData->bOBrienContacted;
	}

	// Restore suspicion
	if (SurveillanceSystem)
	{
		SurveillanceSystem->GlobalSuspicion = SaveData->SavedSuspicion;
		SurveillanceSystem->DecisionHistory = SaveData->DecisionHistory;
	}

	// Restore GameState
	if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
	{
		GS->ThoughtcrimeCount = SaveData->ThoughtcrimeCount;
	}

	CurrentAct = static_cast<int32>(SaveData->SavedAct) + 1;
	bPlayerCaptured = (SaveData->SavedAct >= ENarrativeAct::CaptureConditioning);

	// Restore player position
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APawn* PlayerPawn = PC->GetPawn())
		{
			PlayerPawn->SetActorLocationAndRotation(
				SaveData->PlayerLocation, SaveData->PlayerRotation);
		}
	}

	UE_LOG(LogTemp, Log,
		TEXT("Project1984GameMode: Save restored — Act=%d Suspicion=%.2f Map=%s"),
		CurrentAct, SaveData->SavedSuspicion, *SaveData->LastMapName);
}
