#ifndef GAME_FUNCTIONS_H
#define GAME_FUNCTIONS_H

struct ScriptFields;
struct ObjectSlot;

#include "xport.h"
#include "game_random.h"
#include "archive_directory.h"
#include "game_progress.h"
#include "collectibles.h"

#include "debug_menu.h"
#include "text_state.h"
#include "intro_sequence.h"
#include "cinematic_state.h"
#include "path_cursor.h"
#include "rotation_axes.h"
#include "collision_state.h"
#include "level_selection.h"
#include "level_resources.h"
#include "save_record.h"
#include "save_session.h"
#include "animation_channel.h"
#include "audio_state.h"

struct MonsterPerception;
struct MonsterBearing;
struct MonsterState;

struct MonsterMotionSample
{
    uint16 translation[3];
    uint16 rotation[3];

    uint32 DebugRotateQuarterTurn();
    void DebugScaleTranslation(const sint16 *scale);
    void RotateQuarterTurn();
    void ScaleTranslation(const sint16 *scale);

    void Clear()
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            translation[axis] = 0;
            rotation[axis] = 0;
        }
    }
};

void EmptyMainState();
uint32 IgnoreMainEvent(void);
/* SLUS_008.06:8008ADB0 uses CdPosToInt with a mapped CdlLOC */
/* SLUS_008.06:8008AC28 uses native CdGetSector with a bounded output span */
uint32 ReadGameRootCounter(uint32 counter);
void VBlankCallback(void);
void DrawCompleteCallback(void);
uint32 EnterGameCriticalSection(void);
void ExitGameCriticalSection(void);
uint32 SetGameRootCounter(uint32 counter, uint32 target, uint32 mode);
uint32 StartGameRootCounter(uint32 counter);
struct BurroState;
struct CamelState;
struct BarrelProfile;
struct GatgunState;
struct GatgunProfile;
struct GatorState;
struct KangaState;
struct SnowboardState;
struct TankState;
void PrintDiagnostic(const char *text, const char *value = 0);
void PrintDiagnostic(const char *text, TextFormatOperands &operands);
uint32 SetIdentityRotation(MATRIX &matrix);
void ResetUnscaledRotation(MATRIX &matrix);
void SetMatrixScaleFlag(MATRIX &matrix, uint16 flag);
uint16 MatrixScaleFlag(const MATRIX &matrix);
void LoadRotationRows(const sint16 (&rows)[3][3]);
uint32 FixedCosine(uint32 angle);
uint32 FixedSine(uint32 angle);
void BuildRotationMatrix(uint16 x, uint16 y, uint16 z, MATRIX &matrix);

// preserve both original return words
struct AnglePair
{
    uint32 cosine;
    uint32 sine;
};

AnglePair FixedCosineAndSine(uint32 angle);
uint32 ApplyVoiceEnvelope(uint32 voice, uint32 attack, uint32 decay, uint32 sustain, uint32 release, uint32 level, uint32 attack_mode, uint32 sustain_mode, uint32 release_mode);
uint32 StopGameRootCounter(uint32 counter);
/* SLUS_008.06:8008BEA8 uses SpuWrite with the original clamp and mapped source span */
uint32 SetGameReverbMode(uint32 mode);
void SetGameReverbDepth(uint32 left, uint32 right);

/* Guest SP is metadata, not a third original event argument */

void IgnoreOverlayCallback3(void);
void IgnoreOverlayCallback4(void);
void IgnoreOverlayCallback6(void);
void IgnoreOverlayCallback5(void);
void IgnoreOverlayCallback2(void);
void IgnoreOverlayCallback1(void);
void IgnoreOverlayCallback7(void);
void IgnoreOverlayCallback8(void);

struct BoxIntersectionResults;

MATRIX *ScaleRotationColumns(MATRIX &matrix, const uint32 *scale);
VECTOR RotatePackedVector(const sint16 (&rows)[3][3], uint32 xy, uint32 z_pad);

uint32 LowercaseSignedByte(uint32 character);
sint32 LoadImageNativeRect(PSX_RECT *rectangle, const LoadedArchiveFile &image, uint32 offset);
void SetGteDepthScale(uint32 zsf3, uint32 zsf4);
struct LevelEventState;
struct SoundEffectState;

uint32 RotateVectorYZ(uint16 *vector, uint32 angle);
uint32 RotateVectorXY(uint16 *vector, uint32 angle);
uint32 ComputeDirectionAndDistance(uint16 output[3], const uint16 origin[3], const uint16 target[3]);
uint32 ComputeDirectionAngles(uint16 output[3], sint32 x, sint32 y, sint32 z);
uint32 FixedVectorLength(sint16 x, sint16 y, sint16 z);
uint32 FixedSquareRoot(uint32 value, uint32 scale);
uint32 ScaleVectorToLength(uint16 output[3], uint32 length, sint16 x, sint16 y, sint16 z);
uint32 ChooseCameraAcceleration(uint32 target, uint32 current, uint32 limit);
uint32 NormalizeVectorFixed(uint16 *vector);
uint32 FixedSquareRoot12(uint32 value);
uint32 AngleDifference(uint32 start_angle, uint32 end_angle);
uint32 AngleFromXY(uint32 y, uint32 x);

struct EffectInitializeArguments
{
    const ModelFace *face;
    const ModelVertex *vertices;
    const uint16 *position;
    const uint16 *velocity;
    const uint16 *acceleration;
    uint32 lifetime;
};

typedef uint32 (*NativeEffectInitializer)(EffectState &effect, EffectUpdateHandler callback, EffectTransform *storage, const EffectInitializeArguments &arguments);

struct FaceSpawnArguments
{
    FaceInitializer initializer;
    EffectUpdateHandler callback;
    uint32 flags;
};

struct FaceInitializeArguments
{
    const ModelFace *face;
    const ModelVertex *vertices;
    const sint16 *origin;
    const sint16 *velocity;
    const sint16 *acceleration;
    uint32 lifetime;
};

struct EffectSpawnArguments
{
    const uint16 *acceleration;
    NativeEffectInitializer initializer;
    EffectUpdateHandler callback;
    EffectTransform *storage;
    uint32 lifetime;
};

enum PropertyTag
{
    PropertyEndFirst = 0x5f646e65,
    PropertyEndSecond = 0x5f5f5f5f,
    PropertyValuePrefix = 0x5f6c6176,
    PropertyCommandPrefix = 0x5f646d63,
    PropertyPointerPrefix = 0x5f727470,
    PropertyValuesPrefix = 0x5f736c76,
};

uint32 ApproximateDisplacementLength(const uint32 displacement[3]);
extern const sint16 n_vectors[244][4];
const sint16 *ModelNormal(uint32 index);
void LoadModelNormal(uint32 slot, uint32 index);
uint32 VectorLengthApprox(uint32 x, uint32 y, uint32 z);

uint32 MatrixToEulerAngles(const MATRIX &matrix, sint16 (&output)[4], uint32 order);

uint32 Atan2(uint32 y, uint32 x);
uint32 RotateMatrixRowsY(uint32 angle, MATRIX &matrix);
uint32 RotateMatrixRowsX(uint32 angle, MATRIX &matrix);
uint32 RotateMatrixRowsZ(uint32 angle, MATRIX &matrix);

uint32 AngleFromCosine(uint32 cosine);

uint32 ScriptSkipOneWordOpcode59(void);
uint32 ComputeSlopeMovement(const sint16 *direction, sint16 *output, uint32 scale);
void RotateMatrixAboutAxis(const sint16 axis[3], MATRIX &matrix, uint32 angle);
uint32 TurningDistanceSquared(uint32 value, uint32 angle);
uint32 StepTowardAngle(sint16 &angle, uint32 target, uint32 step);

struct LaunchVelocity
{
    uint32 Calculate(const sint16 (&source)[3], const sint16 (&target)[3], uint32 speed, uint32 gravity, uint32 minimum, uint32 maximum);

    uint16 horizontal;
    uint16 vertical;
};

sint32 *InvertTransform(MATRIX &output, const MATRIX &matrix);
uint32 BuildSurfaceViewMatrix(MATRIX &matrix, const sint16 *direction, const sint16 *position);
void BuildDirectionMatrix(MATRIX &matrix, const sint16 *direction);
void ComposeModelView(const MATRIX &scene, const MATRIX &seg, MATRIX &result);
void CopySegmentMatrix(MATRIX &destination, const MATRIX &source);
uint32 ApproximatePlanarLength(uint32 dx, uint32 dy);
uint32 BuildSegmentRotationX(uint32 angle, MATRIX &matrix);

void BeforeFrameUpdate(void);

void AfterIntroUpdate(void);
void AfterFramePresentation(void);
uint32 ScriptStopOpcode60(void);
uint32 ScriptSkipTwoWordsOpcode5(void);
uint32 ScriptSkipTwoWordsOpcode6(void);
uint32 ScriptSkipTwoWordsOpcode11(void);
uint32 ScriptSkipTwoWordsOpcode21(void);
uint32 ScriptSkipTwoWordsOpcode22(void);
uint32 ScriptSkipTwoWordsOpcode127(void);
uint32 ScriptSkipFiveWordsOpcode107(void);
void AfterFrameOverlay(void);
void BeforeFrameLighting(void);
void AfterFrameLighting(void);

uint32 ScriptSkipTwoWordsOpcode73(void);

uint32 ScriptSkipTwoWordsOpcode74(void);

uint32 ScriptSkipTwoWordsOpcode75(void);

uint32 ScriptSkipTwoWordsOpcode81(void);

uint32 ScriptSkipTwoWordsOpcode82(void);

uint32 ScriptSkipOneWordOpcode102(void);

void StopPadCommunication(void);

uint32 RotateVectorXZ(uint16 *vector, uint32 angle);

uint32 RoundedPlanarLength(uint32 dx, uint32 dy);

uint32 ApproximatePointDistance(const sint16 left[3], const sint16 right[3]);

uint32 ApproximatePlanarDistance(const sint16 left[3], const sint16 right[3]);

void IgnoreDirectScriptValue(void);

void IgnoreSelectedScriptValue(void);

char *FormatTvLevelName(const uint8 *prefix, const uint8 *root, uint32 suffix);
uint32 AngleBetweenDirections(const sint16 *dir0, const sint16 *dir1);
uint8 *SplitLevelName(uint8 *root, uint8 *name, const uint8 *text);
uint32 EstimateVectorLength(const uint16 vector[3]);
uint32 FixedPlanarLength(const uint16 vector[2]);
uint32 StepToward(sint16 &position, uint32 target, uint32 step);
uint32 ApproachPathPoint(sint16 *position, const sint16 *target, uint32 threshold);
uint32 DampVelocityComponent(sint32 value, sint32 factor);

uint32 ApproachCoordinate(sint16 &value, uint32 target, uint32 step);

uint32 ComputeCameraProjection(uint16 *projected, uint16 &length, const uint16 *origin, const uint16 *target);

uint32 EulerAnglesToMatrix(const sint16 (&angles)[4], MATRIX &output);

struct LevelCommandParameters
{
    const sint16 *values;
    uint32 available;

    sint16 operator[](uint32 index) const;
    uint32 ScriptAddress() const;
    void CopyVector(sint16 (&output)[3]) const;
};

struct LevelCommandCursor
{
    LevelCommandParameters parameters;
    uint32 next_address;
    uint32 payload;
    uint16 kind;
    uint16 size;

    explicit LevelCommandCursor(uint32 address) : next_address(address)
    {
    }

    uint32 Find(uint16 wanted, uint16 stop);
    uint32 Next();
};

// Complete level modules and separately reviewed native helpers
uint32 ApproachBirdHeight(uint32 speed, uint32 target, ObjectSlot &slot);

struct BirdAnimation
{
    static BirdAnimation Lookup(uint32 variant, uint32 mode, uint32 phase);

    sint16 animation;
    sint16 first_frame;
    sint16 limit;
    sint16 reserved;
};

void BlinkCollectedObject(ObjectSlot *event_slot, sint32 duration, sint32 counter);
uint32 GatgunMoveToward(sint16 (&output)[3], const sint16 (&pos0)[3], const sint16 (&pos1)[3], uint32 step);
uint32 GatgunTurnToward(sint16 (&output)[3], const sint16 (&angle0)[3], const sint16 (&angle1)[3], uint32 step);

struct GuyAnimation
{
    static GuyAnimation Lookup(uint32 variant, uint32 mode, uint32 phase);

    sint16 animation;
    sint16 first_frame;
    sint16 limit;
    uint16 flags;
};

void MonsterProjectSeparation(sint16 *output, const sint16 *vector, const sint16 *normal);
void MstrdbgExtraAnimationDiagnostic(uint32 name);
void MstrdbgProjectSeparation(sint16 *output, const sint16 *vector, const sint16 *normal);
// Native module and event routing services
sint32 NativeMainEvent(void);
sint32 NativeClockEvent(void);

sint32 NativeAudioEvent(void);

#endif
