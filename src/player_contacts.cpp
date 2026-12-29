#include "psx.h"
#include "object_pool.h"
#include "xport.h"
#include "game_functions.h"
#include "script_suspension.h"
#include "controller_input.h"
#include "voice_stream.h"

uint32 PlayerLifecycle::FilterAndForwardContact(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006dd7c, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x30;
    uint32 result = 1;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    sint32 type = (sint32)event_packet.kind;
    uint32 primitive = event_packet.primitive;
    bool plain = false;
    if (type == 1)
        plain = level_res.ContactSphere(primitive).id == 0;
    if ((sint32)(sint16)game_progress.game_mode == 1 || (sint32)(sint16)game_progress.play_mode == 6 || (player_motion.action & 0x32000000u) != 0)
        result = 0;
    if ((sint32)player_motion.action < 0 && plain)
        result = 0;
    if (type == 1 && (!plain || player_motion.action == 0x40000000u))
    {
        SegmentMatrixSlot matrix = actor.matrices;
        if ((sint16)MatrixScaleFlag(*game_progress.frame_buffers.MatrixSpan(matrix.Advance(1))) == type)
            result = 0;
    }
    if (player_motion.mode == 1 && plain)
    {
        sint32 shape = (sint32)event_packet.other_kind;
        uint32 face = event_packet.other_prim;
        bool move = shape == 1 && (level_res.ContactSphere(face).flags & 0x2000) != 0;
        if (!move && shape == 5)
            move = (level_res.CollisionBoxes(face, 1)->flags & 0x2000) != 0;
        if (!move)
        {
            result = 0;
            if (shape == 2)
                move = (level_res.CollisionFace(face).material & 0xf) != 8;
        }
        if (move)
        {
            uint32 position = (uint16)actor.pose.pos.xyz.x;
            uint32 offset = (uint32)(uint16)event_packet.delta.vx;
            actor.pose.pos.xyz.x = (sint16)(position + offset);
            position = (uint16)actor.pose.pos.xyz.y;
            offset = (uint32)(uint16)event_packet.delta.vy;
            actor.pose.pos.xyz.y = (sint16)(position + offset);
            position = (uint16)actor.pose.pos.xyz.z;
            offset = (uint32)(uint16)event_packet.delta.vz;
            actor.pose.pos.xyz.z = (sint16)(position + offset);
            ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
            result = 0;
        }
    }
    if ((sint32)player_motion.action >= 0 || !plain)
        return result;
    ObjectSlot *linked = this->objects.mount;
    if (linked == 0)
        return result;
    ContactParticipant other = event_packet.other;
    if (other.Matches(linked))
        return result;
    if (!other.Empty() && other.Matches(this->objects.ptbug))
        return result;
    ObjectSlot &mount = *linked;
    mount.contact.Publish(event_packet);
    ObjectEventHandler target = mount.state.render.event_handler;
    if (!target.Empty())
        target.Invoke(&mount, game, 0x12, event_packet, frame);
    return result;
}

CollisionVector CollisionVector::ContactImpulse(const sint16 (&origin)[3], const sint16 (&target)[3], sint16 mag)
{
    FUNCTION_MARKER(0x8005ace4, "SLUS_008.06");
    sint32 length = mag / 5;
    sint16 difference[3];
    uint16 scaled[3];
    difference[0] = (sint16)((uint32)(uint16)target[0] - (uint16)origin[0]);
    difference[1] = (sint16)((uint32)(uint16)target[1] - (uint16)origin[1]);
    difference[2] = 0;
    ScaleVectorToLength(scaled, (uint32)(sint16)length, difference[0], difference[1], difference[2]);
    CollisionVector impulse;
    impulse.x = (uint32)scaled[0] << 16;
    impulse.z = (uint32)scaled[2] << 16;
    impulse.y = (uint32)scaled[1] << 16;
    return impulse;
}

uint32 ObjectSlot::HandlePlayerAttackContact(ContactPacket &event_packet, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006e6f4, "SLUS_008.06");
    PlayerMotion &player_motion = this->state.behavior.player;
    uint32 frame = guest_stack - 0x58;
    uint32 primitive = event_packet.primitive;
    ContactParticipant other = event_packet.other;
    bool attack = ContactPacket::IsAttackPrimitive(event_packet.kind, primitive);
    if (!attack)
        return 9;
    if (!other.Empty())
    {
        ContactClasses classes;
        event_packet.Classify(classes);
        uint32 recipient_class = classes.recipient;
        if (recipient_class - 6u < 4)
        {
            uint32 other_class = classes.other;
            if (other_class == 9 || other_class - 3u < 3)
            {
                ObjectSlot &other_recipient = other.RequireSlot();
                DamagePacket packet;
                packet.impulse = CollisionVector::ContactImpulse(this->state.render.pose.pos.component, other_recipient.state.render.pose.pos.component, 250);
                packet.damage = 1;
                packet.kind = 0;
                packet.flags = 0;
                if ((player_motion.ability_flags & 2) != 0)
                    packet.flags = 1;
                if ((player_motion.flags & 8) == 0)
                {
                    ObjectSlot *linked = player_lifecycle.objects.mount;
                    if (linked == 0 || !event_packet.other.Matches(linked))
                    {
                        uint32 desc = other_recipient.state.render.resource;
                        if ((level_res.Resource(desc)->event_flags & 0x1000) != 0)
                        {
                            ObjectRenderState &cur_other = event_packet.other.RequireSlot().state.render;
                            uint32 flags = cur_other.event_flags;
                            desc = cur_other.resource;
                            cur_other.event_flags = flags | 0x200;
                            if (level_res.Resource(desc)->anims != 0)
                                player_motion.flags = player_motion.flags | 0x10000;
                        }
                        else
                            audio_state.PlayDefaultEffect(0x810, 0);
                        pad_vibration.StartEffect(0, 1, 0xffffffffu, 0x266, 6, false);
                    }
                }
                uint32 mode = player_motion.action;
                switch (mode)
                {
                    case 0x10:
                    case 0x2000:
                        packet.kind = 0;
                        break;
                    case 0x20:
                    case 0x80:
                        packet.kind = 1;
                        break;
                    case 0x200:
                        packet.kind = 1;
                        other_recipient.state.render.event_flags |= 2;
                        break;
                    case 0x40000:
                        packet.kind = 2;
                        other_recipient.state.render.event_flags |= 0x01000000u;
                        break;
                }
                sint32 response = packet.kind;
                if (response == 1)
                    other_recipient.state.render.event_flags |= 2;
                else if (response == 0)
                    other_recipient.state.render.event_flags |= 1;
                else if (response == 2)
                    other_recipient.state.render.event_flags |= 0x01000000u;
                ObjectEventHandler target = other_recipient.state.render.event_handler;
                if (!target.Empty())
                {
                    target.Invoke(&other_recipient, &game_progress, 8, StateEventPayload(packet, event_packet), frame);
                }
            }
        }
    }
    uint32 result = player_motion.flags & 8;
    if (result != 0)
        return result;
    ObjectSlot *linked = player_lifecycle.objects.mount;
    if (linked != 0)
    {
        result = event_packet.other.identity;
        if (event_packet.other.Matches(linked))
            return result;
    }
    sint32 shape = (sint32)event_packet.other_kind;
    if (shape == 1 || shape == 5)
    {
        if (event_packet.RequiresSeparation(ContactPacket::CheckMaterial))
        {
            this->state.render.SpawnJointWhackBurst();
        }
    }
    result = player_motion.flags | 8;
    player_motion.flags = result;
    return result;
}

void PlayerLifecycle::HandlePlayerCollision(ObjectSlot *event_slot, GameProgress *game, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006e1b0, "SLUS_008.06");
    PackedObjectIdentity object = PackedObjectIdentity::From(event_slot);
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x40;
    ContactPacket &event_packet = ObjectSlot::Checked(event_slot).contact.Current();
    PlayerMovement &motion_state = this->asset.runtime.movement;
    SegmentMatrixSlot matrix = actor.matrices;
    sint32 type = (sint32)event_packet.kind;
    sint32 shape = (sint32)event_packet.other_kind;
    uint32 primitive = event_packet.primitive;
    uint32 face = event_packet.other_prim;
    ContactParticipant other = event_packet.other;
    if (shape == 0)
        return;
    if (!other.Empty())
    {
        ObjectSlot &other_recipient = other.RequireSlot();
        bool notify = type == 4;
        if (!notify)
        {
            uint32 desc = other_recipient.state.render.resource;
            notify = (sint32)level_res.Resource(desc)->event_flags < 0;
        }
        if (notify)
        {
            uint32 flags = other_recipient.state.render.flags | 0x80000000u;
            other_recipient.state.render.flags = flags;
            if ((flags & 0x04000000u) == 0)
            {
                ObjectEventHandler target = other_recipient.state.render.event_handler;
                if (!target.Empty())
                    target.Invoke(&other_recipient, game, 2010, object, frame);
            }
        }
    }
    if (type == 4 && shape == 3)
    {
        uint32 cur_face = event_packet.other_prim;
        uint32 flags = level_res.CollisionFace(cur_face).material;
        uint32 sequence = game_progress.level_bindings.Level().SurfaceMaterial(flags).contact_sequence;
        if (sequence != 0)
            script_suspension.RunObjectScript(&ObjectSlot::Checked(event_slot), sequence + 4, frame);
    }
    if (this->FilterAndForwardContact(event_slot, game, frame) == 0)
        return;
    if (shape == 1)
    {
        bool move = type == 4;
        if (!move)
        {
            if (!ContactPacket::IsAttackPrimitive(type, primitive))
                move = (level_res.ContactSphere(face).flags & 0x6000) == 0x2000;
        }
        if (move)
        {
            uint32 position = (uint16)actor.pose.pos.xyz.x;
            uint32 delta = (uint32)(uint16)event_packet.delta.vx;
            actor.pose.pos.xyz.x = (sint16)(position + delta);
            position = (uint16)actor.pose.pos.xyz.y;
            delta = (uint32)(uint16)event_packet.delta.vy;
            actor.pose.pos.xyz.y = (sint16)(position + delta);
            position = (uint16)actor.pose.pos.xyz.z;
            delta = (uint32)(uint16)event_packet.delta.vz;
            actor.pose.pos.xyz.z = (sint16)(position + delta);
            ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
            if (type == shape)
            {
                ContactParticipant touched = event_packet.other;
                ObjectSlot *platform = this->objects.platform;
                uint32 flags = this->asset.runtime.contact.flags;
                this->asset.runtime.contact.flags = flags | (touched.Matches(platform) ? 0x10 : 4);
            }
        }
        if (type == 4)
        {
            motion_state.flags = (uint16)(motion_state.flags | 1);
            return;
        }
        event_slot->HandlePlayerAttackContact(event_packet, frame);
        return;
    }
    PlayerContactProbe *work = &this->ActiveProbe();
    event_packet.ResolveNormal(work->normal.component);
    if (type != 4)
    {
        if (type != 1)
            return;
        if (level_res.ContactSphere(primitive).id != 0)
        {
            if (shape == 3)
                return;
            bool process = shape == type && (level_res.ContactSphere(face).flags & 0x2000) != 0;
            if (!process && shape == 5)
                process = (level_res.CollisionBoxes(face, 1)->flags & 0x2000) != 0;
            if (!process && shape == 2)
                process = (level_res.CollisionFace(face).material & 0xf) != 8;
            if (process)
                event_slot->HandlePlayerAttackContact(event_packet, frame);
            return;
        }
    }
    bool move = (uint32)(shape - 2) < 2;
    if (move)
    {
        work = &this->ActiveProbe();
        work->face = SupportFace::FromFile(face);
    }
    else if (shape == 5)
        move = (level_res.CollisionBoxes(face, 1)->flags & 0x2000) != 0;
    if (move)
    {
        if (type == 4)
        {
            bool mark = true;
            if (shape != 5 && (level_res.CollisionFace(face).material & 0xf) == 2)
            {
                motion_state.flags = (uint16)(motion_state.flags | 0x41);
                mark = (level_res.CollisionFace(face).material & 0xf) != 2;
            }
            if (mark)
                motion_state.flags = (uint16)(motion_state.flags | 1);
        }
        else if (type == 1)
        {
            uint32 mode = player_motion.action;
            if ((mode & 0x4046a) != 0)
            {
                work = &this->ActiveProbe();
                uint32 axis = (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[0][1];
                uint32 normal = (uint32)work->normal.xyz.x;
                uint32 dot = axis * normal;
                axis = (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[1][1];
                normal = (uint32)work->normal.xyz.y;
                dot += axis * normal;
                axis = (uint32)(sint16)game_progress.frame_buffers.MatrixSpan(matrix)->m[2][1];
                normal = (uint32)work->normal.xyz.z;
                dot += axis * normal;
                if ((sint32)dot > 0x00f00000 && ((shape == 5 && (mode & 0x402) != 0) || (uint32)(shape - 2) < 2))
                    motion_state.flags = (uint16)(motion_state.flags | 2);
            }
            motion_state.flags = (uint16)(motion_state.flags | 4);
            if (shape == 2 || shape == 5)
            {
                ContactParticipant touched = event_packet.other;
                ObjectSlot *platform = this->objects.platform;
                uint32 flags = this->asset.runtime.contact.flags;
                this->asset.runtime.contact.flags = flags | (touched.Matches(platform) ? 0x10 : 4);
            }
            else if (shape == 3)
                this->asset.runtime.contact.flags = this->asset.runtime.contact.flags | 4;
        }
        uint32 position = (uint16)actor.pose.pos.xyz.x;
        uint32 delta = (uint32)(uint16)event_packet.delta.vx;
        actor.pose.pos.xyz.x = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.y;
        delta = (uint32)(uint16)event_packet.delta.vy;
        actor.pose.pos.xyz.y = (sint16)(position + delta);
        position = (uint16)actor.pose.pos.xyz.z;
        delta = (uint32)(uint16)event_packet.delta.vz;
        actor.pose.pos.xyz.z = (sint16)(position + delta);
        ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(ObjectTranslation::FromVector(event_packet.delta));
    }
    if (player_motion.mode != 0 || shape == 5)
        return;
    uint32 flags = level_res.CollisionFace(face).material;
    if ((flags & 1) != 0)
        return;
    if ((game_progress.level_bindings.Level().SurfaceMaterial(flags).flags & 1) != 0)
    {
        uint32 mag = (uint32)this->asset.runtime.tuning.physics.contact_mag;
        this->HitAndLaunchAlongFaceNormal(game, mag, face, frame);
    }
}

uint32 PlayerLifecycle::SnapToSupportHeight(ObjectSlot *event_slot, uint32 height)
{
    FUNCTION_MARKER(0x8006ea4c, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    if ((motion_state.flags & 1) != 0)
    {
        uint32 position = (uint32)actor.pose.pos.xyz.z;
        uint32 velocity = player_motion.velocity[2];
        if ((sint32)(position + velocity) >= (sint32)(sint16)height)
            return 0;
    }
    uint32 position = (uint16)actor.pose.pos.xyz.z;
    uint32 difference = height - position;
    ObjectTranslation displacement = {0};
    displacement.axis[2] = (uint16)difference;
    uint32 velocity = player_motion.velocity[2];
    sint32 delta = (sint32)(sint16)difference;
    if (delta < (sint32)velocity)
    {
        uint32 result = 0u - (uint32)delta;
        if (delta >= 0)
            player_motion.velocity[2] = result;
        return result;
    }
    PlayerContactProbe *work = &this->ActiveProbe();
    work->normal.xyz.x = (sint16)(0);
    work->normal.xyz.y = (sint16)(0);
    work->normal.xyz.z = (sint16)(0x1000);
    motion_state.flags = (uint16)(motion_state.flags | 0x11);
    position = (uint16)actor.pose.pos.xyz.z;
    difference = displacement.axis[2];
    actor.pose.pos.xyz.z = (sint16)(position + difference);
    return ObjectSlot::Checked(event_slot).state.render.TranslateSegmentMatrices(displacement);
}

uint32 PlayerLifecycle::UpdatePlayerGroundState(uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006eb20, "SLUS_008.06");
    uint32 frame = guest_stack - 0x98;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    sint16 ray_origin[3];
    ContactPacket outgoing = {};
    const LevelSurfaceMaterial *material = 0;
    ObjectSlot *player = &player_lifecycle.default_slot;
    PlayerMovement &motion_state = this->asset.runtime.movement;
    if ((sint32)(sint16)game_progress.game_mode == 1)
        return 1;
    uint32 result = player->state.behavior.player.action & 0x32000000u;
    if (result != 0)
        return result;
    if ((player->state.render.render_flags & 1) == 0)
    {
        uint32 flags = player->state.render.flags;
        uint32 face = player->state.render.surface.face;
        flags &= 0xbfffffffu;
        player->state.render.flags = flags;
        bool update = false;
        if (face != 0)
        {
            uint32 attributes = level_res.CollisionFace(face).material;
            material = &game_progress.level_bindings.Level().SurfaceMaterial(attributes);
            if ((material->flags & 0x10) != 0)
                player->state.render.flags = flags | 0x40000000u;
            update = (material->flags & 0x80) == 0;
        }
        else
        {
            face = this->asset.runtime.water.face;
            if (face != 0)
            {
                uint32 attributes = level_res.CollisionFace(face).material;
                material = &game_progress.level_bindings.Level().SurfaceMaterial(attributes);
                update = (material->flags & 0x90) == 0;
            }
        }
        if (update)
            this->UpdateWaterEffects(player);
    }
    uint32 activity = player->state.behavior.player.mode;
    if (activity - 2u < 2)
        return 1;
    if ((player->state.behavior.player.flags & 0x1000) != 0)
        return 1;
    if (activity == 1)
    {
        uint32 flags = player->state.render.flags;
        const ControllerButtons *input = (flags & 0x100) != 0 ? &game_progress.inactive_controls.buttons : &game_progress.mapped_controls[0].buttons;
        this->ValidatePlayerContacts(player, frame);
        this->TryLeaveSurface(player, input);
    }
    else
    {
        if ((player->state.behavior.player.action & 0x7000) != 0)
        {
            sint32 height = player->state.render.pose.pos.xyz.z;
            sint32 floor_height = player->state.render.ground_pos.xyz.z;
            if (height + 0x20 < floor_height && height + 0x100 >= floor_height)
            {
                ray_end[0] = (sint16)((uint16)player->state.render.pose.pos.xyz.x);
                ray_end[1] = (sint16)((uint16)player->state.render.pose.pos.xyz.y);
                ray_end[2] = (sint16)((uint16)player->state.render.pose.pos.xyz.z);
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    ray_origin[axis] = ray_end[axis];
                }
                query.flags = 0x1f;
                query.point = ray_end;
                query.origin = ray_origin;
                uint32 bottom = (uint16)ray_end[2];
                uint32 top = (uint16)ray_origin[2];
                query.source = player;
                ray_end[2] = (sint16)(bottom - 0x100);
                ray_origin[2] = (sint16)(top + 0x80);
                uint32 flags = player->state.render.flags;
                player->state.render.flags = flags | 0x40;
                col_state.QueryObjectBuckets(query, &game_progress, frame);
                player->state.render.flags = player->state.render.flags & 0xffffffbfu;
                player->state.render.ground_pos.xyz.z = (sint16)((uint16)ray_end[2]);
            }
        }
        if ((sint32)player->state.behavior.player.velocity[2] <= 0)
        {
            sint32 height = player->state.render.pose.pos.xyz.z;
            sint32 floor_height = player->state.render.ground_pos.xyz.z;
            if (height - 0x40 < floor_height && floor_height < height + 0x80)
            {
                const SavedGroundQuery &request = ground_query;
                outgoing.kind = 4;
                uint32 value = (uint16)request.kind;
                outgoing.primitive = 0;
                outgoing.other_kind = (sint16)value;
                value = request.primitive;
                outgoing.recipient = ContactParticipant::From(player);
                outgoing.other_prim = value;
                outgoing.other = ContactParticipant::From(request.target);
                value = (uint16)player->state.render.ground_pos.xyz.x;
                outgoing.projected.vx = (sint16)value;
                outgoing.point.vx = (sint16)value;
                value = (uint16)player->state.render.ground_pos.xyz.y;
                outgoing.projected.vy = (sint16)value;
                outgoing.point.vy = (sint16)value;
                value = (uint16)player->state.render.ground_pos.xyz.z;
                outgoing.delta.vx = 0;
                outgoing.delta.vy = 0;
                outgoing.projected.vy = (sint16)value;
                outgoing.point.vy = (sint16)value;
                uint32 target_height = (uint16)player->state.render.ground_pos.xyz.z;
                uint32 cur_height = (uint16)player->state.render.pose.pos.xyz.z;
                outgoing.delta.vz = (sint16)(target_height - cur_height);
                ContactDelivery delivery(*player, outgoing);
                this->HandlePlayerCollision(player, &game_progress, frame);
                ObjectSlot *target = request.kind ? request.target : 0;
                this->DispatchPlayerContact(request.kind, request.primitive, target, player->state.render.ground_pos.component, outgoing.delta, frame);
            }
        }
        bool supported = false;
        if (player->state.render.surface.Present())
        {
            // callbacks may change the face after the initial material lookup
            if (material && (player->state.render.render_flags & 1) == 0)
            {
                uint32 sequence = material->contact_sequence;
                if (sequence != 0)
                    script_suspension.RunObjectScript(player, sequence + 4, frame);
            }
            if (player->state.render.surface.Present())
            {
                bool adjust = false;
                uint32 previous = 0;
                if (material && (player->state.render.render_flags & 1) == 0)
                {
                    sint32 prev_signed = this->asset.runtime.travel.threshold_counter;
                    previous = (uint16)this->asset.runtime.travel.threshold_counter;
                    if (prev_signed != 5 && (sint32)player->state.behavior.player.velocity[2] <= 0)
                        adjust = (material->flags & 0x40) != 0;
                }
                if (adjust)
                {
                    uint32 height = (uint16)player->state.render.terrain_pos.xyz.z;
                    uint32 difference = (uint32)(sint32)(sint16)(height - previous);
                    this->SnapToSupportHeight(player, difference);
                    supported = true;
                }
                else
                    supported = player->state.render.surface.Present();
            }
        }
        if (!supported && (motion_state.flags & 1) != 0)
            this->asset.runtime.travel.threshold_counter = (sint16)(5);
    }
    ObjectSurface saved_surface = player->state.render.surface;
    sint16 saved_pos[4];
    for (uint32 index = 0; index < 4; ++index)
    {
        saved_pos[index] = player->state.render.terrain_pos.component[index];
    }
    this->ProbeSupportAhead(player, 0, frame);
    player->state.render.surface = saved_surface;
    for (uint32 index = 0; index < 4; ++index)
    {
        player->state.render.terrain_pos.component[index] = saved_pos[index];
    }
    uint32 flags = motion_state.flags;
    result = flags & 0xff7f;
    if ((flags & 1) != 0)
    {
        PlayerContactProbe *work = &this->ActiveProbe();
        motion_state.flags = (uint16)(flags | 0x80);
        result = work->face.Result();
        player->state.render.floor_face = work->face;
    }
    else
    {
        motion_state.flags = (uint16)(result);
        player->state.render.floor_face = SupportFace();
    }
    return result;
}

uint32 PlayerLifecycle::ProbeSupportAhead(ObjectSlot *event_slot, uint32 argument3, uint32 guest_stack)
{
    FUNCTION_MARKER(0x8006efe0, "SLUS_008.06");
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 frame = guest_stack - 0x60;
    CollisionQuery query = {};
    sint16 ray_end[4] = {0};
    sint16 ray_origin[3];
    PlayerMovement &motion_state = this->asset.runtime.movement;
    uint32 flags = motion_state.flags;
    motion_state.flags = (uint16)(flags & 0xfdff);
    uint32 mode = ObjectSlot::Checked(event_slot).state.behavior.player.action;
    uint32 result = flags & 1;
    if ((mode & 0x80001) == 0 || result == 0)
        return result;
    uint32 angle = (uint32)motion_state.heading.requested;
    uint32 cosine = FixedCosine(angle - 0x400);
    uint32 offset = cosine << 6;
    uint32 coord = (uint16)actor.pose.pos.xyz.x;
    ray_end[0] = (sint16)(coord + (uint32)((sint32)offset >> 12));
    angle = (uint32)motion_state.heading.requested;
    uint32 sine = FixedSine(angle - 0x400);
    offset = sine << 6;
    coord = (uint16)actor.pose.pos.xyz.y;
    ray_end[1] = (sint16)(coord + (uint32)((sint32)offset >> 12));
    coord = (uint16)actor.pose.pos.xyz.z;
    ray_end[2] = (sint16)(coord);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        ray_origin[axis] = ray_end[axis];
    }
    query.flags = 0x1f;
    query.point = ray_end;
    query.origin = ray_origin;
    uint32 bottom = (uint16)ray_end[2];
    uint32 top = (uint16)ray_origin[2];
    query.source = event_slot;
    ray_end[2] = (sint16)(bottom - 0x80);
    ray_origin[2] = (sint16)(top + 0x80);
    flags = actor.flags;
    actor.flags = flags | 0x40;
    col_state.QueryObjectBuckets(query, &game_progress, frame);
    flags = actor.flags;
    actor.flags = flags & 0xffffffbf;
    result = query.kind;
    if (result != 0)
    {
        flags = motion_state.flags;
        result = flags | 0x210;
        motion_state.flags = (uint16)(result);
    }
    return result;
}

uint32 PlayerLifecycle::BeginKnockback()
{
    FUNCTION_MARKER(0x8006f468, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 result = player->state.behavior.player.mode;
    if (result == 1)
    {
        uint32 flags = player->state.behavior.player.flags;
        if ((flags & 0x20000) == 0 && player->state.behavior.player.action != 0x02000000u)
            this->ClearPlayerContacts(player);
        result = player->state.behavior.player.mode;
    }
    if (result == 0)
    {
        uint32 flags = player->state.behavior.player.action;
        result = 0x20000;
        if ((flags & 0x76400000u) == 0)
        {
            player->state.behavior.player.action = result;
            result = 0x13;
            player->state.render.pose.animation = (uint16)result;
            player->state.render.pose.frame = 0;
            this->asset.runtime.movement.phase = (sint16)(0);
        }
    }
    return result;
}

uint32 DampVelocityComponent(sint32 value, sint32 factor)
{
    FUNCTION_MARKER(0x80039dbc, "SLUS_008.06");
    uint32 product = value * (uint32)factor;
    sint32 change = (sint32)product >> 12;
    if ((change == 0 && factor != 0) || (value >= 0 ? value < change : change < value))
        return 0;
    return value - (uint32)change;
}

uint32 PlayerLifecycle::TryEnterSurfaceMovement(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x8007205c, "SLUS_008.06");
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    PlayerContactProbe *scratch = &this->ActiveProbe();
    SupportFace face = scratch->face;
    if (face.Empty())
        return 0;
    uint32 type = face.Material() & 0xf;
    if (type != 4 && (player_motion.flags & 0x10000000) == 0)
        return 0;
    sint16 *normal = scratch->normal.component;
    if (normal[0] == 0 && normal[1] == 0)
        normal[0] = 0x7d;
    this->asset.prev_face = SupportFace();
    uint32 y = (uint16)normal[1];
    uint32 x = (uint32)normal[0];
    uint32 z = (uint16)normal[2];
    uint16 direction[3];
    direction[0] = 0;
    direction[1] = (uint16)y;
    direction[2] = (uint16)z;
    uint32 length = EstimateVectorLength(direction);
    y = (uint32)(sint16)direction[1];
    z = (uint32)(sint16)direction[2];
    uint32 pitch = Atan2(y, z);
    actor.pose.angles.euler.x = (sint16)(0 - pitch);
    uint32 yaw = Atan2(x, length);
    actor.pose.angles.euler.y = (sint16)yaw;
    if ((this->asset.runtime.movement.flags & 1) == 0)
    {
        uint32 position = (uint16)actor.pose.pos.xyz.z;
        actor.pose.pos.xyz.z = (sint16)(position + 0x100);
        for (uint32 coord = 0; coord < 3; ++coord)
        {
            uint32 component = (uint16)normal[coord];
            position = (uint16)actor.pose.pos.component[coord];
            uint32 offset = (uint32)((sint32)(component << 16) >> 21);
            actor.pose.pos.component[coord] = (sint16)(position - offset);
        }
    }
    uint32 flags = player_motion.action & 6;
    player_motion.mode = 1;
    if (flags != 0 && normal[2] >= 0xaf1)
    {
        uint32 owner = actor.resource;
        player_motion.action = 0x1000000;
        actor.pose.animation = 0x26;
        uint32 count = (uint16)level_res.Resource(owner)->AnimationAt(actor.pose.animation).frame_count;
        actor.pose.frame = (sint16)(count - 1);
    }
    else
    {
        actor.pose.animation = 0xc;
        player_motion.action = 2;
        actor.pose.frame = 0;
    }
    player_motion.velocity[2] = 0;
    game_progress.camera_matrices.SetRotationScale(0);
    this->SetHeadingFromSurface(event_slot);
    return this->ApplySurfaceRotation(event_slot);
}

uint32 PlayerLifecycle::TryLeaveSurface(ObjectSlot *event_slot, const ControllerButtons *input)
{
    FUNCTION_MARKER(0x8007246c, "SLUS_008.06");
    PlayerMovement &motion_state = this->asset.runtime.movement;
    PlayerMotion &player_motion = ObjectSlot::Checked(event_slot).state.behavior.player;
    ObjectRenderState &actor = ObjectSlot::Checked(event_slot).state.render;
    uint32 flags = player_motion.flags;
    uint32 result = flags & 0x10000000u;
    if (result != 0)
        return result;
    if ((input->pressed & 0x80) == 0 && (flags & 0x100) == 0)
    {
        PlayerContactProbe *work = &this->ActiveProbe();
        result = work->face.Result();
        if (result != 0)
            return result;
    }
    PlayerContactProbe *work = &this->ActiveProbe();
    SupportFace face = work->face;
    sint16 combined[3];
    sint16 displacement[3];
    uint32 found = this->CombineProbeNormals(combined);
    flags = player_motion.flags;
    if ((flags & 0x100) != 0)
        player_motion.flags = flags & 0xfffffeffu;
    this->asset.prev_face = SupportFace();
    this->ClearPlayerContacts(event_slot);
    if (found == 0)
    {
        player_motion.action = 8;
        return 8;
    }
    bool boost = false;
    if (!face.Empty())
    {
        uint32 attributes = face.Material();
        boost = (game_progress.level_bindings.Level().SurfaceMaterial(attributes).flags & 0x20) != 0;
    }
    if (boost)
        player_motion.velocity[2] = 100;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = (uint16)combined[axis];
        sint32 signed_val = (sint32)(sint16)value;
        uint32 delta = boost ? (uint32)(signed_val >> 3) : (uint32)((signed_val >> 4) + (signed_val >> 6));
        displacement[axis] = (sint16)(delta);
    }
    if (boost)
    {
        uint32 end = (uint16)this->asset.runtime.tuning.speed.count;
        uint32 key = (uint16)motion_state.speed_limit;
        motion_state.speed_idx = (sint16)(end - 1);
        motion_state.speed_counter = (sint16)(key - 1);
    }
    uint32 position = (uint16)actor.pose.pos.xyz.x;
    uint32 delta = (uint16)displacement[0];
    actor.pose.pos.xyz.x = (sint16)(position + delta);
    position = (uint16)actor.pose.pos.xyz.y;
    delta = (uint16)displacement[1];
    uint32 y = position + delta;
    uint32 z = (uint16)actor.pose.pos.xyz.z;
    actor.pose.pos.xyz.y = (sint16)y;
    delta = (uint16)displacement[2];
    z += delta;
    actor.pose.pos.xyz.z = (sint16)z;
    if (combined[2] < -0xfc2)
        actor.pose.pos.xyz.z = (sint16)(z - 0x40);
    this->BeginKnockback();
    uint32 x_vel = (uint32)((sint32)(sint16)(uint16)displacement[0] >> 4);
    motion_state.velocity.xyz.x = (sint16)(x_vel);
    uint32 y_delta = (uint16)displacement[1];
    uint32 x_acceleration = 0u - (uint32)((sint32)(sint16)x_vel >> 3);
    uint32 y_vel = (uint32)((sint32)(sint16)y_delta >> 4);
    motion_state.velocity.xyz.y = (sint16)(y_vel);
    uint32 z_delta = (uint16)displacement[2];
    motion_state.acceleration.xyz.x = (sint16)(x_acceleration);
    y_vel = (uint16)motion_state.velocity.xyz.y;
    motion_state.acceleration.xyz.z = (sint16)(0);
    uint32 z_vel = (uint32)((sint32)(sint16)z_delta >> 4);
    result = 0u - (uint32)((sint32)(sint16)y_vel >> 3);
    motion_state.velocity.xyz.z = (sint16)(z_vel);
    motion_state.acceleration.xyz.y = (sint16)(result);
    return result;
}

uint32 PlayerLifecycle::UpdateWaterEffects(ObjectSlot *event_slot)
{
    FUNCTION_MARKER(0x800734c8, "SLUS_008.06");
    uint32 result = ObjectSlot::Checked(event_slot).state.render.render_flags & 1;
    if (result != 0)
        return result;
    uint32 parameters = 0;
    uint32 face = ObjectSlot::Checked(event_slot).state.render.surface.face;
    if (face != 0)
    {
        uint32 flags = level_res.CollisionFace(face).material;
        const LevelSurfaceMaterial &material = game_progress.level_bindings.Level().SurfaceMaterial(flags);
        if ((material.flags & 0x10) != 0)
            parameters = material.water_parameters;
    }
    if (parameters == 0)
        parameters = named_res.Get(ResourceWaterfx);
    if (parameters != 0)
        return ObjectSlot::Checked(event_slot).UpdateWaterContact(parameters);
    return 0x800a0000u;
}

uint32 PlayerLifecycle::LaunchAlongFaceNormal(uint32 mag, uint32 face)
{
    FUNCTION_MARKER(0x80073b9c, "SLUS_008.06");
    ObjectSlot *player = &player_lifecycle.default_slot;
    uint32 flags = player->state.behavior.player.action;
    if (flags == 0x02000000u)
        return player->links.token.identity;
    this->BeginKnockback();
    PlayerMovement &motion_state = this->asset.runtime.movement;
    motion_state.velocity.xyz.x = (sint16)(0);
    motion_state.velocity.xyz.y = (sint16)(0);
    motion_state.velocity.xyz.z = (sint16)(0);
    motion_state.acceleration.xyz.x = (sint16)(0);
    motion_state.acceleration.xyz.y = (sint16)(0);
    motion_state.acceleration.xyz.z = (sint16)(0);
    sint16 normal[3] = {0, 0, 0x1000};
    if (face != 0)
    {
        const TerrainHeader &terrain = level_res.Terrain(game_progress.level_bindings.Level().root);
        uint32 index = (uint32)level_res.CollisionFace(face).normal;
        const CollisionNormals ns = level_res.Normals(terrain.ns, terrain.n_count);
        col_state.DecodeNormal(index, ns, normal);
    }
    uint32 product = (uint32)(sint32)normal[0] * mag;
    player = &player_lifecycle.default_slot;
    player->state.behavior.player.velocity[0] = (uint32)((sint32)product >> 12);
    product = (uint32)(sint32)normal[1] * mag;
    player->state.behavior.player.velocity[1] = (uint32)((sint32)product >> 12);
    product = (uint32)(sint32)normal[2] * mag;
    uint32 position = (uint16)player->state.render.pose.pos.xyz.z;
    player->state.behavior.player.action = 0x00200000u;
    player->state.behavior.player.velocity[2] = (uint32)((sint32)product >> 12);
    uint32 displacement = (uint16)player->state.behavior.player.velocity[2];
    player->state.render.pose.animation = 0x2e;
    player->state.render.pose.pos.xyz.z = (sint16)(position + displacement);
    uint32 index = (uint16)this->asset.runtime.tuning.speed.count;
    const PlayerSpeedCurve &table = this->asset.active_speeds->thresholds;
    index -= 1;
    motion_state.speed_idx = (sint16)(index);
    uint32 result = (uint16)table[(sint16)index] - 1u;
    motion_state.speed_counter = (sint16)(result);
    return result;
}

uint32 PlayerLifecycle::HitAndLaunchAlongFaceNormal(GameProgress *game, uint32 mag, uint32 face, uint32 guest_stack)
{
    FUNCTION_MARKER(0x80073ce8, "SLUS_008.06");
    uint32 frame = guest_stack - 0x20;
    uint32 result = this->ForceHit(&player_lifecycle.default_slot, game, frame);
    if (result != 0)
        result = this->LaunchAlongFaceNormal(mag, face);
    return result;
}

uint32 PlayerLifecycle::IsAttackSphereContact(const ContactPacket &contact)
{
    ContactParticipant owner = contact.other;
    ObjectSlot *player = game_progress.level_bindings.player;
    if (!owner.Matches(player))
        return 0;
    if (ObjectSlot::Checked(game_progress.level_bindings.player).state.behavior.player.action != 16)
        return 0;
    if ((sint32)contact.other_kind != 1)
        return 0;
    uint32 desc = contact.other_prim;
    uint32 kind = level_res.ContactSphere(desc).type;
    return kind - 6 < 4;
}

uint32 PlayerLifecycle::HasJumpOrBounceAction(ObjectSlot *player)
{
    return (ObjectSlot::Checked(player).state.behavior.player.action & 0x40088) != 0 ? 1 : 0;
}

uint32 PlayerLifecycle::IsDyingOrRecovering(void)
{
    ObjectSlot *player = game_progress.level_bindings.player;
    uint32 mode = ObjectSlot::Checked(player).state.behavior.player.mode;
    ObjectSlot::Checked(player);
    if (mode - 4 < 2)
        return 1;
    return this->asset.runtime.jump.damage_timer != 0 ? 1 : 0;
}
