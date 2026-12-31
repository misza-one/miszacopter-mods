//! What a radar takes a target for. It knows no friend from foe.
enum RIS_ETargetKind
{
	UNKNOWN,
	WHEELS,
	TRACKS,

	//! Launchers and radars that other addons have told of (RIS_Radar.Register)
	DEFENCE,
	HELICOPTER
}
