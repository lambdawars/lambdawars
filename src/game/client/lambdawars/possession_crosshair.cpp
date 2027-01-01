//====== Lambda AI Works ======================================================//
//
// Third-person possession crosshair.
//
// Shots leave the unit's gun along the first-person view angles. The
// shoulder camera does not sit on that line, so screen center is not
// where the shot lands. This draws the crosshair on that point.
//
//=============================================================================//

#include "cbase.h"
#include "possession_crosshair.h"
#include "hudelement.h"
#include "hud.h"
#include "iclientmode.h"
#include "cdll_util.h"
#include "input.h"
#include "c_hl2wars_player.h"
#include "unit_base_shared.h"
#include "vgui_controls/Panel.h"
#include "vgui/ISurface.h"

#include "tier0/memdbgon.h"

extern ConVar crosshair;

bool PossessionCrosshairActive()
{
	if ( !crosshair.GetBool() )
		return false;

	C_HL2WarsPlayer *pPlayer = C_HL2WarsPlayer::GetLocalHL2WarsPlayer();
	if ( !pPlayer || !pPlayer->GetControlledUnit() )
		return false;

	return input->CAM_IsThirdPerson();
}

class CHudPossessionCrosshair : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudPossessionCrosshair, vgui::Panel );

public:
	CHudPossessionCrosshair( const char *pElementName );

	virtual void Init() {}
	virtual void ApplySchemeSettings( vgui::IScheme *scheme );
	virtual bool ShouldDraw();
	virtual void Paint();
};

DECLARE_HUDELEMENT( CHudPossessionCrosshair );

CHudPossessionCrosshair::CHudPossessionCrosshair( const char *pElementName )
	: CHudElement( pElementName ), BaseClass( NULL, "HudPossessionCrosshair" )
{
	vgui::Panel *pParent = GetClientMode()->GetViewport();
	SetParent( pParent );
	SetHiddenBits( HIDEHUD_PLAYERDEAD | HIDEHUD_CROSSHAIR );
	SetMouseInputEnabled( false );
	SetKeyBoardInputEnabled( false );
}

void CHudPossessionCrosshair::ApplySchemeSettings( vgui::IScheme *scheme )
{
	BaseClass::ApplySchemeSettings( scheme );
	SetPaintBackgroundEnabled( false );
	SetSize( ScreenWidth(), ScreenHeight() );
}

bool CHudPossessionCrosshair::ShouldDraw()
{
	return CHudElement::ShouldDraw() && PossessionCrosshairActive();
}

void CHudPossessionCrosshair::Paint()
{
	C_HL2WarsPlayer *pPlayer = C_HL2WarsPlayer::GetLocalHL2WarsPlayer();
	CBaseEntity *pControlled = pPlayer ? pPlayer->GetControlledUnit() : NULL;
	CUnitBase *pUnit = pControlled ? pControlled->MyUnitPointer() : NULL;
	if ( !pUnit )
		return;

	Vector forward;
	AngleVectors( QAngle( pUnit->m_fEyePitch, pUnit->m_fEyeYaw, 0 ), &forward );

	Vector start = pUnit->Weapon_ShootPosition();
	Vector end = start + forward * MAX_TRACE_LENGTH;

	trace_t tr;
	CTraceFilterSkipTwoEntities filter( pUnit, pPlayer, COLLISION_GROUP_NONE );
	UTIL_TraceLine( start, end, MASK_SHOT, &filter, &tr );

	int x, y;
	if ( !GetVectorInScreenSpace( tr.endpos, x, y ) )
		return;

	// Same plus as the stock crosshair, kept at that size wherever it sits.
	int basis = ScreenHeight() / 2;
	int width = MAX( 1, (int)( basis * 0.03f ) );
	int height = MAX( 1, (int)( basis * 0.005f ) );

	vgui::surface()->DrawSetColor( 128, 196, 220, 255 );

	vgui::surface()->DrawFilledRect( x - width - height, y - height / 2, x - width, y + height / 2 );
	vgui::surface()->DrawFilledRect( x + width, y - height / 2, x + width + height, y + height / 2 );
	vgui::surface()->DrawFilledRect( x - height / 2, y - width - height, x + height / 2, y - width );
	vgui::surface()->DrawFilledRect( x - height / 2, y + width, x + height / 2, y + width + height );
	vgui::surface()->DrawFilledRect( x - height / 2, y - height / 2, x + height / 2, y + height / 2 );
}
