#include <stdlib.h>

#include "xport.h"
#include "psx.h"
#include "game_functions.h"
#include "object_pool.h"
#include "script_suspension.h"

static uint32 DispatchCameraTransition(uint32 message, const CameraEventPayload &data, uint32)
{
    return game_progress.HandleCameraTransitionEvent(message, data);
}

static uint32 DispatchFollowCamera(uint32 message, const CameraEventPayload &data, uint32 stack)
{
    return game_progress.follow_camera.HandleEvent(message, data, stack);
}

static uint32 DispatchLookCamera(uint32 message, const CameraEventPayload &data, uint32 stack)
{
    return game_progress.look_camera.HandleEvent(message, data.value, stack);
}

static uint32 DispatchPathCamera(uint32 message, const CameraEventPayload &data, uint32)
{
    return game_progress.path_camera.HandleEvent(message, data);
}

static uint32 DispatchCinematicCamera(uint32 message, const CameraEventPayload &data, uint32 stack)
{
    return cinematic_sequences.HandleEvent(message, data, stack);
}

static uint32 DispatchDeathCamera(uint32 message, const CameraEventPayload &, uint32)
{
    return game_progress.death_camera.HandleEvent(message);
}

static uint32 IgnoreCameraEvent(uint32, const CameraEventPayload &, uint32)
{
    FUNCTION_MARKER(0x8005402C, "SLUS_008.06");
    return 0;
}

static uint32 DispatchTimedCamera(uint32 message, const CameraEventPayload &data, uint32 stack)
{
    return game_progress.timed_camera.HandleEvent(message, data.value, stack);
}

static uint32 DispatchRelativeOrbitCamera(uint32 message, const CameraEventPayload &data, uint32)
{
    return game_progress.camera_orbit.HandleEvent(message, data.value);
}

static uint32 DispatchCameraBlend(uint32 message, const CameraEventPayload &data, uint32 stack)
{
    return game_progress.camera_blend.HandleEvent(message, data.value, stack);
}

static uint32 DispatchOrbitCamera(uint32 message, const CameraEventPayload &data, uint32)
{
    return game_progress.orbit_camera.HandleEvent(message, data);
}

const CameraHandler CameraModes::handlers[22] = {DispatchFollowCamera, 0, DispatchCameraTransition, 0, 0, DispatchCinematicCamera, DispatchLookCamera, DispatchDeathCamera, IgnoreCameraEvent, 0, 0, 0, 0, 0, 0, IgnoreCameraEvent, DispatchFollowCamera, DispatchCameraBlend, DispatchPathCamera, DispatchTimedCamera, DispatchRelativeOrbitCamera, DispatchOrbitCamera};

CameraHandler CameraModes::HandlerFor(uint32 state)
{
    state &= 0x1fffffff;
    return state < 22 ? handlers[state] : 0;
}

uint32 CameraModes::Invoke(CameraHandler handler, uint32 message, const CameraEventPayload &data, uint32 stack)
{
    if (handler == 0)
        abort();
    return handler(message, data, stack);
}

void CameraModes::ClearPreviousPosition()
{
    for (uint32 index = 0; index < 4; ++index)
    {
        prev_pos[index] = 0;
    }
}

uint32 CameraModes::Change(uint32 state, uint32 transition, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013864, "SLUS_008.06");
    uint32 frame = guest_stack - 0x50;
    uint32 effect = 0;
    bool popped = false;
    if ((sint32)state < 0)
    {
        uint32 count = history_count;
        if (count == 0 || count > 4)
            return 0;
        --count;
        history_count = count;
        state = history[count];
        popped = true;
        history[count] = 0;
    }
    uint32 prev_state = active_mode;
    if (state - 0x0a < 2)
    {
        view_mode = state == 0x0a ? 1 : 0;
        return 0;
    }
    CameraHandler target = CameraModes::HandlerFor(state);
    if (target == 0)
        return 0;
    if (!popped)
    {
        target = CameraModes::HandlerFor(prev_state);
        if (target != 0)
        {
            uint32 rejected = CameraModes::Invoke(target, 0x18, state, frame);
            if (rejected != 0)
                return 0;
        }
    }
    uint32 current = active_mode;
    if (state == current)
    {
        target = CameraModes::HandlerFor(state);
        uint32 accepted = CameraModes::Invoke(target, 0x15, 0, frame);
        if (accepted == 0)
            return 0;
    }
    current = active_mode;
    CameraModes::Broadcast(0x0a, CameraEventPayload(current, state), frame);
    bool push = !popped && (state == 5 || state == 7 || state == 8 || state == 0x0f || state == 0x14 || state == 6);
    if (push)
    {
        current = active_mode;
        target = CameraModes::HandlerFor(current);
        uint32 accepted = 0;
        if (target != 0)
        {
            accepted = CameraModes::Invoke(target, 0x16, state, frame);
        }
        if (accepted == 0)
            return 0;
        uint32 count = history_count;
        if (count >= 4)
            return 0;
        current = active_mode;
        history[count] = current;
        count = history_count;
        history_count = count + 1;
    }
    else
    {
        current = active_mode;
        target = CameraModes::HandlerFor(current);
        if (target != 0)
        {
            CameraModes::Invoke(target, 2, state, frame);
        }
    }
    if (transition != 0)
    {
        target = CameraModes::HandlerFor(state);
        if (target != 0)
        {
            effect = CameraModes::Invoke(target, 7, 0, frame);
        }
    }
    if (!popped)
    {
        current = active_mode;
        target = CameraModes::HandlerFor(state);
        CameraModes::Invoke(target, 0, current, frame);
    }
    if (effect != 0)
    {
        target = CameraModes::HandlerFor(17);
        CameraModes::Invoke(target, 0, state, frame);
        game_progress.camera_blend.SetGate(transition);
        SetCurrent(0x11);
        uint32 direction = transition_mode;
        if ((sint32)direction < 0)
            transition_mode = uint32(0) - direction;
    }
    else
    {
        SetCurrent(state);
        if (prev_state != 0x13)
        {
            current = active_mode;
            target = CameraModes::HandlerFor(current);
            if (target != 0)
            {
                CameraModes::Invoke(target, 0x10, 0, frame);
            }
        }
    }
    return 1;
}

uint32 CameraModes::TransitionSign(uint32 value)
{
    FUNCTION_MARKER(0x80013c40, "SLUS_008.06");
    if ((sint32)value < 0)
        return 0xffffffff;
    return value != 0 ? 1 : 0;
}

uint32 CameraModes::Pop(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013c54, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 direction = transition_mode;
    uint32 transition = TransitionSign(direction);
    return Change(0xffffffff, transition, frame);
}

uint32 CameraModes::Select(uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013c94, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 direction = transition_mode;
    uint32 transition = TransitionSign(direction);
    return Change(state, transition, frame);
}

uint32 CameraModes::Request(uint32 state, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80013cdc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 current = active_mode;
    if (current == 6)
        return 6;
    if (current == 0x14)
        return 0x14;
    uint32 allowed = Normalize(state);
    if (allowed == 0)
        return 0;
    return Select(state, frame);
}

uint32 CameraModes::SetFlags(uint32 mask)
{
    FUNCTION_MARKER(0x80014220, "SLUS_008.06");
    if ((mask & 0x80) != 0)
        mask = (mask & 0xffffff7f) | 0x200;
    uint32 previous = mode_flags;
    uint32 result = previous | mask;
    mode_flags = result;
    return result;
}

uint32 CameraModes::ClearFlags(uint32 mask)
{
    FUNCTION_MARKER(0x80014254, "SLUS_008.06");
    if ((mask & 0x80) != 0)
        mask = (mask & 0xffffff7f) | 0x200;
    uint32 previous = mode_flags;
    uint32 result = previous & ~mask;
    mode_flags = result;
    return result;
}

void CameraModes::SetTransition(uint32 direction)
{
    FUNCTION_MARKER(0x80014288, "SLUS_008.06");
    transition_mode = direction;
}

uint32 CameraModes::Shake(uint32 frames, uint32 amplitude)
{
    FUNCTION_MARKER(0x80014460, "SLUS_008.06");
    uint32 prev_frames = shake_frames;
    if (prev_frames == 0)
    {
        shake_frames = frames;
        shake_amplitude = amplitude;
        return 0;
    }
    if ((sint32)prev_frames < (sint32)frames)
        prev_frames = frames;
    uint32 prev_amplitude = shake_amplitude;
    shake_frames = prev_frames;
    uint32 result = (sint32)prev_amplitude < (sint32)amplitude ? 1 : 0;
    if (result != 0)
        prev_amplitude = amplitude;
    shake_amplitude = prev_amplitude;
    return result;
}

uint32 CameraModes::UpdateFrame(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8001471c, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    sint32 mode = (sint32)(sint16)game_progress.play_mode;
    if (mode == 4)
        return 4;
    game_progress.UpdateTrackedCameraPosition(0, frame);
    game_progress.camera_aim.CopyPosition(prev_pos);
    uint32 state = active_mode;
    CameraHandler target = CameraModes::HandlerFor(state);
    if (target != 0)
    {
        CameraModes::Invoke(target, 1, 0, frame);
    }
    uint32 count = shake_frames;
    if ((sint32)count > 0)
    {
        for (uint32 component = 0; component < 3; ++component)
        {
            if (component != 0)
                count = shake_frames;
            sint32 index = (sint32)count % 16;
            sint32 displacement = shake_offsets[index][component];
            uint32 amplitude = shake_amplitude;
            uint32 product = (uint32)displacement * amplitude;
            uint32 coord = (uint16)game_progress.camera_aim.position.component[component];
            uint32 delta = (uint32)((sint32)product >> 12);
            game_progress.camera_aim.position.component[component] = (sint16)(coord + delta);
        }
        count = shake_frames;
        shake_frames = count - 1;
    }
    uint32 timer = effect_timer;
    game_progress.camera_input_negative = 0;
    game_progress.camera_input_positive = 0;
    game_progress.camera_input_override = 0;
    uint32 result = timer - 1;
    if (timer != 0)
        effect_timer = result;
    return result;
}

uint32 CameraModes::UpdatePlayerInput(ObjectSlot &slot, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80014970, "SLUS_008.06");
    ObjectRenderState &actor = slot.state.render;
    uint32 frame = guest_stack - 0x30;
    uint32 mode = active_mode;
    const ControllerButtons *controls = &game_progress.mapped_controls[0].buttons;
    if (mode == 8)
        return 8;
    if ((mode_flags & 4) == 0 && (actor.flags & 0x100) == 0)
    {
        CameraHandler target = CameraModes::HandlerFor(mode);
        bool changed = false;
        bool permitted = false;
        if (target != 0)
        {
            permitted = CameraModes::Invoke(target, 9, mode, frame) != 0;
        }
        if (permitted)
        {
            if ((controls->held & 0x100) != 0)
            {
                changed = true;
                game_progress.camera_input_negative = 1;
            }
            if ((controls->held & 0x200) != 0)
            {
                changed = true;
                game_progress.camera_input_positive = 1;
            }
        }
        if (changed)
        {
            uint32 timeout = game_progress.camera_input_timeout;
            sint32 minimum = (sint32)game_progress.camera_tuning.minimum_input_timeout;
            game_progress.camera_input_override = 1;
            if ((sint32)timeout < minimum)
                timeout = (uint32)minimum;
            game_progress.camera_input_timeout = timeout;
        }
        uint32 timeout = game_progress.camera_input_timeout;
        if (timeout != 0)
            game_progress.camera_input_timeout = timeout - 1;
    }
    if ((sint32)(sint16)game_progress.game_mode == 1)
    {
        uint32 input = controls->held;
        if ((input & 0x4001) == 0x4001)
        {
            uint32 height = (uint16)actor.pose.pos.xyz.z;
            slot.state.behavior.player.velocity[2] = 0;
            actor.pose.pos.xyz.z = (sint16)(height + 100);
        }
        else if ((input & 0x4002) == 0x4002)
        {
            uint32 height = (uint16)actor.pose.pos.xyz.z;
            slot.state.behavior.player.velocity[2] = 0;
            actor.pose.pos.xyz.z = (sint16)(height - 100);
        }
    }
    bool cycle_held = false;
    if ((actor.flags & 0x100) == 0 && (game_progress.camera_control_flags & 0x800) == 0)
    {
        if ((controls->held & 0x400) != 0)
        {
            uint32 count = game_progress.camera_cycle_hold;
            game_progress.camera_cycle_hold = count + 1;
            cycle_held = true;
        }
        else
        {
            uint32 count = game_progress.camera_cycle_hold;
            if (count != 0 && (sint32)count < 10)
            {
                mode = active_mode;
                CameraHandler target = CameraModes::HandlerFor(mode);
                bool permitted = false;
                if (target != 0)
                {
                    permitted = CameraModes::Invoke(target, 8, mode, frame) != 0;
                }
                if (permitted)
                {
                    count = game_progress.camera_zoom_idx + 1;
                    game_progress.camera_zoom_idx = count;
                    if ((sint32)count >= 3)
                        game_progress.camera_zoom_idx = 0;
                    game_progress.ApplyZoomPreset();
                    mode = active_mode;
                    target = CameraModes::HandlerFor(mode);
                    if (target != 0)
                    {
                        uint32 selection = game_progress.camera_zoom_idx;
                        CameraModes::Invoke(target, 12, selection, frame);
                    }
                }
            }
        }
    }
    if (!cycle_held)
        game_progress.camera_cycle_hold = 0;
    bool recover = true;
    uint32 timer;
    if ((controls->held & 0x10) != 0 && (actor.flags & 0x100) == 0)
    {
        timer = recovery_timer;
        if (timer == 0)
        {
            if (game_progress.camera_tracking.moved == 0)
                recover = false;
            else
                timer = recovery_timer;
        }
    }
    else
        timer = recovery_timer;
    if (recover)
    {
        if ((sint32)timer > 0)
            recovery_timer = timer - 1;
        if (recovery_timer == 0 || (sint32)hold_frames < 10)
        {
            game_progress.camera_gate = (uint16)(1);
            ExitLookMode(frame);
        }
    }
    else if ((sint16)game_progress.camera_gate != 0 && active_mode != 5)
    {
        uint32 count = hold_frames + 1;
        hold_frames = count;
        if (count == 10 && player_lifecycle.CanEnterLookMode(frame) != 0 && (mode_flags & 0x200) == 0)
        {
            Select(6, frame);
            if (active_mode == 6)
            {
                player_lifecycle.EnterLookMode(&slot);
                uint32 flags = game_progress.game_flags;
                game_progress.game_flags = flags | 0x800000;
            }
        }
    }
    sint16 delta_x = (sint16)(actor.pose.pos.xyz.x - actor.prev_pose.pos.xyz.x);
    sint16 delta_y = (sint16)(actor.pose.pos.xyz.y - actor.prev_pose.pos.xyz.y);
    uint32 result = actor.flags & 0x100;
    if (result == 0)
    {
        result = game_progress.camera_control_flags & 0x100;
        if (result == 0)
        {
            if ((controls->held & 0x10) != 0)
            {
                result = player_lifecycle.QueryCameraMovement(&slot, frame);
                if (result != 0)
                {
                    result = (uint32)(sint32)delta_x;
                    if (result == 0)
                        result = (uint32)(sint32)delta_y;
                    if (result == 0)
                    {
                        result = controls->held & 15;
                        if (result == 0)
                        {
                            result = (sint16)game_progress.camera_gate;
                            if (result != 0)
                            {
                                result = game_progress.camera_idle_counter + 1;
                                game_progress.camera_idle_counter = result;
                            }
                            return result;
                        }
                    }
                }
            }
            else
            {
                uint32 count = game_progress.camera_idle_counter;
                result = (sint32)count < 10 ? 1 : 0;
                if (count != 0 && result != 0)
                {
                    result = mode_flags & 1;
                    if (result == 0)
                    {
                        result = game_progress.timed_camera.NeedsTurn(frame);
                        if (result != 0)
                        {
                            Select(19, frame);
                            result = game_progress.ActivateTimedCameraFlags();
                        }
                    }
                }
            }
        }
    }
    game_progress.camera_idle_counter = 0;
    return result;
}

void CameraModes::SetCurrent(uint32 state)
{
    FUNCTION_MARKER(0x80015098, "SLUS_008.06");
    active_mode = state;
}

uint32 GameProgress::SetCameraYaw(uint32 value, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80014298, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 result = CameraModes::Broadcast(0x13, value & 0x0fff, frame);
    this->camera_aim.saved_angles.euler.z = (sint16)(value);
    this->camera_aim.target_angles.euler.z = (sint16)(value);
    this->camera_aim.angles.euler.z = (sint16)(value);
    this->movement_camera_yaw = (uint32)(sint32)(sint16)(value & 0xffff);
    return result;
}

uint32 CameraModes::ScriptSetCameraFlags(const CameraMaskCommand &args)
{
    FUNCTION_MARKER(0x8001580c, "SLUS_008.06");
    uint32 mask = args.mask;
    this->SetFlags(mask);
    return 2;
}

uint32 CameraModes::ScriptClearCameraFlags(const CameraMaskCommand &args)
{
    FUNCTION_MARKER(0x8001583c, "SLUS_008.06");
    uint32 mask = args.mask;
    this->ClearFlags(mask);
    return 2;
}

uint32 GameProgress::ScriptRequestCameraMode(const CameraStateCommand &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800157DC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 state = args.state;
    this->camera_modes.Request(state, frame);
    return 2;
}

uint32 CameraModes::ScriptSetCameraTransition(const CameraDirectionCommand &args)
{
    FUNCTION_MARKER(0x8001586C, "SLUS_008.06");
    uint32 direction = args.direction;
    this->SetTransition(direction);
    return 2;
}

uint32 CameraModes::ScriptShakeCamera(const CameraShakeCommand &args)
{
    FUNCTION_MARKER(0x80016a68, "SLUS_008.06");
    this->Shake(args.frames, args.amplitude);
    return 3;
}

uint32 CameraModes::ApplyPlayerDisplacement(const PlayerDisplacement &delta, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004D784, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 flags = game_progress.camera_control_flags;
    game_progress.camera_control_flags = flags & 0xfffffdff;
    game_progress.UpdateTrackedCameraPosition(1, frame);
    uint32 state = active_mode;
    CameraHandler target = CameraModes::HandlerFor(state);
    if (target == 0)
        return 0;
    uint32 result = CameraModes::Invoke(target, 11, delta.yaw, frame);
    if (result == 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 component = (uint16)game_progress.camera_aim.position.component[axis];
            result = component + delta.translation.axis[axis];
            game_progress.camera_aim.position.component[axis] = (sint16)result;
        }
    }
    return result;
}

uint32 CameraModes::ViewMode() const
{
    FUNCTION_MARKER(0x8004D9C0, "SLUS_008.06");
    return view_mode;
}

uint32 CameraModes::Current() const
{
    FUNCTION_MARKER(0x8004dabc, "SLUS_008.06");
    return active_mode;
}

uint32 CameraModes::InCinematicMode() const
{
    FUNCTION_MARKER(0x8004DACC, "SLUS_008.06");
    return active_mode == 5 ? 1 : 0;
}

uint32 CameraModes::InLookMode() const
{
    FUNCTION_MARKER(0x8004dae4, "SLUS_008.06");
    uint32 state = active_mode;
    return state == 6 ? 1 : 0;
}

uint32 CameraModes::LookModeReady() const
{
    FUNCTION_MARKER(0x8004db2c, "SLUS_008.06");
    if (active_mode == 6)
        return game_progress.look_camera.IsReady();
    return 0;
}

uint32 CameraModes::ExitLookMode(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80051FE4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 mode = active_mode;
    uint32 result = 6;
    if (mode == 6)
    {
        PopLookMode(frame);
        if (game_progress.timed_camera.NeedsTurn(frame) != 0)
            Select(19, frame);
        result = game_progress.game_flags & 0xff7fffff;
        game_progress.game_flags = result;
    }
    hold_frames = 0;
    recovery_timer = 0;
    return result;
}

uint32 CameraModes::DelayLookRecovery(uint32 delay)
{
    FUNCTION_MARKER(0x80052060, "SLUS_008.06");
    uint32 result = (sint32)hold_frames < 10;
    if (result == 0)
        recovery_timer = delay;
    return result;
}

uint32 CameraModes::PopLookMode(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80052088, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 saved = (uint16)transition_mode;
    transition_mode = 8;
    uint32 result = Pop(frame);
    transition_mode = (uint32)(sint32)(sint16)saved;
    return result;
}

uint32 CameraModes::Normalize(uint32 &state)
{
    FUNCTION_MARKER(0x80053f40, "SLUS_008.06");
    uint32 value = state;
    if (value == 0 || value == 0x10)
        value = 0x10;
    else if ((sint32)value < 0 || (value >= 0x10 && value != 0x12))
    {
        state = 0;
        return 0;
    }
    state = value;
    return 1;
}

uint32 CameraModes::Broadcast(uint32 message, const CameraEventPayload &data, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80053f98, "SLUS_008.06");
    uint32 frame = guest_stack - 0x30;
    uint32 index = 0;
    do
    {
        CameraHandler target = CameraModes::HandlerFor(index);
        if (target != 0)
            CameraModes::Invoke(target, message, data, frame);
        ++index;
    } while (index < 0x17);
    return 0;
}

uint32 GameProgress::ScriptSetCameraParameter(const CameraParameterCommand &args, uint32 guest_stack)
{
    FUNCTION_MARKER(0x800158AC, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 index = args.idx;
    uint32 value = args.val;
    this->SetCameraParameter(index, value, frame);
    return 3;
}

void PathCamera::SetReference(uint32 target)
{
    FUNCTION_MARKER(0x8004d860, "SLUS_008.06");
    this->reference = target;
}

uint32 GameProgress::ScriptSetCameraPath(const CameraPathCommand &args)
{
    FUNCTION_MARKER(0x80017d00, "SLUS_008.06");
    uint32 mode = args.mode;
    uint32 object = args.placement;
    if (mode == 0 || mode == 1)
    {
        uint32 target = object != 0 ? level_res.Placement(object).paths : 0;
        if (mode == 0)
            this->path_camera.SetReference(target);
        else
            this->SetSecondaryCameraReference(target);
    }
    return 3;
}

void GameProgress::SetSecondaryCameraReference(uint32 target)
{
    FUNCTION_MARKER(0x8004d870, "SLUS_008.06");
    this->camera_secondary_reference = target;
}

void CameraBlendState::Reset(void)
{
    FUNCTION_MARKER(0x8004DF5C, "SLUS_008.06");
    this->Clear();
}

uint32 CameraBlendState::Initialize(uint32 next_mode)
{
    FUNCTION_MARKER(0x8004DF88, "SLUS_008.06");
    this->Clear();
    prev_mode = game_progress.camera_modes.active_mode;
    mode = next_mode;
    progress = 0x1000;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        prev_rot[axis] = (uint16)game_progress.camera_aim.target_angles.component[axis];
        prev_pos[axis] = (uint16)game_progress.camera_aim.position.component[axis];
    }
    this->active = 1;
    this->duration = 30;
    return 30;
}

uint32 CameraBlendState::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E03C, "SLUS_008.06");
    uint32 frame = guest_stack - 0x70;
    CameraHandler target = CameraModes::HandlerFor(this->mode);
    uint32 completed = 0;
    CameraPose requested;
    if (!CameraModes::Invoke(target, 4, requested, frame))
        abort();
    uint32 coord = requested.position[0];
    uint32 delta_x = coord - (uint16)game_progress.camera_aim.position.xyz.x;
    sint32 x = (sint16)delta_x;
    uint32 squared_x = (uint32)(x * x);
    coord = requested.position[1];
    uint32 delta_y = coord - (uint16)game_progress.camera_aim.position.xyz.y;
    sint32 y = (sint16)delta_y;
    uint32 squared_y = (uint32)(y * y);
    coord = requested.position[2];
    uint32 delta_z = coord - (uint16)game_progress.camera_aim.position.xyz.z;
    sint32 z = (sint16)delta_z;
    uint32 squared_z = (uint32)(z * z);
    uint32 requested_angle = (uint32)(sint16)requested.angles[0];
    uint32 cur_angle = (uint32)game_progress.camera_aim.saved_angles.euler.x;
    uint32 sq_len = squared_x + squared_y + squared_z;
    uint32 difference = AngleDifference(cur_angle, requested_angle);
    if (this->active != 0 && (sint32)sq_len < 64)
    {
        sint32 signed_difference = (sint16)difference;
        uint32 mag = signed_difference < 0 ? 0u - (uint32)signed_difference : (uint32)signed_difference;
        if ((sint32)mag < 8)
            completed = 1;
    }
    CameraPose pose;
    if (completed == 0)
    {
        uint32 result = Blend(requested, pose, completed);
        if (result == 0)
            return result;
    }
    this->active = 0;
    if (completed != 0)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            pose.position[axis] = requested.position[axis];
            pose.angles[axis] = requested.angles[axis];
        }
        this->Finish(frame);
    }
    return game_progress.ApplyCameraPose(pose);
}

uint32 CameraBlendState::Finish(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E1F4, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    uint32 state = this->mode;
    game_progress.camera_modes.SetCurrent(state);
    CameraHandler target = CameraModes::HandlerFor(game_progress.camera_modes.active_mode);
    if (target == 0)
        return 0;
    uint32 payload = game_progress.camera_modes.transition_mode;
    return CameraModes::Invoke(target, 16, payload, frame);
}

uint32 CameraBlendState::ForwardYaw(uint16 yaw, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E260, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 state = this->mode;
    game_progress.camera_modes.SetCurrent(state);
    CameraHandler target = CameraModes::HandlerFor(game_progress.camera_modes.active_mode);
    if (target == 0)
        return 0;
    return CameraModes::Invoke(target, 11, yaw, frame);
}

uint32 CameraBlendState::SetGate(uint32 transition)
{
    FUNCTION_MARKER(0x8004E2D0, "SLUS_008.06");
    this->gate = transition == 0xffffffff;
    return 1;
}

uint32 CameraBlendState::Blend(const CameraPose &target, CameraPose &output, uint32 &completed)
{
    FUNCTION_MARKER(0x8004E2F4, "SLUS_008.06");
    completed = 0;
    if (gate != 0 && game_progress.camera_tracking.moved == 0)
        return 0;
    uint16 difference[3];
    uint16 scaled[3];
    uint16 rot_difference[3];
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 coord = target.position[index];
        uint32 previous = prev_pos[index];
        difference[index] = (uint16)(coord - previous);
    }
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 angle = target.angles[index];
        uint32 previous = prev_rot[index];
        rot_difference[index] = (uint16)(angle - previous);
    }
    uint32 distance = FixedVectorLength(difference[0], difference[1], difference[2]);
    uint32 angle = rot_difference[0] & 0xfff;
    rot_difference[0] = (uint16)angle;
    if (angle >= 0x800)
        rot_difference[0] = (uint16)(angle - 0x1000);
    angle = rot_difference[2] & 0xfff;
    rot_difference[2] = (uint16)angle;
    if (angle >= 0x800)
        rot_difference[2] = (uint16)(angle - 0x1000);
    if (distance == 0 && (sint16)rot_difference[0] == 0 && (sint16)rot_difference[1] == 0 && (sint16)rot_difference[2] == 0)
    {
        completed = 1;
        return 1;
    }
    uint32 step = duration == 0 ? 0xffffffff : (uint32)(4096 / (sint32)duration);
    uint32 signed_rate = (uint32)(sint16)this->rate;
    uint32 blend_progress = (uint32)(sint16)this->progress;
    uint32 previous;
    uint32 coord;
    uint32 change = ChooseCameraAcceleration(blend_progress, signed_rate, step);
    change = (uint32)(sint16)change;
    uint32 mag = (sint32)change < 0 ? 0u - change : change;
    if ((sint32)mag < 9)
    {
        completed = 1;
        return 1;
    }
    blend_progress = this->progress + change;
    uint32 weight = 0x1000u - blend_progress;
    uint32 product = weight * distance;
    this->progress = blend_progress;
    if ((sint32)product < 0)
        product += 0xfff;
    uint32 length = (uint32)((sint32)(product << 4) >> 16);
    ScaleVectorToLength(scaled, length, difference[0], difference[1], difference[2]);
    for (uint32 index = 0; index < 3; ++index)
    {
        coord = scaled[index];
        previous = prev_pos[index];
        output.position[index] = (uint16)(coord + previous);
    }
    uint32 pitch = (uint32)(sint16)rot_difference[0] * weight;
    if ((sint32)pitch < 0)
        pitch += 0xfff;
    uint32 yaw = (uint32)(sint16)rot_difference[2] * weight;
    pitch = (uint32)((sint32)pitch >> 12);

    if ((sint32)yaw < 0)
        yaw += 0xfff;
    yaw = (uint32)((sint32)yaw >> 12);

    previous = prev_rot[0];
    output.angles[0] = (uint16)(pitch + previous);
    coord = 0;
    previous = prev_rot[1];
    output.angles[1] = (uint16)(coord + previous);
    coord = (uint16)yaw;
    previous = prev_rot[2];
    output.angles[2] = (uint16)(coord + previous);
    return 1;
}

uint32 CameraBlendState::HandleEvent(uint32 event, uint32 payload, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8004E5F8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    switch (event)
    {
        case 0:
            this->Initialize(payload);
            return 1;
        case 1:
            this->Update(frame);
            return 1;
        case 2:
        {
            uint32 interrupted_mode = mode;
            this->Finish(frame);
            if (payload == interrupted_mode)
                return 1;
            CameraHandler target = CameraModes::HandlerFor(game_progress.camera_modes.active_mode);
            if (target == 0)
                return 0;
            return CameraModes::Invoke(target, 2, payload, frame);
        }
        case 6:
            this->Reset();
            return 1;
        case 11:
            this->ForwardYaw((uint16)payload, frame);
            return 1;
        case 22:
        {
            this->Finish(frame);
            CameraHandler target = CameraModes::HandlerFor(game_progress.camera_modes.active_mode);
            if (target == 0)
                return 0;
            return CameraModes::Invoke(target, 22, payload, frame);
        }
        case 24:
        {
            CameraHandler target = CameraModes::HandlerFor(this->mode);
            return CameraModes::Invoke(target, 24, payload, frame);
        }
        default:
            return 0;
    }
}
