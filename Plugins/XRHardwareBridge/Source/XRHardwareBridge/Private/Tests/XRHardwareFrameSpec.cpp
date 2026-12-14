// Vectors match VRMIDIPiano/packages/xr-hardware-bridge/python/xr_hardware_bridge/protocol.py.

#include "Misc/AutomationTest.h"
#include "XRHardwareFrame.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(
	FXRHardwareFrameSpec,
	"Project1984.XRHardwareBridge.Frame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
END_DEFINE_SPEC(FXRHardwareFrameSpec)

void FXRHardwareFrameSpec::Define()
{
	Describe("EncodeFrame", [this]()
	{
		It("raises note-on velocity 0 to 1", [this]()
		{
			const TArray<uint8> Bytes = UXRHardwareFrameLibrary::EncodeFrame(UXRHardwareFrameLibrary::MakeNoteOn(60, 0));
			const TArray<uint8> Expected = { 0xA5, 0x3C, 0x01, 0x90, 0x5A };
			TestTrue(TEXT("bytes"), Bytes == Expected);
		});

		It("clamps data to 7 bits", [this]()
		{
			const TArray<uint8> Bytes = UXRHardwareFrameLibrary::EncodeFrame(UXRHardwareFrameLibrary::MakeControlChange(300, -5));
			TestEqual(TEXT("data1"), static_cast<int32>(Bytes[1]), 127);
			TestEqual(TEXT("data2"), static_cast<int32>(Bytes[2]), 0);
		});

		It("packs key colors like the Python reference", [this]()
		{
			const TArray<uint8> Bytes = UXRHardwareFrameLibrary::EncodeFrame(
				UXRHardwareFrameLibrary::MakeKeyColor(60, FColor(255, 128, 200)));
			const TArray<uint8> Expected = { 0xA5, 0x3C, 0x7F, 0xC1, 0x5A };
			TestTrue(TEXT("bytes"), Bytes == Expected);
		});
	});

	Describe("UnpackRGB332", [this]()
	{
		It("expands 3-3-1 bits to 8-bit channels", [this]()
		{
			TestEqual(TEXT("white"), UXRHardwareFrameLibrary::UnpackRGB332(0x7F), FColor(255, 255, 255));
			TestEqual(TEXT("mixed"), UXRHardwareFrameLibrary::UnpackRGB332(0x26), FColor(72, 109, 0));
		});
	});

	Describe("ParseBytes", [this]()
	{
		It("skips noise and drops frames with unknown commands", [this]()
		{
			const TArray<uint8> Stream = {
				0x00,
				0xA5, 60, 100, 0x90, 0x5A,
				0xA5, 1, 2, 0x91, 0x5A,
				0xA5, 61, 0, 0x80, 0x5A
			};
			const TArray<FXRHardwareFrame> Frames = UXRHardwareFrameLibrary::ParseBytes(Stream);
			if (TestEqual(TEXT("frame count"), Frames.Num(), 2))
			{
				TestTrue(TEXT("note on"), Frames[0] == UXRHardwareFrameLibrary::MakeNoteOn(60, 100));
				TestTrue(TEXT("note off"), Frames[1] == UXRHardwareFrameLibrary::MakeNoteOff(61));
			}
		});

		It("joins a frame split across two feeds", [this]()
		{
			FXRHardwareFrameParser Parser;
			TArray<FXRHardwareFrame> Frames;
			const uint8 First[] = { 0xA5, 64, 90 };
			const uint8 Second[] = { 0x90, 0x5A };
			Parser.Feed(First, Frames);
			TestEqual(TEXT("no frame yet"), Frames.Num(), 0);
			Parser.Feed(Second, Frames);
			if (TestEqual(TEXT("one frame"), Frames.Num(), 1))
			{
				TestTrue(TEXT("note on"), Frames[0] == UXRHardwareFrameLibrary::MakeNoteOn(64, 90));
			}
		});

		It("drops a frame without the end byte", [this]()
		{
			const TArray<uint8> Stream = { 0xA5, 60, 100, 0x90, 0x00 };
			TestEqual(TEXT("frame count"), UXRHardwareFrameLibrary::ParseBytes(Stream).Num(), 0);
		});
	});
}

#endif
