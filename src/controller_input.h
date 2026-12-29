#ifndef CONTROLLER_INPUT_H
#define CONTROLLER_INPUT_H

#include "game_vectors.h"
#include "xport.h"
#include "archive_directory.h"

struct CodeSequenceProgress
{
    uint8 position;
    uint8 ready;
};

struct CodeSequenceRecognizer
{
    CodeSequenceProgress progress[15];
    uint32 prev_buttons;
    void Initialize();
    uint32 Activate(uint32 index, uint32 guest_stack);
    uint32 MarkReady(uint32 index);
    uint32 Update(uint32 guest_stack);
};

extern CodeSequenceRecognizer code_sequence_recognizer;

struct VibrationCommand;
struct ObjectRenderState;

struct VibrationEffect
{
    uint16 motor;
    uint16 amplitude;
    sint16 index;
    uint16 flags;
    uint16 strength;
    sint16 scale;
    uint16 timer;
    uint16 target;
    uint16 increment;
    uint16 remaining;
    const VibrationCommand *commands;
    uint32 count;
    uint32 cursor;
    const ObjectRenderState *moving_src;
    Vector3s origin;
    sint16 outer_radius;
    sint16 inner_radius;

    uint32 SpatialStrength() const;
};

struct GameControllerVibration
{
    uint32 SupportsVibration();
    void DisableVibration(void);
    uint32 EnableVibration(void);

    uint32 VibrationEnabled(void);
    void PauseEffects();
    void ResumeEffects();
    uint32 ResetEffects();
    uint32 ResetMotorState();

    uint32 Update();
    VibrationEffect *FindEffect(uint32 kind, uint32 index, bool allocate);

    uint32 enabled;
    uint32 prev_mode;
    VibrationEffect effects[2][4];
    VibrationEffect *cur_effect;
    uint32 active[2];
    uint8 motor_output[2][4];
    uint8 motor_ports[4];
    uint8 motor_alignment[8];
    uint32 StartEffect(uint32 kind, uint32 mode, uint32 index, uint32 strength, uint32 scale, bool repeat);
    uint32 StartSpatialEffect(uint32 mode, uint32 strength, uint32 scale, const ObjectRenderState &source, uint32 radius, uint32 inner_radius, bool follow_src);
    uint32 StopEffect(uint32 kind, uint32 index);
    uint32 SetEffectStrength(uint32 kind, uint32 index, uint32 strength);

    void BindFirstPadMotors(void);

    void ClearDeviceState()
    {
        cur_effect = 0;
        for (uint32 bank = 0; bank < 2; ++bank)
        {
            active[bank] = 0;
            VibrationEffect empty = {0};
            for (uint32 slot = 0; slot < 4; ++slot)
            {
                effects[bank][slot] = empty;
            }
            for (uint32 byte = 0; byte < 4; ++byte)
            {
                motor_output[bank][byte] = 0;
            }
        }
    }

    void Initialize()
    {
        enabled = 0;
        prev_mode = 0;
        ClearDeviceState();
        motor_ports[0] = 0;
        motor_ports[1] = 0x10;
        motor_ports[2] = motor_ports[3] = 0;
        motor_alignment[0] = 0;
        motor_alignment[1] = 1;
        for (uint32 i = 2; i < 6; ++i)
        {
            motor_alignment[i] = 0xff;
        }
        motor_alignment[6] = motor_alignment[7] = 0;
    }
};

extern GameControllerVibration pad_vibration;

struct GameReplayInput
{
    uint16 buttons;
    uint16 remaining;
    OwnedArchiveFile recording;
    uint32 position;
    void Initialize();
    uint32 LoadLevel(uint32 guest_stack);
    uint32 ReadRecord(uint32 *buttons_out);
};

struct GamePadSnapshot
{
    uint8 bytes[34];
    void Clear();
    uint16 Buttons() const;
    void SetButtons(uint32 value);
};

typedef char GamePadPacketSize[sizeof(GamePadSnapshot) == 0x22 ? 1 : -1];

struct ControllerButtons
{
    uint32 held;
    uint32 pressed;
};

struct CardinalDirections
{
    uint32 negative_y;
    uint32 positive_y;
    uint32 negative_x;
    uint32 positive_x;
};

struct MappedController
{
    ControllerButtons buttons;
    uint32 released;
    uint32 axis_x;
    uint32 axis_y;

    uint32 ReadCardinalDirections(CardinalDirections &dirs) const;
};

struct InactiveController
{
    ControllerButtons buttons;
};

struct GameControllerRecord
{
    uint32 held;
    uint32 pressed;
    uint32 released;
    uint32 axis_x;
    uint32 axis_y;
    void Clear();
    void MapGameControls(MappedController &destination, uint32 index);
    uint32 MapButtons(uint32 current, uint32 previous);
};

#endif
