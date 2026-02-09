// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Navigation/NeonNavigationCommon.h"

namespace NeonNavigationCommon
{
	dtReal dtRealDistancePtSegSqr(const dtReal* pt, const dtReal* p, const dtReal* q)
	{
		dtReal seg[3], toPt[3], closest[3];
		dtRealSub(seg, q, p);
		dtRealSub(toPt, pt, p);

		const dtReal d1 = dtRealdot(toPt, seg);
		const dtReal d2 = dtRealdot(seg, seg);
		if (d1 <= 0)
		{
			dtRealCopy(closest, p);
		}
		else if (d2 <= d1)
		{
			dtRealCopy(closest, q);
		}
		else
		{
			dtRealMad(closest, p, seg, d1 / d2);
		}

		dtRealSub(toPt, closest, pt);
		return dtRealLenSqr(toPt);
	}
}
