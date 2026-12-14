#include "XRHardwareBridgeSubsystem.h"

#include "Common/UdpSocketBuilder.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "IPAddress.h"
#include "Sockets.h"
#include "SocketSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogXRHardwareBridge, Log, All);

namespace
{
	constexpr int32 MaxDatagramSize = 1024;
}

void UXRHardwareBridgeSubsystem::Deinitialize()
{
	StopListening();
	Super::Deinitialize();
}

bool UXRHardwareBridgeSubsystem::StartListening(int32 Port)
{
	StopListening();

	if (Port <= 0 || Port > 65535)
	{
		UE_LOG(LogXRHardwareBridge, Warning, TEXT("Invalid UDP port %d"), Port);
		return false;
	}

	ListenSocket = FUdpSocketBuilder(TEXT("XRHardwareBridgeListen"))
		.AsNonBlocking()
		.AsReusable()
		.BoundToAddress(FIPv4Address::Any)
		.BoundToPort(Port)
		.WithReceiveBufferSize(64 * 1024);

	if (!ListenSocket)
	{
		UE_LOG(LogXRHardwareBridge, Warning, TEXT("Could not bind UDP port %d"), Port);
		return false;
	}

	ListenPort = Port;
	Parser.Reset();
	ReceiveBuffer.SetNumUninitialized(MaxDatagramSize);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UXRHardwareBridgeSubsystem::Poll));
	UE_LOG(LogXRHardwareBridge, Log, TEXT("Listening for XR hardware frames on UDP %d"), Port);
	return true;
}

void UXRHardwareBridgeSubsystem::StopListening()
{
	if (TickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}

	if (ListenSocket)
	{
		ListenSocket->Close();
		ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(ListenSocket);
		ListenSocket = nullptr;
	}

	ListenPort = 0;
}

bool UXRHardwareBridgeSubsystem::Poll(float DeltaTime)
{
	uint32 PendingSize = 0;
	while (ListenSocket && ListenSocket->HasPendingData(PendingSize))
	{
		int32 BytesRead = 0;
		if (!ListenSocket->Recv(ReceiveBuffer.GetData(), ReceiveBuffer.Num(), BytesRead) || BytesRead <= 0)
		{
			break;
		}
		InjectBytes(TArrayView<const uint8>(ReceiveBuffer.GetData(), BytesRead));
	}
	return true;
}

void UXRHardwareBridgeSubsystem::InjectBytes(TArrayView<const uint8> Bytes)
{
	TArray<FXRHardwareFrame> Frames;
	Parser.Feed(Bytes, Frames);
	for (const FXRHardwareFrame& Frame : Frames)
	{
		Dispatch(Frame);
	}
}

void UXRHardwareBridgeSubsystem::Dispatch(const FXRHardwareFrame& Frame)
{
	OnFrame.Broadcast(Frame);

	switch (Frame.Command)
	{
	case EXRHardwareCommand::NoteOn:
		if (Frame.Data2 > 0)
		{
			OnNoteOn.Broadcast(Frame.Data1, Frame.Data2);
		}
		else
		{
			OnNoteOff.Broadcast(Frame.Data1);
		}
		break;
	case EXRHardwareCommand::NoteOff:
		OnNoteOff.Broadcast(Frame.Data1);
		break;
	case EXRHardwareCommand::ControlChange:
		OnControlChange.Broadcast(Frame.Data1, Frame.Data2);
		break;
	case EXRHardwareCommand::KeyColor:
		OnKeyColor.Broadcast(Frame.Data1, UXRHardwareFrameLibrary::UnpackRGB332(Frame.Data2));
		break;
	}
}

bool UXRHardwareBridgeSubsystem::SendFrame(const FString& Host, int32 Port, const FXRHardwareFrame& Frame)
{
	FIPv4Address Address;
	if (!FIPv4Address::Parse(Host, Address) || Port <= 0 || Port > 65535)
	{
		UE_LOG(LogXRHardwareBridge, Warning, TEXT("Invalid UDP endpoint %s:%d"), *Host, Port);
		return false;
	}

	FSocket* SendSocket = FUdpSocketBuilder(TEXT("XRHardwareBridgeSend")).AsNonBlocking();
	if (!SendSocket)
	{
		return false;
	}

	const TArray<uint8> Bytes = UXRHardwareFrameLibrary::EncodeFrame(Frame);
	const FIPv4Endpoint Endpoint(Address, static_cast<uint16>(Port));
	int32 BytesSent = 0;
	const bool bSent = SendSocket->SendTo(Bytes.GetData(), Bytes.Num(), BytesSent, *Endpoint.ToInternetAddr());

	SendSocket->Close();
	ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(SendSocket);
	return bSent && BytesSent == Bytes.Num();
}
