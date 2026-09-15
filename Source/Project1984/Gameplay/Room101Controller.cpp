#include "Room101Controller.h"
#include "Project1984/Core/Systems/SurveillanceSystem.h"
#include "Project1984/Core/Systems/NarrativeManager.h"
#include "Project1984/Audio/SurveillanceAudioManager.h"
#include "Project1984/Core/GameMode/Project1984GameState.h"
#include "Project1984/UI/PropagandaHUD.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

ARoom101Controller::ARoom101Controller()
{
	PrimaryActorTick.bCanEverTick = false;

	CurrentPhase       = ERoom101Phase::Entry;
	bChoiceMade        = false;
	bBetrayedJulia     = false;
	SurveillanceSystem = nullptr;
	NarrativeManager   = nullptr;
	AudioManager       = nullptr;
}

void ARoom101Controller::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		SurveillanceSystem = GI->GetSubsystem<USurveillanceSystem>();
		NarrativeManager   = GI->GetSubsystem<UNarrativeManager>();
		AudioManager       = GI->GetSubsystem<USurveillanceAudioManager>();
	}

	UE_LOG(LogTemp, Log, TEXT("Room101Controller: Initialized. Awaiting sequence start."));
}

void ARoom101Controller::BeginSequence()
{
	CurrentPhase = ERoom101Phase::Entry;
	bChoiceMade  = false;

	// Activate Room 101 audio mode
	if (AudioManager)
	{
		AudioManager->SetRoom101Mode(true);
	}

	// Lock the door — disable player escape
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		// Input stays enabled — the player needs to make choices
	}

	ApplyPhaseEffects();
	OnPhaseChanged.Broadcast(CurrentPhase);

	// Auto-advance to Confrontation after 5 seconds (player takes in the room)
	GetWorldTimerManager().SetTimer(
		PhaseTimerHandle, this, &ARoom101Controller::AdvancePhase,
		5.0f, false);

	if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
	{
		GS->RecordDecision(TEXT("Room101_Entered"), TEXT("true"));
	}

	UE_LOG(LogTemp, Warning,
		TEXT("Room101Controller: === ROOM 101 SEQUENCE BEGINS === "
		     "\"You asked me once what was in Room 101. I told you that you knew the answer already.\""));
}

void ARoom101Controller::AdvancePhase()
{
	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);

	switch (CurrentPhase)
	{
	case ERoom101Phase::Entry:
		CurrentPhase = ERoom101Phase::Confrontation;
		// O'Brien enters — auto-advance after dialogue
		GetWorldTimerManager().SetTimer(
			PhaseTimerHandle, this, &ARoom101Controller::AdvancePhase,
			15.0f, false);
		break;

	case ERoom101Phase::Confrontation:
		CurrentPhase = ERoom101Phase::FearStimulus;
		// The fear materialises — auto-advance after exposure
		GetWorldTimerManager().SetTimer(
			PhaseTimerHandle, this, &ARoom101Controller::AdvancePhase,
			10.0f, false);
		break;

	case ERoom101Phase::FearStimulus:
		CurrentPhase = ERoom101Phase::BreakingPoint;
		// Player must choose: betray Julia or resist
		// No auto-advance — waits for BetrayJulia() or Resist()
		break;

	case ERoom101Phase::BreakingPoint:
		CurrentPhase = ERoom101Phase::Resolution;
		// Handled by BetrayJulia() / Resist()
		break;

	case ERoom101Phase::Resolution:
		// Sequence complete — transition to Act V
		if (NarrativeManager && NarrativeManager->CurrentAct < ENarrativeAct::Resolution)
		{
			NarrativeManager->AdvanceAct();
		}
		if (AudioManager)
		{
			AudioManager->SetRoom101Mode(false);
		}
		break;
	}

	ApplyPhaseEffects();
	OnPhaseChanged.Broadcast(CurrentPhase);

	UE_LOG(LogTemp, Log, TEXT("Room101Controller: Phase → %d"), static_cast<int32>(CurrentPhase));
}

void ARoom101Controller::BetrayJulia()
{
	if (bChoiceMade || CurrentPhase != ERoom101Phase::BreakingPoint) return;

	bChoiceMade    = true;
	bBetrayedJulia = true;

	UE_LOG(LogTemp, Warning,
		TEXT("Room101Controller: Player BETRAYED Julia. "
		     "\"Do it to Julia! Do it to Julia! Not me! Julia! I don't care what you do to her!\""));

	if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
	{
		GS->RecordDecision(TEXT("Room101_BetrayJulia"), TEXT("betrayed"));
	}

	if (SurveillanceSystem)
	{
		const float T = GetWorld()->GetTimeSeconds();
		SurveillanceSystem->DecisionHistory.Add(
			FString::Printf(TEXT("[%.2fs] ROOM 101: Player betrayed Julia — "
				"\"Do it to Julia! Not me!\""), T));
	}

	EndingType = DetermineEnding();
	OnRoom101Choice.Broadcast(true, EndingType);

	// Advance to Resolution after a pause
	GetWorldTimerManager().SetTimer(
		PhaseTimerHandle, this, &ARoom101Controller::AdvancePhase,
		5.0f, false);
	CurrentPhase = ERoom101Phase::BreakingPoint; // Will advance to Resolution

	// Show educational debrief
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APropagandaHUD* HUD = Cast<APropagandaHUD>(PC->GetHUD()))
		{
			if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
			{
				HUD->ShowDebriefScreen(EndingType, GS->ExportDecisionLogJSON());
			}
		}
	}
}

void ARoom101Controller::Resist()
{
	if (bChoiceMade || CurrentPhase != ERoom101Phase::BreakingPoint) return;

	bChoiceMade    = true;
	bBetrayedJulia = false;

	UE_LOG(LogTemp, Warning,
		TEXT("Room101Controller: Player RESISTED. "
		     "Inner defiance held — but at what cost?"));

	if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
	{
		GS->RecordDecision(TEXT("Room101_Resist"), TEXT("resisted"));
	}

	if (SurveillanceSystem)
	{
		const float T = GetWorld()->GetTimeSeconds();
		SurveillanceSystem->DecisionHistory.Add(
			FString::Printf(TEXT("[%.2fs] ROOM 101: Player resisted — "
				"refused to betray Julia."), T));
	}

	EndingType = DetermineEnding();
	OnRoom101Choice.Broadcast(false, EndingType);

	GetWorldTimerManager().SetTimer(
		PhaseTimerHandle, this, &ARoom101Controller::AdvancePhase,
		5.0f, false);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APropagandaHUD* HUD = Cast<APropagandaHUD>(PC->GetHUD()))
		{
			if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
			{
				HUD->ShowDebriefScreen(EndingType, GS->ExportDecisionLogJSON());
			}
		}
	}
}

FString ARoom101Controller::DetermineEnding() const
{
	AProject1984GameState* GS = GetWorld()
		? GetWorld()->GetGameState<AProject1984GameState>()
		: nullptr;

	int32 Thoughtcrimes = GS ? GS->ThoughtcrimeCount : 0;

	// Ending criteria:
	// TotalCompliance  — betrayed Julia AND low thoughtcrime count (conformist playthrough)
	// PartialResistance — betrayed Julia BUT high thoughtcrime count (tried but broke)
	// Martyrdom         — resisted in Room 101 (rare — the unbroken mind)

	if (!bBetrayedJulia)
	{
		return TEXT("Martyrdom");
	}

	if (Thoughtcrimes <= 3)
	{
		return TEXT("TotalCompliance");
	}

	return TEXT("PartialResistance");
}

void ARoom101Controller::ApplyPhaseEffects()
{
	// Phase-specific environmental effects. Blueprint subclass reads CurrentPhase
	// to drive lights, particle systems, and camera shake. C++ handles the
	// state machine and data; Blueprint handles the spectacle.

	switch (CurrentPhase)
	{
	case ERoom101Phase::Entry:
		UE_LOG(LogTemp, Log,
			TEXT("Room101: [Entry] — White fluorescent light. Steel chair. Locked door. Silence."));
		break;

	case ERoom101Phase::Confrontation:
		UE_LOG(LogTemp, Log,
			TEXT("Room101: [Confrontation] — O'Brien enters. "
			     "\"You knew this, Winston. Don't deceive yourself. You did know it — you have always known it.\""));
		break;

	case ERoom101Phase::FearStimulus:
		UE_LOG(LogTemp, Log,
			TEXT("Room101: [Fear Stimulus] — The cage. The rats. "
			     "\"It was a common punishment in Imperial China.\""));
		break;

	case ERoom101Phase::BreakingPoint:
		UE_LOG(LogTemp, Log,
			TEXT("Room101: [Breaking Point] — "
			     "The mask is fastened. The choice: betray Julia, or endure."));
		break;

	case ERoom101Phase::Resolution:
		UE_LOG(LogTemp, Log,
			TEXT("Room101: [Resolution] — The sequence ends. Ending: %s"), *EndingType);
		break;
	}
}
