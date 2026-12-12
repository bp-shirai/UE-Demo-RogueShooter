// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/RxCharacterMovementComponent.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"

#include "Character/RxCharacterBase.h"
#include "GAS/RxGameplayTags.h"

URxCharacterMovementComponent::URxCharacterMovementComponent()
{
    SprintSpeedMultiplier      = 1.4f;
    ADSSpeedMultiplier         = 0.55f;
    CrouchSpeedMultiplier      = 0.65;
    KnockedDownSpeedMultiplier = 0.4f;
}

float URxCharacterMovementComponent::GetMaxSpeed() const
{
    ARxCharacterBase* Owner = Cast<ARxCharacterBase>(GetOwner());
    if (!Owner)
    {
        UE_LOG(LogTemp, Error, TEXT("%s() No Owner"), *FString(__FUNCTION__));
        return Super::GetMaxSpeed();
    }

    if (!Owner->IsAlive())
    {
        return 0.0f;
    }

    const UAbilitySystemComponent* ASC = Owner->GetAbilitySystemComponent();

    // Don't move while interacting or being interacted on (revived)
    if (ASC && ASC->GetTagCount(TAG::State::Interacting) > ASC->GetTagCount(TAG::State::InteractingRemoval))
    {
        return 0.0f;
    }

    if (ASC && ASC->HasMatchingGameplayTag(TAG::State::KnockedDown))
    {
        return Owner->GetMoveSpeed() * KnockedDownSpeedMultiplier;
    }

    if (RequestToStartSprinting)
    {
        return Owner->GetMoveSpeed() * SprintSpeedMultiplier;
    }

    // ADS and crouch can happen simultanously, so we only return the slowest of the two (ADS) when both are requested
    if (RequestToStartADS)
    {
        return Owner->GetMoveSpeed() * ADSSpeedMultiplier;
    }

    if (RequestToStartCrouching)
    {
        return Owner->GetMoveSpeed() * CrouchSpeedMultiplier;
    }

    return Owner->GetMoveSpeed();
}

void URxCharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);

    // The Flags parameter contains the compressed input flags that are stored in the saved move.
    // UpdateFromCompressed flags simply copies the flags from the saved move into the movement component.
    // It basically just resets the movement component to the state when the move was made so it can simulate from there.
    RequestToStartSprinting = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;

    RequestToStartADS = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
}

FNetworkPredictionData_Client* URxCharacterMovementComponent::GetPredictionData_Client() const
{
    check(PawnOwner != NULL);

    if (!ClientPredictionData)
    {
        URxCharacterMovementComponent* MutableThis = const_cast<URxCharacterMovementComponent*>(this);

        MutableThis->ClientPredictionData                         = new FRxNetworkPredictionData_Client(*this);
        MutableThis->ClientPredictionData->MaxSmoothNetUpdateDist = 92.f;
        MutableThis->ClientPredictionData->NoSmoothNetUpdateDist  = 140.f;
    }

    return ClientPredictionData;
}

void URxCharacterMovementComponent::StartSprinting()
{
    RequestToStartSprinting = true;
}

void URxCharacterMovementComponent::StopSprinting()
{
    RequestToStartSprinting = false;
}

void URxCharacterMovementComponent::StartAimDownSights()
{
    RequestToStartADS = true;
}

void URxCharacterMovementComponent::StopAimDownSights()
{
    RequestToStartADS = false;
}

void URxCharacterMovementComponent::StartCrouching()
{
    RequestToStartCrouching = true;
}

void URxCharacterMovementComponent::StopCrouching()
{
    RequestToStartCrouching = false;
}

const FRxCharacterGroundInfo& URxCharacterMovementComponent::GetGroundInfo()
{
    if (!CharacterOwner || (GFrameCounter == CachedGroundInfo.LastUpdateFrame))
    {
        return CachedGroundInfo;
    }

    if (MovementMode == MOVE_Walking)
    {
        CachedGroundInfo.GroundHitResult = CurrentFloor.HitResult;
        CachedGroundInfo.GroundDistance  = 0.0f;
    }
    else
    {
        const UCapsuleComponent* CapsuleComp = CharacterOwner->GetCapsuleComponent();
        check(CapsuleComp);

        const float CapsuleHalfHeight            = CapsuleComp->GetUnscaledCapsuleHalfHeight();
        const ECollisionChannel CollisionChannel = (UpdatedComponent ? UpdatedComponent->GetCollisionObjectType() : ECC_Pawn);
        const FVector TraceStart(GetActorLocation());
        const FVector TraceEnd(TraceStart.X, TraceStart.Y, (TraceStart.Z - GroundTraceDistance - CapsuleHalfHeight));

        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LyraCharacterMovementComponent_GetGroundInfo), false, CharacterOwner);
        FCollisionResponseParams ResponseParam;
        InitCollisionParams(QueryParams, ResponseParam);

        FHitResult HitResult;
        GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, CollisionChannel, QueryParams, ResponseParam);

        CachedGroundInfo.GroundHitResult = HitResult;
        CachedGroundInfo.GroundDistance  = GroundTraceDistance;

        if (MovementMode == MOVE_NavWalking)
        {
            CachedGroundInfo.GroundDistance = 0.0f;
        }
        else if (HitResult.bBlockingHit)
        {
            CachedGroundInfo.GroundDistance = FMath::Max((HitResult.Distance - CapsuleHalfHeight), 0.0f);
        }
    }

    CachedGroundInfo.LastUpdateFrame = GFrameCounter;

    return CachedGroundInfo;
}

void URxCharacterMovementComponent::FRxSavedMove::Clear()
{
    Super::Clear();

    SavedRequestToStartSprinting = false;
    SavedRequestToStartADS       = false;
}

uint8 URxCharacterMovementComponent::FRxSavedMove::GetCompressedFlags() const
{
    uint8 Result = Super::GetCompressedFlags();

    if (SavedRequestToStartSprinting)
    {
        Result |= FLAG_Custom_0;
    }

    if (SavedRequestToStartADS)
    {
        Result |= FLAG_Custom_1;
    }

    return Result;
}

bool URxCharacterMovementComponent::FRxSavedMove::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const
{
    // Set which moves can be combined together. This will depend on the bit flags that are used.
    if (SavedRequestToStartSprinting != ((FRxSavedMove*)NewMove.Get())->SavedRequestToStartSprinting)
    {
        return false;
    }

    if (SavedRequestToStartADS != ((FRxSavedMove*)NewMove.Get())->SavedRequestToStartADS)
    {
        return false;
    }

    return Super::CanCombineWith(NewMove, Character, MaxDelta);
}

void URxCharacterMovementComponent::FRxSavedMove::SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
    Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);

    URxCharacterMovementComponent* CharacterMovement = Cast<URxCharacterMovementComponent>(Character->GetCharacterMovement());
    if (CharacterMovement)
    {
        SavedRequestToStartSprinting = CharacterMovement->RequestToStartSprinting;
        SavedRequestToStartADS       = CharacterMovement->RequestToStartADS;
    }
}

void URxCharacterMovementComponent::FRxSavedMove::PrepMoveFor(ACharacter* Character)
{
    Super::PrepMoveFor(Character);

    URxCharacterMovementComponent* CharacterMovement = Cast<URxCharacterMovementComponent>(Character->GetCharacterMovement());
    if (CharacterMovement)
    {
    }
}

URxCharacterMovementComponent::FRxNetworkPredictionData_Client::FRxNetworkPredictionData_Client(const UCharacterMovementComponent& ClientMovement)
    : Super(ClientMovement)
{
}

FSavedMovePtr URxCharacterMovementComponent::FRxNetworkPredictionData_Client::AllocateNewMove()
{
    return FSavedMovePtr(new FRxSavedMove());
}
