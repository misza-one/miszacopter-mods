//! Where the crew of the AH-64D flies to, as an ordinary marker on the paper map of each of them. Nobody else sees it. Who drags it
//! moves the point, and who deletes it lets the point go.
class RIS_PointMarker
{
	static const string ICON = "waypoint";
	protected static const string COLOR = "green";

	//! Seconds between two looks whether the player has changed it
	protected static const float INTERVAL = 0.5;

	//! Metres it has to be away from its place to count as dragged, because a marker lies on whole metres
	protected static const float DRAGGED = 2;

	protected SCR_HelicopterControllerComponent m_Crew;
	protected float m_fNextLook;

	//! What it shows, 0 for nothing, and whether the game has taken it
	protected int m_iNumber;
	protected vector m_vPlace;
	protected bool m_bIsOnMap;

	//------------------------------------------------------------------------------------------------
	void RIS_PointMarker(notnull IEntity vehicle)
	{
		m_Crew = SCR_HelicopterControllerComponent.Cast(vehicle.FindComponent(SCR_HelicopterControllerComponent));
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (player)
			player.m_OnControlledEntityChanged.Insert(OnOtherBody);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_PointMarker()
	{
		if (!GetGame() || !GetGame().GetWorld())
			return;

		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (player)
			player.m_OnControlledEntityChanged.Remove(OnOtherBody);

		Remove();
	}

	//------------------------------------------------------------------------------------------------
	//! Who dies in the seat never leaves it, and the marker would stay on the map of their next body
	protected void OnOtherBody(IEntity from, IEntity to)
	{
		Remove();
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the marker with that number is called
	protected static string GetName(int number)
	{
		return "W" + number.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true for a marker of this kind, which the display of the map has a symbol of its own for
	static bool IsOne(notnull SCR_MapMarkerBase marker)
	{
		string name = marker.GetCustomText();
		if (marker.GetMarkerOwnerID() != SCR_PlayerController.GetLocalPlayerId() || name.Length() != 3 || name[0] != "W" || name.Substring(1, 2).ToInt() < 1)
			return false;

		// Players give their own markers such names, too
		ResourceName imageset;
		string image;
		return marker.GetIconEntry() == RIS_Target.FindIcon(imageset, image, ICON);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame, also while the paper map is open
	//! \param[in] now world time in seconds
	void Update(float now)
	{
		if (!m_Crew || now < m_fNextLook && m_fNextLook < now + INTERVAL * 2)
			return;

		m_fNextLook = now + INTERVAL;
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager)
			return;

		vector place, from;
		int number = m_Crew.RIS_GetPoint(place, from);
		if (number != m_iNumber || number > 0 && vector.DistanceXZ(place, m_vPlace) > 0.01)
		{
			Remove();
			m_iNumber = number;
			m_vPlace = place;
			if (number > 0)
				Insert(manager);

			return;
		}

		if (m_bIsOnMap)
			FollowPlayer(manager);
	}

	//------------------------------------------------------------------------------------------------
	protected void FollowPlayer(notnull SCR_MapMarkerManagerComponent manager)
	{
		SCR_MapMarkerBase marker = Find(manager);
		if (!marker)
		{
			m_Crew.RIS_DropPoint();
			return;
		}

		int place[2];
		marker.GetWorldPos(place);
		vector dragged = Vector(place[0], 0, place[1]);
		if (vector.DistanceXZ(dragged, m_vPlace) > DRAGGED)
			RIS_PointChooser.Take(m_Crew, dragged, string.Empty, m_iNumber);
	}

	//------------------------------------------------------------------------------------------------
	protected void Insert(notnull SCR_MapMarkerManagerComponent manager)
	{
		ResourceName imageset;
		string image;
		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetWorldPos(Math.Round(m_vPlace[0]), Math.Round(m_vPlace[2]));
		marker.SetCustomText(GetName(m_iNumber));
		marker.SetIconEntry(RIS_Target.FindIcon(imageset, image, ICON));
		marker.SetColorEntry(RIS_Target.FindColor(COLOR));
		manager.InsertStaticMarker(marker, true);
		m_bIsOnMap = Find(manager) != null;
	}

	//------------------------------------------------------------------------------------------------
	//! For a player who has left the seat, and before another one takes its place
	void Remove()
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager || m_iNumber == 0)
			return;

		SCR_MapMarkerBase marker = Find(manager);
		m_iNumber = 0;
		m_bIsOnMap = false;
		if (!marker)
			return;

		// The game removes only markers it does not keep disabled for being out of view
		manager.SetStaticMarkerDisabled(marker, false);
		manager.RemoveStaticMarker(marker);
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_MapMarkerBase Find(notnull SCR_MapMarkerManagerComponent manager)
	{
		array<SCR_MapMarkerBase> markers = {};
		markers.InsertAll(manager.GetStaticMarkers());
		markers.InsertAll(manager.GetDisabledMarkers());
		foreach (SCR_MapMarkerBase marker : markers)
		{
			if (marker && IsOne(marker) && marker.GetCustomText() == GetName(m_iNumber))
				return marker;
		}

		return null;
	}
}
