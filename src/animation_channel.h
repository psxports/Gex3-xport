#ifndef ANIMATION_CHANNEL_H
#define ANIMATION_CHANNEL_H

#include "xport.h"

class AnimationBitReader
{
public:
    const uint32 *cursor;
    const uint32 *end;
    uint32 word;
    uint32 remaining;
    uint32 Initialize(const uint32 *data, uint32 words, uint32 bit_offset);
    uint32 Read();
};

struct AnimationChannels;
struct AnimationClip;

struct AnimationSamples
{
    const uint16 *words;
    uint32 length;
    uint32 position;
    uint32 address;

    void Begin(uint32 samples);
    uint16 Read(uint32 offset) const;
};

struct AnimationChannelReader
{
    AnimationSamples samples;
    uint16 start_frame;
    uint16 end_frame;
    const AnimationClip *clip;
    AnimationChannels *block;
    uint32 index;
    uint32 Read();
    uint32 ReadSamples();
    uint32 ReadConstant();
    uint32 ReadDelta();
    uint32 ReadSegments();
};

struct AnimationChannel
{
    uint16 step_or_phase;
    uint16 accumulator;
    uint32 (AnimationChannelReader::*read)();
};

struct AnimationMasks
{
    AnimationMasks *next;
    uint16 values[8];
};

struct AnimationChannels
{
    AnimationChannels *next;
    AnimationChannel values[8];
};

struct AnimationChannelDecoder
{
    AnimationSamples samples;
    const AnimationClip *clip;
    uint32 DecodeSamples(AnimationChannel &destination);
    uint32 DecodeConstant(AnimationChannel &destination);
    uint32 DecodeDelta(AnimationChannel &destination);
    uint32 DecodeSegments(AnimationChannel &destination);
    uint32 Decode(AnimationChannel &destination);
};

struct AnimationBlockPool
{
    uint16 free_indices[128];
    uint32 used;
    uint32 capacity;
    uint32 idx_base;

    uint32 Initialize(uint32 count, uint32 block_bytes);
    uint32 Reset();
    uint32 Acquire();
    uint32 Release(uint32 index);
};

class AnimationPools
{
    friend struct ObjectAnimation;
    friend struct ObjectSlot;

    AnimationBlockPool channel_pool;
    AnimationBlockPool mask_pool;
    AnimationChannels channel_blocks[128];
    AnimationMasks mask_blocks[96];

public:
    uint32 Initialize();

private:
    uint32 ReleaseMasks(AnimationMasks *head, uint32 result);

public:
private:
    uint32 ReleaseChannels(AnimationChannels *head, uint32 result);

public:
};

extern AnimationPools anim_pools;

#endif
