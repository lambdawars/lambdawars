//====== Lambda AI Works ======================================================//
//
// Possession camera distance.
//
// The engine measures third-person distance from the player pawn. While a
// unit is possessed, that pawn stays at the strategic camera, so the wall
// check hits the map immediately and the distance collapses onto the body.
//
// This runs after that engine update. It measures from the unit's eyes
// instead, and ignores the unit's own body. A real wall still pulls the
// camera in.
//
//=============================================================================//

#include "cbase.h"
#include "possession_camera.h"
#include "c_hl2wars_player.h"

#include "tier0/memdbgon.h"

extern ConVar cam_idealdist;

// Engine camera offset is stored as (pitch, yaw, distance).
static const int kDistance = 2;

// Same size as the engine camera hull (CAM_HULL_OFFSET in in_camera.cpp).
static const float kCameraHull = 9.0f;

static float s_Distance = -1.0f;

static void OnShoulderDistanceChanged( IConVar *pConVar, const char * /*pOldValue*/, float /*flOldValue*/ )
{
	// The engine copies this into cam_idealdist only when shoulder mode is
	// toggled on. Copy it on every change so the cvar moves the camera.
	cam_idealdist.SetValue( ((ConVar *)pConVar)->GetFloat() );
}

class CPossessionCameraSystem : public CAutoGameSystem
{
public:
	CPossessionCameraSystem() : CAutoGameSystem( "PossessionCamera" ) {}

	virtual void PostInit()
	{
		ConVar *pShoulderDistance = g_pCVar->FindVar( "c_thirdpersonshoulderdist" );
		if ( pShoulderDistance )
			pShoulderDistance->InstallChangeCallback( OnShoulderDistanceChanged, false );
	}
};

static CPossessionCameraSystem s_PossessionCameraSystem;

static float EaseTowardIdeal( float ideal )
{
	if ( s_Distance < 0.0f )
		s_Distance = ideal;

	static ConVarRef cam_snapto( "cam_snapto" );
	static ConVarRef cam_ideallag( "cam_ideallag" );

	if ( cam_snapto.GetBool() || fabsf( s_Distance - ideal ) < 2.0f )
	{
		s_Distance = ideal;
		return s_Distance;
	}

	float lag = MAX( 1.0f, 1.0f + cam_ideallag.GetFloat() );
	s_Distance += ( ideal - s_Distance ) / lag;
	return s_Distance;
}

static float DistanceBeforeAWall( C_HL2WarsPlayer *pPlayer, CBaseEntity *pUnit, const Vector &cameraOffset, float distance )
{
	Vector forward;
	AngleVectors( QAngle( cameraOffset[PITCH], cameraOffset[YAW], 0 ), &forward, NULL, NULL );

	Vector eyes = pUnit->EyePosition();
	Vector hull( kCameraHull, kCameraHull, kCameraHull );

	trace_t trace;
	CTraceFilterSkipTwoEntities filter( pPlayer, pUnit, COLLISION_GROUP_NONE );
	UTIL_TraceHull( eyes, eyes - forward * distance, -hull, hull, MASK_SOLID, &filter, &trace );

	if ( trace.fraction < 1.0f )
		distance *= trace.fraction;

	return distance;
}

void FixPossessionCameraDistance( Vector &cameraOffset )
{
	C_HL2WarsPlayer *pPlayer = C_HL2WarsPlayer::GetLocalHL2WarsPlayer();
	CBaseEntity *pUnit = pPlayer ? pPlayer->GetControlledUnit() : NULL;
	if ( !pPlayer || !pUnit )
	{
		s_Distance = -1.0f;
		return;
	}

	float distance = EaseTowardIdeal( cam_idealdist.GetFloat() );

	static ConVarRef cam_collision( "cam_collision" );
	if ( cam_collision.GetInt() )
		distance = DistanceBeforeAWall( pPlayer, pUnit, cameraOffset, distance );

	cameraOffset[kDistance] = distance;
}
