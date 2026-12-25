#include "save_record.h"
#include "game_functions.h"
#include "psx.h"

uint32 SaveRecord::Checksum() const
{
    return SaveChecksum((const uint8 *)&payload, (uint32)sizeof(payload));
}

bool SaveRecord::Valid() const
{
    return payload.magic == 0xabacabcd && (Checksum() & 0xffff) == checksum;
}

uint32 SavePayload::Capture(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006b58c, "SLUS_008.06");
    uint32 game = save_session.PayloadGame();
    uint32 elapsed = save_session.Elapsed();
    this->elapsed = elapsed;
    uint32 selected = save_session.Selected();
    this->selected = selected;
    this->level = game_progress.current_level;
    this->session_value = game_progress.seen_sequences;
    this->quantity = game_progress.lives;
    this->player_stat_a = game_progress.health_current;
    this->player_stat_b = game_progress.health_maximum;
    this->progress[0] = game_progress.item_count_a;
    this->progress[1] = game_progress.item_count_b;
    this->progress[2] = game_progress.item_count_c;
    this->progress[3] = game_progress.fifty_reward_claimed;
    this->progress[4] = game_progress.level_completion_flags;
    this->options[1] = game_progress.sound.volume_a;
    this->options[0] = game_progress.sound.volume_b;
    this->options[2] = game_progress.sound.volume_c;
    uint32 value = G3Function8008102C();
    this->options[3] = value;
    value = G3Function8004DF3C();
    this->options[4] = value;
    uint32 first = game_progress.named_flags[0];
    uint32 second = game_progress.named_flags[1];
    uint32 third = game_progress.named_flags[2];
    uint32 fourth = game_progress.named_flags[3];
    this->counters[0] = first;
    this->counters[1] = second;
    this->counters[2] = third;
    this->counters[3] = fourth;
    for (uint32 region = 0; region < 2; ++region)
    {
        uint32 *destination = region == 0 ? this->level_state_a : this->level_state_b;
        for (uint32 offset = 0; offset < 0x30; offset += 0x10)
        {
            first = game_progress.ReadLevelItemWord(region, offset / 4);
            second = game_progress.ReadLevelItemWord(region, offset / 4 + 1);
            third = game_progress.ReadLevelItemWord(region, offset / 4 + 2);
            fourth = game_progress.ReadLevelItemWord(region, offset / 4 + 3);
            destination[offset / 4] = first;
            destination[offset / 4 + 1] = second;
            destination[offset / 4 + 2] = third;
            destination[offset / 4 + 3] = fourth;
        }
        first = game_progress.ReadLevelItemWord(region, 12);
        second = game_progress.ReadLevelItemWord(region, 13);
        destination[12] = first;
        destination[13] = second;
    }
    first = game_progress.ReadLevelMarkWord(0);
    second = game_progress.ReadLevelMarkWord(1);
    third = game_progress.ReadLevelMarkWord(2);
    fourth = game_progress.ReadLevelMarkWord(3);
    this->level_flags[0] = first;
    this->level_flags[1] = second;
    this->level_flags[2] = third;
    this->level_flags[3] = fourth;
    first = game_progress.ReadLevelMarkWord(4);
    second = game_progress.ReadLevelMarkWord(5);
    third = game_progress.ReadLevelMarkWord(6);
    this->level_flags[4] = first;
    this->level_flags[5] = second;
    this->level_flags[6] = third;
    this->magic = 0xabacabcd;
    return 0xabacabcd;
}

uint32 SavePayload::ApplyOptions(uint32 game, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8006b2fc, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    game_progress.sound.volume_b = this->options[0];
    audio_state.SetSoundVolumeOption(this->options[0]);
    game_progress.sound.volume_a = this->options[1];
    audio_state.SetSequenceVolumeOption(this->options[1]);
    game_progress.sound.volume_c = this->options[2];
    audio_state.SetVoiceVolumeOption(this->options[2]);
    if (this->options[3] != 0)
        G3Function8008101C();
    else
        G3Function80081010();
    uint32 enabled = this->options[4];
    return G3Function8004DF00(enabled, frame);
}

uint32 SavePayload::Restore(uint32 mode, uint32 guest_stack) const
{
    FUNCTION_MARKER(0x8006b3a0, "SLUS_008.06");
    uint32 frame = guest_stack - 0x28;
    uint32 game = save_session.PayloadGame();
    if (this->magic != 0xabacabcd)
        return 0;
    this->ApplyOptions(game, frame);
    if (mode != 0)
        return 1;
    save_session.SetElapsed(this->elapsed);
    save_session.SetSelected(this->selected);
    game_progress.seen_sequences = this->session_value;
    uint32 quantity = this->quantity;
    game_progress.lives = quantity;
    if ((sint32)quantity < 5)
        game_progress.lives = 5;
    game_progress.health_current = (uint16)(this->player_stat_a);
    game_progress.health_maximum = (uint16)(this->player_stat_b);
    game_progress.item_count_a = this->progress[0];
    game_progress.item_count_b = this->progress[1];
    game_progress.item_count_c = this->progress[2];
    game_progress.fifty_reward_claimed = this->progress[3];
    game_progress.level_completion_flags = this->progress[4];
    uint32 first = this->counters[0];
    uint32 second = this->counters[1];
    uint32 third = this->counters[2];
    uint32 fourth = this->counters[3];
    game_progress.named_flags[0] = first;
    game_progress.named_flags[1] = second;
    game_progress.named_flags[2] = third;
    game_progress.named_flags[3] = fourth;
    for (uint32 region = 0; region < 2; ++region)
    {
        const uint32 *source = region == 0 ? this->level_state_a : this->level_state_b;
        for (uint32 offset = 0; offset < 0x30; offset += 0x10)
        {
            first = source[offset / 4];
            second = source[offset / 4 + 1];
            third = source[offset / 4 + 2];
            fourth = source[offset / 4 + 3];
            game_progress.WriteLevelItemWord(region, offset / 4, first);
            game_progress.WriteLevelItemWord(region, offset / 4 + 1, second);
            game_progress.WriteLevelItemWord(region, offset / 4 + 2, third);
            game_progress.WriteLevelItemWord(region, offset / 4 + 3, fourth);
        }
        first = source[12];
        second = source[13];
        game_progress.WriteLevelItemWord(region, 12, first);
        game_progress.WriteLevelItemWord(region, 13, second);
    }
    first = this->level_flags[0];
    second = this->level_flags[1];
    third = this->level_flags[2];
    fourth = this->level_flags[3];
    game_progress.WriteLevelMarkWord(0, first);
    game_progress.WriteLevelMarkWord(1, second);
    game_progress.WriteLevelMarkWord(2, third);
    game_progress.WriteLevelMarkWord(3, fourth);
    first = this->level_flags[4];
    second = this->level_flags[5];
    third = this->level_flags[6];
    game_progress.WriteLevelMarkWord(4, first);
    game_progress.WriteLevelMarkWord(5, second);
    game_progress.WriteLevelMarkWord(6, third);
    return 1;
}
