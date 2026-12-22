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
	//! Server only. Puts a prefab into the user's inventory, or next to the user when the inventory
	//! is full.
	static void GiveToUser(ResourceName prefab, notnull IEntity user)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (inventory && inventory.TrySpawnPrefabToStorage(prefab))
			return;

		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		user.GetWorldTransform(params.Transform);
		params.Transform[3] = params.Transform[3] + vector.Up * 0.1;
		GetGame().SpawnEntityPrefab(resource, user.GetWorld(), params);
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
