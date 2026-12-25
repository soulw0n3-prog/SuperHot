#include "BTService_AimLead.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

UBTService_AimLead::UBTService_AimLead()
{
	NodeName = "Aim Lead Tracking Service";

	Interval = 0.0f;
	RandomDeviation = 0.0f;
}

void UBTService_AimLead::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIC = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (AIC && Blackboard)
	{
		FVector TargetLocation = Blackboard->GetValueAsVector(TEXT("PredictedAimLocation"));

		if (TargetLocation.IsZero())
		{
			APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
			if (PlayerPawn)
			{
				TargetLocation = PlayerPawn->GetActorLocation();
			}
		}

		DrawDebugSphere(GetWorld(), TargetLocation, 20.0f, 8, FColor::Red, false, -1.0f, 0, 2.0f);

		AIC->SetFocalPoint(TargetLocation, EAIFocusPriority::Gameplay);
	}
}
