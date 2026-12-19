//====== Lambda AI Works ======================================================//
//
// The shoulder camera looks where view angles plus cam_idealpitch/yaw point.
// The unit pose was using the raw view pitch, so after a lobby the body
// could only aim from horizontal down to its feet. This writes the aim the
// camera is actually using onto the possessed unit.
//
//=============================================================================//

#include "cbase.h"
#include "possession_aim.h"
#include "unit_base_shared.h"
#include "c_hl2wars_player.h"

#include "tier0/memdbgon.h"

void PossessionAim_Apply( C_UnitBase *pUnit )
{
	if ( !pUnit )
		return;

	C_HL2WarsPlayer *pLocal = C_HL2WarsPlayer::GetLocalHL2WarsPlayer();
	if ( !pLocal || pLocal->GetControlledUnit() != static_cast<C_BaseEntity *>( pUnit ) )
		return;

	QAngle view;
	engine->GetViewAngles( view );

	static ConVarRef s_IdealPitch( "cam_idealpitch" );
	static ConVarRef s_IdealYaw( "cam_idealyaw" );

	pUnit->m_fEyePitch = AngleNormalize( view[PITCH] + s_IdealPitch.GetFloat() );
	pUnit->m_fEyeYaw = AngleNormalize( view[YAW] + s_IdealYaw.GetFloat() );
	pUnit->m_fSmoothedEyePitch = pUnit->m_fEyePitch;
}
