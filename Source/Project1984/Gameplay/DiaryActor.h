#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Project1984/VR/IGrabbable.h"
#include "DiaryActor.generated.h"

class USuspicionComponent;
class USurveillanceSystem;
class UNarrativeManager;
class AWinstonCharacter;

/**
 * ADiaryActor
 *
 * Winston's forbidden diary — the central interactive object in the game.
 * When picked up and opened, it triggers diary-writing mode on the
 * WinstonCharacter, raises suspicion, and advances the narrative from
 * Act I (Ordinary Life) to Act II (Growing Doubt).
 *
 * The physical diary is a graspable VR object. Opening it reveals
 * a world-space text panel for writing entries. Each entry is logged
 * in the decision system for the educational debrief.
 */
UCLASS()
class PROJECT1984_API ADiaryActor : public AActor, public IGrabbable
{
	GENERATED_BODY()

public:
	ADiaryActor();

	virtual void BeginPlay() override;

	// --- IGrabbable interface ---
	virtual bool CanBeGrabbed_Implementation() const override;
	virtual void OnGrabbed_Implementation(AActor* GrabbingHand) override;
	virtual void OnReleased_Implementation(AActor* ReleasingHand) override;
	virtual FString GetGrabDecisionID_Implementation() const override;

	/** Open the diary and begin writing mode */
	UFUNCTION(BlueprintCallable, Category = "1984|Diary")
	void OpenDiary();

	/** Close the diary and end writing mode */
	UFUNCTION(BlueprintCallable, Category = "1984|Diary")
	void CloseDiary();

	/** Write an entry to the diary (educational decision log) */
	UFUNCTION(BlueprintCallable, Category = "1984|Diary")
	void WriteEntry(const FString& EntryText);

	/** Whether the diary is currently open */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Diary")
	bool bIsOpen;

	/** Whether the diary has been picked up at least once */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Diary")
	bool bHasBeenAcquired;

	/** Number of diary entries written this session */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Diary")
	int32 EntryCount;

	/** Visual mesh component (Blueprint assigns the actual mesh asset) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Diary")
	UStaticMeshComponent* DiaryMesh;

	// Delegate for Blueprint-side open/close animations
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDiaryStateChanged, bool, bOpened);
	UPROPERTY(BlueprintAssignable, Category = "1984|Diary")
	FOnDiaryStateChanged OnDiaryStateChanged;

protected:
	USurveillanceSystem* SurveillanceSystem;
	UNarrativeManager*   NarrativeManager;

	/** Resolve the player AWinstonCharacter reference */
	AWinstonCharacter* GetWinston() const;
};
