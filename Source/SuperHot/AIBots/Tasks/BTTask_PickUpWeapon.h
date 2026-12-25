// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_PickUpWeapon.generated.h"

UCLASS()
class SUPERHOT_API UBTTask_PickUpWeapon : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_PickUpWeapon();


protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;

    UFUNCTION() void OnWeaponDestroyed(AActor* DestroyedActor);


    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector WeaponKey;

private:
    UFUNCTION()
    void HandlePickUpNotify(FName NotifyName, const FBranchingPointNotifyPayload& Payload);

    UPROPERTY()
    UBehaviorTreeComponent* CachedOwnerComp;

    UPROPERTY()
    AActor* CachedWeaponActor;
};