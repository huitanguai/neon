#include "FirePointBase.h"

AFirePointBase::AFirePointBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
}

FNeonDamageResult AFirePointBase::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	return OnReceiveDamage(DamageContext);
}

FNeonDamageResult AFirePointBase::OnReceiveDamage_Implementation(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult DamageResult;
	return DamageResult;
}