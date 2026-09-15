#include "ObjectiveTracker.h"
#include "NarrativeManager.h"
#include "SurveillanceSystem.h"
#include "Project1984/Core/GameMode/Project1984GameState.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

UObjectiveTracker::UObjectiveTracker()
{
	PrimaryComponentTick.bCanEverTick = false;
	NarrativeManager = nullptr;
}

void UObjectiveTracker::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			NarrativeManager = GI->GetSubsystem<UNarrativeManager>();
		}
	}

	LoadObjectives();

	UE_LOG(LogTemp, Log, TEXT("ObjectiveTracker: Loaded %d objectives across all acts."),
		AllObjectives.Num());
}

void UObjectiveTracker::LoadObjectives()
{
	auto Add = [this](const FString& ID, const FString& Desc, ENarrativeAct Act, bool bHidden = false)
	{
		FObjective Obj;
		Obj.ObjectiveID  = ID;
		Obj.Description  = Desc;
		Obj.Act          = Act;
		Obj.bHidden      = bHidden;
		Obj.bCompleted   = false;
		AllObjectives.Add(Obj);
	};

	// -----------------------------------------------------------------------
	// Act I — Ordinary Life
	// -----------------------------------------------------------------------
	Add(TEXT("ACT1_WakeUp"),
		TEXT("Wake up in Victory Mansions. Participate in the morning telescreen exercises."),
		ENarrativeAct::OrdinaryLife);

	Add(TEXT("ACT1_GoToWork"),
		TEXT("Travel to the Ministry of Truth. Begin your shift at the Records Department."),
		ENarrativeAct::OrdinaryLife);

	Add(TEXT("ACT1_RectifyRecord"),
		TEXT("Complete a record rectification task — rewrite history as the Party demands."),
		ENarrativeAct::OrdinaryLife);

	Add(TEXT("ACT1_TwoMinutesHate"),
		TEXT("Attend the Two Minutes Hate. Express adequate fury toward Goldstein."),
		ENarrativeAct::OrdinaryLife);

	// -----------------------------------------------------------------------
	// Act II — Growing Doubt
	// -----------------------------------------------------------------------
	Add(TEXT("ACT2_FindDiary"),
		TEXT("Acquire the diary from Mr. Charrington's shop in the Prole district."),
		ENarrativeAct::GrowingDoubt);

	Add(TEXT("ACT2_FirstEntry"),
		TEXT("Write your first diary entry — commit your first thoughtcrime."),
		ENarrativeAct::GrowingDoubt);

	Add(TEXT("ACT2_NoticeJulia"),
		TEXT("Notice the dark-haired girl who keeps appearing near you."),
		ENarrativeAct::GrowingDoubt, /*bHidden=*/true);

	Add(TEXT("ACT2_ExploreProles"),
		TEXT("Explore the Prole districts. Observe life outside Party control."),
		ENarrativeAct::GrowingDoubt);

	// -----------------------------------------------------------------------
	// Act III — Rebellion
	// -----------------------------------------------------------------------
	Add(TEXT("ACT3_MeetJulia"),
		TEXT("Receive Julia's note. Meet her in the countryside."),
		ENarrativeAct::Rebellion);

	Add(TEXT("ACT3_SecretRoom"),
		TEXT("Rent the room above Mr. Charrington's shop as a secret meeting place."),
		ENarrativeAct::Rebellion);

	Add(TEXT("ACT3_ContactOBrien"),
		TEXT("Make contact with O'Brien. Learn about the Brotherhood."),
		ENarrativeAct::Rebellion);

	Add(TEXT("ACT3_ReadGoldstein"),
		TEXT("Read Goldstein's forbidden book — 'The Theory and Practice of Oligarchical Collectivism'."),
		ENarrativeAct::Rebellion, /*bHidden=*/true);

	// -----------------------------------------------------------------------
	// Act IV — Capture & Conditioning
	// -----------------------------------------------------------------------
	Add(TEXT("ACT4_Arrested"),
		TEXT("You have been arrested by the Thought Police."),
		ENarrativeAct::CaptureConditioning);

	Add(TEXT("ACT4_Interrogation"),
		TEXT("Endure O'Brien's interrogation. Answer his questions."),
		ENarrativeAct::CaptureConditioning);

	Add(TEXT("ACT4_Room101"),
		TEXT("Face your greatest fear in Room 101."),
		ENarrativeAct::CaptureConditioning);

	// -----------------------------------------------------------------------
	// Act V — Resolution
	// -----------------------------------------------------------------------
	Add(TEXT("ACT5_Release"),
		TEXT("You are released. Return to ordinary life."),
		ENarrativeAct::Resolution);

	Add(TEXT("ACT5_ChestnutTree"),
		TEXT("Sit at the Chestnut Tree Café. Contemplate what you have become."),
		ENarrativeAct::Resolution);

	Add(TEXT("ACT5_Debrief"),
		TEXT("Review your journey — educational reflection."),
		ENarrativeAct::Resolution);
}

bool UObjectiveTracker::CompleteObjective(const FString& ObjectiveID)
{
	for (FObjective& Obj : AllObjectives)
	{
		if (Obj.ObjectiveID == ObjectiveID && !Obj.bCompleted)
		{
			Obj.bCompleted = true;
			OnObjectiveCompleted.Broadcast(ObjectiveID);

			// Log to decision system
			if (UWorld* World = GetWorld())
			{
				if (AProject1984GameState* GS = World->GetGameState<AProject1984GameState>())
				{
					GS->RecordDecision(ObjectiveID, TEXT("completed"));
				}
			}

			UE_LOG(LogTemp, Log, TEXT("ObjectiveTracker: '%s' completed — \"%s\""),
				*ObjectiveID, *Obj.Description);

			CheckActCompletion();
			return true;
		}
	}
	return false;
}

void UObjectiveTracker::RevealObjective(const FString& ObjectiveID)
{
	for (FObjective& Obj : AllObjectives)
	{
		if (Obj.ObjectiveID == ObjectiveID && Obj.bHidden)
		{
			Obj.bHidden = false;
			OnObjectiveRevealed.Broadcast(ObjectiveID);

			UE_LOG(LogTemp, Log, TEXT("ObjectiveTracker: '%s' revealed — \"%s\""),
				*ObjectiveID, *Obj.Description);
			return;
		}
	}
}

bool UObjectiveTracker::IsObjectiveCompleted(const FString& ObjectiveID) const
{
	for (const FObjective& Obj : AllObjectives)
	{
		if (Obj.ObjectiveID == ObjectiveID)
		{
			return Obj.bCompleted;
		}
	}
	return false;
}

TArray<FObjective> UObjectiveTracker::GetActiveObjectives() const
{
	TArray<FObjective> Active;

	const ENarrativeAct CurrentAct = NarrativeManager
		? NarrativeManager->CurrentAct
		: ENarrativeAct::OrdinaryLife;

	for (const FObjective& Obj : AllObjectives)
	{
		if (Obj.Act == CurrentAct && !Obj.bCompleted && !Obj.bHidden)
		{
			Active.Add(Obj);
		}
	}

	return Active;
}

float UObjectiveTracker::GetActCompletionProgress() const
{
	const ENarrativeAct CurrentAct = NarrativeManager
		? NarrativeManager->CurrentAct
		: ENarrativeAct::OrdinaryLife;

	int32 Total     = 0;
	int32 Completed = 0;

	for (const FObjective& Obj : AllObjectives)
	{
		if (Obj.Act == CurrentAct && !Obj.bHidden)
		{
			Total++;
			if (Obj.bCompleted) Completed++;
		}
	}

	return Total > 0 ? static_cast<float>(Completed) / static_cast<float>(Total) : 0.0f;
}

void UObjectiveTracker::CheckActCompletion()
{
	if (!NarrativeManager) return;

	const float Progress = GetActCompletionProgress();

	// Sync narrative flags from objective completion
	if (IsObjectiveCompleted(TEXT("ACT2_FindDiary")))
	{
		NarrativeManager->bDiaryAcquired = true;
	}
	if (IsObjectiveCompleted(TEXT("ACT3_MeetJulia")))
	{
		NarrativeManager->bJuliaMet = true;
	}
	if (IsObjectiveCompleted(TEXT("ACT3_ContactOBrien")))
	{
		NarrativeManager->bOBrienContacted = true;
	}

	// Auto-advance act when all visible objectives are complete
	if (Progress >= 1.0f && NarrativeManager->CanAdvanceAct())
	{
		UE_LOG(LogTemp, Log,
			TEXT("ObjectiveTracker: Act %d objectives 100%% complete — advancing."),
			static_cast<int32>(NarrativeManager->CurrentAct) + 1);

		NarrativeManager->AdvanceAct();
	}
}
