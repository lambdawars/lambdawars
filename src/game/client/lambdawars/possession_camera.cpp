//====== Lambda AI Works ======================================================//
//
// Possession camera distance and zoom.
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
#include "c_unit_base.h"
#include "unit_base_shared.h"
#include "in_buttons.h"
#include "input.h"
#include "view_shared.h"

#ifdef ENABLE_PYTHON
#include "srcpy.h"
#endif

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

// How far a full zoom may carry the camera toward the aim point.
static const float kZoomTravel = 480.0f;
// Stay this far short of the surface the crosshair is on.
static const float kZoomStandoff = 96.0f;
static const float kZoomFov = 30.0f;

static float s_Zoom = 0.0f;

static float UnitZoomValue( CBaseEntity *pControlled, const char *pField, float fallback )
{
#ifdef ENABLE_PYTHON
	if ( pControlled && SrcPySystem() && SrcPySystem()->IsPythonRunning() )
	{
		try
		{
			boost::python::object pyUnit = pControlled->GetPyHandle();
			if ( !pyUnit.is_none() && hasattr( pyUnit, "unitinfo" ) )
			{
				boost::python::object info = pyUnit.attr( "unitinfo" );
				PYGETVALUE( pField, info, float, fallback );
			}
		}
		catch ( boost::python::error_already_set & )
		{
			PyErr_Clear();
		}
	}
#endif
	return fallback;
}

void ApplyPossessionZoom( CViewSetup *pSetup )
{
	if ( !pSetup )
		return;

	C_HL2WarsPlayer *pPlayer = C_HL2WarsPlayer::GetLocalHL2WarsPlayer();
	CBaseEntity *pControlled = pPlayer ? pPlayer->GetControlledUnit() : NULL;
	bool bZoom = pPlayer && pControlled && input->CAM_IsThirdPerson() && ( pPlayer->m_nButtons & IN_ATTACK2 );

	float goal = bZoom ? 1.0f : 0.0f;
	float step = gpGlobals->frametime * 6.0f;
	if ( step > 1.0f )
		step = 1.0f;
	s_Zoom += ( goal - s_Zoom ) * step;
	if ( s_Zoom < 0.001f )
	{
		s_Zoom = 0.0f;
		return;
	}

	CUnitBase *pUnit = pControlled ? pControlled->MyUnitPointer() : NULL;
	if ( !pUnit )
		return;

	Vector forward;
	AngleVectors( QAngle( pUnit->m_fEyePitch, pUnit->m_fEyeYaw, 0 ), &forward );

	Vector start = pUnit->Weapon_ShootPosition();
	trace_t aimTrace;
	CTraceFilterSkipTwoEntities aimFilter( pUnit, pPlayer, COLLISION_GROUP_NONE );
	UTIL_TraceLine( start, start + forward * MAX_TRACE_LENGTH, MASK_SHOT, &aimFilter, &aimTrace );

	Vector aim = aimTrace.endpos;
	Vector toAim = aim - pSetup->origin;
	float distance = toAim.Length();
	if ( distance < 1.0f )
		return;

	Vector direction = toAim / distance;
	float available = distance - kZoomStandoff;
	if ( available < 0.0f )
		available = 0.0f;
	float travel = MIN( available, UnitZoomValue( pControlled, "shoulder_zoom_dist", kZoomTravel ) ) * s_Zoom;

	Vector destination = pSetup->origin + direction * travel;

	trace_t wall;
	CTraceFilterSkipTwoEntities wallFilter( pPlayer, pUnit, COLLISION_GROUP_NONE );
	Vector hull( 8, 8, 8 );
	UTIL_TraceHull( pSetup->origin, destination, -hull, hull, MASK_SOLID, &wallFilter, &wall );
	if ( wall.fraction < 1.0f )
		destination = wall.endpos;

	QAngle look;
	VectorAngles( aim - destination, look );

	pSetup->origin = destination;
	pSetup->angles[PITCH] += AngleDiff( look[PITCH], pSetup->angles[PITCH] ) * s_Zoom;
	pSetup->angles[YAW] += AngleDiff( look[YAW], pSetup->angles[YAW] ) * s_Zoom;
	pSetup->fov += ( kZoomFov - pSetup->fov ) * s_Zoom;
}
