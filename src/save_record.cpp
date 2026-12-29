#include "save_record.h"
#include "game_functions.h"
#include "psx.h"

static uint32 SaveChecksum(const uint8 *buffer, uint32 bytes)
{
    uint32 sum = 0;
    if ((sint32)bytes > 0)
    {
        uint32 index = 0;
        do
        {
            uint32 value = buffer[index];
            ++index;
            sum += value;
        } while ((sint32)index < (sint32)bytes);
    }
    return (sum & 0xffff ^ 0x8000) - 0x8000;
}

uint32 SaveRecord::Checksum() const
{
    return SaveChecksum((const uint8 *)&payload, (uint32)sizeof(payload));
}

bool SaveRecord::Valid() const
{
    return payload.magic == 0xabacabcd && (Checksum() & 0xffff) == checksum;
}

uint32 SavePayload::ApplyOptions(uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8006b2fc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_progress.sound.effect_volume = this->effect_volume;
    audio_state.SetSoundVolumeOption(this->effect_volume);
    game_progress.sound.music_volume = this->music_volume;
    audio_state.SetSequenceVolumeOption(this->music_volume);
    game_progress.sound.voice_volume = this->voice_volume;
    audio_state.SetVoiceVolumeOption(this->voice_volume);
    if (this->vibration_enabled != 0)
        pad_vibration.EnableVibration();
    else
        pad_vibration.DisableVibration();
    uint32 enabled = this->camera_tracking_enabled;
    return game_progress.SetCameraTrackingPreference(enabled, frame);
}

uint32 SavePayload::Restore(uint32 mode, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8006b3a0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    if (this->magic != 0xabacabcd)
        return 0;
    this->ApplyOptions(frame);
    if (mode != 0)
        return 1;
    save_session.SetElapsed(this->elapsed);
    save_session.SetSelected(this->sel);
    game_progress.seen_sequences = this->seen_sequences;
    uint32 saved_lives = this->lives;
    game_progress.lives = saved_lives;
    if ((sint32)saved_lives < 5)
        game_progress.lives = 5;
    game_progress.health_cur = (uint16)(this->health_cur);
    game_progress.health_maximum = (uint16)(this->health_maximum);
    game_progress.paw_coins = this->paw_coins;
    game_progress.bonus_coins = this->bonus_coins;
    game_progress.remote_count = this->remote_count;
    game_progress.fifty_reward_claimed = this->fifty_reward_claimed;
    game_progress.level_completion_flags = this->level_completion_flags;
    uint32 packed_flags0 = this->named_flags[0];
    uint32 packed_flags1 = this->named_flags[1];
    uint32 packed_flags2 = this->named_flags[2];
    uint32 packed_flags3 = this->named_flags[3];
    game_progress.named_flags[0] = packed_flags0;
    game_progress.named_flags[1] = packed_flags1;
    game_progress.named_flags[2] = packed_flags2;
    game_progress.named_flags[3] = packed_flags3;
    for (uint32 region = 0; region < 2; ++region)
    {
        const uint32 *source = region == 0 ? this->paw_coin_masks : this->bonus_coin_masks;
        for (uint32 offset = 0; offset < 0x30; offset += 0x10)
        {
            packed_flags0 = source[offset / 4];
            packed_flags1 = source[offset / 4 + 1];
            packed_flags2 = source[offset / 4 + 2];
            packed_flags3 = source[offset / 4 + 3];
            game_progress.WriteLevelItemWord(region, offset / 4, packed_flags0);
            game_progress.WriteLevelItemWord(region, offset / 4 + 1, packed_flags1);
            game_progress.WriteLevelItemWord(region, offset / 4 + 2, packed_flags2);
            game_progress.WriteLevelItemWord(region, offset / 4 + 3, packed_flags3);
        }
        packed_flags0 = source[12];
        packed_flags1 = source[13];
        game_progress.WriteLevelItemWord(region, 12, packed_flags0);
        game_progress.WriteLevelItemWord(region, 13, packed_flags1);
    }
    packed_flags0 = this->level_marks[0];
    packed_flags1 = this->level_marks[1];
    packed_flags2 = this->level_marks[2];
    packed_flags3 = this->level_marks[3];
    game_progress.WriteLevelMarkWord(0, packed_flags0);
    game_progress.WriteLevelMarkWord(1, packed_flags1);
    game_progress.WriteLevelMarkWord(2, packed_flags2);
    game_progress.WriteLevelMarkWord(3, packed_flags3);
    packed_flags0 = this->level_marks[4];
    packed_flags1 = this->level_marks[5];
    packed_flags2 = this->level_marks[6];
    game_progress.WriteLevelMarkWord(4, packed_flags0);
    game_progress.WriteLevelMarkWord(5, packed_flags1);
    game_progress.WriteLevelMarkWord(6, packed_flags2);
    return 1;
}

uint32 SavePayload::Capture()
{
    FUNCTION_MARKER(0x8006b58c, "SLUS_008.06");
    uint32 elapsed = save_session.Elapsed();
    this->elapsed = elapsed;
    uint32 sel = save_session.Selected();
    this->sel = sel;
    this->level = game_progress.cur_level;
    this->seen_sequences = game_progress.seen_sequences;
    this->lives = game_progress.lives;
    this->health_cur = game_progress.health_cur;
    this->health_maximum = game_progress.health_maximum;
    this->paw_coins = game_progress.paw_coins;
    this->bonus_coins = game_progress.bonus_coins;
    this->remote_count = game_progress.remote_count;
    this->fifty_reward_claimed = game_progress.fifty_reward_claimed;
    this->level_completion_flags = game_progress.level_completion_flags;
    this->music_volume = game_progress.sound.music_volume;
    this->effect_volume = game_progress.sound.effect_volume;
    this->voice_volume = game_progress.sound.voice_volume;
    uint32 value = pad_vibration.VibrationEnabled();
    this->vibration_enabled = value;
    value = game_progress.CameraTrackingEnabled();
    this->camera_tracking_enabled = value;
    uint32 packed_flags0 = game_progress.named_flags[0];
    uint32 packed_flags1 = game_progress.named_flags[1];
    uint32 packed_flags2 = game_progress.named_flags[2];
    uint32 packed_flags3 = game_progress.named_flags[3];
    this->named_flags[0] = packed_flags0;
    this->named_flags[1] = packed_flags1;
    this->named_flags[2] = packed_flags2;
    this->named_flags[3] = packed_flags3;
    for (uint32 region = 0; region < 2; ++region)
    {
        uint32 *destination = region == 0 ? this->paw_coin_masks : this->bonus_coin_masks;
        for (uint32 offset = 0; offset < 0x30; offset += 0x10)
        {
            packed_flags0 = game_progress.ReadLevelItemWord(region, offset / 4);
            packed_flags1 = game_progress.ReadLevelItemWord(region, offset / 4 + 1);
            packed_flags2 = game_progress.ReadLevelItemWord(region, offset / 4 + 2);
            packed_flags3 = game_progress.ReadLevelItemWord(region, offset / 4 + 3);
            destination[offset / 4] = packed_flags0;
            destination[offset / 4 + 1] = packed_flags1;
            destination[offset / 4 + 2] = packed_flags2;
            destination[offset / 4 + 3] = packed_flags3;
        }
        packed_flags0 = game_progress.ReadLevelItemWord(region, 12);
        packed_flags1 = game_progress.ReadLevelItemWord(region, 13);
        destination[12] = packed_flags0;
        destination[13] = packed_flags1;
    }
    packed_flags0 = game_progress.ReadLevelMarkWord(0);
    packed_flags1 = game_progress.ReadLevelMarkWord(1);
    packed_flags2 = game_progress.ReadLevelMarkWord(2);
    packed_flags3 = game_progress.ReadLevelMarkWord(3);
    this->level_marks[0] = packed_flags0;
    this->level_marks[1] = packed_flags1;
    this->level_marks[2] = packed_flags2;
    this->level_marks[3] = packed_flags3;
    packed_flags0 = game_progress.ReadLevelMarkWord(4);
    packed_flags1 = game_progress.ReadLevelMarkWord(5);
    packed_flags2 = game_progress.ReadLevelMarkWord(6);
    this->level_marks[4] = packed_flags0;
    this->level_marks[5] = packed_flags1;
    this->level_marks[6] = packed_flags2;
    this->magic = 0xabacabcd;
    return 0xabacabcd;
}
