// Shared 5-byte XR hardware frame, wire-compatible with
// VRMIDIPiano/packages/xr-hardware-bridge/protocols/midi-frame.md.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "XRHardwareFrame.generated.h"

/** Command byte of a fast XR hardware frame. */
UENUM(BlueprintType)
enum class EXRHardwareCommand : uint8
{
	NoteOff       = 0x80 UMETA(DisplayName = "Note Off"),
	NoteOn        = 0x90 UMETA(DisplayName = "Note On"),
	ControlChange = 0xB0 UMETA(DisplayName = "Control Change"),
	/** LED key color; Data1 is the note, Data2 the RGB332-packed color. */
	KeyColor      = 0xC1 UMETA(DisplayName = "Key Color")
};

/** One decoded frame: START, Data1, Data2, Command, END. */
USTRUCT(BlueprintType)
struct XRHARDWAREBRIDGE_API FXRHardwareFrame
{
	GENERATED_BODY()

	/** MIDI note, controller number or hardware address. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XR Hardware Bridge", meta = (ClampMin = "0", ClampMax = "127"))
	int32 Data1 = 0;

	/** Velocity, controller value or RGB332 color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XR Hardware Bridge", meta = (ClampMin = "0", ClampMax = "127"))
	int32 Data2 = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "XR Hardware Bridge")
	EXRHardwareCommand Command = EXRHardwareCommand::NoteOn;

	bool operator==(const FXRHardwareFrame& Other) const
	{
		return Data1 == Other.Data1 && Data2 == Other.Data2 && Command == Other.Command;
	}
};

/**
 * Incremental stream parser. Keeps partial frames between Feed calls, so it
 * accepts UDP datagrams and serial chunks alike. Same rules as the Python
 * reference parse_stream: skip bytes until START, then take 5 bytes and drop
 * the frame if END or the command is wrong.
 */
class XRHARDWAREBRIDGE_API FXRHardwareFrameParser
{
public:
	static constexpr uint8 StartByte = 0xA5;
	static constexpr uint8 EndByte = 0x5A;
	static constexpr int32 FrameLength = 5;

	/** Appends every complete, valid frame in Bytes to OutFrames. */
	void Feed(TArrayView<const uint8> Bytes, TArray<FXRHardwareFrame>& OutFrames);

	void Reset() { Index = 0; }

	static bool IsSupportedCommand(uint8 Command);

private:
	uint8 Buffer[FrameLength] = {};
	int32 Index = 0;
};

/** Encoding and decoding helpers for XR hardware frames. */
UCLASS()
class XRHARDWAREBRIDGE_API UXRHardwareFrameLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Encodes a frame to its 5 wire bytes. Data values are clamped to 0-127. */
	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static TArray<uint8> EncodeFrame(const FXRHardwareFrame& Frame);

	/** Decodes all complete frames in Bytes; partial or invalid frames are dropped. */
	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static TArray<FXRHardwareFrame> ParseBytes(const TArray<uint8>& Bytes);

	/** Note on; velocity is raised to at least 1 so it is never read as note off. */
	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static FXRHardwareFrame MakeNoteOn(int32 Note, int32 Velocity);

	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static FXRHardwareFrame MakeNoteOff(int32 Note);

	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static FXRHardwareFrame MakeControlChange(int32 Controller, int32 Value);

	/** LED color for one key, packed to RGB332 (3 bits red, 3 green, 1 blue). */
	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static FXRHardwareFrame MakeKeyColor(int32 Note, FColor Color);

	/** Packs a color to the 7-bit RGB332 value used by KeyColor frames. */
	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static int32 PackRGB332(FColor Color);

	/** Unpacks a 7-bit RGB332 value; blue is either 0 or 255. */
	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	static FColor UnpackRGB332(int32 Packed);
};
