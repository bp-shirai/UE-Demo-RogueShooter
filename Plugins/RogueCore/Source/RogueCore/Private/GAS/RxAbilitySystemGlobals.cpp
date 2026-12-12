// Fill out your copyright notice in the Description page of Project Settings.

#include "GAS/RxAbilitySystemGlobals.h"

#include "GAS/Types/RxGameplayEffectTypes.h"

URxAbilitySystemGlobals::URxAbilitySystemGlobals()
{
}

FGameplayEffectContext* URxAbilitySystemGlobals::AllocGameplayEffectContext() const
{
    return new FRxGameplayEffectContext();
}
