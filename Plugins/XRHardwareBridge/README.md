# XRHardwareBridge

Unreal side of the shared XR hardware protocol from
[VRMIDIPiano](https://github.com/sparesparrow/VRMIDIPiano) (`packages/xr-hardware-bridge`).
It receives and sends the fixed 5-byte frames over UDP, so 1984 can react to the
VR piano, the ESP32 bridge or a replay script, and can drive the ESP32's LEDs.

| Byte | Field | Value |
|---|---|---|
| 0 | start | `0xA5` |
| 1 | data1 | note, controller or address, 0-127 |
| 2 | data2 | velocity, value or RGB332 color, 0-127 |
| 3 | command | `0x80` note off, `0x90` note on, `0xB0` control change, `0xC1` key color |
| 4 | end | `0x5A` |

## Use from Blueprint

1. Get the `XR Hardware Bridge Subsystem` from the game instance.
2. Call `Start Listening` (default port 5004).
3. Bind `On Note On`, `On Note Off`, `On Control Change`, `On Key Color`, or `On Frame` for every frame.
4. `Send Frame` with `Make Note On`, `Make Key Color` and the other `Make` nodes sends to an ESP32 or another app.

Events fire on the game thread. A note on with velocity 0 is raised as `On Note Off`.

## Test without a headset

From a VRMIDIPiano checkout, send notes to the machine or headset running 1984:

```bash
python packages/xr-hardware-bridge/tools/packet_replay.py --host <quest-or-pc-ip> --port 5004 --sequence 60,64,67,72
```

Automation tests are under `Project1984.XRHardwareBridge` (Session Frontend, or
`-ExecCmds="Automation RunTests Project1984.XRHardwareBridge;quit"`). Their vectors come from the Python reference
implementation, so a mismatch means the two sides disagree on the wire format.

## Not yet

- The extended variable-length frame (`xr-event-frame.md`) is still only a plan in VRMIDIPiano.
- No AI toolset: `ToolsetRegistry` is not available on UE 5.3.
