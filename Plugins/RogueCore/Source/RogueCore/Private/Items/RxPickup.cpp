
#include "Items/RxPickup.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"

#include "RogueCoreTypes.h"
#include "GAS/RxAbilitySystemGlobals.h"
#include "GAS/Abilities/RxGameplayAbility.h"
#include "GAS/RxGameplayTags.h"
#include "Character/RxCharacterBase.h"

// Sets default values
ARxPickup::ARxPickup()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates                   = true;
    bIsActive                     = true;
    bCanRespawn                   = true;
    RespawnTime                   = 5.0f;

    CollisionComp = CreateDefaultSubobject<UCapsuleComponent>(FName("CollisionComp"));
    CollisionComp->InitCapsuleSize(40.0f, 50.0f);
    CollisionComp->SetCollisionObjectType(COLLISION_PICKUP);
    CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CollisionComp->SetCollisionResponseToAllChannels(ECR_Ignore);
    CollisionComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    RootComponent = CollisionComp;

    RestrictedPickupTags.AddTag(TAG::State::Dead);
    RestrictedPickupTags.AddTag(TAG::State::KnockedDown);
}

void ARxPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ThisClass, bIsActive);
    DOREPLIFETIME(ThisClass, PickedUpBy);
}

void ARxPickup::NotifyActorBeginOverlap(AActor* Other)
{
    if (GetLocalRole() == ROLE_Authority && Other && Other != this)
    {
        PickupOnTouch(Cast<ARxCharacterBase>(Other));
    }
}

bool ARxPickup::CanBePickedUp(ARxCharacterBase* TestCharacter) const
{
    return bIsActive && TestCharacter && TestCharacter->IsAlive() && IsValidChecked(this) &&
           !TestCharacter->GetAbilitySystemComponent()->HasAnyMatchingGameplayTags(RestrictedPickupTags) &&
           K2_CanBePickedUp(TestCharacter);
}

bool ARxPickup::K2_CanBePickedUp_Implementation(ARxCharacterBase* TestCharacter) const
{
    return true;
}

void ARxPickup::PickupOnTouch(ARxCharacterBase* Pawn)
{
    if (CanBePickedUp(Pawn))
    {
        GivePickupTo(Pawn);
        PickedUpBy = Pawn;
        bIsActive  = false;
        OnPickedUp();

        if (bCanRespawn && RespawnTime > 0.0f)
        {
            GetWorldTimerManager().SetTimer(TimerHandle_RespawnPickup, this, &ThisClass::RespawnPickup, RespawnTime, false);
        }
        else
        {
            Destroy();
        }
    }
}

void ARxPickup::GivePickupTo(ARxCharacterBase* Pawn)
{
    UAbilitySystemComponent* ASC = Pawn->GetAbilitySystemComponent();

    if (!ASC)
    {
        UE_LOG(LogTemp, Error, TEXT("%s Pawn's ASC is null."), *FString(__FUNCTION__));
        return;
    }

    for (TSubclassOf<URxGameplayAbility> AbilityClass : AbilityClasses)
    {
        if (!AbilityClass)
        {
            continue;
        }

        FGameplayAbilitySpec AbilitySpec = FGameplayAbilitySpec(
            AbilityClass, 1, static_cast<int32>(AbilityClass.GetDefaultObject()->AbilityInputID), this);
        ASC->GiveAbilityAndActivateOnce(AbilitySpec);
    }

    FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
    EffectContext.AddSourceObject(this);

    for (TSubclassOf<UGameplayEffect> EffectClass : EffectClasses)
    {
        if (!EffectClass)
        {
            continue;
        }

        FGameplayEffectSpecHandle NewHandle = ASC->MakeOutgoingSpec(EffectClass, Pawn->GetCharacterLevel(), EffectContext);

        if (NewHandle.IsValid())
        {
            ASC->ApplyGameplayEffectSpecToSelf(*NewHandle.Data.Get());
        }
    }
}

void ARxPickup::OnPickedUp()
{
    K2_OnPickedUp();

    if (PickupSound && PickedUpBy.IsValid())
    {
        UGameplayStatics::SpawnSoundAttached(PickupSound, PickedUpBy.Get()->GetRootComponent());
    }
}

void ARxPickup::RespawnPickup()
{
    bIsActive = true;
    // PickedUpBy = NULL;
    PickedUpBy.Reset();

    OnRespawned();

    TSet<AActor*> OverlappingPawns;
    GetOverlappingActors(OverlappingPawns, ARxCharacterBase::StaticClass());

    for (AActor* OverlappingPawn : OverlappingPawns)
    {
        PickupOnTouch(CastChecked<ARxCharacterBase>(OverlappingPawn));
    }
}

void ARxPickup::OnRespawned()
{
    K2_OnRespawned();
}

void ARxPickup::OnRep_IsActive()
{
    if (bIsActive)
    {
        OnRespawned();
    }
    else
    {
        OnPickedUp();
    }
}
