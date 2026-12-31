//====== Lambda AI Works ======================================================//
//
// Possession camera distance and zoom.
//
//=============================================================================//

#ifndef POSSESSION_CAMERA_H
#define POSSESSION_CAMERA_H

class CViewSetup;

// cameraOffset is the engine offset: pitch, yaw, then distance.
void FixPossessionCameraDistance( Vector &cameraOffset );

// Hold the right mouse button to move the shoulder camera toward the
// first-person aim point and narrow the view.
void ApplyPossessionZoom( CViewSetup *pSetup );

#endif
