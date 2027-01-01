//====== Lambda AI Works ======================================================//
//
// Camera movement lock and unit control release lock.
//
// Both locks are replicated console variables, so the server sets them and
// every client applies the same state.
//
//=============================================================================//

#ifndef CAMERA_LOCK_H
#define CAMERA_LOCK_H

class CBasePlayer;
class CMoveData;

bool IsCameraLocked( CBasePlayer *pPlayer );
void ApplyCameraLock( CBasePlayer *pPlayer, CMoveData *mv );
bool IsControlReleaseLocked();

#endif
