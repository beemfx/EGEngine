// (c) 2020 Beem Media.

#include "EGTween.h"

template<>
void EGTween<eg_transform>::ApplyTransitionTime( eg_real NormalizedTransition )
{
	CurrentValue = eg_transform::Lerp( StartValue , EndValue , NormalizedTransition );
}
