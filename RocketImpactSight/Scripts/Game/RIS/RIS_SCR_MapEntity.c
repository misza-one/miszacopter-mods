//! The game can draw its map in one place at a time. While the player's own map is closed, it can
//! be drawn in the cockpit.
modded class SCR_MapEntity
{
	protected static const ResourceName RIS_CONFIG = "{A786DD4868598F15}Configs/Map/MapPlain.conf";

	//! Steps to a more detailed map than the game would show in so small a picture
	protected static const int RIS_DETAIL = 1;

	protected ref MapConfiguration m_RIS_Config;

	//------------------------------------------------------------------------------------------------
	//! Has to be called again whenever the player's own map was open in the meantime
	//! \return false when the map cannot be drawn now
	bool RIS_Prepare(notnull CanvasWidget widget)
	{
		if (m_bIsOpen)
			return false;

		if (!m_RIS_Config)
		{
			Resource resource = BaseContainerTools.LoadContainer(RIS_CONFIG);
			if (!resource || !resource.IsValid())
				return false;

			SCR_MapConfig source = SCR_MapConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
			if (!source)
				return false;

			m_RIS_Config = new MapConfiguration();
			SetupLayersAndProps(m_RIS_Config, source);
			SetupDescriptorTypes(source.m_DescriptorDefaultsConfig);
		}

		InitLayers(m_RIS_Config);
		widget.SetSizeInUnits(Vector(m_iMapSizeX, m_iMapSizeY, 0));
		EnableGrid(true);
		EnableVisualisation(true);

		// The player's own map has to come back with the zoom and the place it had
		m_bDoUpdate = true;
		return true;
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
