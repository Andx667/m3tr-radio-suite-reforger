//! Adds the M3TRS props (radio props and accessories) to Game Master's content browser.
//!
//! The browser lists the prefabs of the registries in SCR_PlacingEditorComponent on the editor's
//! edit mode prefab (EditorModeEdit.et). Instead of overriding that prefab, which would clash with
//! other mods, this appends the M3TRS registry after the vanilla ones when the component's prefab
//! data is built. It runs the same on every machine, so the prefab indexes match across the network.
modded class SCR_PlacingEditorComponentClass
{
	protected static const ResourceName M3TRS_REGISTRY = "{2196BA88A2B39299}Configs/Editor/PlaceableEntities/M3TRS/M3TRS_Props.conf";
	protected static const string M3TRS_EDIT_MODE = "EditorModeEdit";

	//------------------------------------------------------------------------------------------------
	void SCR_PlacingEditorComponentClass(IEntityComponentSource componentSource, IEntitySource parentSource, IEntitySource prefabSource)
	{
		// Only Game Master's edit mode, not Conflict's building mode and other editor modes
		if (!m_Registries || !prefabSource || !prefabSource.GetResourceName().Contains(M3TRS_EDIT_MODE))
			return;

		SCR_PlaceableEntitiesRegistry registry = SCR_ConfigHelperT<SCR_PlaceableEntitiesRegistry>.GetConfigObject(M3TRS_REGISTRY);
		if (!registry)
		{
			Print("[M3TRS] Game Master registry " + M3TRS_REGISTRY + " could not be loaded", LogLevel.WARNING);
			return;
		}

		m_aIndexes.Insert(m_iPrefabCount);
		m_iPrefabCount += registry.GetPrefabs().Count();
		m_Registries.Insert(registry);
	}
}
