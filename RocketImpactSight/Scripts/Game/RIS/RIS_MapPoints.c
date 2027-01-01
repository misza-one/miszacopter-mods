//! Knows what the paper map of the player shows: bases, places to come back, marks of the own side, the squad and the tasks.
//! It goes by the rules of that map, so the screens never tell more than it does: a base out of the reach of the radio has
//! no side, and marks of the enemy are not there. Everything is already in the game of the player, nothing is asked of the
//! server. The player chooses which of these layers they want to see.
class RIS_MapPoints
{
	//! What the paper map shows for a player of the own squad
	protected static const ResourceName MEMBER_IMAGES = "{F1C5FFB823624D44}UI/Textures/GroupManagement/FlagIcons/GroupFlagsShared.imageset";
	protected static const string MEMBER_IMAGE = "system";
	protected static const float FLAG_RATIO = 0.625;

	//! Seconds between two looks. The game itself moves the marks of the players only once in a second.
	protected static const float INTERVAL = 1;

	//! Who is nearer to the helicopter than this sits in it, or as good as that. In metres.
	protected static const float ABOARD = 25;

	//! Sizes as parts of the width of the screen
	protected static const float LARGE = 0.09;
	protected static const float COMMON = 0.07;
	protected static const float SMALL = 0.045;

	//! How light the strongest part of a dark colour is on the screen
	protected static const float DARKEST = 110;

	protected static const vector WHITE = "255 255 255";
	//! A screen glows, and a little of the other two makes every colour pale there
	protected static const vector SQUAD = "0 220 40";
	protected static const vector OTHERS = "0 130 255";
	protected static const vector TASK = "255 190 0";

	//! Two are off at first: in Conflict nearly every task lies on a base, and names of places fill so small a map
	protected static ref array<bool> s_aShown = {true, true, true, false, false};

	protected ref array<ref RIS_MapPoint> m_aPoints = {};
	protected float m_fNextLook;

	//------------------------------------------------------------------------------------------------
	static bool IsShown(RIS_EMapLayer layer)
	{
		return s_aShown[layer];
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that layer shows now
	static bool Switch(RIS_EMapLayer layer)
	{
		s_aShown[layer] = !s_aShown[layer];
		return s_aShown[layer];
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] own the helicopter
	//! \param[in] now world time in seconds
	//! \return those of the layers the player wants to see, the most important ones first
	array<ref RIS_MapPoint> Get(notnull IEntity own, float now)
	{
		if (now < m_fNextLook && m_fNextLook < now + INTERVAL * 2)
			return m_aPoints;

		m_fNextLook = now + INTERVAL;
		m_aPoints = {};
		if (IsShown(RIS_EMapLayer.POINTS))
		{
			FindBases();
			FindSpawnPoints();
		}

		if (IsShown(RIS_EMapLayer.TEAM))
			FindMarks(SCR_HelicopterControllerComponent.Cast(own.FindComponent(SCR_HelicopterControllerComponent)));

		if (IsShown(RIS_EMapLayer.GROUP))
			FindPlayers(own.GetOrigin());

		if (IsShown(RIS_EMapLayer.TASKS))
			FindTasks();

		return m_aPoints;
	}

	//------------------------------------------------------------------------------------------------
	//! After a layer was switched
	void Refresh()
	{
		m_fNextLook = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_MapPoint Add(RIS_EMapLayer layer, vector position, float size, vector color, string text)
	{
		RIS_MapPoint point = new RIS_MapPoint();
		point.m_eLayer = layer;
		point.m_vPosition = position;
		point.m_fSize = size;
		point.m_vColor = color;
		point.m_sText = WidgetManager.Translate(text);
		m_aPoints.Insert(point);
		return point;
	}

	//------------------------------------------------------------------------------------------------
	//! The colours are made for paper. The dark ones would be black on a screen, so they get lighter and stay as pure as they
	//! are.
	protected static vector ToVector(Color color)
	{
		if (!color)
			return WHITE;

		vector parts = Vector(color.R(), color.G(), color.B()) * 255;
		float most = Math.Max(Math.Max(parts[0], parts[1]), parts[2]);
		if (most < 1)
			return Vector(DARKEST, DARKEST, DARKEST);

		return parts * ((DARKEST + most * (255 - DARKEST) / 255) / most);
	}

	//------------------------------------------------------------------------------------------------
	//! Those of Conflict
	protected void FindBases()
	{
		SCR_MilitaryBaseSystem system = SCR_MilitaryBaseSystem.GetInstance();
		SCR_CampaignFaction own = SCR_CampaignFaction.Cast(SCR_FactionManager.SGetLocalPlayerFaction());
		if (!system || !own)
			return;

		array<SCR_MilitaryBaseComponent> all = {};
		system.GetBases(all);
		foreach (SCR_MilitaryBaseComponent one : all)
		{
			SCR_CampaignMilitaryBaseComponent base = SCR_CampaignMilitaryBaseComponent.Cast(one);
			if (!base || !base.IsInitialized() || !base.GetOwner())
				continue;

			bool isHeard = base.IsHQRadioTrafficPossible(own);
			if (base.GetFaction() != own && (base.IsHQ() || base.GetBuiltByPlayers() && !isHeard))
				continue;

			SCR_CampaignFaction side;
			if (base.IsHQ() || isHeard)
				side = base.GetCampaignFaction();

			float size = COMMON;
			int icons;
			if (base.GetType() == SCR_ECampaignBaseType.RELAY)
			{
				size = LARGE;
				icons = EMilitarySymbolIcon.RELAY;
			}
			else if (base.GetType() == SCR_ECampaignBaseType.SOURCE_BASE)
				icons = EMilitarySymbolIcon.SUPPLY;
			else if (base.GetSpawnPoint() && base.GetSpawnPoint().GetFactionKey() == own.GetFactionKey())
				icons = EMilitarySymbolIcon.RESPAWN;

			if (base.IsHQ() || base.IsControlPoint())
				size = LARGE;

			string name = base.GetCallsignDisplayNameOnlyUC();
			if (name.IsEmpty())
				name = base.GetBaseName();

			SetSymbol(Add(RIS_EMapLayer.POINTS, base.GetOwner().GetOrigin(), size, WHITE, name), side, icons);
		}

		SCR_CampaignMobileAssemblyStandaloneComponent assembly = own.GetMobileAssembly();
		if (assembly && assembly.GetOwner())
			SetSymbol(Add(RIS_EMapLayer.POINTS, assembly.GetOwner().GetOrigin(), LARGE, WHITE, "#AR-Vehicle_MobileAssembly_Name"), own, EMilitarySymbolIcon.MOBILEHQ | EMilitarySymbolIcon.RELAY);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] side whose base that is, null when it is not known
	//! \param[in] icons EMilitarySymbolIcon
	protected void SetSymbol(notnull RIS_MapPoint point, SCR_CampaignFaction side, int icons)
	{
		point.m_iIdentity = EMilitarySymbolIdentity.UNKNOWN;
		point.m_iDimension = EMilitarySymbolDimension.INSTALLATION;
		point.m_iIcons = icons;
		point.m_Tint = new Color(0.945, 0.643, 0.137, 1);
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.GetInstance();
		if (!side || !campaign)
			return;

		point.m_Tint = side.GetFactionColor();
		FactionKey key = side.GetFactionKey();
		if (key == campaign.GetFactionKeyByEnum(SCR_ECampaignFaction.BLUFOR))
			point.m_iIdentity = EMilitarySymbolIdentity.BLUFOR;
		else if (key == campaign.GetFactionKeyByEnum(SCR_ECampaignFaction.OPFOR))
			point.m_iIdentity = EMilitarySymbolIdentity.OPFOR;
		else if (key == campaign.GetFactionKeyByEnum(SCR_ECampaignFaction.INDFOR))
			point.m_iIdentity = EMilitarySymbolIdentity.INDFOR;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the own side can come back, except in the bases, which show already
	protected void FindSpawnPoints()
	{
		Faction own = SCR_FactionManager.SGetLocalPlayerFaction();
		if (!own)
			return;

		IEntity mobile;
		SCR_CampaignFaction campaign = SCR_CampaignFaction.Cast(own);
		if (campaign && campaign.GetMobileAssembly())
			mobile = campaign.GetMobileAssembly().GetOwner();

		foreach (SCR_SpawnPoint spawn : SCR_SpawnPoint.GetSpawnPointsForFaction(own.GetFactionKey()))
		{
			if (!spawn || spawn == mobile || SCR_CampaignSpawnPointGroup.Cast(spawn) || spawn.GetVisibleInDeployMapOnly())
				continue;

			if (!spawn.IsSpawnPointVisibleForPlayer(SCR_PlayerController.GetLocalPlayerId()))
				continue;

			RIS_MapPoint point = Add(RIS_EMapLayer.POINTS, spawn.GetOrigin(), COMMON, WHITE, spawn.GetSpawnPointName());
			point.m_iIdentity = EMilitarySymbolIdentity.UNKNOWN;
			SCR_Faction side = SCR_Faction.Cast(own);
			if (side)
				point.m_iIdentity = GetIdentity(side);

			point.m_iDimension = EMilitarySymbolDimension.LAND;
			point.m_iIcons = EMilitarySymbolIcon.RESPAWN;
			if (SCR_PlayerSpawnPoint.Cast(spawn))
				point.m_iIcons = EMilitarySymbolIcon.RELAY;

			point.m_Tint = own.GetFactionColor();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static int GetIdentity(notnull SCR_Faction side)
	{
		SCR_GroupIdentityCore core = SCR_GroupIdentityCore.Cast(SCR_GroupIdentityCore.GetInstance(SCR_GroupIdentityCore));
		if (!core || !core.GetSymbolRuleSet())
			return EMilitarySymbolIdentity.UNKNOWN;

		SCR_MilitarySymbol symbol = new SCR_MilitarySymbol();
		core.GetSymbolRuleSet().UpdateSymbol(symbol, side);
		return symbol.GetIdentity();
	}

	//------------------------------------------------------------------------------------------------
	//! What players have drawn on their maps. The game sends everybody all of it and leaves out that of the other sides.
	//! \param[in] crew of the own helicopter
	protected void FindMarks(SCR_HelicopterControllerComponent crew)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager || !manager.GetMarkerConfig())
			return;

		// The disabled ones lie only outside of what the paper map showed last
		array<SCR_MapMarkerBase> marks = manager.GetStaticMarkers();
		marks.InsertAll(manager.GetDisabledMarkers());
		FactionManager factions = GetGame().GetFactionManager();
		Faction own = SCR_FactionManager.SGetLocalPlayerFaction();
		foreach (SCR_MapMarkerBase mark : marks)
		{
			if (!mark || mark.GetBlocked() || RIS_PointMarker.IsOne(mark))
				continue;

			if (own && factions && mark.GetMarkerFactionFlags() != 0 && !mark.IsFaction(factions.GetFactionIndex(own)))
				continue;

			// What the own crew has marked shows already as what the radar has found
			if (crew && mark.GetType() == SCR_EMapMarkerType.PLACED_CUSTOM && mark.GetFlags() != 0 && crew.RIS_GetMark(mark.GetFlags()) != RIS_EMark.NONE)
				continue;

			int place[2];
			mark.GetWorldPos(place);
			RIS_MapPoint point = AddMark(mark, manager.GetMarkerConfig().GetMarkerEntryConfigByType(mark.GetType()), Vector(place[0], 0, place[1]));
			if (mark.GetType() != SCR_EMapMarkerType.PLACED_CUSTOM || mark.GetFlags() == 0)
				continue;

			point.m_Vehicle = mark.GetFlags();
			point.m_bIsHostile = RIS_TeamMarks.IsHostile(point.m_sImage);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected RIS_MapPoint AddMark(notnull SCR_MapMarkerBase mark, SCR_MapMarkerEntryConfig config, vector position)
	{
		RIS_MapPoint point = Add(RIS_EMapLayer.TEAM, position, COMMON, WHITE, mark.GetCustomText());
		SCR_MapMarkerEntryPlaced placed = SCR_MapMarkerEntryPlaced.Cast(config);
		if (placed)
		{
			placed.GetIconEntry(mark.GetIconEntry(), point.m_sImages, point.m_sEdges, point.m_sImage);
			point.m_vColor = ToVector(placed.GetColorEntry(mark.GetColorEntry()));
			point.m_fTurn = mark.GetRotation();
			return point;
		}

		SCR_MapMarkerEntryMilitary military = SCR_MapMarkerEntryMilitary.Cast(config);
		if (!military)
			return point;

		// Both are in one number, as the paper map takes them out of it
		SCR_MarkerMilitaryFactionEntry side = military.GetFactionEntry(mark.GetMarkerConfigID() % military.FACTION_DETERMINATOR);
		SCR_MarkerMilitaryDimension dimension = military.GetDimensionEntry(mark.GetMarkerConfigID() * military.DIMENSION_DETERMINATOR);
		if (!side || !dimension)
			return point;

		point.m_iIdentity = side.GetFactionIdentity();
		point.m_iDimension = dimension.GetDimension();
		point.m_iIcons = mark.GetFlags();
		point.m_Tint = side.GetColor();
		if (!point.m_sText.IsEmpty())
			return point;

		// Without a word of the player it says what kind of unit that is
		foreach (SCR_MarkerMilitaryType type : military.GetMilitaryTypes())
		{
			if (mark.GetFlags() & type.GetType())
			{
				point.m_sText = WidgetManager.Translate(type.GetTranslation());
				return point;
			}
		}

		return point;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] own place of the helicopter
	protected void FindPlayers(vector own)
	{
		SCR_MapMarkerManagerComponent manager = SCR_MapMarkerManagerComponent.GetInstance();
		if (!manager)
			return;

		foreach (SCR_MapMarkerEntity mark : manager.GetDynamicMarkers())
		{
			if (!mark || !mark.RIS_IsShown())
				continue;

			vector place = mark.RIS_GetPlace();
			if (place == vector.Zero || vector.DistanceXZ(place, own) < ABOARD)
				continue;

			vector color = OTHERS;
			if (mark.RIS_IsOwnSquad())
				color = SQUAD;

			RIS_MapPoint point = Add(RIS_EMapLayer.GROUP, place, COMMON, color, mark.RIS_GetText());
			point.m_fRatio = FLAG_RATIO;
			if (mark.RIS_GetFlag(point.m_sImages, point.m_sImage))
			{
				point.m_vColor = WHITE;
			}
			else if (SCR_MapMarkerSquadMember.Cast(mark))
			{
				point.m_fSize = SMALL;
				point.m_sImages = MEMBER_IMAGES;
				point.m_sImage = MEMBER_IMAGE;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void FindTasks()
	{
		SCR_TaskSystem system = SCR_TaskSystem.GetInstance();
		SCR_TaskExecutor player = SCR_TaskExecutor.FromPlayerID(SCR_PlayerController.GetLocalPlayerId());
		if (!system || !player)
			return;

		array<SCR_Task> tasks = {};
		system.GetTasksVisibleFor(tasks, player);
		foreach (SCR_Task task : tasks)
		{
			SCR_ETaskState state = task.GetTaskState();
			if (state == SCR_ETaskState.COMPLETED || state == SCR_ETaskState.FAILED || state == SCR_ETaskState.CANCELLED)
				continue;

			vector place = system.GetTaskLocation(task);
			if (place == vector.Zero || !system.IsTaskVisibleOnMap(task))
				continue;

			RIS_MapPoint point = Add(RIS_EMapLayer.TASKS, place, COMMON, TASK, string.Empty);
			point.m_sImages = task.GetTaskIconPath();
			point.m_sImage = task.GetTaskIconSetName();
		}
	}
}
