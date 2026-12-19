//====== Lambda AI Works ======================================================//
//
// Proximity voice, client side.
//
// +lwvoip tells the server to switch the channel, then waits for lwvoip_go
// before the microphone starts. That avoids a burst of team voice.
//
// The engine places a player's voice on the player pawn. While possessing,
// that pawn stays at the strategic camera, so this moves the sound onto the
// unit and quiets it toward sv_lwvoip_distance.
//
//=============================================================================//

#include "cbase.h"
#include "c_hl2wars_player.h"
#include "soundinfo.h"

#include "tier0/memdbgon.h"

extern ConVar sv_lwvoip_distance;

static bool s_bProximityKeyHeld = false;

static void OnProximityKeyDown( const CCommand &args )
{
	if ( !engine )
		return;

	s_bProximityKeyHeld = true;
	engine->ServerCmd( "lwvoip 1" );
}

static void OnProximityKeyUp( const CCommand &args )
{
	if ( !engine )
		return;

	s_bProximityKeyHeld = false;
	engine->ServerCmd( "lwvoip 0" );
	engine->ExecuteClientCmd( "voicerecord_toggle off" );
}

static void OnProximityChannelReady( const CCommand &args )
{
	if ( !engine || !s_bProximityKeyHeld )
		return;

	engine->ExecuteClientCmd( "voicerecord_toggle on" );
}

static ConCommand lwvoip_on( "+lwvoip", OnProximityKeyDown, "Proximity voice from the unit you are controlling" );
static ConCommand lwvoip_off( "-lwvoip", OnProximityKeyUp, "Stop proximity voice" );
static ConCommand lwvoip_go( "lwvoip_go", OnProximityChannelReady, "Start proximity recording once the server mask is set", FCVAR_HIDDEN );

bool C_HL2WarsPlayer::GetSoundSpatialization( SpatializationInfo_t &info )
{
	CBaseEntity *pUnit = GetControlledUnit();
	if ( !pUnit || pUnit->GetHealth() <= 0 )
		return BaseClass::GetSoundSpatialization( info );

	// Listeners can see the unit. The pawn is often dormant because it never
	// leaves the strategic camera.
	if ( pUnit->IsDormant() )
		return false;

	bool bAudible = BaseClass::GetSoundSpatialization( info );
	if ( !bAudible )
	{
		const model_t *pModel = pUnit->GetModel();
		if ( info.pflRadius )
			*info.pflRadius = modelinfo->GetModelRadius( pModel );
	}

	if ( info.pOrigin )
		*info.pOrigin = pUnit->WorldSpaceCenter();
	if ( info.pAngles )
		VectorCopy( pUnit->GetAbsAngles(), *info.pAngles );

	int nChannel = info.info.nChannel;
	bool bNetworkVoice = ( nChannel == CHAN_VOICE ) ||
		( nChannel >= CHAN_VOICE_BASE && nChannel < CHAN_USER_BASE );
	if ( !bNetworkVoice || !info.pOrigin )
		return true;

	// The engine holds voice at about half gain. Let the curve reach the floor.
	static bool s_bLoweredVoiceFloor = false;
	if ( !s_bLoweredVoiceFloor )
	{
		ConVarRef voiceMinimumGain( "voice_minimum_gain" );
		if ( voiceMinimumGain.IsValid() )
			voiceMinimumGain.SetValue( 0.01f );
		s_bLoweredVoiceFloor = true;
	}

	if ( info.pflRadius )
		*info.pflRadius = 0.0f;

	float flMaxDist = sv_lwvoip_distance.GetFloat();
	Vector vDelta = *info.pOrigin - info.info.vListenerOrigin;
	float flDist = vDelta.Length();
	if ( flMaxDist > 1.0f && flDist > 1.0f )
	{
		float t = clamp( flDist / flMaxDist, 0.0f, 1.0f );
		// Loud up close. The last stretch of the range is what gets quiet.
		float tFade = clamp( ( t - 0.25f ) / 0.75f, 0.0f, 1.0f );
		tFade *= tFade;
		const float flQuietDist = 12000.0f;
		float flEngineDist = flDist + ( flQuietDist - flDist ) * tFade;
		*info.pOrigin = info.info.vListenerOrigin + vDelta * ( flEngineDist / flDist );
	}

	return true;
}
