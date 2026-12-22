[ComponentEditorProps(category: "M3TRS", description: "Marks a child entity of an M3TRS radio as an antenna model: shown while that antenna is fitted.")]
class M3TRS_AntennaVisualComponentClass : ScriptComponentClass
{
}

//! Marker for M3TRS_RadioAntennaComponent: the child entity carrying it is the model of one antenna
//! on the radio's connector, shown only while that antenna is fitted.
class M3TRS_AntennaVisualComponent : ScriptComponent
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Antenna prefab this model shows; prefabs inheriting from it too. Empty: shown with any antenna", "et", category: "M3TRS")]
	protected ResourceName m_sAntenna;

	//------------------------------------------------------------------------------------------------
	//! True if this model shows the fitted antenna (empty: none fitted)
	bool ShowsAntenna(ResourceName fitted)
	{
		if (fitted.IsEmpty())
			return false;

		if (m_sAntenna.IsEmpty())
			return true;

		return M3TRS_Inventory.IsPrefabFrom(fitted, {m_sAntenna});
	}
}
