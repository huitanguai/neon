// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonDamageHandlerInterface.h"


// Add default functionality here for any INeonDamageHandlerInterface functions that are not pure virtual.

ANeonDamageableActorBase::ANeonDamageableActorBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
}

FNeonDamageResult ANeonDamageableActorBase::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	return OnReceiveDamage(DamageContext);
}

FNeonDamageResult ANeonDamageableActorBase::OnReceiveDamage_Implementation(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult DamageResult;
	return DamageResult;
}