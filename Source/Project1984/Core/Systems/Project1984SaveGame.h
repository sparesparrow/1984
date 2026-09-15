#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Project1984/Core/Systems/NarrativeManager.h"
#include "Project1984SaveGame.generated.h"

/**
 * UProject1984SaveGame
 *
 * Persists the player's progress across sessions. Captures the full
 * game state: narrative act, suspicion level, decision history, and
 * inventory flags. Saved to the Quest's local storage via
 * UGameplayStatics::SaveGameToSlot / LoadGameFromSlot.
 */
UCLASS()
class PROJECT1984_API UProject1984SaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UProject1984SaveGame();

	/** The narrative act the player was in when saving */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	ENarrativeAct SavedAct;

	/** Global suspicion level at time of save */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	float SavedSuspicion;

	/** Accumulated thoughtcrime count */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	int32 ThoughtcrimeCount;

	/** Whether Winston has the diary */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	bool bDiaryAcquired;

	/** Whether Julia contact has been made */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	bool bJuliaMet;

	/** Whether O'Brien has been contacted */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	bool bOBrienContacted;

	/** Decision log (DecisionID → Choice) for ending determination */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	TMap<FString, FString> DecisionLog;

	/** Surveillance system decision history (raw log lines) */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	TArray<FString> DecisionHistory;

	/** Last map the player was on */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	FString LastMapName;

	/** Player world position at time of save */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	FVector PlayerLocation;

	/** Player rotation at time of save */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	FRotator PlayerRotation;

	/** Wall-clock timestamp of the save */
	UPROPERTY(VisibleAnywhere, Category = "1984|Save")
	FDateTime SaveTimestamp;

	/** Default save slot name */
	static const FString DefaultSlotName;
};
