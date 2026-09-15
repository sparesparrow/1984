#include "DiaryActor.h"
#include "Project1984/Core/Systems/SurveillanceSystem.h"
#include "Project1984/Core/Systems/NarrativeManager.h"
#include "Project1984/Core/Systems/SuspicionComponent.h"
#include "Project1984/Core/Characters/WinstonCharacter.h"
#include "Project1984/Core/GameMode/Project1984GameState.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

ADiaryActor::ADiaryActor()
{
	PrimaryActorTick.bCanEverTick = false;

	DiaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DiaryMesh"));
	RootComponent = DiaryMesh;

	// Physics setup for VR grabbing
	DiaryMesh->SetSimulatePhysics(true);
	DiaryMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DiaryMesh->SetCollisionProfileName(TEXT("PhysicsActor"));

	bIsOpen         = false;
	bHasBeenAcquired = false;
	EntryCount      = 0;
	SurveillanceSystem = nullptr;
	NarrativeManager   = nullptr;
}

void ADiaryActor::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		SurveillanceSystem = GI->GetSubsystem<USurveillanceSystem>();
		NarrativeManager   = GI->GetSubsystem<UNarrativeManager>();
	}

	UE_LOG(LogTemp, Log, TEXT("DiaryActor: Spawned at %s. Awaiting player discovery."),
		*GetActorLocation().ToString());
}

// ---------------------------------------------------------------------------
// IGrabbable
// ---------------------------------------------------------------------------

bool ADiaryActor::CanBeGrabbed_Implementation() const
{
	return true;
}

void ADiaryActor::OnGrabbed_Implementation(AActor* GrabbingHand)
{
	if (!bHasBeenAcquired)
	{
		bHasBeenAcquired = true;

		// Grant the diary to Winston
		if (AWinstonCharacter* Winston = GetWinston())
		{
			Winston->bHasDiary = true;
		}

		// Mark narrative flag
		if (NarrativeManager)
		{
			NarrativeManager->bDiaryAcquired = true;
		}

		// Log the acquisition
		if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
		{
			GS->RecordDecision(TEXT("DiaryAcquired"), TEXT("true"));
		}

		UE_LOG(LogTemp, Log, TEXT("DiaryActor: First acquisition — Winston now has the diary."));
	}

	// Possessing the diary is itself suspicious if observed
	if (SurveillanceSystem)
	{
		SurveillanceSystem->ReportIncident(
			ESuspicionEvent::EnteringRestrictedArea,
			USurveillanceSystem::GetDefaultEventWeight(ESuspicionEvent::EnteringRestrictedArea) * 0.5f);
	}

	// Disable physics while held
	DiaryMesh->SetSimulatePhysics(false);
}

void ADiaryActor::OnReleased_Implementation(AActor* ReleasingHand)
{
	if (bIsOpen)
	{
		CloseDiary();
	}

	DiaryMesh->SetSimulatePhysics(true);
}

FString ADiaryActor::GetGrabDecisionID_Implementation() const
{
	return TEXT("DiaryInteraction");
}

// ---------------------------------------------------------------------------
// Diary interaction
// ---------------------------------------------------------------------------

void ADiaryActor::OpenDiary()
{
	if (bIsOpen) return;

	bIsOpen = true;
	OnDiaryStateChanged.Broadcast(true);

	if (AWinstonCharacter* Winston = GetWinston())
	{
		Winston->StartDiaryWriting();
	}

	UE_LOG(LogTemp, Log, TEXT("DiaryActor: Opened — writing mode active."));
}

void ADiaryActor::CloseDiary()
{
	if (!bIsOpen) return;

	bIsOpen = false;
	OnDiaryStateChanged.Broadcast(false);

	if (AWinstonCharacter* Winston = GetWinston())
	{
		Winston->StopDiaryWriting();
	}

	UE_LOG(LogTemp, Log, TEXT("DiaryActor: Closed — writing mode ended. %d entries total."), EntryCount);
}

void ADiaryActor::WriteEntry(const FString& EntryText)
{
	if (!bIsOpen) return;

	EntryCount++;

	if (AProject1984GameState* GS = GetWorld()->GetGameState<AProject1984GameState>())
	{
		GS->RecordDecision(
			FString::Printf(TEXT("DiaryEntry_%d"), EntryCount),
			EntryText.Left(256)); // Cap stored length
	}

	if (SurveillanceSystem)
	{
		const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		SurveillanceSystem->DecisionHistory.Add(
			FString::Printf(TEXT("[%.2fs] DiaryEntry #%d: \"%s\""),
				T, EntryCount, *EntryText.Left(128)));
	}

	UE_LOG(LogTemp, Log, TEXT("DiaryActor: Entry #%d written — \"%s\""),
		EntryCount, *EntryText.Left(64));
}

AWinstonCharacter* ADiaryActor::GetWinston() const
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	return PC ? Cast<AWinstonCharacter>(PC->GetPawn()) : nullptr;
}
