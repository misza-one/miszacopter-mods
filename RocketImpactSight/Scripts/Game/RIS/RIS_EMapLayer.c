//! What the crew can put on the map of the screens, or take off it, each by its own button.
enum RIS_EMapLayer
{
	//! Bases and the places where the own side can come back
	POINTS,

	//! What the own side has drawn on its paper maps
	TEAM,

	//! The leaders of the squads, and for a leader the players of his own one
	GROUP,

	TASKS,

	//! Names of towns and bays, and what else is printed on the map
	NAMES
}
