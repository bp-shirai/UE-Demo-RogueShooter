// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"

#include "AS_Ammo.generated.h"

// Uses macros from AttributeSet.h
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)


/**
 * 
 */
UCLASS()
class ROGUECORE_API UAS_Ammo : public UAttributeSet
{
	GENERATED_BODY()
	
public:

	UAS_Ammo();

	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_NormalReserveAmmo)
	FGameplayAttributeData NormalReserveAmmo;
	ATTRIBUTE_ACCESSORS(UAS_Ammo, NormalReserveAmmo)

	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_MaxNormalReserveAmmo)
	FGameplayAttributeData MaxNormalReserveAmmo;
	ATTRIBUTE_ACCESSORS(UAS_Ammo, MaxNormalReserveAmmo)

	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_HeavyReserveAmmo)
	FGameplayAttributeData HeavyReserveAmmo;
	ATTRIBUTE_ACCESSORS(UAS_Ammo, HeavyReserveAmmo)

	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_MaxHeavyReserveAmmo)
	FGameplayAttributeData MaxHeavyReserveAmmo;
	ATTRIBUTE_ACCESSORS(UAS_Ammo, MaxHeavyReserveAmmo)

	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_SpecialReserveAmmo)
	FGameplayAttributeData SpecialReserveAmmo;
	ATTRIBUTE_ACCESSORS(UAS_Ammo, SpecialReserveAmmo)

	UPROPERTY(BlueprintReadOnly, Category = "Ammo", ReplicatedUsing = OnRep_MaxSpecialReserveAmmo)
	FGameplayAttributeData MaxSpecialReserveAmmo;
	ATTRIBUTE_ACCESSORS(UAS_Ammo, MaxSpecialReserveAmmo)

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static FGameplayAttribute GetReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag);
	static FGameplayAttribute GetMaxReserveAmmoAttributeFromTag(FGameplayTag& PrimaryAmmoTag);

protected:
	// Cache tags
	//FGameplayTag NormalAmmoTag;
	//FGameplayTag HeavyAmmoTag;
	//FGameplayTag SpecialAmmoTag;

	// Helper function to proportionally adjust the value of an attribute when it's associated max attribute changes.
	// (i.e. When MaxHealth increases, Health increases by an amount that maintains the same percentage as before)
	void AdjustAttributeForMaxChange(FGameplayAttributeData& AffectedAttribute, const FGameplayAttributeData& MaxAttribute, float NewMaxValue, const FGameplayAttribute& AffectedAttributeProperty);

	/**
	* These OnRep functions exist to make sure that the ability system internal representations are synchronized properly during replication
	**/
	
	UFUNCTION()
	virtual void OnRep_NormalReserveAmmo(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaxNormalReserveAmmo(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_HeavyReserveAmmo(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaxHeavyReserveAmmo(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_SpecialReserveAmmo(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaxSpecialReserveAmmo(const FGameplayAttributeData& OldValue);
};