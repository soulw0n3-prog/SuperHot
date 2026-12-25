// Fill out your copyright notice in the Description page of Project Settings.


#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTDecorator_CanShootTarget.generated.h"

UCLASS()
class SUPERHOT_API UBTDecorator_CanShootTarget : public UBTDecorator
{
	GENERATED_BODY()

public:
	UBTDecorator_CanShootTarget();

protected:
	UPROPERTY(EditAnywhere, Category = "Combat") float MaxDistance;

	UPROPERTY(EditAnywhere, Category = "Combat") bool bRequireFullVisibility = true;

	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;
};