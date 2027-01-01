//====== Lambda AI Works ======================================================//
//
// Camera movement lock and unit control release lock.
//
// sv_camera_lock_players lists the players whose strategic camera cannot move.
// sv_control_release_lock stops players from releasing the unit they control.
//
//=============================================================================//

#include "cbase.h"
#include "camera_lock.h"
#include "gamemovement.h"

#include "tier0/memdbgon.h"

static ConVar sv_camera_lock_players( "sv_camera_lock_players", "", FCVAR_REPLICATED,
	"One character per player entity index. '1' locks that player's camera movement." );
static ConVar sv_control_release_lock( "sv_control_release_lock", "0", FCVAR_REPLICATED,
	"Prevent players from releasing the unit they control." );

bool IsCameraLocked( CBasePlayer *pPlayer )
{
	if ( !pPlayer )
		return false;

	const char *players = sv_camera_lock_players.GetString();
	int index = pPlayer->entindex();
	if ( index < 1 || index >= V_strlen( players ) )
		return false;
	return players[index] == '1';
}

void ApplyCameraLock( CBasePlayer *pPlayer, CMoveData *mv )
{
	if ( !mv || !IsCameraLocked( pPlayer ) )
		return;

	mv->m_flForwardMove = 0;
	mv->m_flSideMove = 0;
	mv->m_flUpMove = 0;
}

bool IsControlReleaseLocked()
{
	return sv_control_release_lock.GetBool();
}

#ifndef CLIENT_DLL
class CCameraLockSystem : public CAutoGameSystem
{
public:
	CCameraLockSystem() : CAutoGameSystem( "CameraLock" ) {}

	virtual void LevelShutdownPostEntity()
	{
		sv_camera_lock_players.SetValue( "" );
		sv_control_release_lock.SetValue( 0 );
	}
};

static CCameraLockSystem s_CameraLockSystem;
#endif
