#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Room101Controller.generated.h"

class USurveillanceSystem;
class UNarrativeManager;
class USurveillanceAudioManager;

/**
 * ERoom101Phase
 *
 * The psychological torture sequence in Room 101 — the climax of the game.
 * The Party's purpose: "The thing that is in Room 101 is the worst
 * thing in the world."
 */
UENUM(BlueprintType)
enum class ERoom101Phase : uint8
{
	/** Player enters — door locks, lights flicker, extreme audio begins */
	Entry			UMETA(DisplayName = "Entry"),
	/** O'Brien confrontation — "You know what is in Room 101, Winston" */
	Confrontation	UMETA(DisplayName = "Confrontation"),
	/** The fear stimulus — the player's "worst thing" */
	FearStimulus	UMETA(DisplayName = "Fear Stimulus"),
	/** The breaking point — does the player betray Julia? */
	BreakingPoint	UMETA(DisplayName = "Breaking Point"),
	/** Resolution — the player is released, broken or unbroken */
	Resolution		UMETA(DisplayName = "Resolution")
};

/**
 * ARoom101Controller
 *
 * Manages the Room 101 sequence — the most psychologically intense part
 * of the game. This is where the player's accumulated choices converge
 * into the ending determination.
 *
 * The controller orchestrates:
 * - Environmental state (lights, audio, VFX)
 * - O'Brien's dialogue sequence
 * - The fear stimulus presentation
 * - The betrayal choice (Julia or resistance)
 * - Ending determination based on total decision history
 */
UCLASS()
class PROJECT1984_API ARoom101Controller : public AActor
{
	GENERATED_BODY()

public:
	ARoom101Controller();

	virtual void BeginPlay() override;

	/** Current phase of the Room 101 sequence */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Room101")
	ERoom101Phase CurrentPhase;

	/** Begin the Room 101 sequence */
	UFUNCTION(BlueprintCallable, Category = "1984|Room101")
	void BeginSequence();

	/** Advance to the next phase */
	UFUNCTION(BlueprintCallable, Category = "1984|Room101")
	void AdvancePhase();

	/** Player choice: betray Julia to save themselves */
	UFUNCTION(BlueprintCallable, Category = "1984|Room101")
	void BetrayJulia();

	/** Player choice: resist (refuse to betray) */
	UFUNCTION(BlueprintCallable, Category = "1984|Room101")
	void Resist();

	/** Whether the player made their choice in this sequence */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Room101")
	bool bChoiceMade;

	/** Whether the player chose to betray Julia */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Room101")
	bool bBetrayedJulia;

	/** The determined ending type based on all decisions */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "1984|Room101")
	FString EndingType;

	// Delegates for Blueprint to drive visuals/audio
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPhaseChanged, ERoom101Phase, NewPhase);
	UPROPERTY(BlueprintAssignable, Category = "1984|Room101")
	FOnPhaseChanged OnPhaseChanged;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRoom101Choice, bool, bBetrayed, const FString&, Ending);
	UPROPERTY(BlueprintAssignable, Category = "1984|Room101")
	FOnRoom101Choice OnRoom101Choice;

protected:
	USurveillanceSystem*        SurveillanceSystem;
	UNarrativeManager*          NarrativeManager;
	USurveillanceAudioManager*  AudioManager;

	/** Timer for phase transitions */
	FTimerHandle PhaseTimerHandle;

	/** Determine the ending based on cumulative decision history */
	FString DetermineEnding() const;

	/** Apply environmental effects for the current phase */
	void ApplyPhaseEffects();
};
