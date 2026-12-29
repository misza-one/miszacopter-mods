//! What can stop a rocket on its way: the ground, buildings, trees and vehicles.
class RIS_Obstacles
{
	protected BaseWorld m_World;
	//! Where to look at a vehicle, as parts of its size: the middle, below the roof, and towards both ends
	protected static const ref array<vector> PARTS = {"0.5 0.5 0.5", "0.5 0.85 0.5", "0.5 0.6 0.15", "0.5 0.6 0.85"};

	protected IEntity m_Carrier;
	protected ref TraceParam m_Line = new TraceParam();
	protected ref TraceSphere m_Ball = new TraceSphere();
	protected ref TraceParam m_Sight = new TraceParam();

	protected ref TraceParam m_View = new TraceParam();

	//! What CanSee looks at
	protected IEntity m_Seen;

	//------------------------------------------------------------------------------------------------
	//! \param[in] world world the rockets fly through
	//! \param[in] carrier helicopter that fires the rockets, it is not in their way
	void RIS_Obstacles(notnull BaseWorld world, IEntity carrier)
	{
		m_World = world;
		m_Carrier = carrier;
		m_Line.Flags = TraceFlags.ENTS;
		m_Line.LayerMask = EPhysicsLayerPresets.Projectile;
		m_Ball.Flags = m_Line.Flags;
		m_Ball.LayerMask = m_Line.LayerMask;
		m_Sight.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Sight.LayerMask = m_Line.LayerMask;
		m_View.Flags = m_Sight.Flags;
		m_View.LayerMask = m_Line.LayerMask | EPhysicsLayerDefs.Foliage;
	}

	//------------------------------------------------------------------------------------------------
	//! \return height of the terrain or the sea, whichever is higher
	static float GetGround(notnull BaseWorld world, vector position)
	{
		float ground = world.GetSurfaceY(position[0], position[2]);
		if (world.IsOcean())
			ground = Math.Max(ground, world.GetOceanBaseHeight());

		return ground;
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres above the ground, negative below it
	float GetHeight(vector position)
	{
		return position[1] - GetGround(m_World, position);
	}

	//------------------------------------------------------------------------------------------------
	//! Look for objects between two places
	//! \param[in] room metres that have to be free on all sides, too
	//! \return part of the way that is free, 1 when nothing stands in it
	float GetFreePart(vector from, vector to, float room = 0)
	{
		TraceParam trace = m_Line;
		if (room > 0)
		{
			m_Ball.Radius = room;
			trace = m_Ball;
		}

		trace.Start = from;
		trace.End = to;
		return m_World.TraceMove(trace, CanStopRocket);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the helicopter that hides nothing from itself
	IEntity GetCarrier()
	{
		return m_Carrier;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] from place on the carrier
	//! \param[in] entity what to look at, null for only a place, and a place inside it
	//! \return true when neither the ground nor an object lies between them
	bool CanSee(vector from, IEntity entity, vector to)
	{
		m_Seen = entity;
		m_Sight.Start = from;
		m_Sight.End = to;
		return m_World.TraceMove(m_Sight, CanHide) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Like the eye and unlike the radar: leaves hide it, too
	//! \param[in] from place on the carrier
	//! \param[in] vehicle what to look at
	//! \return true when at least one part of it can be seen
	bool CanWatch(vector from, notnull IEntity vehicle)
	{
		vector low, high;
		vehicle.GetBounds(low, high);
		m_Seen = vehicle;
		foreach (vector part : PARTS)
		{
			vector place = low;
			for (int i = 0; i < 3; i++)
			{
				place[i] = Math.Lerp(low[i], high[i], part[i]);
			}

			m_View.Start = from;
			m_View.End = vehicle.CoordToParent(place);
			if (m_World.TraceMove(m_View, CanHide) >= 1)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Measures like a laser
	//! \param[in] way unit vector, where to
	//! \param[in] reach metres it can measure
	//! \param[out] entity what it has hit, null for the ground
	//! \return metres, -1 when nothing sends the light back
	float Measure(vector from, vector way, float reach, out IEntity entity = null)
	{
		m_Sight.Start = from;
		m_Sight.End = from + way * reach;
		m_Sight.TraceEnt = null;
		float part = m_World.TraceMove(m_Sight, CanStopRocket);
		entity = null;
		if (part >= 1)
			return -1;

		if (m_Sight.TraceEnt)
			entity = m_Sight.TraceEnt.GetRootParent();

		return part * reach;
	}

	//------------------------------------------------------------------------------------------------
	//! Measures how far one can see. Leaves stop no rocket, but the view.
	//! \param[in] way unit vector, where to
	//! \return metres, -1 when there is nothing within the reach
	float MeasureView(vector from, vector way, float reach)
	{
		m_View.Start = from;
		m_View.End = from + way * reach;
		float part = m_World.TraceMove(m_View, CanStopRocket);
		if (part >= 1)
			return -1;

		return part * reach;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanHide(notnull IEntity entity, vector start = "0 0 0", vector direction = "0 0 0")
	{
		if (Projectile.Cast(entity))
			return false;

		// What to look at can be a part of something larger, like the launcher of a battery, whose other parts do hide it
		while (entity)
		{
			if (entity == m_Carrier || entity == m_Seen)
				return false;

			entity = entity.GetParent();
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Rockets that are in the air already are gone before the next one gets there
	protected bool CanStopRocket(notnull IEntity entity, vector start = "0 0 0", vector direction = "0 0 0")
	{
		return !Projectile.Cast(entity) && entity.GetRootParent() != m_Carrier;
	}
}
