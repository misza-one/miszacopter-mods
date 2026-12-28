//! What somebody of the crew has chosen their target with.
enum RIS_ETargetSource
{
	RADAR,
	CAMERA,
	GUNNER,
	MAP,

	//! The place where the radar has seen something last that it does not see any more
	MEMORY
}
