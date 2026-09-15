#include "Project1984SaveGame.h"

const FString UProject1984SaveGame::DefaultSlotName = TEXT("Project1984_Save");

UProject1984SaveGame::UProject1984SaveGame()
{
	SavedAct          = ENarrativeAct::OrdinaryLife;
	SavedSuspicion    = 0.0f;
	ThoughtcrimeCount = 0;
	bDiaryAcquired    = false;
	bJuliaMet         = false;
	bOBrienContacted  = false;
	LastMapName       = TEXT("");
	PlayerLocation    = FVector::ZeroVector;
	PlayerRotation    = FRotator::ZeroRotator;
	SaveTimestamp     = FDateTime::Now();
}
