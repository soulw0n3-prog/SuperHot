#include "SuperHot/UI/CrosshairWidget.h"
#include "Kismet/GameplayStatics.h"

void UCrosshairWidget::OnCrosshairStateChanged(ECrosshairState NewState)
{
	ActiveState = NewState;

	if (CrosshairSwitcher)
	{
		CrosshairSwitcher->SetActiveWidgetIndex(static_cast<int32>(NewState));

		if (NewState != ECrosshairState::WeaponCooldown)
		{
			CurrentScale = PopScale;
			CrosshairSwitcher->SetRenderScale(FVector2D(CurrentScale, CurrentScale));

			CurrentAngle = 0.0f;
			CrosshairSwitcher->SetRenderTransformAngle(0.0f);
		}
	}
}

void UCrosshairWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!CrosshairSwitcher) return;

	if (!FMath::IsNearlyEqual(CurrentScale, 1.0f, 0.001f))
	{
		CurrentScale = FMath::FInterpTo(CurrentScale, 1.0f, InDeltaTime, ScaleInterpSpeed);
		CrosshairSwitcher->SetRenderScale(FVector2D(CurrentScale, CurrentScale));
	}

	if (ActiveState == ECrosshairState::WeaponCooldown && CooldownDuration > 0.0f)
	{
		float TimeDilation = UGameplayStatics::GetGlobalTimeDilation(GetWorld());
		float GameDeltaTime = InDeltaTime * TimeDilation;

		float SpinSpeed = CooldownTargetAngle / CooldownDuration;
		CurrentAngle = FMath::Clamp(CurrentAngle + (SpinSpeed * GameDeltaTime), 0.0f, CooldownTargetAngle);

		CrosshairSwitcher->SetRenderTransformAngle(CurrentAngle);
	}
}