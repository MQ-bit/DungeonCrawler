# 파이터식 전투 Implementation Plan

**Goal:** 분노와 무기 특수기를 걷어 내고, 스태미나·마나, 방향 막기와 패링, 기본 방패, 기술 2개, 들고 다니는 포션과 로비 포션 구매로 전투를 느리고 무겁게 바꾼다.
**Architecture:** 자원은 GAS 속성(`CurrentStamina/MaxStamina` 신설, `CurrentMana/MaxMana` 재사용)이고, 스태미나 회복과 달리기는 주인공의 새 컴포넌트가 프레임마다 계산한다. 막기 결과(일반, 패링, 가드 브레이크)는 주인공 C++ 함수 하나가 정하고 적 근접·투사체 판정이 그것을 부른다. 기술과 포션 마시기는 C++ GA와 그 블루프린트 자식, 비용과 쿨다운은 GAS Cost/Cooldown GE로 만든다.
**Engine / stack:** UE 5.9, C++ 모듈 `Warrior`, GAS, Enhanced Input(`DA_InputConfig`, `IMC_Default`, `IMC_Axe`), UMG(C++로 짜는 `UWarriorRunHUDWidget`·`UWarriorStashWidget`과 블루프린트 `WBP_HeroOverlay`), 에디터 조작은 MCP(포트 8100)와 Python.
**Spec:** `docs/specs/2026-12-20-fighter-combat-design.md`

## Global Constraints
- 싱글플레이. 복제를 고려하지 않는다.
- 공개 레포. 서드파티와 그 파생 에셋은 git에 넣지 않는다. 커밋에 AI 공동 작성자 트레일러를 넣지 않는다.
- 테스트는 실제 세이브 슬롯을 쓰지 않는다(`DungeonCrawlerTestSlot` 가드).
- 에디터가 켜져 있으면 C++을 빌드하지 않는다. `Build.bat ... -NoHotReloadFromIDE`.
- 주석은 '왜'만 한 줄. shortcut은 `shortcut: <한계>, <언제 바꿀지>`.
- 각 작업 끝: 에디터 빌드, 전체 테스트(`DungeonCrawler`), 바꾼 블루프린트 컴파일 오류 0.

## 설계와 다르게 정한 것 (Ruling)
1. 막기 스태미나 비용: 막는 순간에는 적 공격의 피해가 아직 계산되지 않는다(피해 사양은 적 GA가 맞은 뒤에 만든다). 그래서 적과 투사체마다 `BlockStaminaDamage`(그 공격 피해 × 1.5에 해당)를 두고 `max(5, BlockStaminaDamage - 방패 방어력)`을 쓴다. 틀렸을 때 비용: 무기나 버프로 적 피해가 바뀌어도 막기 부담은 그대로다.
2. 포션 가격: 판매 가격(`GetSellPrice`)처럼 `UWarriorStash::GetPotionPrice` 한 곳에 둔다. 틀렸을 때 비용: 물건이 늘면 데이터로 옮겨야 한다.

## Review Focus
1. 분노와 특수기를 지우며 남은 참조로 블루프린트가 깨지거나 HUD가 비는 것 → Task 2 Step 6, 7
2. 좌클릭 짧게/길게 판정이 Started로 묶여 누르자마자 약공격이 나가거나 길게 눌러도 강공격이 안 나가는 것 → Task 2 Step 3, 8
3. 패링 창 판정이 C++(비용)과 `GA_Hero_Block`(마무리 일격, 큐) 두 곳에서 어긋나는 것 → Task 4 Step 5, 8
4. 포션이 판 사이에 복제되거나 사라지는 것(탈출, 사망, 자동 챙기기) → Task 6 Step 7
5. 기존 세이브의 골드를 100으로 덮는 것 → Task 7 Step 2

---

### Task 1: 기본 방패와 기본 장비 규칙

**Files:**
- Modify: `Source/Warrior/Public/Items/WarriorStash.h`, `Private/Items/WarriorStash.cpp` (`GetStarterWeaponId`, `IsStarterWeapon`)
- Modify: `Private/GameModes/WarriorDungeonGameMode.cpp` (`FinishRun` 필터)
- Modify: `Private/Components/Equipment/HeroEquipmentComponent.cpp` (`Unequip`)
- Modify: `Private/Widgets/WarriorBagWidget.cpp` (벗기 버튼 숨김 조건)
- Modify: `Private/Tests/WarriorRunTests.cpp`, `WarriorEquipmentTests.cpp`, `WarriorStashTests.cpp`
- Assets: `/Game/DungeonCrawler/Items/Definitions/DA_Item_Shield_Starter`(새), `/Game/DungeonCrawler/Characters/Hero/DA_Hero`(`StartingLoadout`)

**Interfaces:**
- Produces: `static bool UWarriorStash::IsStarterItem(const FWarriorItemInstance& Item)`, `static TConstArrayView<FPrimaryAssetId> UWarriorStash::GetStarterItemIds()` (검 `DA_Item_Axe_Starter`, 방패 `DA_Item_Shield_Starter`). `GetStarterWeaponId`, `IsStarterWeapon`은 지운다.

- [ ] Step 1: 테스트를 먼저 쓴다.
  - `DungeonCrawler.Equipment.StarterShieldCannotBeUnequipped`: 시작 방패를 입힌 뒤 `Unequip(Item_Slot_Shield)`가 false, 방패 칸이 그대로다.
  - `DungeonCrawler.Stash.CompleteRunSkipsStarterShield`: 탈출로 시작 방패와 다른 아이템을 넘기면 창고에는 다른 아이템만 들어간다.
  - `DungeonCrawler.Run.RunResultSkipsStarterShield`: `FinishRun` 결과에 시작 방패가 없다.
- [ ] Step 2: Verify: 빌드 후 위 세 테스트 실행 → 셋 다 실패(정의가 없거나 거절하지 않음).
- [ ] Step 3: `DA_Item_Shield_Starter`를 `DA_Item_Shield_Round`에서 복제한다. 이름 "낡은 원형 방패", `BaseStats` 비움, 메시와 변환은 그대로 둔다. 드롭 목록에는 넣지 않는다.
- [ ] Step 4: `GetStarterItemIds`, `IsStarterItem`을 만들고 기존 두 사용처(`CompleteRun`, `FinishRun`)를 바꾼다. 정적 초기화 순서 문제를 피하려고 처음 부를 때 만드는 함수 안 static 배열로 둔다(지금 주석 유지).
- [ ] Step 5: `Unequip`이 `Item_Slot_Shield`도 거절하고, 가방 화면의 벗기 버튼도 방패 칸에서 숨긴다. 기존 shortcut 주석은 무기에 대한 것이라 방패용 이유 한 줄을 더한다(기본 방패가 늘 있어야 막기가 성립한다).
- [ ] Step 6: `DA_Hero.StartingLoadout`에 시작 방패 일반 등급을 더한다.
- [ ] Step 7: Verify: 전체 테스트 통과(테스트 수 +3). 데모 맵 Play → 시작하자마자 왼팔에 방패가 보이고, 가방 화면 방패 줄에 벗기 버튼이 없다.

### Task 2: 키 재배치, 분노와 무기 특수기 제거

**Files:**
- Modify: `Public/Components/Input/WarriorInputComponent.h` (`BindAbilityInputAction`)
- Modify: `Public/WarriorGameplayTags.h/.cpp` (분노·특수기 태그 제거)
- Modify: `Public/AbilitySystem/WarriorAttributeSet.h/.cpp` (`CurrentRage`, `MaxRage`와 그 분기 제거)
- Modify: 분노·특수기를 쓰는 C++ 전부(이 작업 Step 5에서 grep으로 확정한 목록)
- Assets: `IA_LightAttack_Axe`, `IA_HeavyAttack_Axe`, `IMC_Axe`, `IMC_Default`, `DA_InputConfig`, `DA_Hero`, `WBP_HeroOverlay`, `GE_Hero_StartUp`, 무기 블루프린트(`BP_HeroAxe`와 자식들), 지울 에셋: `GA_Hero_Rage`, `GE_Hero_Cost_Rage`, `GE_Hero_GainRage`, `GC_Hero_ActivateRage`, `IA_Rage`, `GA_Hero_LightWeaponAbility_Axe`, `GA_Hero_HeavyWeaponAbility_Axe`, `GE_Hero_Cooldown_AxeAbility_Light/Heavy`, `IA_SpecialWeaponAbility_Light/Heavy/Trigger`

**Interfaces:**
- Produces: 능력 입력은 입력 액션 에셋에 트리거가 있으면 `ETriggerEvent::Triggered`, 없으면 `Started`에 눌림으로 묶인다(뗌은 그대로 `Completed`).
- `BP_RagePotion`은 Task 6에서 마나 포션으로 바꾸므로 지우지 않는다. 분노 발동 몽타주는 Task 5의 전투 함성이 쓰므로 GA만 지우고 몽타주는 남긴다.

- [ ] Step 1: `IA_LightAttack_Axe`의 트리거를 `Tap`(TapReleaseTimeThreshold 0.4), `IA_HeavyAttack_Axe`의 트리거를 `Hold`(HoldTimeThreshold 0.4, bIsOneShot true)로 둔다.
- [ ] Step 2: `IMC_Axe`: `IA_Block` → RightMouseButton, `IA_HeavyAttack_Axe` → LeftMouseButton, `IA_Rage`와 `IA_SpecialWeaponAbility_*` 매핑 제거. `IMC_Default`: `IA_Roll` → LeftControl.
- [ ] Step 3: `BindAbilityInputAction`의 눌림 이벤트를 위 규칙으로 바꾼다.
- [ ] Step 4: 분노·특수기 에셋마다 참조자를 Python(`EditorAssetLibrary.find_package_referencers_for_asset`)으로 뽑아 목록을 만든다. Expected: 목록에 위 Assets 밖의 에셋이 있으면 그것도 이 작업에서 정리한다.
- [ ] Step 5: C++에서 `Rage`, `SpecialWeaponAbility`, `CurrentRage`를 grep해 태그, 속성, UI 델리게이트, 무기 특수기 부여 코드를 지운다. `FOnAbilityIconSlotUpdatedDelegate`와 `FOnAbilityCooldownBeginDelegate`는 Task 5가 쓰므로 남긴다.
- [ ] Step 6: 에셋 정리: `DA_Hero`의 분노 능력, `GE_Hero_StartUp`의 분노 수정자, 무기 블루프린트의 특수기 배열, `WBP_HeroOverlay`의 분노 막대를 지우고, 지울 에셋을 지운다.
- [ ] Step 7: Verify: 에디터 빌드, 전체 테스트 통과, `WBP_HeroOverlay`·`DA_Hero`·무기 블루프린트·공격 GA 컴파일 오류 0, 로그에 누락 참조 경고 없음.
- [ ] Step 8: Verify (데모 맵 Play): 좌클릭 짧게 → 뗄 때 약공격, 좌클릭 0.4초 이상 → 강공격, 우클릭 → 막기(방패 앞으로), Ctrl → 구르기, Shift·Space → 아무 일 없음, 좌클릭을 길게 누른 채 우클릭 → 막기만 나가고 강공격은 안 나감(공격 GA의 ActivationBlockedTags에 Blocking이 없으면 이 작업에서 더함), HUD에 분노 막대와 특수기 아이콘 없음.

### Task 3: 스태미나·마나, 달리기, HUD 막대

**Files:**
- Create: `Public/AbilitySystem/WarriorStaminaMath.h` (순수 계산)
- Create: `Public/Components/Stamina/HeroStaminaComponent.h`, `Private/Components/Stamina/HeroStaminaComponent.cpp`
- Modify: `WarriorAttributeSet.h/.cpp`, `GE_HeroEquipment.cpp`(스탯 맵), `WarriorGameplayTags.h/.cpp`, `WarriorHeroCharacter.h/.cpp`(컴포넌트, 달리기 입력, `RefreshMaxWalkSpeed`), `Widgets/WarriorRunHUDWidget.h/.cpp`
- Create test: `Private/Tests/WarriorStaminaTests.cpp`
- Assets: `IA_Sprint`(새, Digital), `IMC_Default`(LeftShift), `DA_InputConfig`(네이티브 `InputTag.Sprint`), `GE_Hero_StartUp`(스태미나·마나 100), `GE_Hero_Cost_Roll`(새, 즉시 `CurrentStamina` -20), `GA_Hero_Roll`(Cost GE)

**Interfaces:**
- Produces 속성: `UWarriorAttributeSet::CurrentStamina`, `MaxStamina` (ATTRIBUTE_ACCESSORS). 현재 값은 `PreAttributeChange`와 `PostGameplayEffectExecute`에서 0~최대로 자른다. 최대가 줄면 현재 값을 최대로 깎는다(체력과 같은 방식).
- Produces 태그: `Stat.MaxStamina`, `Stat.MaxMana`, `InputTag.Sprint`, `Player.Status.Drinking`(Task 6가 붙임).
- Produces 계산:
  ```cpp
  namespace WarriorStaminaMath
  {
      constexpr float RegenPerSecond = 30.f, RegenDelay = 0.8f, BlockingRegenScale = 1.f / 3.f;
      constexpr float SprintDrainPerSecond = 15.f, SprintRestartThreshold = 20.f, SprintSpeedScale = 1.5f, BlockingSpeedScale = 0.5f;
      // 달리면 줄고, 아니면 지연이 지난 뒤 회복한다.
      float Step(float Current, float Max, float DeltaSeconds, float SecondsSinceSpent, bool bSprinting, bool bBlocking, float RegenScale);
  }
  ```
- Produces 컴포넌트: `UHeroStaminaComponent : UActorComponent` (Tick)
  - `void SetSprintHeld(bool bHeld);`
  - `bool IsSprinting() const;` 누르고 있음 && 수평 속도 > 10 && Blocking·Drinking 태그 없음 && `Player.Ability.Attack` 하위 능력이 활성 아님 && 바닥 잠금 아님.
  - 바닥 잠금: 달리다 0이 되면 켜지고, 스태미나가 `SprintRestartThreshold` 이상이면 풀린다.
  - `CurrentStamina`가 줄 때마다 마지막 사용 시각을 갱신한다(속성 변경 델리게이트).
  - `float RegenScale` 기본 1. Task 5의 전투 함성이 1.5로 올린다(태그 `Player.Status.WarCry` 있으면 1.5).
- 주인공: `RefreshMaxWalkSpeed`가 달리기면 × `SprintSpeedScale`, Blocking 또는 Drinking이면 × `BlockingSpeedScale`.

- [ ] Step 1: `WarriorStaminaTests.cpp`에 `Step` 테스트를 쓴다: 지연 전 회복 없음, 지연 뒤 초당 30, 막는 중 10, 달리면 초당 15 감소, 0과 최대에서 자름.
- [ ] Step 2: Verify: 빌드 실패(헤더 없음) 확인 후 헤더를 만들고 테스트 실패 확인 → 구현 → 통과.
- [ ] Step 3: 속성 두 개와 스탯 태그 두 개를 더하고 `GE_HeroEquipment` 스탯 맵에 잇는다. `GE_Hero_StartUp`에서 스태미나·마나 최대·현재를 100으로 둔다.
- [ ] Step 4: 컴포넌트 테스트(`FHeroTestRig`): 스태미나를 40 깎고 0.5초 진행 → 그대로, 1초 더 → 회복됨. 달리기 잠금: 달리다 0 → `IsSprinting` false, 20 미만 동안 false, 20 이상에서 true.
- [ ] Step 5: 컴포넌트를 구현하고 주인공에 붙인다. Shift(`IA_Sprint`) Started/Completed를 `SetSprintHeld`에 묶는다. `RefreshMaxWalkSpeed`를 달리기·막기·마시기 상태가 바뀔 때도 부른다.
- [ ] Step 6: `GE_Hero_Cost_Roll`을 만들고 `GA_Hero_Roll`의 Cost GE로 둔다.
- [ ] Step 7: `UWarriorRunHUDWidget`에 스태미나(초록)·마나(파랑) 막대 두 개를 체력 막대 바로 아래에 둔다. 값은 `NativeTick`에서 속성을 읽는다.
- [ ] Step 8: Verify: 전체 테스트 통과. 데모 맵 Play → Shift를 누르고 걸으면 빨라지고 초록 막대가 준다. 바닥나면 걷기로 돌아가고, 20까지 다시 찰 때까지 Shift가 안 먹는다. Ctrl 구르기마다 20이 줄고, 20 미만이면 구르지 않는다. 우클릭 막는 동안 이동이 느려진다.

### Task 4: 위치 기준 막기, 가드 브레이크, 패링

**Files:**
- Modify: `Private/WarriorFunctionLibrary.cpp` (`IsValidBlock`)
- Modify: `Public/Characters/WarriorEnemyCharacter.h` (`BlockStaminaDamage`), `Public/Items/WarriorProjectileBase.h` (`BlockStaminaDamage`)
- Modify: `Private/Components/Combat/EnemyCombatComponent.cpp`, `Private/Items/WarriorProjectileBase.cpp` (막기 유효 시 주인공 호출)
- Modify: `WarriorHeroCharacter.h/.cpp` (막기 시작 시각, `ReceiveBlockedAttack`), `HeroEquipmentComponent.h/.cpp` (`GetSlotStat`), `WarriorGameplayTags.h/.cpp`
- Create test: `Private/Tests/WarriorBlockTests.cpp`
- Assets: `GE_Hero_GuardBreak`(1초, `Player.Status.GuardBroken`), `GE_Enemy_ParryStagger`(1.2초, `Enemy.Status.Staggered`), `GA_Hero_Block`(그래프), 주인공 공격·막기·구르기 GA의 ActivationBlockedTags, 적 근접 GA의 ActivationBlockedTags, 적 블루프린트별 `BlockStaminaDamage`

**Interfaces:**
- Produces:
  ```cpp
  UENUM() enum class EWarriorBlockResult : uint8 { Blocked, Parried, GuardBroken };
  // 막기가 유효한 공격마다 부른다. 패링이면 비용 없이 적을 경직시키고 마나를 채운다.
  EWarriorBlockResult AWarriorHeroCharacter::ReceiveBlockedAttack(AActor* Attacker, float StaminaDamage);
  float UHeroEquipmentComponent::GetSlotStat(FGameplayTag SlotTag, FGameplayTag StatTag) const; // 기본 능력치 + 접사
  ```
- 값: 막기 각도 반폭 60도, 패링 창 0.25초, 패링 마나 +15, 비용 `max(5, StaminaDamage - 방패 DefensePower)`.
- 태그: `Player.Status.GuardBroken`, `Enemy.Status.Staggered`.

- [ ] Step 1: 테스트를 쓴다(`FHeroTestRig` + `AWarriorTestEnemyCharacter`).
  - `IsValidBlock`: 정면 0도·50도 → true, 70도·뒤 → false(서로 바라보는 방향과 상관없이 위치로).
  - 막기 시작 0.5초 뒤 `ReceiveBlockedAttack(적, 30)` → Blocked, 스태미나 100 → 70(방패 방어력 0).
  - 0.1초 안 → Parried, 스태미나 그대로, 마나 +15, 적에게 `Enemy.Status.Staggered`.
  - 스태미나 10에서 30짜리 → GuardBroken, 스태미나 0, 주인공에게 `Player.Status.GuardBroken`, Blocking 태그 없음.
- [ ] Step 2: Verify: 테스트 실패 확인.
- [ ] Step 3: `IsValidBlock(InAttacker, InDefender)`를 위치 기준으로 바꾼다. 수평면에서 수비자 정면과 공격자 방향의 내적이 `cos(60°)` 이상이면 유효.
- [ ] Step 4: 주인공이 Blocking 태그가 붙는 순간의 월드 시간을 기록하고(태그 이벤트 구독), `ReceiveBlockedAttack`을 구현한다. 가드 브레이크는 막기 능력을 취소하고(`Player.Ability.Block` 태그로 취소) `GE_Hero_GuardBreak`를 붙이고 주인공에게 `Shared.Event.HitReact`를 보낸다. 패링은 적 ASC에 `GE_Enemy_ParryStagger`를 붙이고 적에게 `Shared.Event.HitReact`를 보낸다.
- [ ] Step 5: 적 근접(`EnemyCombatComponent`)과 투사체에서 막기가 유효하면 `SuccessfulBlock` 이벤트를 보내기 전에 `ReceiveBlockedAttack`을 부른다. 기본값: 적 20, 투사체 15.
- [ ] Step 6: 데이터: 수호자 20, 글레이서 근접 15, 타락한 기사 30, 서리 거인 45. 공격·막기·구르기 GA의 ActivationBlockedTags에 `Player.Status.GuardBroken`, 적 근접 GA에 `Enemy.Status.Staggered`.
- [ ] Step 7: `GA_Hero_Block` 그래프: 일반 막기 분기의 `SetGlobalTimeDilation(0.2) → Delay 0.08 → 1.0`을 지우고, 완벽한 막기 분기에 `SetGlobalTimeDilation(0.05) → Delay 0.005 → 1.0`(실제 약 0.1초)을 넣는다. 완벽한 막기 판정 값 0.25는 C++과 같다는 것을 그래프에서 확인한다.
- [ ] Step 8: Verify: 전체 테스트 통과, `GA_Hero_Block` 컴파일 오류 0. 데모 맵 Play: 수호자를 정면에서 막으면 막히고 초록 막대가 준다. 옆으로 돌아 막으면 맞는다. 계속 막아 0이 되면 막기가 풀리고 잠깐 못 움직인다. 공격 직전에 막으면 적이 비틀거리고 다음 좌클릭이 마무리 일격으로 나가며 파란 막대가 찬다.

### Task 5: 기술 2개 (Q 방패 돌진, R 전투 함성)

**Files:**
- Create: `Public/AbilitySystem/Abilities/HeroGameplayAbility_ShieldCharge.h/.cpp`, `HeroGameplayAbility_WarCry.h/.cpp`
- Modify: `WarriorGameplayTags.h/.cpp`, `HeroStaminaComponent.cpp`(전투 함성 회복 배율), `EnemyCombatComponent.cpp`(돌진 중 정면 막기), `WarriorRunHUDWidget.cpp`(마나 비용 표시)
- Create test: `Private/Tests/WarriorSkillTests.cpp`
- Assets: `GA_Hero_ShieldCharge`, `GA_Hero_WarCry`(C++ GA의 블루프린트 자식: 몽타주, 아이콘, Cost·Cooldown GE), `GE_Hero_Cost_ShieldCharge`(마나 -30), `GE_Hero_Cost_WarCry`(-40), `GE_Hero_Cooldown_ShieldCharge`(10초), `GE_Hero_Cooldown_WarCry`(30초), `GE_Hero_WarCry`(8초, AttackPower × 1.2, `Player.Status.WarCry`), `GE_Enemy_Flinch`(1.5초, `Enemy.Status.Staggered`), `IA_Skill_1`(Q), `IA_Skill_2`(R), `IMC_Default`, `DA_InputConfig`, `DA_Hero`(능력 세트), `WBP_HeroOverlay`(아이콘 칸 태그를 Skill_1/2로)

**Interfaces:**
- Produces 태그: `InputTag.Skill.1`, `InputTag.Skill.2`, `Player.Ability.Skill.ShieldCharge`, `Player.Ability.Skill.WarCry`, `Player.Cooldown.Skill.ShieldCharge`, `Player.Cooldown.Skill.WarCry`, `Player.Status.Charging`, `Player.Status.WarCry`.
- Produces:
  ```cpp
  // 반경 안 적에게 움찔을, 자신에게 버프를 건다. 맞은 적 수를 돌려준다.
  static int32 UHeroGameplayAbility_WarCry::ApplyWarCry(AWarriorHeroCharacter* Hero, float Radius,
      TSubclassOf<UGameplayEffect> SelfBuff, TSubclassOf<UGameplayEffect> EnemyFlinch);
  ```
- 방패 돌진: 몽타주 재생과 함께 `ApplyRootMotionConstantForce`(정면, 400cm/0.4초). 그동안 `Player.Status.Charging`. 정면 1.5m 캡슐에 처음 닿은 적마다 무기 기본 피해 × 0.5의 피해 사양(강공격 공격 유형 태그), `LaunchCharacter` 정면 600, `GE_Enemy_ParryStagger`를 1초로 쓰지 않고 `GE_Enemy_Flinch`(1.5초)를 쓴다.
- 돌진 중 정면 공격: `EnemyCombatComponent`가 Charging을 Blocking처럼 보되 `ReceiveBlockedAttack`을 부르지 않는다(비용 없음).

- [ ] Step 1: 테스트: `ApplyWarCry`가 5m 적에게 Staggered, 7m 적에게 없음, 주인공 AttackPower 10 → 12와 `Player.Status.WarCry`. 마나 20일 때 돌진 능력 `CanActivateAbility` false(Cost GE로).
- [ ] Step 2: Verify: 실패 확인 → 구현 → 통과.
- [ ] Step 3: 블루프린트 자식, GE, 입력, `DA_Hero` 능력 세트를 만든다. 몽타주는 돌진에 막기 시작 몽타주, 함성에 분노 발동 몽타주(Task 2에서 GA만 지우고 몽타주는 남긴다)를 쓴다. 연출은 돌진 끝에 `NS_BlockImpact`, 함성에 먼지·충격파 성격의 가진 나이아가라 하나(이 단계에서 후보 캡처 후 고름).
- [ ] Step 4: HUD: 기존 아이콘 칸이 `InputTag.Skill.1/2`로 아이콘과 쿨다운을 받는다. `UWarriorRunHUDWidget`에 "Q 30 / R 40" 표시를 두고 마나가 모자라면 회색으로.
- [ ] Step 5: Verify: 전체 테스트 통과, 새 GA·`WBP_HeroOverlay` 컴파일 오류 0. 데모 맵 Play: Q로 앞으로 돌진해 수호자를 밀치고 비틀거리게 한다. R로 주변 적이 움찔하고 8초 동안 피해가 늘어난다. 마나가 모자라면 눌러도 아무 일 없고 표시가 회색이다. 쿨다운이 아이콘에 보인다.

### Task 6: 포션 허리띠와 마시기

**Files:**
- Modify: `Public/Items/WarriorItemTypes.h` (`EWarriorPotionType`)
- Modify: `HeroInventoryComponent.h/.cpp` (허리띠), `WarriorPotionBase.h/.cpp` (종류), `HeroGameplayAbility_PickUpPotion.cpp` (허리띠에 넣기)
- Create: `Public/AbilitySystem/Abilities/HeroGameplayAbility_DrinkPotion.h/.cpp`
- Modify: `WarriorStash.h/.cpp`, `SaveGame/WarriorSaveGame.h` (`StashPotions`), `WarriorDungeonGameMode.cpp` (`StartRun`, `FinishRun`), `WarriorRunHUDWidget.cpp` (개수)
- Create test: `Private/Tests/WarriorPotionTests.cpp`
- Assets: `BP_RagePotion` → 이름 `BP_ManaPotion`(파란색, 종류 Mana), `BP_HealthPotion`(종류 Health), `GA_Hero_DrinkPotion_Health`, `GA_Hero_DrinkPotion_Mana`, `GE_Potion_Health`(5초, 1초마다 최대 체력의 8%), `GE_Potion_Mana`(즉시 +50), `IA_DrinkPotion_Health`(2), `IA_DrinkPotion_Mana`(3), `IMC_Default`, `DA_InputConfig`, `DA_Hero`, `DemoMap`(홀에 체력·마나 포션 3개씩)

**Interfaces:**
- Produces:
  ```cpp
  UENUM(BlueprintType) enum class EWarriorPotionType : uint8 { Health, Mana };
  // UHeroInventoryComponent
  static constexpr int32 MaxPotionsPerType = 3;
  int32 GetPotionCount(EWarriorPotionType Type) const;
  bool AddPotion(EWarriorPotionType Type);      // 가득이면 false
  bool RemovePotion(EWarriorPotionType Type);   // 없으면 false
  const TMap<EWarriorPotionType, int32>& GetPotions() const;
  void SetPotions(const TMap<EWarriorPotionType, int32>& InPotions); // 종류별 최대로 자름
  // UWarriorStash
  int32 GetPotionCount(EWarriorPotionType Type) const;
  TMap<EWarriorPotionType, int32> TakePotionsForRun(int32 MaxPerType); // 창고에서 뺀다
  void AddPotions(const TMap<EWarriorPotionType, int32>& InPotions);   // 저장한다
  ```
- 마시기 GA: `PotionType`, `DrinkSeconds = 1.f`, `TSubclassOf<UGameplayEffect> PotionEffect`. 개수가 0이면 활성 불가. 활성 동안 `Player.Status.Drinking`(막기·공격·구르기·달리기 차단, 이동 × 0.5). `Shared.Event.HitReact`를 받으면 취소(포션 유지). 다 마시면 `RemovePotion` 후 효과 적용.
- `UWarriorStash::CompleteRun`이 탈출 시 허리띠 포션을 받도록 인자를 더한다: `void CompleteRun(bool bExtracted, TConstArrayView<FWarriorItemInstance> CarriedItems, const TMap<EWarriorPotionType, int32>& CarriedPotions);`

- [ ] Step 1: 테스트: 허리띠 최대 3(4번째 false), Remove가 0에서 false. 창고에 체력 5, 마나 1 → `TakePotionsForRun(3)`이 3·1을 주고 창고에 2·0이 남는다. 탈출 → 허리띠 포션이 창고로, 사망 → 창고 그대로. 저장 후 다시 읽어도 같다(테스트 슬롯).
- [ ] Step 2: Verify: 실패 확인 → 구현 → 통과.
- [ ] Step 3: `StartRun`이 창고에서 챙긴 포션을 `SetPotions`로 넣고, `FinishRun`이 허리띠 포션을 `CompleteRun`에 넘긴다.
- [ ] Step 4: 줍기 GA가 포션을 `AddPotion`으로 넣고 성공한 것만 지운다. 가득이면 바닥에 남긴다.
- [ ] Step 5: 마시기 GA와 블루프린트 자식, GE, 입력, 능력 세트를 만든다.
- [ ] Step 6: HUD에 "2 체력 ×N / 3 마나 ×N"을 둔다. 데모 맵 홀에 포션을 놓는다.
- [ ] Step 7: Verify: 전체 테스트 통과. 데모 맵 Play: E로 포션을 주우면 개수가 오르고 3개에서 멈춘다. 2를 누르면 1초 동안 느려지고 그 뒤 5초에 걸쳐 체력이 찬다. 마시는 도중 맞으면 끊기고 개수가 그대로다. 3을 누르면 파란 막대가 50 찬다.

### Task 7: 로비 포션 구매와 시작 골드

**Files:**
- Modify: `WarriorStash.h/.cpp` (`GetPotionPrice`, `BuyPotion`), `SaveGame/WarriorSaveGame.h/.cpp` (`LoadOrCreate`), `Widgets/WarriorStashWidget.h/.cpp`
- Modify test: `Private/Tests/WarriorStashTests.cpp`

**Interfaces:**
- Produces:
  ```cpp
  static int32 UWarriorStash::GetPotionPrice(EWarriorPotionType Type); // 체력 30, 마나 40
  bool UWarriorStash::BuyPotion(EWarriorPotionType Type);             // 골드가 모자라면 false, 사면 저장
  static constexpr int32 UWarriorSaveGame::StartingGold = 100;
  ```

- [ ] Step 1: 테스트: 골드 100에서 체력 포션 사기 → 골드 70, 개수 1, 다시 읽어도 같다. 골드 20에서 마나 → false, 그대로. 슬롯이 없을 때 `LoadOrCreate` → 골드 100. 골드 0으로 저장된 슬롯을 읽으면 0.
- [ ] Step 2: Verify: 실패 확인 → 구현 → 통과. `LoadOrCreate`는 슬롯이 없어 새로 만들 때만 `StartingGold`를 넣는다(`Gold` 기본값은 0 그대로 둬서 저장된 0이 덮이지 않게).
- [ ] Step 3: 창고 화면 골드 줄 아래에 포션 두 줄("체력 포션 N개" + "사기 (30골드)" 버튼, 마나 같은 형식). 골드가 모자라면 버튼 비활성, 사면 골드·개수 다시 그림.
- [ ] Step 4: Verify: 전체 테스트 통과. `DungeonMap` Play: 창고 화면에서 체력 포션을 사면 골드가 30 줄고 개수가 오른다. 출정하면 HUD 허리띠에 들어와 있다.

### Task 8: 공격 속도와 수치 조정

**Files:**
- Assets: 주인공 공격 몽타주(검·도끼 약공격·강공격, `GA_Hero_LightAttackMaster`·`GA_Hero_HeavyAttackMaster`가 재생하는 것), 적 블루프린트 `BlockStaminaDamage`, 적 포션 드롭 GA
- Modify: `docs/specs/2026-12-20-fighter-combat-design.md` (조정한 최종 수치)

- [ ] Step 1: 공격 몽타주의 재생 속도가 몽타주 `RateScale`인지 GA의 재생 속도 핀인지 읽고 지금 값을 적는다. Expected: 약공격 2.2, 강공격 1.2/1.1.
- [ ] Step 2: 그 자리를 약공격 1.4, 강공격 0.9로 바꾼다.
- [ ] Step 3: 데모 맵에서 적 넷과 싸우며 막기 비용, 회복, 기술, 포션 드롭 확률을 조정한다. 바꾼 값은 설계 문서 수치 표에 반영한다.
- [ ] Step 4: Verify: 전체 테스트 통과, 게임 타깃 빌드 성공, 데모 맵에서 수호자 한 마리를 막기·패링·기술·포션을 섞어 잡는 장면 캡처.
