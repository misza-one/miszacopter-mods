//! A picture on a flat square pane in the cockpit. What it shows is up to the widgets inside. More panes can show
//! the same picture.
class RIS_Pane
{
	//! Flat square of one metre from the game, and the name of its material
	protected static const ResourceName SQUARE = "{1FA59B6C4ED25DE6}system/wbdata/MaterialEditor/MaterialPlane.xob";
	protected static const string SQUARE_MATERIAL = "DummyMaterial";

	//! The square lies this far in front of its own middle, as a part of its size
	protected static const float SQUARE_LIFT = 0.01;

	//! Pixels of the picture for one pixel of the screen, and how far that may change before the
	//! picture gets a new size. Thin lines break up when the picture is shown much smaller.
	protected static const float DENSITY = 1.25;
	protected static const float MAX_DENSITY = 1.6;
	protected static const float MIN_PIXELS = 64;

	protected IEntity m_Square;
	protected ref array<IEntity> m_aSquares = {};
	protected ResourceName m_sMaterial;
	protected RTTextureWidget m_wTexture;

	//! Width and height in metres, and of the picture in pixels
	protected float m_fSize;
	protected float m_fPixels;

	//! Where the square belongs, in the coordinates of the part
	protected vector m_vPlace[4];

	//------------------------------------------------------------------------------------------------
	//! \param[in] part part of the cockpit the pane belongs to
	//! \param[in] middle middle of the pane, in the coordinates of that part
	//! \param[in] up unit vector to the upper edge of the pane
	//! \param[in] size metres from edge to edge
	//! \param[in] material how the picture shines, it calls the picture $rendertarget
	//! \param[in] right unit vector to the right edge, for a pane that is turned to the side
	void RIS_Pane(notnull IEntity part, vector middle, vector up, float size, ResourceName material, vector right = vector.Right)
	{
		m_fSize = size;
		m_sMaterial = material;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return;

		m_Square = PutSquare(part, middle, up, right, size);
		if (!m_Square)
			return;

		m_Square.GetLocalTransform(m_vPlace);

		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
		m_wTexture = RTTextureWidget.Cast(workspace.CreateWidget(WidgetType.RTTextureWidgetTypeID, flags, Color.FromInt(0), 0, workspace));
		FrameSlot.SetAnchorMin(m_wTexture, 0, 0);
		FrameSlot.SetAnchorMax(m_wTexture, 0, 0);
		FrameSlot.SetPos(m_wTexture, 0, 0);
		m_wTexture.SetRenderTarget(m_Square);
	}

	//------------------------------------------------------------------------------------------------
	void ~RIS_Pane()
	{
		foreach (IEntity square : m_aSquares)
		{
			if (!square)
				continue;

			if (m_wTexture)
				m_wTexture.RemoveRenderTarget(square);

			SCR_EntityHelper.DeleteEntityAndChildren(square);
		}

		if (m_wTexture)
			m_wTexture.RemoveFromHierarchy();
	}

	//------------------------------------------------------------------------------------------------
	//! Show the same picture in another place, too
	//! \param[in] part,middle,up,right as for the first one
	//! \param[in] size metres from edge to edge there, 0 for the same as in the first place
	void Repeat(notnull IEntity part, vector middle, vector up, vector right = vector.Right, float size = 0)
	{
		if (!m_wTexture)
			return;

		if (size <= 0)
			size = m_fSize;

		IEntity square = PutSquare(part, middle, up, right, size);
		if (square)
			m_wTexture.SetRenderTarget(square);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity PutSquare(notnull IEntity part, vector middle, vector up, vector right, float size)
	{
		Resource mesh = Resource.Load(SQUARE);
		if (!mesh || !mesh.IsValid())
			return null;

		vector place[4];
		part.GetWorldTransform(place);
		vector backward = SCR_Math3D.Cross(up, right);
		EntitySpawnParams spawn = new EntitySpawnParams();
		spawn.TransformMode = ETransformMode.WORLD;
		spawn.Transform[0] = right.Multiply3(place);
		spawn.Transform[1] = backward.Multiply3(place);
		spawn.Transform[2] = up.Multiply3(place);
		spawn.Transform[3] = (middle - backward * (SQUARE_LIFT * size)).Multiply4(place);
		IEntity square = GetGame().SpawnEntity(GenericEntity, part.GetWorld(), spawn);
		if (!square)
			return null;

		square.SetObject(mesh.GetResource().ToVObject(), string.Format("$remap '%1' '%2';", SQUARE_MATERIAL, m_sMaterial));
		square.SetScale(size);
		part.AddChild(square, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
		m_aSquares.Insert(square);
		return square;
	}

	//------------------------------------------------------------------------------------------------
	//! \return parent for the widgets of the picture, null when the pane could not be created
	RTTextureWidget GetPicture()
	{
		return m_wTexture;
	}

	//------------------------------------------------------------------------------------------------
	//! \return width and height of the picture in pixels
	float GetPictureSize()
	{
		return m_fPixels;
	}

	//------------------------------------------------------------------------------------------------
	//! Give the picture a new size when the player zooms in or out
	//! \param[in] distance metres from the eye to the pane
	//! \return true when the size has changed
	bool FitPicture(float distance)
	{
		float onScreen = GetPixelsPerDegree() * Math.RAD2DEG * m_fSize / Math.Max(distance, 0.01);
		if (m_fPixels >= onScreen && m_fPixels <= onScreen * MAX_DENSITY)
			return false;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float pixels = Math.Round(Math.Clamp(onScreen * DENSITY, MIN_PIXELS, workspace.GetHeight()));
		if (pixels == m_fPixels)
			return false;

		SetPictureSize(pixels);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] pixels width and height of the picture
	void SetPictureSize(float pixels)
	{
		m_fPixels = pixels;
		float size = GetGame().GetWorkspace().DPIUnscale(pixels);
		FrameSlot.SetSize(m_wTexture, size, size);
	}

	//------------------------------------------------------------------------------------------------
	//! Place the pane so that its picture looks right from where the eye is now
	//! \param[in] drawnFor where the eye was for the picture the game shows now, in the coordinates of the part
	//! \param[in] eye where it is
	//! \param[in] factor how many times farther from the eye than the pane's own place, and larger
	void Follow(vector drawnFor, vector eye, float factor)
	{
		if (!m_Square)
			return;

		vector place[4];
		for (int i = 0; i < 3; i++)
		{
			place[i] = m_vPlace[i].Normalized() * (m_fSize * factor);
		}

		place[3] = eye + (m_vPlace[3] - drawnFor) * factor;
		m_Square.SetLocalTransform(place);
	}

	//------------------------------------------------------------------------------------------------
	//! \return pixels of the screen for one degree in the middle of the view
	static float GetPixelsPerDegree()
	{
		float view = 60;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (camera)
			view = camera.GetVerticalFOV();

		return GetGame().GetWorkspace().GetHeight() * 0.5 / Math.Tan(view * 0.5 * Math.DEG2RAD) * Math.DEG2RAD;
	}

	//------------------------------------------------------------------------------------------------
	//! Lets only some of the places be seen
	//! \param[in] places one bit for each place, in the order in which they came
	void SetShown(int places)
	{
		if (m_wTexture)
			m_wTexture.SetVisible(places != 0);

		foreach (int i, IEntity square : m_aSquares)
		{
			if (!square)
				continue;

			if ((places & (1 << i)) != 0)
				square.SetFlags(EntityFlags.VISIBLE, false);
			else
				square.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	void SetVisible(bool visible)
	{
		if (m_wTexture)
			m_wTexture.SetVisible(visible);

		foreach (IEntity square : m_aSquares)
		{
			if (!square)
				continue;

			if (visible)
				square.SetFlags(EntityFlags.VISIBLE, false);
			else
				square.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}
}
