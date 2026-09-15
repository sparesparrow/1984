#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Project1984/Core/Systems/NarrativeManager.h"
#include "ObjectiveTracker.generated.h"

/**
 * FObjective
 *
 * A single trackable player objective.
 */
USTRUCT(BlueprintType)
struct FObjective
{
	GENERATED_BODY()

	/** Unique identifier */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString ObjectiveID;

	/** Display text shown to the player (diegetic — on work terminal or diary) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString Description;

	/** Whether this objective has been completed */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bCompleted;

	/** Whether this is a hidden/secret objective (not shown until discovered) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bHidden;

	/** Narrative act this objective belongs to */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ENarrativeAct Act;

	FObjective()
		: bCompleted(false)
		, bHidden(false)
		, Act(ENarrativeAct::OrdinaryLife)
	{}
};

/**
 * UObjectiveTracker
 *
 * Component attached to the GameMode that manages narrative objectives.
 * Objectives are act-aware and drive the NarrativeManager's completion
 * flags. The PropagandaHUD and world-space UI actors read from this
 * component to display task information diegetically.
 */
UCLASS(ClassGroup = "1984", meta = (BlueprintSpawnableComponent))
class PROJECT1984_API UObjectiveTracker : public UActorComponent
{
	GENERATED_BODY()

public:
	UObjectiveTracker();

	virtual void BeginPlay() override;

	/** Complete an objective by ID */
	UFUNCTION(BlueprintCallable, Category = "1984|Objectives")
	bool CompleteObjective(const FString& ObjectiveID);

	/** Reveal a hidden objective */
	UFUNCTION(BlueprintCallable, Category = "1984|Objectives")
	void RevealObjective(const FString& ObjectiveID);

	/** Check if an objective is completed */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "1984|Objectives")
	bool IsObjectiveCompleted(const FString& ObjectiveID) const;

	/** Get all active (non-completed, non-hidden) objectives for the current act */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "1984|Objectives")
	TArray<FObjective> GetActiveObjectives() const;

	/** Get completion percentage for the current act (0.0–1.0) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "1984|Objectives")
	float GetActCompletionProgress() const;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnObjectiveCompleted, const FString&, ObjectiveID);
	UPROPERTY(BlueprintAssignable, Category = "1984|Objectives")
	FOnObjectiveCompleted OnObjectiveCompleted;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnObjectiveRevealed, const FString&, ObjectiveID);
	UPROPERTY(BlueprintAssignable, Category = "1984|Objectives")
	FOnObjectiveRevealed OnObjectiveRevealed;

protected:
	UPROPERTY()
	TArray<FObjective> AllObjectives;

	class UNarrativeManager* NarrativeManager;

	/** Populate the objective list for the five-act structure */
	void LoadObjectives();

	/** Check if all required objectives for the current act are done */
	void CheckActCompletion();
};
