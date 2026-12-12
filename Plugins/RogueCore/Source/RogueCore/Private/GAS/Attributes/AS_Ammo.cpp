// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/Attributes/AS_Ammo.h"

#include "GameplayEffect.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

#include "GAS/RxGameplayTags.h"

UAS_Ammo::UAS_Ammo()
{
}

void UAS_Ammo::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
}

void UAS_Ammo::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetNormalReserveAmmoAttribute())
	{
		float Ammo = GetNormalReserveAmmo();
		SetNormalReserveAmmo(FMath::Clamp<float>(Ammo, 0, GetMaxNormalReserveAmmo()));
	}
	else if (Data.EvaluatedData.Attribute == GetHeavyReserveAmmoAttribute())
	{
		float Ammo = GetHeavyReserveAmmo();
		SetHeavyReserveAmmo(FMath::Clamp<float>(Ammo, 0, GetMaxHeavyReserveAmmo()));
	}
	else if (Data.EvaluatedData.Attribute == GetSpecialReserveAmmoAttribute())
	{
		float Ammo = GetSpecialReserveAmmo();
		SetSpecialReserveAmmo(FMath::Clamp<float>(Ammo, 0, GetMaxSpecialReserveAmmo()));
	}
}

void UAS_Ammo::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, NormalReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxNormalReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, HeavyReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxHeavyReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, SpecialReserveAmmo, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxSpecialReserveAmmo, COND_None, REPNOTIFY_Always);
}

FGameplayAttribute UAS_Ammo::GetReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag)
{
	if (PrimaryAmmoTag == TAG::Weapon::Ammo_Normal)
	{
		return GetNormalReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == TAG::Weapon::Ammo_Heavy)
	{
		return GetHeavyReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == TAG::Weapon::Ammo_Special)
	{
		return GetSpecialReserveAmmoAttribute();
	}

	return FGameplayAttribute();
}

FGameplayAttribute UAS_Ammo::GetMaxReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag)
{
	if (PrimaryAmmoTag == TAG::Weapon::Ammo_Normal)
	{
		return GetMaxNormalReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == TAG::Weapon::Ammo_Heavy)
	{
		return GetMaxHeavyReserveAmmoAttribute();
	}
	else if (PrimaryAmmoTag == TAG::Weapon::Ammo_Special)
	{
		return GetMaxSpecialReserveAmmoAttribute();
	}

	return FGameplayAttribute();
}

void UAS_Ammo::AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute, const FGameplayAttributeData& MaxAttribute, float NewMaxValue, const FGameplayAttribute& AffectedAttributeProperty)
{
	UAbilitySystemComponent* AbilityComp = GetOwningAbilitySystemComponent();
	const float CurrentMaxValue = MaxAttribute.GetCurrentValue();
	if (!FMath::IsNearlyEqual(CurrentMaxValue, NewMaxValue) && AbilityComp)
	{
		// Change current value to maintain the current Val / Max percent
		const float CurrentValue = AffectedAttribute.GetCurrentValue();
		float NewDelta = (CurrentMaxValue > 0.f) ? (CurrentValue * NewMaxValue / CurrentMaxValue) - CurrentValue : NewMaxValue;

		AbilityComp->ApplyModToAttributeUnsafe(AffectedAttributeProperty, EGameplayModOp::Additive, NewDelta);
	}
}

void UAS_Ammo::OnRep_NormalReserveAmmo(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, NormalReserveAmmo, OldValue);
}

void UAS_Ammo::OnRep_MaxNormalReserveAmmo(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxNormalReserveAmmo, OldValue);
}

void UAS_Ammo::OnRep_HeavyReserveAmmo(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, HeavyReserveAmmo, OldValue);
}

void UAS_Ammo::OnRep_MaxHeavyReserveAmmo(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHeavyReserveAmmo, OldValue);
}

void UAS_Ammo::OnRep_SpecialReserveAmmo(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, SpecialReserveAmmo, OldValue);
}

void UAS_Ammo::OnRep_MaxSpecialReserveAmmo(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxSpecialReserveAmmo, OldValue);
}
