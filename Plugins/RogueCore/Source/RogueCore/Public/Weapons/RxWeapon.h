
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpec.h"
#include "GameplayTagContainer.h"

#include "RogueCoreTypes.h"

#include "RxWeapon.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponAmmoChangedDelegate, int32, OldValue, int32, NewValue);

class ATA_LineTrace;
class ATA_LineTraceWithBloom;
class ATA_SphereTrace;
class AHeroCharacter;
class UAnimMontage;
class URxAbilitySystemComponent;
class URxGameplayAbility;
class UPaperSprite;
class USkeletalMeshComponent;
class UAnimInstance;

UCLASS(Blueprintable, BlueprintType)
class ROGUECORE_API ARxWeapon : public AActor, public IAbilitySystemInterface
{
    GENERATED_BODY()

public:
    // Sets default values for this actor's properties
    ARxWeapon();

protected:
    virtual void Tick(float DeltaTime) override;

public:
    // Whether or not to spawn this weapon with collision enabled (pickup mode).
    // Set to false when spawning directly into a player's inventory or true when spawning into the world in pickup
    // mode.
    UPROPERTY(BlueprintReadWrite)
    bool bSpawnWithCollision;

    // This tag is primarily used by the first person Animation Blueprint to determine which animations to play
    // (Rifle vs Rocket Launcher)
    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GAS|Weapon")
    FGameplayTag WeaponTag;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GAS|Weapon")
    FGameplayTagContainer RestrictedPickupTags;

    // UI HUD Primary Icon when equipped. Using Sprites because of the texture atlas from ShooterGame.
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    UPaperSprite* PrimaryIcon;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    UPaperSprite* SecondaryIcon;

    // UI HUD Primary Clip Icon when equipped
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    UPaperSprite* PrimaryClipIcon;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    UPaperSprite* SecondaryClipIcon;

    UPROPERTY(BlueprintReadWrite, VisibleInstanceOnly, Category = "GAS|Weapon")
    FGameplayTag FireMode;
    FGameplayTag FullAutoFireMode;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GAS|Weapon")
    FGameplayTag PrimaryAmmoType;

    UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "GAS|Weapon")
    FGameplayTag SecondaryAmmoType;

    // Things like fire mode for rifle
    UPROPERTY(BlueprintReadWrite, VisibleInstanceOnly, Category = "GAS|Weapon")
    FText StatusText;

    UPROPERTY(BlueprintAssignable, Category = "GAS|Weapon")
    FWeaponAmmoChangedDelegate OnPrimaryClipAmmoChanged;

    UPROPERTY(BlueprintAssignable, Category = "GAS|Weapon")
    FWeaponAmmoChangedDelegate OnMaxPrimaryClipAmmoChanged;

    UPROPERTY(BlueprintAssignable, Category = "GAS|Weapon")
    FWeaponAmmoChangedDelegate OnSecondaryClipAmmoChanged;

    UPROPERTY(BlueprintAssignable, Category = "GAS|Weapon")
    FWeaponAmmoChangedDelegate OnMaxSecondaryClipAmmoChanged;

    // Implement IAbilitySystemInterface
    virtual class UAbilitySystemComponent* GetAbilitySystemComponent() const override;

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "GAS|Weapon")
    virtual USkeletalMeshComponent* GetWeaponMesh1P() const;

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "GAS|Weapon")
    virtual USkeletalMeshComponent* GetWeaponMesh3P() const;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    virtual void PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker) override;

    void SetOwningCharacter(AHeroCharacter* InOwningCharacter);

    // Pickup on touch
    virtual void NotifyActorBeginOverlap(class AActor* Other) override;

    // Called when the player equips this weapon
    virtual void Equip();

    // Called when the player unequips this weapon
    virtual void UnEquip();

    virtual void AddAbilities();

    virtual void RemoveAbilities();

    virtual int32 GetAbilityLevel(ERxAbilityInputID AbilityID);

    // Resets things like fire mode to default
    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual void ResetWeapon();

    UFUNCTION(NetMulticast, Reliable)
    void OnDropped(FVector NewLocation);
    virtual void OnDropped_Implementation(FVector NewLocation);
    virtual bool OnDropped_Validate(FVector NewLocation);

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual int32 GetPrimaryClipAmmo() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual int32 GetMaxPrimaryClipAmmo() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual int32 GetSecondaryClipAmmo() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual int32 GetMaxSecondaryClipAmmo() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual void SetPrimaryClipAmmo(int32 NewPrimaryClipAmmo);

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual void SetMaxPrimaryClipAmmo(int32 NewMaxPrimaryClipAmmo);

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual void SetSecondaryClipAmmo(int32 NewSecondaryClipAmmo);

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual void SetMaxSecondaryClipAmmo(int32 NewMaxSecondaryClipAmmo);

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    TSubclassOf<class UHUDReticle> GetPrimaryHUDReticleClass() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    virtual bool HasInfiniteAmmo() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Animation")
    UAnimMontage* GetEquip1PMontage() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Animation")
    UAnimMontage* GetEquip3PMontage() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Audio")
    class USoundCue* GetPickupSound() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Weapon")
    FText GetDefaultStatusText() const;

    // Getter for LineTraceTargetActor. Spawns it if it doesn't exist yet.
    UFUNCTION(BlueprintCallable, Category = "GAS|Targeting")
    ATA_LineTrace* GetLineTraceTargetActor();

    UFUNCTION(BlueprintCallable, Category = "GAS|Targeting")
    ATA_LineTraceWithBloom* GetLineTraceWithBloomTargetActor();

    // Getter for SphereTraceTargetActor. Spawns it if it doesn't exist yet.
    UFUNCTION(BlueprintCallable, Category = "GAS|Targeting")
    ATA_SphereTrace* GetSphereTraceTargetActor();

    FVector GetADSOffset() const;

protected:
    UPROPERTY()
    URxAbilitySystemComponent* AbilitySystemComponent;

    // How much ammo in the clip the gun starts with
    UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_PrimaryClipAmmo, Category = "GAS|Weapon|Ammo")
    int32 PrimaryClipAmmo;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_MaxPrimaryClipAmmo, Category = "GAS|Weapon|Ammo")
    int32 MaxPrimaryClipAmmo;

    // How much ammo in the clip the gun starts with. Used for things like rifle grenades.
    UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_SecondaryClipAmmo, Category = "GAS|Weapon|Ammo")
    int32 SecondaryClipAmmo;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_MaxSecondaryClipAmmo,
              Category = "GAS|Weapon|Ammo")
    int32 MaxSecondaryClipAmmo;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Weapon|Ammo")
    bool bInfiniteAmmo;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|UI")
    TSubclassOf<class UHUDReticle> PrimaryHUDReticleClass;

    UPROPERTY()
    ATA_LineTrace* LineTraceTargetActor;

    UPROPERTY()
    ATA_LineTraceWithBloom* LineTraceWithBloomTargetActor;

    UPROPERTY()
    ATA_SphereTrace* SphereTraceTargetActor;

    // Collision capsule for when weapon is in pickup mode
    UPROPERTY(VisibleAnywhere)
    class UCapsuleComponent* CollisionComp;

    UPROPERTY(VisibleAnywhere, Category = "GAS|Weapon")
    USkeletalMeshComponent* WeaponMesh1P;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Weapon")
    TSubclassOf<UAnimInstance> WeaponAnimLinkLayer1P;

    UPROPERTY(VisibleAnywhere, Category = "GAS|Weapon")
    USkeletalMeshComponent* WeaponMesh3P;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Weapon")
    TSubclassOf<UAnimInstance> WeaponAnimLinkLayer3P;

    // How much to offset the viewmodel to align to the center of the camera when adsing
    UPROPERTY(EditDefaultsOnly, Category = "GAS|Weapon")
    FVector ADSOffset;

    // Relative Location of weapon 3P Mesh when in pickup mode
    // 1P weapon mesh is invisible so it doesn't need one
    UPROPERTY(EditDefaultsOnly, Category = "GAS|Weapon")
    FVector WeaponMesh3PickupRelativeLocation;

    // Relative Location Offset of the offset root
    // This is only necessary because right now, I'm using first person animations from all over around the
    // internet/marketplace so they are not consistent in how the character hierarchy and viewport location are setup.
    // This offset will fixes that for each weapon
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Weapon")
    FVector OffsetRootLocationOffset;

    // Relative Location of weapon 1P Mesh when equipped
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Weapon")
    FVector WeaponMesh1PEquippedRelativeLocation;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Weapon")
    FRotator WeaponMesh1PEquippedRelativeRotation = FRotator{0.f, 0.f, -90.f};

    // Relative Location of weapon 3P Mesh when equipped
    UPROPERTY(EditDefaultsOnly, Category = "GAS|Weapon")
    FVector WeaponMesh3PEquippedRelativeLocation;

    UPROPERTY(EditDefaultsOnly, Category = "GAS|Weapon")
    FRotator WeaponMesh3PEquippedRelativeRotation = FRotator{0.f, 0.f, -90.f};

    UPROPERTY(BlueprintReadOnly, Replicated, Category = "GASWeapon")
    AHeroCharacter* OwningCharacter;

    UPROPERTY(EditAnywhere, Category = "GAS|Weapon")
    TArray<TSubclassOf<URxGameplayAbility>> Abilities;

    UPROPERTY(BlueprintReadOnly, Category = "GAS|Weapon")
    TArray<FGameplayAbilitySpecHandle> AbilitySpecHandles;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "GAS|Weapon")
    FGameplayTag DefaultFireMode;

    // Things like fire mode for rifle
    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Weapon")
    FText DefaultStatusText;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GAS|Animation")
    UAnimMontage* Equip1PMontage;

    UPROPERTY(BlueprintReadonly, EditAnywhere, Category = "GAS|Animation")
    UAnimMontage* Equip3PMontage;

    // Sound played when player picks it up
    UPROPERTY(EditDefaultsOnly, Category = "GAS|Audio")
    class USoundCue* PickupSound;

    // Cache tags
    // FGameplayTag WeaponPrimaryInstantAbilityTag;
    // FGameplayTag WeaponSecondaryInstantAbilityTag;
    // FGameplayTag WeaponAlternateInstantAbilityTag;
    // FGameplayTag WeaponIsFiringTag;

    virtual void BeginPlay() override;
    virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

    // Called when the player picks up this weapon
    virtual void PickUpOnTouch(AHeroCharacter* InCharacter);

    UFUNCTION()
    virtual void OnRep_PrimaryClipAmmo(int32 OldPrimaryClipAmmo);

    UFUNCTION()
    virtual void OnRep_MaxPrimaryClipAmmo(int32 OldMaxPrimaryClipAmmo);

    UFUNCTION()
    virtual void OnRep_SecondaryClipAmmo(int32 OldSecondaryClipAmmo);

    UFUNCTION()
    virtual void OnRep_MaxSecondaryClipAmmo(int32 OldMaxSecondaryClipAmmo);

    /////////////////////////////////// Destiny-like Recoil
    UFUNCTION(BlueprintCallable, Category = "GAS|Recoil")
    float SampleRecoilDirection(float x);

    UPROPERTY(EditAnywhere, BlueprintReadWrite,
              Category = "GAS|Recoil") // might want to make this a part of attribute set?
    float RecoilStat = 70.f;

    UFUNCTION(BlueprintCallable, Category = "GAS|Recoil")
    void StartRecoil();
    bool bIsRecoilActive;

    UPROPERTY(EditAnywhere)
    float BaseRecoilPitchForce = 8.f;
    float InitialRecoilPitchForce;
    float RecoilPitchDamping;
    float RecoilPitchVelocity;

    UPROPERTY(EditAnywhere)
    float BaseRecoilYawForce = 8.f;
    float InitialRecoilYawForce;
    float RecoilYawDamping;
    float RecoilYawVelocity;

    UFUNCTION(BlueprintCallable, Category = "GAS|Recoil")
    void StartRecoilRecovery();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    float TargetingSpreadMax = 5.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    float TargetingSpreadMaxADS = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    float TargetingSpreadIncrement = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    float BaseSpread = 1.f;
    UPROPERTY(BlueprintReadOnly, Category = "GAS|Recoil")
    float CurrentTargetingSpread = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    float SpreadIncrementADSMod = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    float SpreadRecoveryInterpSpeed = 20.f;
    // UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    // float SpreadRecoveryInterpSpeedAiming = 35.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil")
    bool bIsUseADSStabilizer = true;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Recoil", meta = (EditCondition = "bIsUseADSStabilizer"))
    float MaxADSHeat     = 10.f;
    float CurrentADSHeat = 0.f;

    // When the heat value reaches its peak, this value (0 - 100 percent) is the amount to reduce the recoil
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GAS|Recoil", meta = (EditCondition = "bIsUseADSStabilizer"))
    float ADSHeatModifierMax = 0.75;

public:
    bool bIsRecoilPitchRecoveryActive;
    bool bIsRecoilYawRecoveryActive;

    UPROPERTY(BlueprintReadWrite, Category = "GAS|Recoil")
    bool bIsRecoilNeutral = true;

    UPROPERTY(BlueprintReadWrite, Category = "GAS|Recoil")
    bool bUpdateRecoilPitchCheckpointInNextShot = false;

    UPROPERTY(BlueprintReadWrite, Category = "GAS|Recoil")
    bool bUpdateRecoilYawCheckpointInNextShot = false;

    UPROPERTY(BlueprintReadWrite, Category = "GAS|Recoil")
    FRotator RecoilCheckpoint;

    UFUNCTION(BlueprintCallable, Category = "GAS|Recoil")
    void IncrementSpread();

    UFUNCTION(BlueprintCallable, Category = "GAS|Recoil")
    float GetCurrentSpread() const;

    UFUNCTION(BlueprintCallable, Category = "GAS|Recoil")
    void ResetADSHeat();
};
