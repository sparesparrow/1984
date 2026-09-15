#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LevelTransitionManager.generated.h"

/**
 * EGameLevel
 *
 * The main playable areas of Airstrip One.
 */
UENUM(BlueprintType)
enum class EGameLevel : uint8
{
	MainMenu			UMETA(DisplayName = "Main Menu"),
	VictoryMansions		UMETA(DisplayName = "Victory Mansions"),
	MinistryOfTruth		UMETA(DisplayName = "Ministry of Truth"),
	ProleDistricts		UMETA(DisplayName = "Prole Districts"),
	RoomOneOhOne		UMETA(DisplayName = "Room 101"),
	ChestnutTreeCafe	UMETA(DisplayName = "Chestnut Tree Café")
};

/**
 * ULevelTransitionManager
 *
 * Coordinates map travel between game areas. Saves game state before
 * each transition, applies a VR-friendly fade, and loads the target map.
 * The act-aware API ensures the correct environments are available at
 * each narrative stage.
 */
UCLASS()
class PROJECT1984_API ULevelTransitionManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	ULevelTransitionManager();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Travel to a specific environment with a VR-safe fade transition */
	UFUNCTION(BlueprintCallable, Category = "1984|Level")
	void TravelToLevel(EGameLevel TargetLevel);

	/** Get the current environment the player is in */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "1984|Level")
	EGameLevel GetCurrentLevel() const { return CurrentLevel; }

	/** Get the map name associated with a given environment */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "1984|Level")
	static FString GetMapNameForLevel(EGameLevel Level);

	/** Check if a level is accessible given the current narrative act */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "1984|Level")
	bool IsLevelAccessible(EGameLevel Level) const;

	/** Delegate broadcast when a transition begins (for UI/audio to react) */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLevelTransition,
		EGameLevel, FromLevel, EGameLevel, ToLevel);

	UPROPERTY(BlueprintAssignable, Category = "1984|Level")
	FOnLevelTransition OnLevelTransitionStarted;

protected:
	/** Current level the player is in */
	UPROPERTY()
	EGameLevel CurrentLevel;

	/** Perform the actual map open after fade completes */
	void ExecuteTravel(EGameLevel TargetLevel);

	/** Timer handle for VR fade delay */
	FTimerHandle FadeTimerHandle;

	/** Pending destination stored while fade plays */
	EGameLevel PendingDestination;
};
