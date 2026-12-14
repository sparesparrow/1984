#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "XRHardwareFrame.h"
#include "XRHardwareBridgeSubsystem.generated.h"

class FSocket;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnXRHardwareFrame, const FXRHardwareFrame&, Frame);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnXRNoteOn, int32, Note, int32, Velocity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnXRNoteOff, int32, Note);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnXRControlChange, int32, Controller, int32, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnXRKeyColor, int32, Note, FColor, Color);

/**
 * Listens for XR hardware frames on a UDP port and raises Blueprint events
 * on the game thread. Also sends frames to another device, such as the
 * ESP32 bridge or a Unity Quest app.
 */
UCLASS()
class XRHARDWAREBRIDGE_API UXRHardwareBridgeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Port used by the ESP32 bridge and packet_replay.py. */
	static constexpr int32 DefaultPort = 5004;

	virtual void Deinitialize() override;

	/**
	 * Binds a UDP socket on all interfaces and starts raising events.
	 * Restarts the listener if one is already running.
	 * @return False if the socket could not be bound.
	 */
	UFUNCTION(BlueprintCallable, Category = "XR Hardware Bridge")
	bool StartListening(int32 Port = 5004);

	UFUNCTION(BlueprintCallable, Category = "XR Hardware Bridge")
	void StopListening();

	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	bool IsListening() const { return ListenSocket != nullptr; }

	/** Port being listened on, or 0 when stopped. */
	UFUNCTION(BlueprintPure, Category = "XR Hardware Bridge")
	int32 GetListenPort() const { return ListenPort; }

	/**
	 * Sends one frame as a UDP datagram.
	 * @param Host IPv4 address, such as 192.168.4.1.
	 * @return False if the address is invalid or the send failed.
	 */
	UFUNCTION(BlueprintCallable, Category = "XR Hardware Bridge")
	bool SendFrame(const FString& Host, int32 Port, const FXRHardwareFrame& Frame);

	/** Feeds bytes as if they had arrived on the socket. Used by tests and replays. */
	void InjectBytes(TArrayView<const uint8> Bytes);

	/** Every valid frame, before the typed events below. */
	UPROPERTY(BlueprintAssignable, Category = "XR Hardware Bridge")
	FOnXRHardwareFrame OnFrame;

	UPROPERTY(BlueprintAssignable, Category = "XR Hardware Bridge")
	FOnXRNoteOn OnNoteOn;

	/** Raised for NoteOff frames and for NoteOn frames with velocity 0. */
	UPROPERTY(BlueprintAssignable, Category = "XR Hardware Bridge")
	FOnXRNoteOff OnNoteOff;

	UPROPERTY(BlueprintAssignable, Category = "XR Hardware Bridge")
	FOnXRControlChange OnControlChange;

	UPROPERTY(BlueprintAssignable, Category = "XR Hardware Bridge")
	FOnXRKeyColor OnKeyColor;

private:
	bool Poll(float DeltaTime);
	void Dispatch(const FXRHardwareFrame& Frame);

	FSocket* ListenSocket = nullptr;
	int32 ListenPort = 0;
	FTSTicker::FDelegateHandle TickerHandle;
	FXRHardwareFrameParser Parser;
	TArray<uint8> ReceiveBuffer;
};
