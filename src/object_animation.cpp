#include <string.h>

#include "psx.h"
#include "object_pool.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "path_cursor.h"
#include "controller_input.h"

uint32 ObjectRenderState::AdvanceAnimationByDistanceOrTime(uint32 selector)
{
    FUNCTION_MARKER(0x80029f0c, "SLUS_008.06");
    uint32 desc = this->resource;
    uint32 anims = level_res.Resource(desc)->anims;
    if (anims == 0)
        this->event_flags = this->event_flags | 0x10;
    else
    {
        sint32 step = 1;
        uint32 mag = (sint32)selector < 0 ? 0 - selector : selector;
        if ((sint32)mag >= 1001)
        {
            selector = (sint32)selector <= 0 ? selector + 1000 : selector - 1000;
            step = -1;
        }
        desc = this->resource;
        uint32 index = this->pose.animation;
        uint32 count = (uint16)level_res.Resource(desc)->AnimationAt(index).frame_count;
        uint32 last = step > 0 ? count - 1 : 0;
        uint32 wrap_boundary = step > 0 ? count : 0xffffffff;
        uint32 wrap_target = step > 0 ? 0 : count - 1;
        if ((sint32)selector > 0)
        {
            uint32 displacement[3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                sint32 current = this->pose.pos.component[axis];
                sint32 previous = this->prev_pose.pos.component[axis];
                displacement[axis] = (uint32)(current - previous);
            }
            uint32 distance = ApproximateDisplacementLength(displacement);
            uint32 accumulator = this->anim_accumulator + distance;
            this->anim_accumulator = (uint16)(accumulator);
            sint32 endpoint = (sint16)last;
            sint32 boundary = (sint16)wrap_boundary;
            while ((sint32)selector < (sint16)accumulator)
            {
                desc = this->resource;
                if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
                    this->PlayAnimationSounds();
                uint32 key = (uint16)this->pose.frame + (uint32)step;
                this->pose.frame = (sint16)key;
                if ((sint16)key == endpoint)
                    this->event_flags = this->event_flags | 0x10;
                else if ((sint16)key == boundary)
                    this->pose.frame = (sint16)wrap_target;
                accumulator = this->anim_accumulator - selector;
                this->anim_accumulator = (uint16)(accumulator);
            }
        }
        else
        {
            uint32 accumulator = this->anim_accumulator - 1;
            this->anim_accumulator = (uint16)(accumulator);
            if ((sint32)(accumulator << 16) > 0)
                this->anim_accumulator = (uint16)(0);
            sint32 remaining = (sint16)this->anim_accumulator;
            if ((sint32)selector >= remaining)
            {
                desc = this->resource;
                if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
                    this->PlayAnimationSounds();
                uint32 key = (uint16)this->pose.frame + (uint32)step;
                this->pose.frame = (sint16)key;
                if ((key << 16) == (last << 16))
                    this->event_flags = this->event_flags | 0x10;
                else if ((sint16)key == (sint16)wrap_boundary)
                    this->pose.frame = (sint16)wrap_target;
                this->anim_accumulator = (uint16)(0);
            }
        }
    }
    return this->event_flags & 0x10;
}

uint32 VectorLengthApprox(uint32 x, uint32 y, uint32 z)
{
    if ((sint32)x < 0)
        x = 0 - x;
    if ((sint32)z < 0)
        z = 0 - z;
    if ((sint32)y < 0)
        y = 0 - y;
    if ((sint32)x > (sint32)y)
    {
        uint32 temporary = x;
        x = y;
        y = temporary;
    }
    if ((sint32)y > (sint32)z)
    {
        uint32 temporary = y;
        y = z;
        z = temporary;
    }
    if ((sint32)x > (sint32)y)
    {
        uint32 temporary = x;
        x = y;
        y = temporary;
    }
    uint32 weighted = z * 30 + y * 12 + x * 9;
    return (sint32)weighted >> 5;
}

uint32 ApproximateDisplacementLength(const uint32 displacement[3])
{
    FUNCTION_MARKER(0x8002fbf8, "SLUS_008.06");
    return VectorLengthApprox(displacement[0], displacement[1], displacement[2]);
}

uint32 StepToward(sint16 &position, uint32 target, uint32 step)
{
    FUNCTION_MARKER(0x80038A4C, "SLUS_008.06");
    uint32 value = (uint16)position;
    sint32 difference = (sint16)(target - value & 0xffff);
    sint32 signed_step = (sint16)(step & 0xffff);
    if (difference < -signed_step)
    {
        position = (sint16)(value - step);
        return 0;
    }
    if (signed_step < difference)
    {
        position = (sint16)(value + step);
        return 0;
    }
    position = (sint16)target;
    return 1;
}

uint32 ObjectRenderState::AdvanceAnimationWithWrapEvent(uint32 rate)
{
    FUNCTION_MARKER(0x8002A1C8, "SLUS_008.06");
    uint32 desc = this->resource;
    uint32 anims = level_res.Resource(desc)->anims;
    uint32 step = 1;
    if (anims == 0)
    {
        uint32 flags = this->event_flags;
        this->event_flags = flags | 0x10;
        return this->event_flags & 0x10;
    }
    uint32 mag = (sint32)rate < 0 ? 0 - rate : rate;
    if ((sint32)mag >= 1001)
    {
        rate += (sint32)rate > 0 ? 0xfffffc18 : 1000;
        step = 0xffffffff;
    }
    desc = this->resource;
    uint32 selector = this->pose.animation;
    sint32 frame_count = level_res.Resource(desc)->AnimationAt(selector).frame_count;
    if ((sint32)rate > 0)
    {
        uint32 displacement[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 current = this->pose.pos.component[axis];
            sint32 previous = this->prev_pose.pos.component[axis];
            displacement[axis] = (uint32)(current - previous);
        }
        uint32 distance = ApproximateDisplacementLength(displacement);
        uint32 accumulated = this->anim_accumulator + distance;
        this->anim_accumulator = (uint16)(accumulated);
        sint32 signed_accumulated = (sint32)(accumulated << 16) >> 16;
        while ((sint32)rate < signed_accumulated)
        {
            uint32 next = (uint16)this->pose.frame + step;
            this->pose.frame = (sint16)next;
            if (((sint32)(next << 16) >> 16) >= frame_count)
            {
                uint32 flags = this->event_flags;
                this->pose.frame = 0;
                this->event_flags = flags | 0x10;
            }
            if (this->pose.frame < 0)
            {
                uint32 flags = this->event_flags;
                this->pose.frame = (sint16)((uint32)frame_count - 1);
                this->event_flags = flags | 0x10;
            }
            accumulated = this->anim_accumulator;
            desc = this->resource;
            this->anim_accumulator = (uint16)(accumulated - rate);
            if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
                this->PlayAnimationSounds();
            signed_accumulated = (sint16)this->anim_accumulator;
        }
    }
    else
    {
        uint32 next = this->anim_accumulator - 1;
        this->anim_accumulator = (uint16)(next);
        if ((sint32)(next << 16) > 0)
            this->anim_accumulator = (uint16)(0);
        if ((sint32)rate >= (sint16)this->anim_accumulator)
        {
            next = (uint16)this->pose.frame + step;
            this->pose.frame = (sint16)next;
            if (((sint32)(next << 16) >> 16) >= frame_count)
            {
                uint32 flags = this->event_flags;
                this->pose.frame = 0;
                this->event_flags = flags | 0x10;
            }
            if (this->pose.frame < 0)
            {
                uint32 flags = this->event_flags;
                this->pose.frame = (sint16)((uint32)frame_count - 1);
                this->event_flags = flags | 0x10;
            }
            desc = this->resource;
            this->anim_accumulator = (uint16)(0);
            if ((level_res.Resource(desc)->event_flags & 0x2000) != 0)
                this->PlayAnimationSounds();
        }
    }
    return this->event_flags & 0x10;
}

uint32 ObjectRenderState::RequestAnimation(uint32 animation, uint32 frame_val)
{
    FUNCTION_MARKER(0x800361dc, "SLUS_008.06");
    SetObjectAnimation(animation, frame_val);
    return 1;
}

uint32 ObjectRenderState::AnimationFrameCount() const
{
    FUNCTION_MARKER(0x800371b8, "SLUS_008.06");
    uint32 resource = this->resource;
    if (resource == 0)
        return 0xffffffff;
    uint32 animation = this->pose.animation;
    sint32 limit = level_res.Resource(resource)->anim_count;
    if ((sint32)animation >= limit)
        return 0xffffffff;
    uint32 table = level_res.Resource(resource)->anims;
    if (table == 0)
        return 0xffffffff;
    return (uint32)level_res.Resource(resource)->AnimationAt(animation).frame_count;
}

uint32 ObjectRenderState::NextAnimationFrame() const
{
    FUNCTION_MARKER(0x80037210, "SLUS_008.06");
    uint32 next = (uint32)this->pose.frame + 1;
    uint32 length = AnimationFrameCount();
    return (sint32)next < (sint32)length ? next : length - 1;
}

uint32 ObjectRenderState::SetAnimationFrame(uint32 requested, uint32 repeat)
{
    FUNCTION_MARKER(0x80037258, "SLUS_008.06");
    uint32 result = requested;
    uint32 length = AnimationFrameCount();
    if (requested == 0xffffffff || length == 0xffffffff)
        return result;
    uint32 current = (uint32)this->pose.frame;
    if (current == requested && requested == length - 1)
    {
        uint32 flags = this->event_flags;
        this->event_flags = flags | 0x10;
    }
    if ((sint32)requested >= (sint32)length)
    {
        uint32 flags = this->event_flags;
        result = length - 1;
        this->event_flags = flags | 0x10;
    }
    if (repeat != 0)
    {
        uint32 flags = this->event_flags;
        if ((flags & 0x10) != 0)
        {
            this->event_flags = flags & 0xffffffef;
            result = 0;
            requested = 0;
        }
    }
    if ((sint32)requested < (sint32)length)
        this->pose.frame = (sint16)result;
    return result;
}

uint32 ObjectRenderState::SetObjectAnimation(uint32 animation, uint32 frame_val)
{
    FUNCTION_MARKER(0x80037348, "SLUS_008.06");
    uint32 resource = this->resource;
    sint32 limit = level_res.Resource(resource)->anim_count;
    if ((sint32)animation >= limit)
        return 0xffffffff;
    uint32 result = animation & 0xffff;
    this->pose.animation = (uint16)animation;
    uint32 flags = this->event_flags;
    this->event_flags = flags & 0xffffffef;
    SetAnimationFrame(frame_val, 0);
    return result;
}

uint32 ObjectRenderState::AdvanceAnimationFrame(ObjectRenderState *actor, uint32 repeat)
{
    FUNCTION_MARKER(0x800373ac, "SLUS_008.06");
    if (!actor)
        return 0xffffffff;
    uint32 next = actor->NextAnimationFrame();
    actor->SetAnimationFrame(next, repeat);
    uint32 resource = actor->resource;
    uint32 flags = level_res.Resource(resource)->event_flags;
    if ((flags & 0x2000) != 0)
        actor->PlayAnimationSounds();
    return next;
}

uint32 BuildSegmentRotationX(uint32 angle, MATRIX &matrix)
{
    FUNCTION_MARKER(0x8005B8D4, "SLUS_008.06");
    AnglePair pair = FixedCosineAndSine(angle);
    matrix.m[0][0] = 0x1000;
    matrix.m[0][1] = 0;
    matrix.m[0][2] = 0;
    matrix.m[1][0] = 0;
    matrix.m[1][1] = (sint16)pair.cosine;
    matrix.m[1][2] = (sint16)(0 - pair.sine);
    matrix.m[2][0] = 0;
    matrix.m[2][1] = (sint16)pair.sine;
    matrix.m[2][2] = (sint16)pair.cosine;
    SetMatrixScaleFlag(matrix, 0);
    return pair.cosine;
}
