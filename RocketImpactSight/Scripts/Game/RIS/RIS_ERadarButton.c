//! Buttons of the pages for the targets that do something else when they are held.
enum RIS_ERadarButton
{
	//! Next target, held: let it go
	TARGET,

	//! Forget old targets without a mark, held: all old ones
	CLEAR,

	//! A single scan, or off when it is on. Held: on
	SCAN
}
