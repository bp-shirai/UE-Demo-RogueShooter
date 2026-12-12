
#pragma once

#include "Engine/EngineTypes.h"
#include "GameplayEffectTypes.h"
#include "Abilities/GameplayAbilityTargetTypes.h"

#include "RxGameplayEffectTypes.generated.h"

/**
 * Data structure that stores an instigator and related data, such as positions and targets
 * Games can subclass this structure and add game-specific information
 * It is passed throughout effect execution so it is a great place to track transient information about an execution
 */
USTRUCT()
struct ROGUECORE_API FRxGameplayEffectContext : public FGameplayEffectContext
{
    GENERATED_BODY()

public:
    virtual FGameplayAbilityTargetDataHandle GetTargetData()
    {
        return TargetData;
    }

    virtual void AddTargetData(const FGameplayAbilityTargetDataHandle& TargetDataHandle)
    {
        TargetData.Append(TargetDataHandle);
    }

    /**
     * Functions that subclasses of FGameplayEffectContext need to override
     */

    virtual UScriptStruct* GetScriptStruct() const override
    {
        return FRxGameplayEffectContext::StaticStruct();
    }

    virtual FRxGameplayEffectContext* Duplicate() const override
    {
        FRxGameplayEffectContext* NewContext = new FRxGameplayEffectContext();
        *NewContext                          = *this;
        NewContext->AddActors(Actors);
        if (GetHitResult())
        {
            // Does a deep copy of the hit result
            NewContext->AddHitResult(*GetHitResult(), true);
        }
        // Shallow copy of TargetData, is this okay?
        NewContext->TargetData.Append(TargetData);
        return NewContext;
    }

    virtual bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess) override;

protected:
    FGameplayAbilityTargetDataHandle TargetData;
};

template <>
struct TStructOpsTypeTraits<FRxGameplayEffectContext> : public TStructOpsTypeTraitsBase2<FRxGameplayEffectContext>
{
    enum
    {
        WithNetSerializer = true,
        WithCopy          = true // Necessary so that TSharedPtr<FHitResult> Data is copied around
    };
};
