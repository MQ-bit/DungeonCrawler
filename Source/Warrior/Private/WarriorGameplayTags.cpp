#include "WarriorGameplayTags.h"

namespace WarriorGameplayTags
{
	/** Input Tags **/
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Move,"InputTag.Move");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Look,"InputTag.Look");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_EquipAxe,"InputTag.EquipAxe");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_UnequipAxe,"InputTag.UnequipAxe");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_LightAttack_Axe,"InputTag.LightAttack.Axe");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_HeavyAttack_Axe,"InputTag.HeavyAttack.Axe");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Roll,"InputTag.Roll");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_SwitchTarget,"InputTag.SwitchTarget");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_SpecialWeaponAbility_Light,"InputTag.SpecialWeaponAbility.Light");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_SpecialWeaponAbility_Heavy,"InputTag.SpecialWeaponAbility.Heavy");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_PickUp_Potion,"InputTag.PickUp.Potion");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Inventory,"InputTag.Inventory");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Sprint,"InputTag.Sprint");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Skill_1,"InputTag.Skill.1");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Skill_2,"InputTag.Skill.2");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_DrinkPotion_Health,"InputTag.DrinkPotion.Health");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_DrinkPotion_Mana,"InputTag.DrinkPotion.Mana");

	UE_DEFINE_GAMEPLAY_TAG(InputTag_MustBeHeld,"InputTag.MustBeHeld");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_MustBeHeld_Block,"InputTag.MustBeHeld.Block");

	UE_DEFINE_GAMEPLAY_TAG(InputTag_Toggleable,"InputTag.Toggleable");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Toggleable_TargetLock,"InputTag.Toggleable.TargetLock");

	/** Player tags **/
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Equip_Axe,"Player.Ability.Equip.Axe");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Unequip_Axe,"Player.Ability.Unequip.Axe");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Attack,"Player.Ability.Attack");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Attack_Light_Axe,"Player.Ability.Attack.Light.Axe");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Attack_Heavy, "Player.Ability.Attack.Heavy");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Attack_Heavy_Axe,"Player.Ability.Attack.Heavy.Axe");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Attack_Skill, "Player.Ability.Attack.Skill");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_HitPause,"Player.Ability.HitPause");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Roll,"Player.Ability.Roll");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Block,"Player.Ability.Block");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Skill_ShieldCharge,"Player.Ability.Skill.ShieldCharge");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Skill_WarCry,"Player.Ability.Skill.WarCry");
	UE_DEFINE_GAMEPLAY_TAG(Player_Cooldown_Skill_ShieldCharge,"Player.Cooldown.Skill.ShieldCharge");
	UE_DEFINE_GAMEPLAY_TAG(Player_Cooldown_Skill_WarCry,"Player.Cooldown.Skill.WarCry");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_TargetLock,"Player.Ability.TargetLock");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_PickUp_Potion,"Player.Ability.PickUp.Potion");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Execute, "Player.Ability.Execute");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_OpenChest, "Player.Ability.OpenChest");



	UE_DEFINE_GAMEPLAY_TAG(Player_Weapon_Axe,"Player.Weapon.Axe");

	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Equip_Axe,"Player.Event.Equip.Axe");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Unequip_Axe,"Player.Event.Unequip.Axe");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_HitPause,"Player.Event.HitPause");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_SuccessfulBlock,"Player.Event.SuccessfulBlock");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_SwitchTarget_Left,"Player.Event.SwitchTarget.Left");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_SwitchTarget_Right,"Player.Event.SwitchTarget.Right");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_ActivateRage,"Player.Event.ActivateRage");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_AOE,"Player.Event.AOE");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_ConsumePotion,"Player.Event.ConsumePotion");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Execute, "Player.Event.Execute");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_OpenChest, "Player.Event.OpenChest");

	UE_DEFINE_GAMEPLAY_TAG(Player_Status_JumpToFinisher,"Player.Status.JumpToFinisher");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Rolling,"Player.Status.Rolling");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Blocking,"Player.Status.Blocking");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_TargetLock,"Player.Status.TargetLock");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Drinking,"Player.Status.Drinking");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_OpeningChest, "Player.Status.OpeningChest");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_GuardBroken,"Player.Status.GuardBroken");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_NoGuard, "Player.Status.NoGuard");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Charging,"Player.Status.Charging");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_WarCry,"Player.Status.WarCry");

	UE_DEFINE_GAMEPLAY_TAG(Player_SetByCaller_AttackType_Light,"Player.SetByCaller.AttackType.Light");
	UE_DEFINE_GAMEPLAY_TAG(Player_SetByCaller_AttackType_Heavy,"Player.SetByCaller.AttackType.Heavy");
	

	/** Enemy tags **/
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Melee,"Enemy.Ability.Melee");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Ranged,"Enemy.Ability.Ranged");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_SummonEnemies,"Enemy.Ability.SummonEnemies");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_SpawnPotion,"Enemy.Ability.SpawnPotion");

	UE_DEFINE_GAMEPLAY_TAG(Enemy_Weapon,"Enemy.Weapon");

	UE_DEFINE_GAMEPLAY_TAG(Enemy_Event_SummonEnemies,"Enemy.Event.SummonEnemies");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Event_TargetAcquired,"Enemy.Event.TargetAcquired");

	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Strafing,"Enemy.Status.Strafing");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_UnderAttack,"Enemy.Status.UnderAttack");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Unbloackable,"Enemy.Status.Unbloackable");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Staggered,"Enemy.Status.Staggered");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Groggy, "Enemy.Status.Groggy");

	/** Shared tags **/
	UE_DEFINE_GAMEPLAY_TAG(Shared_Ability_HitReact,"Shared.Ability.HitReact");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Ability_Death,"Shared.Ability.Death");

	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_MeleeHit,"Shared.Event.MeleeHit");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_HitReact,"Shared.Event.HitReact");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_SpawnProjectile,"Shared.Event.SpawnProjectile");

	UE_DEFINE_GAMEPLAY_TAG(Shared_SetByCaller_BaseDamage,"Shared.SetByCaller.BaseDamage");
	UE_DEFINE_GAMEPLAY_TAG(Shared_SetByCaller_Duration,"Shared.SetByCaller.Duration");

	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_Dead,"Shared.Status.Dead");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Front,"Shared.Status.HitReact.Front");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Left,"Shared.Status.HitReact.Left");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Right,"Shared.Status.HitReact.Right");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact_Back,"Shared.Status.HitReact.Back");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_Invincible,"Shared.Status.Invincible");

	/** Game Data tags **/
	UE_DEFINE_GAMEPLAY_TAG(GameData_Level_SurvivalGameModeMap,"GameData.Level.SurvivalGameModeMap");
	UE_DEFINE_GAMEPLAY_TAG(GameData_Level_MainMenuMap,"GameData.Level.MainMenuMap");
	UE_DEFINE_GAMEPLAY_TAG(GameData_Level_DungeonMap,"GameData.Level.DungeonMap");

	UE_DEFINE_GAMEPLAY_TAG(GameData_SaveGame_Slot_1,"GameData.SaveGame.Slot.1");

	/** Item tags **/
	UE_DEFINE_GAMEPLAY_TAG(Item_Slot_Weapon,"Item.Slot.Weapon");
	UE_DEFINE_GAMEPLAY_TAG(Item_Slot_Head,"Item.Slot.Head");
	UE_DEFINE_GAMEPLAY_TAG(Item_Slot_Chest,"Item.Slot.Chest");
	UE_DEFINE_GAMEPLAY_TAG(Item_Slot_Hands, "Item.Slot.Hands");
	UE_DEFINE_GAMEPLAY_TAG(Item_Slot_Legs,"Item.Slot.Legs");
	UE_DEFINE_GAMEPLAY_TAG(Item_Slot_Shield,"Item.Slot.Shield");

	/** Stat tags **/
	UE_DEFINE_GAMEPLAY_TAG(Stat_MaxHealth,"Stat.MaxHealth");
	UE_DEFINE_GAMEPLAY_TAG(Stat_AttackPower,"Stat.AttackPower");
	UE_DEFINE_GAMEPLAY_TAG(Stat_DefensePower,"Stat.DefensePower");
	UE_DEFINE_GAMEPLAY_TAG(Stat_MovementSpeed,"Stat.MovementSpeed");
	UE_DEFINE_GAMEPLAY_TAG(Stat_AttackSpeed,"Stat.AttackSpeed");
	UE_DEFINE_GAMEPLAY_TAG(Stat_MaxStamina,"Stat.MaxStamina");
	UE_DEFINE_GAMEPLAY_TAG(Stat_MaxMana,"Stat.MaxMana");

	/** Class tags **/
	UE_DEFINE_GAMEPLAY_TAG(Class_Warrior,"Class.Warrior");
	UE_DEFINE_GAMEPLAY_TAG(Class_Ranger,"Class.Ranger");
	UE_DEFINE_GAMEPLAY_TAG(Class_Mage,"Class.Mage");

}