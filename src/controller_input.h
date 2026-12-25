#ifndef G3_CONTROLLER_INPUT_H
#define G3_CONTROLLER_INPUT_H

#include "xport.h"

struct CodeSequenceProgress
{
    uint8 position;
    uint8 ready;
};

struct CodeSequenceRecognizer
{
    CodeSequenceProgress progress[15];
    uint32 previous_buttons;
    void Initialize();
    uint32 MarkReady(uint32 index);
    uint32 Activate(uint32 index, uint32 guest_stack);
    uint32 Update(uint32 game, uint32 guest_stack);
};

extern CodeSequenceRecognizer code_sequence_recognizer;

struct GameControllerVibration
{
    uint32 Update(uint32 guest_stack);
    uint32 ResetMotorState();
    uint32 ResetEffects();

    uint32 StartEffect(uint32 kind, uint32 mode, uint32 index, uint32 strength, uint32 guest_stack);
    uint32 FindEffect(uint32 kind, uint32 index, uint32 allocate);
    uint32 StartSpatialEffect(uint32 kind, uint32 mode, uint32 index, uint32 strength, uint32 guest_stack);
    uint32 StopEffect(uint32 kind, uint32 index);
    uint32 SetEffectStrength(uint32 kind, uint32 index, uint32 strength);

    void PauseEffects();
    void ResumeEffects();

    uint32 enabled;
    uint32 previous_mode;
    uint32 current_effect;
    uint32 active[2];
    uint8 motor_output[2][4];
    uint8 motor_ports[4];
    uint8 motor_alignment[8];
    uint32 PortByte(uint32 offset) const;
    uint32 SupportsVibration(uint32 index);
    void ClearDeviceState()
    {
        current_effect = 0;
        for (uint32 bank = 0; bank < 2; ++bank)
        {
            active[bank] = 0;
            for (uint32 byte = 0; byte < 4; ++byte)
                motor_output[bank][byte] = 0;
        }
    }
    void Initialize() { enabled = 0; previous_mode = 0; ClearDeviceState(); motor_ports[0] = 0; motor_ports[1] = 0x10; motor_ports[2] = motor_ports[3] = 0; motor_alignment[0] = 0; motor_alignment[1] = 1; for (uint32 i = 2; i < 6; ++i) motor_alignment[i] = 0xff; motor_alignment[6] = motor_alignment[7] = 0; }
};

extern GameControllerVibration controller_vibration;

struct GameReplayInput
{
    uint16 buttons;
    uint16 remaining;
    uint8 *data;
    uint32 size;
    uint32 position;
    void Initialize();
    uint32 LoadLevel(uint32 guest_stack);
    bool Start(const uint8 *source, uint32 bytes);
    uint32 ReadRecord(uint32 *buttons_out);
};


struct GamePadSnapshot
{
    uint8 bytes[34];
    void Clear();
    uint16 Buttons() const;
    void SetButtons(uint32 value);
    void CopyFromDevice(uint32 source);
};

struct GameControllerRecord
{
    uint32 held;
    uint32 pressed;
    uint32 released;
    uint32 axis_x;
    uint32 axis_y;
    void Clear();
    uint32 MapButtons(uint32 current, uint32 previous);
    void MapGameControls(uint32 output, uint32 index);
};

#endif
