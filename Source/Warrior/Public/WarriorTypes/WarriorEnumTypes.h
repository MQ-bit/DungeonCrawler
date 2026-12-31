#pragma once

UENUM()
enum class EWarriorBlockResult : uint8
{
	Blocked,
	Parried,
	GuardBroken
};

/** 약공격 입력이 들어온 순간의 움직임 */
UENUM()
enum class EWarriorMoveAttack : uint8
{
	None,
	Sprint,
	Roll
};

UENUM()
enum class EWarriorConfirmType : uint8
{
	Yes,
	No
};

UENUM()
enum class EWarriorValidType : uint8
{
	Valid,
	Invalid
};

UENUM()
enum class EWarriorSuccessType : uint8
{
	Successful,
	Failed
};

UENUM()
enum class EWarriorCountDownActionInput : uint8
{
	Start,
	Cancel
};

UENUM()
enum class EWarriorCountDownActionOutput : uint8
{
	Updated,
	Completed,
	Cancelled
};

UENUM(BlueprintType)
enum class EWarriorGameDifficulty : uint8
{
	Easy,
	Normal,
	Hard,
	Challenge
};

UENUM(BlueprintType)
enum class EWarriorInputMode : uint8
{
	GameOnly,
	UIOnly
};

/** 던전 방의 깊이. 드롭 등급 비율을 고른다. */
UENUM(BlueprintType)
enum class EWarriorDungeonZone : uint8
{
	Shallow,
	Middle,
	Deep
};
