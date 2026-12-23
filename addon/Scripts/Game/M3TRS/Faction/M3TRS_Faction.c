//! Adds the M3TRS radios, antennas and batteries to the Arsenal.
//!
//! An arsenal offers the items in its faction's ITEM catalog. Instead of overriding vanilla's US
//! catalog, which would clash with other mods, this appends the M3TRS catalog to the faction's
//! list before it is initialised: vanilla merges catalogs of the same type into one. It runs the
//! same on every machine, so the catalog indexes match across the network.
//!
//! Only factions with the encryption key our radios use get them: the US, its Conflict variants
//! and mod factions built on it. The radios couldn't talk to any other faction's.
modded class SCR_Faction
{
	protected static const ResourceName M3TRS_CATALOG = "{F54F81BAA1E6F589}Configs/EntityCatalog/M3TRS/M3TRS_InventoryItems.conf";
	//! "Encryption key" of the radio prefabs
	protected static const string M3TRS_ENCRYPTION_KEY = "chickenNuggets";

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity owner)
	{
		if (!SCR_Global.IsEditMode())
			M3TRS_AddCatalog();

		super.Init(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void M3TRS_AddCatalog()
	{
		if (!m_aEntityCatalogs || GetFactionRadioEncryptionKey() != M3TRS_ENCRYPTION_KEY)
			return;

		// A faction without items has no arsenal to add to
		bool hasItems;
		foreach (SCR_EntityCatalog catalog : m_aEntityCatalogs)
		{
			if (catalog && catalog.GetCatalogType() == EEntityCatalogType.ITEM)
				hasItems = true;
		}

		if (!hasItems)
			return;

		// A new instance for each faction: its entries belong to the catalog they are merged into
		SCR_EntityCatalog radios = SCR_ConfigHelperT<SCR_EntityCatalog>.GetConfigObject(M3TRS_CATALOG);
		if (!radios)
		{
			Print("[M3TRS] Arsenal catalog " + M3TRS_CATALOG + " could not be loaded", LogLevel.WARNING);
			return;
		}

		m_aEntityCatalogs.Insert(radios);
	}
}
