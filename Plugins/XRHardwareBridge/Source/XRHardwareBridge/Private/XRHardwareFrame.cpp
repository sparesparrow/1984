#include "XRHardwareFrame.h"

namespace
{
	uint8 Clamp7Bit(int32 Value)
	{
		return static_cast<uint8>(FMath::Clamp(Value, 0, 127));
	}

	FXRHardwareFrame MakeFrame(int32 Data1, int32 Data2, EXRHardwareCommand Command)
	{
		FXRHardwareFrame Frame;
		Frame.Data1 = Clamp7Bit(Data1);
		Frame.Data2 = Clamp7Bit(Data2);
		Frame.Command = Command;
		return Frame;
	}
}

bool FXRHardwareFrameParser::IsSupportedCommand(uint8 Command)
{
	switch (static_cast<EXRHardwareCommand>(Command))
	{
	case EXRHardwareCommand::NoteOff:
	case EXRHardwareCommand::NoteOn:
	case EXRHardwareCommand::ControlChange:
	case EXRHardwareCommand::KeyColor:
		return true;
	default:
		return false;
	}
}

void FXRHardwareFrameParser::Feed(TArrayView<const uint8> Bytes, TArray<FXRHardwareFrame>& OutFrames)
{
	for (const uint8 Byte : Bytes)
	{
		if (Index == 0 && Byte != StartByte)
		{
			continue;
		}

		Buffer[Index++] = Byte;
		if (Index < FrameLength)
		{
			continue;
		}

		Index = 0;
		if (Buffer[4] != EndByte || !IsSupportedCommand(Buffer[3]))
		{
			continue;
		}

		FXRHardwareFrame Frame;
		Frame.Data1 = Buffer[1] & 0x7F;
		Frame.Data2 = Buffer[2] & 0x7F;
		Frame.Command = static_cast<EXRHardwareCommand>(Buffer[3]);
		OutFrames.Add(Frame);
	}
}

TArray<uint8> UXRHardwareFrameLibrary::EncodeFrame(const FXRHardwareFrame& Frame)
{
	return {
		FXRHardwareFrameParser::StartByte,
		Clamp7Bit(Frame.Data1),
		Clamp7Bit(Frame.Data2),
		static_cast<uint8>(Frame.Command),
		FXRHardwareFrameParser::EndByte
	};
}

TArray<FXRHardwareFrame> UXRHardwareFrameLibrary::ParseBytes(const TArray<uint8>& Bytes)
{
	FXRHardwareFrameParser Parser;
	TArray<FXRHardwareFrame> Frames;
	Parser.Feed(Bytes, Frames);
	return Frames;
}

FXRHardwareFrame UXRHardwareFrameLibrary::MakeNoteOn(int32 Note, int32 Velocity)
{
	return MakeFrame(Note, FMath::Max(1, Velocity), EXRHardwareCommand::NoteOn);
}

FXRHardwareFrame UXRHardwareFrameLibrary::MakeNoteOff(int32 Note)
{
	return MakeFrame(Note, 0, EXRHardwareCommand::NoteOff);
}

FXRHardwareFrame UXRHardwareFrameLibrary::MakeControlChange(int32 Controller, int32 Value)
{
	return MakeFrame(Controller, Value, EXRHardwareCommand::ControlChange);
}

FXRHardwareFrame UXRHardwareFrameLibrary::MakeKeyColor(int32 Note, FColor Color)
{
	return MakeFrame(Note, PackRGB332(Color), EXRHardwareCommand::KeyColor);
}

int32 UXRHardwareFrameLibrary::PackRGB332(FColor Color)
{
	// Same as the Python reference: channels are clamped to 7 bits before packing.
	const int32 R = (Clamp7Bit(Color.R) >> 4) & 0x07;
	const int32 G = (Clamp7Bit(Color.G) >> 4) & 0x07;
	const int32 B = Clamp7Bit(Color.B) >= 64 ? 1 : 0;
	return (R << 4) | (G << 1) | B;
}

FColor UXRHardwareFrameLibrary::UnpackRGB332(int32 Packed)
{
	const int32 Value = Clamp7Bit(Packed);
	return FColor(
		static_cast<uint8>(((Value >> 4) & 0x07) * 255 / 7),
		static_cast<uint8>(((Value >> 1) & 0x07) * 255 / 7),
		static_cast<uint8>((Value & 0x01) ? 255 : 0),
		255);
}
