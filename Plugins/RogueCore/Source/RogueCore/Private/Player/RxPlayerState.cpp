// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/RxPlayerState.h"

#include "GAS/RxAbilitySystemComponent.h"
#include "GAS/RxAbilitySystemGlobals.h"
#include "GAS/RxGameplayTags.h"
#include "GAS/Attributes/AS_Ammo.h"
#include "GAS/Attributes/AS_Base.h"
#include "GAS/Types/RxTargetTypes.h"
#include "Character/HeroCharacter.h"
#include "Player/RxPlayerController.h"
#include "UI/FloatingStatusBar.h"
#include "UI/HUDWidget.h"
#include "Weapons/RxWeapon.h"

ARxPlayerState::ARxPlayerState()
{
	// Create ability system component, and set it to be explicitly replicated
	AbilitySystemComponent = CreateDefaultSubobject<URxAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);

	// Mixed mode means we only are replicated the GEs to ourself, not the GEs to simulated proxies. If another GDPlayerState (Hero) receives a GE,
	// we won't be told about it by the Server. Attributes, GameplayTags, and GameplayCues will still replicate to us.
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Create the attribute set, this replicates by default
	// Adding it as a subobject of the owning actor of an AbilitySystemComponent
	// automatically registers the AttributeSet with the AbilitySystemComponent
	AS_Base = CreateDefaultSubobject<UAS_Base>(TEXT("AttributeSetBase"));

	AS_Ammo = CreateDefaultSubobject<UAS_Ammo>(TEXT("AmmoAttributeSet"));

	// Set PlayerState's NetUpdateFrequency to the same as the Character.
	// Default is very low for PlayerStates and introduces perceived lag in the ability system.
	// 100 is probably way too high for a shipping game, you can adjust to fit your needs.
	//NetUpdateFrequency = 100.0f;
	SetNetUpdateFrequency(100.0f);

	//DeadTag = FGameplayTag::RequestGameplayTag("State.Dead");
	//KnockedDownTag = FGameplayTag::RequestGameplayTag("State.KnockedDown");
}

UAbilitySystemComponent* ARxPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

UAS_Base* ARxPlayerState::GetAttributeSetBase() const
{
	return AS_Base;
}

UAS_Ammo* ARxPlayerState::GetAmmoAttributeSet() const
{
	return AS_Ammo;
}

bool ARxPlayerState::IsAlive() const
{
	return GetHealth() > 0.0f;
}

void ARxPlayerState::ShowAbilityConfirmPrompt(bool bShowPrompt)
{
	ARxPlayerController* PC = Cast<ARxPlayerController>(GetOwner());
	if (PC)
	{
		UHUDWidget* HUD = PC->GetHUD();
		if (HUD)
		{
			HUD->ShowAbilityConfirmPrompt(bShowPrompt);
		}
	}
}

void ARxPlayerState::ShowInteractionPrompt(float InteractionDuration)
{
	ARxPlayerController* PC = Cast<ARxPlayerController>(GetOwner());
	if (PC)
	{
		UHUDWidget* HUD = PC->GetHUD();
		if (HUD)
		{
			HUD->ShowInteractionPrompt(InteractionDuration);
		}
	}
}

void ARxPlayerState::HideInteractionPrompt()
{
	ARxPlayerController* PC = Cast<ARxPlayerController>(GetOwner());
	if (PC)
	{
		UHUDWidget* HUD = PC->GetHUD();
		if (HUD)
		{
			HUD->HideInteractionPrompt();
		}
	}
}

void ARxPlayerState::StartInteractionTimer(float InteractionDuration)
{
	ARxPlayerController* PC = Cast<ARxPlayerController>(GetOwner());
	if (PC)
	{
		UHUDWidget* HUD = PC->GetHUD();
		if (HUD)
		{
			HUD->StartInteractionTimer(InteractionDuration);
		}
	}
}

void ARxPlayerState::StopInteractionTimer()
{
	ARxPlayerController* PC = Cast<ARxPlayerController>(GetOwner());
	if (PC)
	{
		UHUDWidget* HUD = PC->GetHUD();
		if (HUD)
		{
			HUD->StopInteractionTimer();
		}
	}
}

float ARxPlayerState::GetHealth() const
{
	return AS_Base->GetHealth();
}

float ARxPlayerState::GetMaxHealth() const
{
	return AS_Base->GetMaxHealth();
}

float ARxPlayerState::GetHealthRegenRate() const
{
	return AS_Base->GetHealthRegenRate();
}

float ARxPlayerState::GetMana() const
{
	return AS_Base->GetMana();
}

float ARxPlayerState::GetMaxMana() const
{
	return AS_Base->GetMaxMana();
}

float ARxPlayerState::GetManaRegenRate() const
{
	return AS_Base->GetManaRegenRate();
}

float ARxPlayerState::GetStamina() const
{
	return AS_Base->GetStamina();
}

float ARxPlayerState::GetMaxStamina() const
{
	return AS_Base->GetMaxStamina();
}

float ARxPlayerState::GetStaminaRegenRate() const
{
	return AS_Base->GetStaminaRegenRate();
}

float ARxPlayerState::GetShield() const
{
	return AS_Base->GetShield();
}

float ARxPlayerState::GetMaxShield() const
{
	return AS_Base->GetMaxShield();
}

float ARxPlayerState::GetShieldRegenRate() const
{
	return AS_Base->GetShieldRegenRate();
}

float ARxPlayerState::GetArmor() const
{
	return AS_Base->GetArmor();
}

float ARxPlayerState::GetMoveSpeed() const
{
	return AS_Base->GetMoveSpeed();
}

int32 ARxPlayerState::GetCharacterLevel() const
{
	return AS_Base->GetCharacterLevel();
}

int32 ARxPlayerState::GetXP() const
{
	return AS_Base->GetXP();
}

int32 ARxPlayerState::GetXPBounty() const
{
	return AS_Base->GetXPBounty();
}

int32 ARxPlayerState::GetGold() const
{
	return AS_Base->GetGold();
}

int32 ARxPlayerState::GetGoldBounty() const
{
	return AS_Base->GetGoldBounty();
}

int32 ARxPlayerState::GetPrimaryClipAmmo() const
{
	AHeroCharacter* Hero = GetPawn<AHeroCharacter>();
	if (Hero)
	{
		return Hero->GetPrimaryClipAmmo();
	}

	return 0;
}

int32 ARxPlayerState::GetPrimaryReserveAmmo() const
{
	AHeroCharacter* Hero = GetPawn<AHeroCharacter>();
	if (Hero && Hero->GetCurrentWeapon() && AS_Ammo)
	{
		FGameplayAttribute Attribute = AS_Ammo->GetReserveAmmoAttributeFromTag(Hero->GetCurrentWeapon()->PrimaryAmmoType);
		if (Attribute.IsValid())
		{
			return AbilitySystemComponent->GetNumericAttribute(Attribute);
		}
	}

	return 0;
}

void ARxPlayerState::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		// Attribute change callbacks
		HealthChangedDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AS_Base->GetHealthAttribute()).AddUObject(this, &ThisClass::HealthChanged);

		// Tag change callbacks
		AbilitySystemComponent->RegisterGameplayTagEvent(TAG::State::KnockedDown, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::KnockDownTagChanged);
	}
}

void ARxPlayerState::HealthChanged(const FOnAttributeChangeData& Data)
{
	// Check for and handle knockdown and death
	AHeroCharacter* Hero = Cast<AHeroCharacter>(GetPawn());
	if (IsValid(Hero) && !IsAlive() && !AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::Dead))
	{
		if (Hero)
		{
			if (!AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::KnockedDown))
			{
				Hero->KnockDown();
			}
			else
			{
				Hero->FinishDying();
			}
		}
	}
}

void ARxPlayerState::KnockDownTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	AHeroCharacter* Hero = Cast<AHeroCharacter>(GetPawn());
	if (!IsValid(Hero))
	{
		return;
	}

	if (NewCount > 0)
	{
		Hero->PlayKnockDownEffects();
	}
	else if (NewCount < 1 && !AbilitySystemComponent->HasMatchingGameplayTag(TAG::State::Dead))
	{
		Hero->PlayReviveEffects();
	}
}
