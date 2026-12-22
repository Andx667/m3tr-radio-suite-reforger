[ComponentEditorProps(category: "M3TRS", description: "Makes this item a GPS antenna for the M3TRS manpacks' GPS socket.")]
class M3TRS_GpsAntennaItemComponentClass : ScriptComponentClass
{
}

//! An inventory item that plugs into the GPS socket of an M3TRS radio (M3TRS_GpsComponent).
class M3TRS_GpsAntennaItemComponent : ScriptComponent
{
	//------------------------------------------------------------------------------------------------
	//! First GPS antenna in the user's inventory, null if there is none.
	static IEntity FindInInventory(notnull IEntity user)
	{
		return M3TRS_Inventory.FindItemWithComponent(user, M3TRS_GpsAntennaItemComponent);
	}
}
