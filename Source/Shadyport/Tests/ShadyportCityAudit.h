#pragma once

#include "CoreMinimal.h"

class UWorld;

// Development only. -CityAudit walks every heist, shop, quay and parking stop of the open city.
namespace ShadyportCityAudit { void Run(UWorld& World); }
