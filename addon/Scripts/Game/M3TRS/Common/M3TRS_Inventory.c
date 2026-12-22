//! Inventory helpers shared by the M3TRS radio parts (antennas, GPS antenna).
class M3TRS_Inventory
{
	//------------------------------------------------------------------------------------------------
	//! First item in the user's inventory that has a component of the given type, null if none.
	static IEntity FindItemWithComponent(notnull IEntity user, typename componentType)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!inventory)
			return null;

		array<IEntity> items = {};
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (item && item.FindComponent(componentType))
				return item;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! All items in the user's inventory that have a component of the given type.
	//! \return number of items found
	static int GetItemsWithComponent(notnull IEntity user, typename componentType, notnull array<IEntity> outItems)
	{
		outItems.Clear();
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!inventory)
			return 0;

		array<IEntity> items = {};
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (item && item.FindComponent(componentType))
				outItems.Insert(item);
		}

		return outItems.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! True if the entity was spawned from one of the prefabs, or from a prefab inheriting from one
	static bool IsFromPrefab(notnull IEntity entity, notnull array<ResourceName> prefabs)
	{
		EntityPrefabData prefabData = entity.GetPrefabData();
		if (!prefabData)
			return false;

		BaseContainer prefab = prefabData.GetPrefab();
		while (prefab)
		{
			if (prefabs.Contains(prefab.GetResourceName()))
				return true;

			prefab = prefab.GetAncestor();
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Puts a prefab into the user's inventory, or next to the user when the inventory
	//! is full.
	static void GiveToUser(ResourceName prefab, notnull IEntity user)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (inventory && inventory.TrySpawnPrefabToStorage(prefab))
			return;

		SpawnForUser(prefab, user);
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Spawns a prefab at the user's feet, for an item that needs setting up (a
	//! battery's charge) before PutIntoInventory.
	//! \return the spawned entity, null if the prefab can't be loaded
	static IEntity SpawnForUser(ResourceName prefab, notnull IEntity user)
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		user.GetWorldTransform(params.Transform);
		params.Transform[3] = params.Transform[3] + vector.Up * 0.1;
		return GetGame().SpawnEntityPrefab(resource, user.GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Moves an item into the user's inventory; it stays where it is when the
	//! inventory is full.
	//! \return true if it went in
	static bool PutIntoInventory(notnull IEntity item, notnull IEntity user)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		return inventory && inventory.TryInsertItem(item);
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Removes an item from the user's inventory.
	//! \return true if it was removed
	static bool TakeFromUser(notnull IEntity item, notnull IEntity user)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		return inventory && inventory.TryDeleteItem(item);
	}

	//------------------------------------------------------------------------------------------------
	//! Shows or hides the child entities of an entity that have a component of the given type.
	//! They stay hidden while M3TRS_HideAttachmentsInSlotComponent hides them (radio worn or stored).
	static void SetChildrenVisible(notnull IEntity owner, typename markerType, bool visible)
	{
		if (visible && M3TRS_HideAttachmentsInSlotComponent.ShouldHide(owner))
			visible = false;

		IEntity child = owner.GetChildren();
		while (child)
		{
			if (child.FindComponent(markerType))
			{
				if (visible)
					child.SetFlags(EntityFlags.VISIBLE);
				else
					child.ClearFlags(EntityFlags.VISIBLE);
			}

			child = child.GetSibling();
		}
	}
}
