//====== Lambda AI Works ======================================================//
//
// Team-voice radio clicks.
//
// OnVoiceTransmit is the only place a voice packet shows up. This branch
// has no proximity channel, so every packet is team voice. core.voice_radio
// plays the click and keeps the two-second cooldown.
//
//=============================================================================//

#include "cbase.h"
#include "hl2wars_player.h"
#include "team_voice_radio.h"

#ifdef ENABLE_PYTHON
#include "srcpy.h"
#endif

#include "tier0/memdbgon.h"

void Wars_NoteTeamVoiceTransmit( CHL2WarsPlayer *pPlayer )
{
	if ( !pPlayer )
		return;

#ifndef ENABLE_PYTHON
	return;
#else
	if ( !SrcPySystem() || !SrcPySystem()->IsPythonRunning() )
		return;

	static boost::python::object s_Note;
	static bool s_Ready = false;
	static float s_flNextTry = 0.0f;

	if ( !s_Ready )
	{
		if ( gpGlobals->curtime < s_flNextTry )
			return;

		boost::python::object mod = SrcPySystem()->Import( "core.voice_radio" );
		if ( !mod.ptr() )
		{
			s_flNextTry = gpGlobals->curtime + 2.0f;
			return;
		}

		try
		{
			s_Note = mod.attr( "NoteVoicePacket" );
			s_Ready = true;
		}
		catch ( boost::python::error_already_set & )
		{
			PyErr_Print();
			s_flNextTry = gpGlobals->curtime + 2.0f;
			return;
		}
	}

	try
	{
		s_Note( pPlayer->GetPyHandle() );
	}
	catch ( boost::python::error_already_set & )
	{
		PyErr_Print();
	}
#endif
}
