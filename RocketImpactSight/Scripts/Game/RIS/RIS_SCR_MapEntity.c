//! The game can draw its map in one place at a time. While the player's own map is closed, it can
//! be drawn in the cockpit.
modded class SCR_MapEntity
{
	protected static const ResourceName RIS_CONFIG = "{A786DD4868598F15}Configs/Map/MapPlain.conf";

	//! Steps to a more detailed map than the game would show in so small a picture
	protected static const int RIS_DETAIL = 1;

	//! One for each way the map is asked for
	protected ref map<string, ref MapConfiguration> m_mRIS_Configs = new map<string, ref MapConfiguration>();
	protected ref map<string, ref SCR_MapDescriptorDefaults> m_mRIS_Names = new map<string, ref SCR_MapDescriptorDefaults>();

	//------------------------------------------------------------------------------------------------
	//! Has to be called again whenever the player's own map was open in the meantime
	//! \param[in] hasNames false to leave out the names of places and the small pictures
	//! \param[in] larger how many times larger these are than on the paper map
	//! \param[in] hasGrid false to leave out the lines of the grid. The player's own map sets them itself whenever it opens.
	//! \return false when the map cannot be drawn now
	bool RIS_Prepare(notnull CanvasWidget widget, bool hasNames = true, float larger = 1, bool hasGrid = true)
	{
		if (m_bIsOpen)
			return false;

		string key = hasNames.ToString() + larger.ToString();
		MapConfiguration config = m_mRIS_Configs.Get(key);
		if (!config)
		{
			Resource resource = BaseContainerTools.LoadContainer(RIS_CONFIG);
			if (!resource || !resource.IsValid())
				return false;

			SCR_MapConfig source = SCR_MapConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!source)
				return false;

			config = new MapConfiguration();
			SetupLayersAndProps(config, source);
			foreach (SCR_DescriptorDefaultsBase kind : config.DescriptorDefsConfig.m_aDescriptorDefaults)
			{
				RIS_Resize(kind, hasNames, larger);
			}

			m_mRIS_Configs.Set(key, config);
			m_mRIS_Names.Set(key, config.DescriptorDefsConfig);
		}

		SetupDescriptorTypes(m_mRIS_Names.Get(key));
		InitLayers(config);
		widget.SetSizeInUnits(Vector(m_iMapSizeX, m_iMapSizeY, 0));
		EnableGrid(hasGrid);
		EnableVisualisation(true);

		// The player's own map has to come back with the zoom and the place it had
		m_bDoUpdate = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] kind belongs to a configuration of our own, the paper map has another one
	protected void RIS_Resize(notnull SCR_DescriptorDefaultsBase kind, bool isShown, float larger)
	{
		if (!isShown)
			kind.m_bIsDefaultInvisible = true;

		SCR_DescriptorDefIcon icon = SCR_DescriptorDefIcon.Cast(kind);
		if (icon)
			icon.m_iIconSize = icon.m_iIconSize * larger;

		SCR_DescriptorDefIconText both = SCR_DescriptorDefIconText.Cast(kind);
		if (both)
			both.m_fTextSize = both.m_fTextSize * larger;

		SCR_DescriptorDefText text = SCR_DescriptorDefText.Cast(kind);
		if (text)
			text.m_fTextSize = text.m_fTextSize * larger;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] middle place in the world that lies in the middle of the picture
	//! \param[in] width,height pixels of the picture
	//! \param[in] scale pixels for one metre
	//! \return false as long as the widget is not ready
	bool RIS_Show(notnull CanvasWidget widget, vector middle, float width, float height, float scale)
	{
		float perUnit = widget.PixelPerUnit();
		if (m_bIsOpen || perUnit <= 0 || scale <= 0)
			return false;

		int layer;
		while (layer < LayerCount() - 1 && scale < GetLayer(layer).GetCeiling())
		{
			layer++;
		}

		SetLayer(Math.Max(layer - RIS_DETAIL, 0));
		ZoomChange(scale / perUnit);
		PosChange(width * 0.5 - (middle[0] - m_iMapOffsetX) * scale, height * 0.5 - (m_iMapSizeY - middle[2] + m_iMapOffsetY) * scale);
		vector half = Vector(width, 0, height) * (0.5 / scale);
		SetFrame(middle - half, middle + half);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void RIS_Hide()
	{
		if (!m_bIsOpen)
			EnableVisualisation(false);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] place wanted middle of a sheet of the map
	//! \param[in] width,height metres of ground on the sheet
	//! \return middle of a sheet that does not reach past the edge of the world
	vector RIS_GetSheet(vector place, float width, float height)
	{
		float x = width * 0.5;
		float y = height * 0.5;
		place[0] = Math.Clamp(place[0], m_iMapOffsetX + x, Math.Max(m_iMapOffsetX + m_iMapSizeX - x, m_iMapOffsetX + x));
		place[2] = Math.Clamp(place[2], m_iMapOffsetY + y, Math.Max(m_iMapOffsetY + m_iMapSizeY - y, m_iMapOffsetY + y));
		return place;
	}
}
