//! How many rockets leave the pods with one pull of the trigger.
enum RIS_EFireMode
{
	NONE,		//!< not known, or the pilot has no choice
	SINGLE,		//!< one
	SALVO,		//!< one from every pod
	RIPPLE,		//!< a fixed number, one after the other
	ALL			//!< everything that is left, one after the other
}
