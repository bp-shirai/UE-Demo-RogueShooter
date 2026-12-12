#pragma once

#include "NativeGameplayTags.h"

namespace TAG
{
    namespace Effect
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_HeadShot);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_CanHeadShot);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(HitReact_Front);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(HitReact_Back);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(HitReact_Right);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(HitReact_Left);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(RemoveOnDeath);
    } // namespace Effect
    namespace State
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dead);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(BeingTakendown);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(KnockedDown);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interacting);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(InteractingRemoval);
    } // namespace State
    namespace Ability
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Takedown);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Revive);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Primary_Instant);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Secondary_Instant);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Alternate_Instant);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_IsChangingDelayReplication);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_IsChanging);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(BlocksInteraction);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Jump);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(CancelsCrouch);


    }
    namespace Weapon
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ammo_None);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ammo_Normal);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ammo_Heavy);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ammo_Special);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(IsFiring);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(FireMode_None);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(FireMode_Complete_FullAuto);
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Equipped_None);
    } // namespace Weapon
    namespace Data
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage);
    }
    namespace GameplayCue
    {
        UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hero_Knockdown);
    }
} // namespace TAG