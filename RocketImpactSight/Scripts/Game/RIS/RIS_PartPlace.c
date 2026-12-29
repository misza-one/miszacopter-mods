//! Where a part of the cockpit is in its helicopter, from how that is built. Its place in the world does not tell: on a
//! server the parts are sometimes a frame behind the helicopter while a picture is drawn, up to some centimetres in slow
//! flight, although the player sees them where they belong.
class RIS_PartPlace
{
	//------------------------------------------------------------------------------------------------
	//! \param[in] part child of the vehicle
	//! \param[out] place its axes and its origin in the coordinates of the vehicle
	static void Get(notnull IEntity vehicle, notnull IEntity part, out vector place[4])
	{
		part.GetLocalTransform(place);
		Animation animation = vehicle.GetAnimation();
		vector bone[4], local[4];

		// The number of a bone can be negative, only -1 is none
		if (part.GetPivot() == -1 || !animation || !animation.GetBoneMatrix(part.GetPivot(), bone))
			return;

		Math3D.MatrixCopy(place, local);
		Math3D.MatrixMultiply4(bone, local, place);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] eye place in the world, which has to fit where the vehicle is
	//! \param[in] place in the coordinates of the part
	//! \return metres from the one to the other
	static float GetDistance(vector eye, notnull IEntity part, vector place)
	{
		IEntity vehicle = part.GetRootParent();
		vector within[4];
		Get(vehicle, part, within);
		return vector.Distance(vehicle.CoordToLocal(eye), place.Multiply4(within));
	}
}
