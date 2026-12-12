#include "GAS/RxGameplayTags.h"

namespace TAG
{
    namespace Effect
    {
        UE_DEFINE_GAMEPLAY_TAG(Damage_HeadShot, "Effect.Damage.HeadShot");
        UE_DEFINE_GAMEPLAY_TAG(Damage_CanHeadShot, "Effect.Damage.CanHeadShot");
        UE_DEFINE_GAMEPLAY_TAG(HitReact_Front, "Effect.HitReact.Front");
        UE_DEFINE_GAMEPLAY_TAG(HitReact_Back, "Effect.HitReact.Back");
        UE_DEFINE_GAMEPLAY_TAG(HitReact_Right, "Effect.HitReact.Right");
        UE_DEFINE_GAMEPLAY_TAG(HitReact_Left, "Effect.HitReact.Left");
        UE_DEFINE_GAMEPLAY_TAG(RemoveOnDeath, "Effect.RemoveOnDeath");
    } // namespace Effect
    namespace State
    {
        UE_DEFINE_GAMEPLAY_TAG(Dead, "State.Dead");
        UE_DEFINE_GAMEPLAY_TAG(BeingTakendown, "State.BeingTakendown");
        UE_DEFINE_GAMEPLAY_TAG(KnockedDown, "State.KnockedDown");
        UE_DEFINE_GAMEPLAY_TAG(Interacting, "State.Interacting");
        UE_DEFINE_GAMEPLAY_TAG(InteractingRemoval, "State.InteractingRemoval");
    } // namespace State
    namespace Ability
    {
        UE_DEFINE_GAMEPLAY_TAG(Takedown, "Ability.Takedown");
        UE_DEFINE_GAMEPLAY_TAG(Weapon, "Ability.Weapon");
        UE_DEFINE_GAMEPLAY_TAG(Weapon_Primary_Instant, "Ability.Weapon.Primary.Instant");
        UE_DEFINE_GAMEPLAY_TAG(Weapon_Secondary_Instant, "Ability.Weapon.Secondary.Instant");
        UE_DEFINE_GAMEPLAY_TAG(Weapon_Alternate_Instant, "Ability.Weapon.Alternate.Instant");
        UE_DEFINE_GAMEPLAY_TAG(Weapon_IsChangingDelayReplication, "Ability.Weapon.IsChangingDelayReplication");
        UE_DEFINE_GAMEPLAY_TAG(Weapon_IsChanging, "Ability.Weapon.IsChanging");
        UE_DEFINE_GAMEPLAY_TAG(Revive, "Ability.Revive");
        UE_DEFINE_GAMEPLAY_TAG(BlocksInteraction, "Ability.BlocksInteraction");
        UE_DEFINE_GAMEPLAY_TAG(Jump, "Ability.Jump");
        UE_DEFINE_GAMEPLAY_TAG(CancelsCrouch, "Ability.CancelsCrouch");
    }
    namespace Weapon
    {
        UE_DEFINE_GAMEPLAY_TAG(Ammo_None, "Weapon.Ammo.None");
        UE_DEFINE_GAMEPLAY_TAG(Ammo_Normal, "Weapon.Ammo.Normal");
        UE_DEFINE_GAMEPLAY_TAG(Ammo_Heavy, "Weapon.Ammo.Heavy");
        UE_DEFINE_GAMEPLAY_TAG(Ammo_Special, "Weapon.Ammo.Special");
        UE_DEFINE_GAMEPLAY_TAG(IsFiring, "Weapon.IsFiring");
        UE_DEFINE_GAMEPLAY_TAG(FireMode_None, "Weapon.FireMode.None");
        UE_DEFINE_GAMEPLAY_TAG(FireMode_Complete_FullAuto, "Weapon.FireMode.Complete.FullAuto");
        UE_DEFINE_GAMEPLAY_TAG(Equipped_None, "Weapon.Equipped.None");
    } // namespace Weapon
    namespace Data
    {
        UE_DEFINE_GAMEPLAY_TAG(Damage, "Data.Damage");
    }
    namespace GameplayCue
    {
        UE_DEFINE_GAMEPLAY_TAG(Hero_Knockdown, "GameplayCue.Hero.Knockdown");
    }
} // namespace TAG