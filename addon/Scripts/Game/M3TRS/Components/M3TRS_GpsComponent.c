[ComponentEditorProps(category: "M3TRS", description: "GPS receiver of an M3TRS radio: built in, or with a socket for the GPS antenna.")]
class M3TRS_GpsComponentClass : ScriptComponentClass
{
}

//! GPS receiver of a radio. The MR3000P has GPS built in; the manpacks need the GPS antenna
//! (an item with M3TRS_GpsAntennaItemComponent) plugged into their socket for a fix.
//!
//! Whether the antenna is plugged in is set on the server and replicated. Child entities with
//! M3TRS_GpsAntennaVisualComponent show the plugged-in antenna.
class M3TRS_GpsComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.CheckBox, "GPS built in: always has a fix, no GPS antenna socket", category: "M3TRS")]
	protected bool m_bBuiltIn;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "GPS antenna plugged in when the radio spawns. Empty: none", "et", category: "M3TRS")]
	protected ResourceName m_sDefaultGpsAntenna;

	//! Prefab of the plugged-in GPS antenna, empty if none
	[RplProp(onRplName: "OnGpsAntennaChanged")]
	protected string m_sGpsAntenna;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (Replication.IsServer() && !m_bBuiltIn && !m_sDefaultGpsAntenna.IsEmpty())
			m_sGpsAntenna = m_sDefaultGpsAntenna;

		ApplyGpsAntenna();
	}

	//------------------------------------------------------------------------------------------------
	bool IsBuiltIn()
	{
		return m_bBuiltIn;
	}

	//------------------------------------------------------------------------------------------------
	bool HasGpsAntenna()
	{
		return !m_sGpsAntenna.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	//! True if the radio knows its position
	bool HasFix()
	{
		return m_bBuiltIn || HasGpsAntenna();
	}

	//------------------------------------------------------------------------------------------------
	//! The radio's position as a six-digit grid ("041 087") and its altitude above sea level in
	//! metres, read where the radio is (in a carrier's inventory: the carrier's position).
	//! \return false without a fix
	bool GetPosition(out string grid, out int altitude)
	{
		IEntity owner = GetOwner();
		if (!owner || !HasFix())
			return false;

		vector position = owner.GetOrigin();
		int gridX, gridZ;
		SCR_MapEntity.GetGridPos(position, gridX, gridZ, 2, 4);
		grid = PadGrid(gridX) + " " + PadGrid(gridZ);
		altitude = Math.Round(position[1]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Unplugs the GPS antenna.
	//! \return prefab of the antenna that was plugged in, empty if none was
	ResourceName RemoveGpsAntenna()
	{
		ResourceName prefab = m_sGpsAntenna;
		if (prefab.IsEmpty())
			return prefab;

		m_sGpsAntenna = string.Empty;
		Replication.BumpMe();
		ApplyGpsAntenna();
		return prefab;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Plugs in a GPS antenna.
	void FitGpsAntenna(ResourceName prefab)
	{
		m_sGpsAntenna = prefab;
		Replication.BumpMe();
		ApplyGpsAntenna();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnGpsAntennaChanged()
	{
		ApplyGpsAntenna();
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyGpsAntenna()
	{
		UpdateVisuals();
	}

	//------------------------------------------------------------------------------------------------
	//! Child entities marked as GPS antenna model are visible only while one is plugged in
	void UpdateVisuals()
	{
		IEntity owner = GetOwner();
		if (owner)
			M3TRS_Inventory.SetChildrenVisible(owner, M3TRS_GpsAntennaVisualComponent, HasGpsAntenna());
	}

	//------------------------------------------------------------------------------------------------
	protected static string PadGrid(int value)
	{
		string text = value.ToString();
		while (text.Length() < 3)
			text = "0" + text;

		return text;
	}
}
