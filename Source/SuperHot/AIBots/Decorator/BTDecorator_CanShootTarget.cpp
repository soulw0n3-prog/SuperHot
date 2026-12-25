#include "BTDecorator_CanShootTarget.h"
#include "AIController.h"
#include "Kismet/GameplayStatics.h"
#include "SuperHot/AIBots/BotCharacter.h"

UBTDecorator_CanShootTarget::UBTDecorator_CanShootTarget()
{
	NodeName = "Can See Player In Range";
	bNotifyTick = true;

	MaxDistance = 1000.0f;
}

bool UBTDecorator_CanShootTarget::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return false;
	}

	ABotCharacter* Bot = Cast<ABotCharacter>(AIController->GetPawn());
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(Bot, 0);

	if (!Bot || !PlayerPawn)
	{
		return false;
	}

	const float DistanceSq = FVector::DistSquared(Bot->GetActorLocation(), PlayerPawn->GetActorLocation());
	if (DistanceSq > FMath::Square(MaxDistance))
	{
		return false;
	}

	return Bot->CanSeeTargetFromWeapon(PlayerPawn, bRequireFullVisibility, -1.0f);
}

void UBTDecorator_CanShootTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	OwnerComp.RequestExecution(this);
}

FString UBTDecorator_CanShootTarget::GetStaticDescription() const
{
	return FString::Printf(TEXT("Player Dist <= %.0f & CanSeeTarget"), MaxDistance);
}