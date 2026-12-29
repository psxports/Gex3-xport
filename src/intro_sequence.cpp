#include "intro_sequence.h"
#include "object_pool.h"
#include "game_functions.h"
#include "psx.h"

IntroSequence intro_sequence;

void IntroSequence::Initialize()
{
    initialized_count = 0;
    sequence_pos = 0;
    sequence_phase = 0;
    prompt_frames = 0;
    shutdown_ticks = 0;
}

void IntroSequence::Reset(void)
{
    FUNCTION_MARKER(0x800657c0, "SLUS_008.06");
    initialized_count = 0;
    sequence_pos = 0;
    sequence_phase = 0;
    prompt_frames = 0;
}

void IntroSequence::Update(uint32 guest_stack)
{
    FUNCTION_MARKER(0x800657d8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (game_progress.cur_level != 0x1b)
    {
        initialized_count = 0;
        sequence_pos = 0;
        return;
    }
    uint32 timer = shutdown_ticks;
    if ((sint32)timer > 0)
    {
        --timer;
        shutdown_ticks = timer;
        if (timer == 0)
            cinematic_sequences.SkipCinematic();
        return;
    }
    uint32 position = cinematic_sequences.QueryCinematicTime(frame, 0);
    sequence_pos = position;
    if ((sint32)position < 0)
        sequence_pos = 0;
    if (title_logo == 0)
        return;
    if (initialized_count == 0)
    {
        save_menu_layout.StartTitle();
        uint32 initialized = initialized_count;
        sequence_phase = 0;
        initialized_count = initialized + 1;
    }
    ObjectSlot *logo = title_logo;
    if (ObjectSlot::Checked(logo).state.behavior.logo.finished == 0)
        return;
    uint32 flags = ObjectSlot::Checked(logo).state.render.render_flags;
    if ((flags & 0x400) != 0)
    {
        if ((game_progress.raw_controls[0].held & 0x4000) != 0)
        {
            ObjectSlot::Checked(logo).state.render.render_flags = flags & 0xfffffbff;
            sequence_phase = 2;
            audio_state.PlayDefaultEffect(0x827, 0);
        }
        else
        {
            Prompt(frame);
            sequence_phase = 1;
        }
        logo = title_logo;
        if ((ObjectSlot::Checked(logo).state.render.render_flags & 0x400) != 0)
            return;
    }
    if (game_progress.ControllerMissingForSixteenTicks() == 0)
    {
        save_menu_layout.DrawPage(2, frame);
    }
    sequence_phase = 2;
}

uint32 IntroSequence::Prompt(uint32 guest_stack)
{
    FUNCTION_MARKER(0x80065948, "SLUS_008.06");
    uint32 frame = guest_stack - 0x18;
    if (game_progress.ControllerMissingForSixteenTicks() == 0)
    {
        game_text_state.QueueLargeDepth(0x1cc);
        game_text_state.QueueCenteredLargeText(GameTextCatalog::Lookup(0x42), 0xe1, 0, 0, 0);
    }
    uint32 count = prompt_frames + 1;
    prompt_frames = count;
    if (count == 0x294)
    {
        shutdown_ticks = 2;
        return level_selection.StartNextReplay(frame);
    }
    return 2;
}

uint32 IntroActor::HandleEvent(ObjectSlot *event_slot, GameProgress *, uint32 message, const StateEventPayload &, uint32)
{
    FUNCTION_MARKER(0x00000000, "G3L_42");
    if (message != 1 && message != 2)
        return 0;
    ObjectSlot &slot = ObjectSlot::Checked(event_slot);
    ObjectRenderState &actor = slot.state.render;
    IntroActor &state = slot.state.behavior.intro;
    if (message == 1)
    {
        state.Initialize(actor);
        return 1;
    }
    if (intro_sequence.Phase() == 2 && state.mode != 1)
    {
        uint32 flags = actor.flags;
        actor.flags = flags & 0xfffffbff;
        slot.RequestRemoval();
        return 1;
    }
    if (state.mode == 0)
        state.UpdateEntrance(actor);
    else if (state.mode == 1)
        state.UpdateCharacter(slot);
    else if (state.mode == 2)
        state.UpdateTriggeredAnimation(actor);
    uint32 resource = actor.resource;
    uint32 animation = actor.pose.animation;
    sint32 count = level_res.Resource(resource)->anim_count;
    if ((sint32)animation >= count)
        actor.pose.animation = 0;
    return 1;
}

void IntroActor::Initialize(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x00000118, "G3L_42");
    uint32 resource = actor.resource;
    Load(level_res.Resource(resource)->custom_data, actor.custom_data);
    uint32 flags = actor.flags;
    actor.pose.animation = 0;
    actor.pose.frame = 0;
    anim_step = 0;
    actor.flags = flags | 0x400;
    if (mode == 0)
        actor.pose.frame = 0x40;
    if (mode == 2)
        actor.flags |= 0x800;
}

void IntroActor::UpdateEntrance(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x000001e8, "G3L_42");
    uint32 resource = actor.resource;
    uint32 animation = actor.pose.animation;
    sint32 count = level_res.Resource(resource)->LevelAnimationFrames((sint32)animation);
    if ((sint32)counter >= 0xfb)
    {
        uint32 flags = actor.flags;
        actor.flags = flags & 0xfffffbff;
    }
    else
    {
        uint32 clock = intro_sequence.Position();
        if (clock - 0x349 < 0x4a)
        {
            LevelPlacement *intro = actor.placement;
            uint32 delta = clock - 0x348;
            uint32 origin = LevelPlacement::Checked(intro).position[2];
            actor.pose.pos.xyz.z = (sint16)(origin + (delta << 2) + delta);
        }
        clock = intro_sequence.Position();
        if (clock == 1000 && actor.pose.animation != 2)
            actor.pose.animation = 2;
        else if (actor.pose.frame < count - 1)
            actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        else
        {
            animation = actor.pose.animation;
            actor.pose.frame = 0;
            if (animation < 2 && (sint32)counter >= 0x3d)
                actor.pose.animation = (uint16)(animation + 1);
        }
    }
    ++counter;
}

void IntroActor::UpdateCharacter(ObjectSlot &slot)
{
    FUNCTION_MARKER(0x00000304, "G3L_42");
    ObjectRenderState &actor = slot.state.render;
    uint32 resource = actor.resource;
    uint32 animation = actor.pose.animation;
    uint32 clock = intro_sequence.Position();
    sint32 count = level_res.Resource(resource)->LevelAnimationFrames((sint32)animation);
    ++counter;
    uint32 flags = actor.flags;
    actor.flags = clock - 0xfb < 0x3b ? flags | 0x800 : flags & 0xfffff7ff;
    if ((sint32)intro_sequence.Position() < 5 && anim_step == 0 && actor.pose.animation == 0)
    {
        actor.pose.animation = 3;
        anim_step = 1;
        actor.pose.frame = 0;
        return;
    }
    if (actor.pose.frame < count - 1)
    {
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
        return;
    }
    uint32 index = anim_step;
    actor.pose.frame = 0;
    if (index >= 5)
        return;
    switch (index)
    {
        case 0:
            animation = actor.pose.animation;
            if (animation == 1)
            {
                actor.pose.animation = 3;
                anim_step = 1;
                return;
            }
            if ((sint32)intro_sequence.Position() >= 0x551 && animation == 0)
                actor.pose.animation = 1;
            return;
        case 1:
        {
            clock = intro_sequence.Position();
            if (clock - 0xfb < 0x27)
            {
                sint32 random = (sint32)game_random.Next();
                if (random % 64 < 16)
                {
                    anim_step = 3;
                    actor.pose.animation = 8;
                }
                return;
            }
            if ((sint32)clock < 0x1ae)
            {
                actor.pose.animation = 0;
                return;
            }
            sint32 random = (sint32)game_random.Next();
            sint32 sel = random % 128;
            if (sel < 48)
            {
                anim_step = 2;
                actor.pose.animation = 2;
            }
            else if (sel < 64)
            {
                anim_step = 2;
                actor.pose.animation = 7;
            }
            else if (sel < 110)
            {
                anim_step = 2;
                actor.pose.animation = 3;
            }
            else
            {
                anim_step = 4;
                actor.pose.animation = 4;
            }
            return;
        }
        case 2:
            actor.pose.animation = 0;
            anim_step = 1;
            return;
        case 3:
            animation = actor.pose.animation;
            if (animation == 9)
            {
                if (intro_sequence.Position() == 250)
                {
                    actor.pose.animation = 0;
                    anim_step = 1;
                }
                else
                    actor.pose.frame = (sint16)((uint32)(count - 1));
                return;
            }
            if (intro_sequence.Position() - 0x28 < 0x19b)
                return;
            if ((sint32)game_random.Next() % 64 < 24)
                actor.pose.animation = 9;
            return;
        case 4:
            animation = actor.pose.animation;
            if (animation == 6)
            {
                if (intro_sequence.Position() - 0xc9 < 0x45)
                {
                    actor.pose.animation = 0;
                    anim_step = 1;
                }
                return;
            }
            if (intro_sequence.Position() - 0x119 < 0x22)
            {
                actor.pose.animation = 6;
                return;
            }
            if (animation == 4)
            {
                actor.pose.animation = 5;
                return;
            }
            if (animation != 5)
                return;
            if ((sint32)game_random.Next() % 64 < 16)
            {
                actor.pose.animation = 0;
                anim_step = 1;
            }
            else
                actor.pose.animation = 4;
            return;
        default:
            return;
    }
}

void IntroActor::UpdateTriggeredAnimation(ObjectRenderState &actor)
{
    FUNCTION_MARKER(0x0000067c, "G3L_42");
    uint32 resource = actor.resource;
    uint32 animation = actor.pose.animation;
    uint32 flags = actor.flags;
    sint32 count = level_res.Resource(resource)->LevelAnimationFrames((sint32)animation);
    if ((flags & 0x800) != 0)
    {
        uint32 clock = intro_sequence.Position();
        if (clock == trigger)
        {
            actor.flags = flags & 0xfffff7ff;
            actor.pose.animation = 0;
            actor.pose.frame = 0;
        }
    }
    else if (actor.pose.frame + 1 < count)
        actor.AdvanceAnimationByDistanceOrTime(0xffffffff);
    else
        actor.flags = flags | 0x800;
    ++counter;
}
