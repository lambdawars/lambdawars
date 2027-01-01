//====== Lambda AI Works ======================================================//
//
// Third-person possession crosshair.
//
//=============================================================================//

#ifndef POSSESSION_CROSSHAIR_H
#define POSSESSION_CROSSHAIR_H
#ifdef _WIN32
#pragma once
#endif

// True while the local player is possessing a unit in third person.
// The stock crosshair stays at screen center, so it is hidden then and
// this one is drawn on the first-person aim point instead.
bool PossessionCrosshairActive();

#endif
