#ifndef G3_ANIMATION_CHANNEL_H
#define G3_ANIMATION_CHANNEL_H

#include "xport.h"

class AnimationBitReader
{
public:
    uint32 cursor;
    uint32 word;
    uint32 remaining;
    uint32 Initialize(uint32 data, uint32 bit_offset);
    uint32 Read();
};

struct AnimationChannels;

struct AnimationChannelReader
{
    uint32 cursor;
    uint16 start_frame;
    uint16 end_frame;
    uint32 descriptor;
    AnimationChannels *block;
    uint32 index;
    uint32 ReadSamples();
    uint32 ReadConstant();
    uint32 ReadDelta();
    uint32 ReadSegments();
    uint32 Read();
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
    uint32 cursor;
    uint32 descriptor;
    uint32 DecodeSamples(AnimationChannel &destination);
    uint32 DecodeConstant(AnimationChannel &destination);
    uint32 DecodeDelta(AnimationChannel &destination);
    uint32 DecodeSegments(AnimationChannel &destination);
    uint32 Decode(AnimationChannel &destination);
};

uint32 InitializeAnimationPools(void);
void ResetObjectAnimation(uint32 object);
uint32 AllocateObjectAnimation(uint32 object);
uint32 ReleaseObjectAnimation(uint32 object, uint32 incoming_v0);
void BuildAnimatedSegmentMatrices(uint32 object, uint32 descriptor, uint32 matrices, uint32 model);

#endif
