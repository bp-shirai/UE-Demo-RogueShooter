// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"

#include "GAS/Interfaces/RxDamageable.h"
#include "RogueCoreTypes.h"

#include "RxCharacterBase.generated.h"

class UGameplayEffect;
class UAbilitySystemComponent;
class URxAbilitySystemComponent;
class URxGameplayAbility;
class UAS_Base;
class UMotionWarpingComponent;
class UFloatingStatusBar;
class UDamageTextComponent;
class UDamageMarkerComponent;
class UKillMarkerComponent;
class UHUDDamageIndicator;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterBaseHitReact, ERxHitReactDirection, Direction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterDied, ARxCharacterBase*, Character);

USTRUCT(BlueprintType)
struct FRxDamageNumber
{
    GENERATED_BODY()

    float DamageAmount;
    FVector HitLocation;
    FGameplayTagContainer Tags;

    FRxDamageNumber() {}
    FRxDamageNumber(float InDamageAmount, FVector InHitLocation, FGameplayTagContainer InTags)
        : DamageAmount(InDamageAmount), HitLocation(InHitLocation), Tags(InTags) {}
};

USTRUCT(BlueprintType)
struct FRxKillMarker
{
    GENERATED_BODY()

    FVector KilledLocation;
    FGameplayTagContainer Tags;

    FRxKillMarker() {}
    FRxKillMarker(FVector InKilledLocation, FGameplayTagContainer InTags)
        : KilledLocation(InKilledLocation), Tags(InTags) {}
};

USTRUCT(BlueprintType)
struct FRxDamageIndicator
{
    GENERATED_BODY()

    FVector SourceLocation;

    FRxDamageIndicator() {}
    FRxDamageIndicator(FVector InSourceLocation) : SourceLocation(InSourceLocation) {}
};

/**
 * The base Character class for the game. Everything with an AbilitySystemComponent in this game will inherit from this class.
 * This class should not be instantiated and instead subclassed.
 */
UCLASS()
class ROGUECORE_API ARxCharacterBase : public ACharacter, public IAbilitySystemInterface, public IRxDamageable
{
    GENERATED_BODY()

public:
    ARxCharacterBase(const FObjectInitializer& ObjectInitializer);

    UPROPERTY(BlueprintAssignable, Category = "GAS|Character")
    FOnCharacterDied OnCharacterDied;

    // Implement IAbilitySystemInterface
    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character")
    virtual bool IsAlive() const;

    // Switch on AbilityID to return individual ability levels.
    UFUNCTION(BlueprintCallable, Category = "GAS|Character")
    virtual int32 GetAbilityLevel(ERxAbilityInputID AbilityID) const;

    // Removes all CharacterAbilities. Can only be called by the Server. Removing on the Server will remove from Client too.
    virtual void RemoveCharacterAbilities();

    virtual void Die();

    UFUNCTION(BlueprintCallable, Category = "GAS|Character")
    virtual void FinishDying();

    virtual void AddDamageNumber(float Damage, FGameplayTagContainer DamageNumberTags, FVector HitLocation);
    virtual void AddKillMarker(FGameplayTagContainer KillMarkerTags, FVector KillLocation);
    virtual void AddDamageIndicator(FVector SourceLocation);

    // I moved perspective up the base because even a minion pawn or tank pawn etc might have a perspective before and as you possess them.
    UFUNCTION(BlueprintCallable, Category = "GAS|Character")
    virtual bool IsInFirstPersonPerspective() const;

    /**
     * Getters for attributes from GSAttributeSetBase
     **/

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    int32 GetCharacterLevel() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetHealth() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetMaxHealth() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetMana() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetMaxMana() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetStamina() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetMaxStamina() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetShield() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetMaxShield() const;

    // Gets the Current value of MoveSpeed
    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetMoveSpeed() const;

    // Gets the Base value of MoveSpeed
    UFUNCTION(BlueprintCallable, Category = "GAS|Character|Attributes")
    float GetMoveSpeedBaseValue() const;

    //////////////////////// Hit React
    // Set the Hit React direction
    UPROPERTY(BlueprintAssignable, Category = "GAS|Character")
    FOnCharacterBaseHitReact ShowHitReact;

    UFUNCTION(BlueprintCallable, Category = "GAS|Character")
    ERxHitReactDirection GetHitReactDirection(const FVector& ImpactPoint);

    UFUNCTION(NetMulticast, Reliable, WithValidation)
    virtual void PlayHitReact(FGameplayTag HitDirection, AActor* DamageCauser);

    /**
     * Damageable interface
     */

    /**
     * This Character can be taken down by other heroes when:
     * HP is less than 25% - to knock them down
     */
    virtual bool IsAvailableForTakedown_Implementation(UPrimitiveComponent* TakedownComponent) const override;

    /**
     * How long to takedown with this player:
     * should be instant
     */
    virtual float GetTakedownDuration_Implementation(UPrimitiveComponent* TakedownComponent) const override;

    /**
     * takedown:
     * activate takedown GA (plays animation)
     */
    virtual void PreTakedown_Implementation(AActor* Takedowner, UPrimitiveComponent* TakedownComponent) override;

    /**
     * takedown:
     * apply takedown GE
     */
    virtual void PostTakedown_Implementation(AActor* Takedowner, UPrimitiveComponent* TakedownComponent) override;

    virtual void GetPreTakedownSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* TakedownComponent) const override;

    /**
     * Cancel takedown:
     * takedown - cancel takedown ability
     */
    virtual void CancelTakedown_Implementation(UPrimitiveComponent* TakedownComponent) override;

    /**
     * Get the delegate for this Actor canceling takedown:
     * cancel being taken down if killed
     */
    FSimpleMulticastDelegate* GetTargetCancelTakedownDelegate(UPrimitiveComponent* TakedownComponent) override;
    FSimpleMulticastDelegate TakedownCanceledDelegate;

    virtual bool IsStatusBarAvailable_Implementation() const override;
    virtual void FadeInStatusBar_Implementation() const override;
    virtual void FadeOutStatusBar_Implementation() const override;

protected:
    TArray<FRxDamageNumber> DamageNumberQueue;
    FTimerHandle DamageNumberTimer;

    TArray<FRxKillMarker> KillMarkerQueue;
    FTimerHandle KillMarkerTimer;

    TArray<FRxDamageIndicator> DamageIndicatorQueue;
    FTimerHandle DamageIndicatorTimer;

    // Reference to the ASC. It will live on the PlayerState or here if the character doesn't have a PlayerState.
    UPROPERTY()
    TObjectPtr<URxAbilitySystemComponent> AbilitySystemComponent;

    UPROPERTY(BlueprintReadOnly, Category = "GAS|Character")
    TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;

    // Reference to the AttributeSetBase. It will live on the PlayerState or here if the character doesn't have a PlayerState.
    UPROPERTY()
    TObjectPtr<UAS_Base> AS_Base;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Character")
    FText CharacterName;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Animation")
    TObjectPtr<UAnimMontage> AM_Revive;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Animation")
    TObjectPtr<UAnimMontage> AM_Death;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Animation")
    TObjectPtr<UAnimMontage> AM_Stun;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Takedown")
    bool bCanEverBeTakenDown;

    // UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GASShooter|Audio")
    // class USoundBase* DeathSound;

    UPROPERTY(BlueprintReadOnly, Category = "GAS|Camera")
    bool bIsFirstPersonPerspective;

    // Default abilities for this Character. These will be removed on Character death and regiven if Character respawns.
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Abilities")
    TArray<TSubclassOf<URxGameplayAbility>> CharacterAbilities;

    // Default attributes for a character for initializing on spawn/respawn.
    // This is an instant GE that overrides the values for attributes that get reset on spawn/respawn.
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Abilities")
    TSubclassOf<UGameplayEffect> DefaultAttributes;

    // These effects are only applied one time on startup
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Abilities")
    TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Abilities")
    TSubclassOf<UGameplayEffect> TakendownEffect;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GAS|UI")
    TSubclassOf<UFloatingStatusBar> UIFloatingStatusBarClass;

    UPROPERTY()
    TObjectPtr<class UFloatingStatusBar> UIFloatingStatusBar;

    UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "GAS|UI")
    TObjectPtr<class UWidgetComponent> UIFloatingStatusBarComponent;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    TSubclassOf<UDamageTextComponent> DamageNumberClass;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    TSubclassOf<UDamageMarkerComponent> DamageMarkerClass;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    TSubclassOf<UKillMarkerComponent> KillMarkerClass;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    TSubclassOf<UHUDDamageIndicator> DamageIndicatorClass;

    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

    // Grant abilities on the Server. The Ability Specs will be replicated to the owning client.
    virtual void AddCharacterAbilities();

    // Initialize the Character's attributes. Must run on Server but we run it on Client too
    // so that we don't have to wait. The Server's replication to the Client won't matter since
    // the values should be the same.
    virtual void InitializeAttributes();

    virtual void AddStartupEffects();

    virtual void ShowDamageNumber();

    virtual void ShowKillMarker();

    virtual void ShowDamageIndicator();

    /**
     * Setters for Attributes. Only use these in special cases like ReSpawning, otherwise use a GE to change Attributes.
     * These change the Attribute's Base Value.
     */

    virtual void SetHealth(float Health);
    virtual void SetMana(float Mana);
    virtual void SetStamina(float Stamina);
    virtual void SetShield(float Shield);
};
