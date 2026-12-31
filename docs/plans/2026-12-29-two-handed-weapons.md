# 양손 무기(대검 한 계열) Implementation Plan

**Goal:** 대검을 끼우면 방패가 가방으로 들어가고, 대검만의 이동·공격·막기·패링·처형이 나오게 한다.
**Architecture:** 아이템 정의의 "양손을 쓰는 무기" 표시 하나로 장비 규칙을 가른다. 방패를 가방으로 옮기는 일은 지금 무기를 맞바꿀 때처럼 가방 컴포넌트가 맡고, 장비 컴포넌트는 방패 칸을 비우기만 한다. 대검의 동작은 이미 무기마다 따로 갖게 돼 있는 `FWarriorHeroWeaponData`에 막기·처형 칸을 더해 채우고, 비어 있으면 주인공 기본(방패) 동작을 쓴다.
**Engine / stack:** UE 5.9, C++ 모듈 `Warrior`, GAS, Enhanced Input(`IMC_Axe`), 링크드 애님 레이어(`AnimLayer_HeroAxe`가 본보기), UMG(C++로 짜는 `UWarriorBagWidget`·`UWarriorStashWidget`), 에디터 조작은 MCP(내 에디터는 포트 8001)와 Python.
**Spec:** `docs/specs/2026-12-29-two-handed-weapons-design.md`

## Global Constraints
- 싱글플레이. 복제를 고려하지 않는다. 무기는 한 자루만 든다.
- 시작 조건: `rpg-motion-swap`, `groggy-execution`, `block-parry-motion`이 main에 합쳐져 있어야 한다. 이 계획의 줄 번호와 시그니처는 세 브랜치를 합친 상태 기준이다. 브랜치 `two-handed-weapons`를 그 main 위로 올린 뒤 시작한다.
- 공개 레포. 서드파티와 그 파생 에셋은 git에 넣지 않는다(`Content/Assets/`, `Content/Dark_Knight/`, `Content/DungeonCrawler/Characters/Enemies/FallenKnight/Derived/`). 서드파티 원본은 고치지 않고 복사본을 고친다. 커밋에 AI 공동 작성자 트레일러를 넣지 않는다.
- 에디터가 켜져 있으면 C++을 빌드하지 않는다. `Build.bat ... -NoHotReloadFromIDE`.
- Python으로 블루프린트 능력 기본값이나 애니메이션 설정을 바꾼 뒤에는 `modify()` → 저장 → 에디터 재시작 후 다시 읽어 확인한다. 블루프린트 그래프를 고친 뒤에는 PIE로 배선을 확인한다.
- 주석은 '왜'만 한 줄. shortcut은 `shortcut: <한계>, <언제 바꿀지>`.
- 각 작업 끝: 에디터 빌드, 전체 테스트(`DungeonCrawler`), 바꾼 블루프린트 컴파일 오류 0. 모션이 바뀌는 작업은 GIF를 화면 모음(아티팩트)에 올리고 노션 문서에 체크 항목을 둔다.

빌드: `"C:/Users/Home/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" WarriorEditor Win64 Development -Project="<P>/Warrior.uproject" -WaitMutex -NoHotReloadFromIDE`
자동 테스트: `"C:/Users/Home/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "<P>/Warrior.uproject" -ExecCmds="Automation RunTests DungeonCrawler;Quit" -unattended -nullrhi -nosplash -nosound -log`

## 설계와 다르게 정한 것 (Ruling)
1. 설계 10절은 "양손 무기를 든 동안 방패 장착 거부"를 장비 컴포넌트에, "방패를 가방으로 옮김"을 가방 컴포넌트에 둔다고만 적었다. 여기서는 장비 컴포넌트의 `Equip`이 양손 무기를 끼울 때 방패 칸을 스스로 비우고, 가방 컴포넌트가 그 전에 방패를 읽어 두었다가 가방에 넣는 것으로 정한다. 지금 같은 부위 장비를 맞바꾸는 방식과 같아서 되돌리기 코드가 필요 없다. 틀렸을 때 비용: 가방을 거치지 않고 `Equip`을 직접 부르는 곳(`InitializeLoadout`, `WarriorHeroController`)에서 방패가 사라질 수 있다. Task 1 Step 6에서 그 두 곳을 막는다.
2. 막기 가능 여부는 장비 컴포넌트가 주인공에게 붙였다 떼는 태그 `Player.Status.NoGuard`로 알린다. `GA_Hero_Block`이 블루프린트라 C++ 부모를 끼우는 것보다 발동 차단 태그 하나를 더하는 쪽이 작다.
3. 그로기 적립량은 지금 `WarriorAttributeSet.cpp`의 상수(약 20, 강 40)다. 대검 값(30, 60)을 넣으려면 무기 데이터에서 읽어야 하므로 `FWarriorHeroWeaponData`에 두 값을 둔다.

## Review Focus
1. 양손 무기를 끼울 때 방패가 가방에도 장비에도 없이 사라지는 것 → Task 1 Step 9 (테스트 4개)
2. 방패 칸이 빈 상태에서 막기·방패 돌진이 여전히 발동하는 것 → Task 1 Step 9, Task 2 Step 4
3. 대검 막기 몽타주가 막힘 반응과 같은 슬롯을 써서 반씩 섞이거나 막기 능력이 끊기는 것 → Task 5 Step 6
4. 제자리 공격 클립의 루트 모션 설정이 어긋나 메시만 움직였다가 캡슐 자리로 튀는 것(타락한 기사에서 본 문제) → Task 4 Step 5
5. 창고에서 양손 무기를 골라 판을 시작할 때 판마다 주는 기본 방패가 사라지는 것 → Task 1 Step 9 (세이브는 낀 장비를 담지 않아 "빈 방패 칸 세이브"는 없는 경우였다)

---

### Task 1: 장비 규칙 (C++와 자동 테스트)

**Files:**
- Modify: `Source/Warrior/Public/Items/WarriorItemDefinition.h`
- Modify: `Source/Warrior/Public/Components/Equipment/HeroEquipmentComponent.h`, `Private/.../HeroEquipmentComponent.cpp` (`Equip`, `Unequip`, `FindEquippableDefinition`)
- Modify: `Private/Components/Inventory/HeroInventoryComponent.cpp` (`EquipFromBag`, `EquipFromPickup`)
- Modify: `Private/AbilitySystem/Abilities/HeroGameplayAbility_ShieldCharge.cpp` (`CanActivateAbility`)
- Modify: `Public/WarriorGameplayTags.h`, `Private/WarriorGameplayTags.cpp`
- Modify: `Private/Widgets/WarriorBagWidget.cpp`(끌어 벗기 조건, 약 184행), `WarriorStashWidget.cpp`(같은 규칙을 쓰는 곳)
- Modify: `Private/Tests/WarriorEquipmentTests.cpp`, `WarriorInventoryTests.cpp`, `WarriorSkillTests.cpp`
- Assets: `/Game/DungeonCrawler/Items/Definitions/DA_Item_Weapon_Test_BothHands`(새, `DA_Item_Weapon_Test`를 복사해 `bUsesBothHands`만 켬)

**Interfaces:**
- Produces: `bool UWarriorItemDefinition::bUsesBothHands = false` (`EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon"`)
- Produces: `bool UHeroEquipmentComponent::IsHoldingBothHandsWeapon() const`, `bool UHeroEquipmentComponent::CanGuard() const`(방패를 끼었거나 양손 무기를 끼었으면 참)
- Produces: 태그 `WarriorGameplayTags::Player_Status_NoGuard` = `"Player.Status.NoGuard"`

- [x] Step 1: 아이템 정의에 `bUsesBothHands`를 더한다. 주석: 방패 칸을 함께 차지하는 무기(대검, 대형 도끼).
- [x] Step 2: `Unequip`이 방패 칸을 비울 수 있게 한다. 무기 칸만 계속 거부하고, 경고 문구와 주석을 그에 맞게 고친다.
- [x] Step 3: `FindEquippableDefinition`에서 방패 부위 아이템은 `IsHoldingBothHandsWeapon()`이면 nullptr을 돌려준다. `CanEquip`과 `Equip`이 같이 거부한다.
- [x] Step 4: `Equip`이 `bUsesBothHands` 무기를 끼우는 데 성공하면 방패 칸의 효과와 아이템을 지우고 `ApplySlotAppearance(Item_Slot_Shield)`를 부른다. `Equip`과 `Unequip`의 끝에서 `CanGuard()`가 거짓이면 주인공 ASC에 `Player_Status_NoGuard` 루즈 태그를 1개 붙이고, 참이면 뗀다(겹쳐 붙지 않게).
- [x] Step 5: `EquipFromBag`: 끼우려는 무기가 `bUsesBothHands`이고 방패를 끼고 있으면, 이전 무기 자리와 방패 자리를 둘 다 찾는다. 끼우려는 아이템이 비우는 칸은 빈 것으로 보고, 두 자리는 서로 겹치면 안 된다. 하나라도 없으면 `NoRoom`을 돌려주고 아무것도 바꾸지 않는다. 성공하면 방패도 가방에 넣는다. `EquipFromPickup`: 방패 자리가 없으면 `false`를 돌려주고 아무것도 바꾸지 않는다. 이전 무기는 지금처럼 가방에 못 넣으면 바닥 아이템과 맞바꾼다.
- [x] Step 6: 가방을 거치지 않는 장착 경로 두 곳을 막는다. `InitializeLoadout`은 `bUsesBothHands` 무기와 방패가 함께 들어오면 방패를 끼우지 않고 돌려주는 목록에 넣는다(순서와 무관하게). `AWarriorHeroController`의 장착 명령(50행 근처, 디버그용)과 `AWarriorDungeonGameMode::StartRun`은 밀려난 방패를 가방에 넣고, 자리가 없으면 발밑에 떨어뜨린다. 막는 중에는 방패를 벗을 수 없다.
- [x] Step 7: 방패 돌진 `CanActivateAbility`에 방패를 끼었는지 확인을 더한다.
- [x] Step 8: 가방 화면에서 방패 칸도 끌어서 벗을 수 있게 한다(무기 칸만 제외). 양손 무기를 든 동안 가방 속 방패의 장착 버튼은 비활성이고 "양손 무기를 든 동안에는 방패를 끼울 수 없습니다"를 보인다. 양손 무기를 끼우려는데 자리가 없으면 "가방에 방패를 넣을 자리가 없습니다"를 보인다. 창고 화면에 같은 장착 경로가 있으면 같은 문구를 쓴다.
- [x] Step 9: 자동 테스트(단위 수준 Automation). 기존 `DungeonCrawler.Equipment.StarterShieldCannotBeUnequipped`는 `ShieldCanBeUnequipped`로 바꿔 반대로 검사한다. 새 테스트:
  - `DungeonCrawler.Equipment.BothHandsWeaponRejectsShield`: 양손 무기를 든 채 방패 `Equip` → false, 방패 칸 비어 있음
  - `DungeonCrawler.Equipment.NoGuardTagFollowsLoadout`: 방패+한손 → 태그 없음, 방패를 벗음 → 태그 있음, 양손 무기 → 태그 없음
  - `DungeonCrawler.Inventory.BothHandsWeaponSendsShieldToBag`: 가방의 양손 무기를 끼움 → 가방에 이전 무기와 방패가 있고 방패 칸이 빔
  - `DungeonCrawler.Inventory.BothHandsWeaponNeedsRoomForShield`: 가방이 방패 한 개가 못 들어가게 차 있음 → `NoRoom`, 장비와 가방이 그대로
  - `DungeonCrawler.Inventory.PickupBothHandsWeaponNeedsRoomForShield`: 바닥의 양손 무기 줍기 → false, 그대로
  - `DungeonCrawler.Equipment.LoadoutWithBothHandsWeaponReturnsShield`: `InitializeLoadout({방패, 양손 무기})`와 `({양손 무기, 방패})` 모두 방패가 돌려주는 목록에 있음
  - `DungeonCrawler.Skill.ShieldChargeNeedsShield`: 방패 칸이 비면 방패 돌진이 발동하지 않고 마나가 그대로
  - `DungeonCrawler.Run.StartRunBothHandsWeaponKeepsStarterShield`: 기본 방패를 낀 채 창고의 양손 무기로 판을 시작 → 방패 칸이 비고 기본 방패가 가방에 있음
  - `DungeonCrawler.Inventory.PickupBothHandsWeaponSendsShieldToBag`: 자리가 있으면 바닥의 양손 무기를 줍고 이전 무기와 방패가 가방에 있음
- [x] Step 10: Verify: 빌드 성공, `Automation RunTests DungeonCrawler` 전부 통과(새 8개 포함).

### Task 2: 에디터 확인과 막기 차단 연결

**Files:**
- Assets: `/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/GA_Hero_Block`(발동 차단 태그), 확인만: `GA_Hero_EquipAxe`, `GA_Hero_UnequipAxe`

**Interfaces:**
- Consumes: `Player_Status_NoGuard`, `DA_Item_Weapon_Test_BothHands`

- [x] Step 1: `GA_Hero_EquipAxe`와 `GA_Hero_UnequipAxe`의 그래프를 읽어, 재생하는 몽타주와 링크하는 애님 레이어를 들고 있는 무기의 `HeroWeaponData`(`EquipMontage`, `UnequipMontage`, `WeaponAnimLayerToLink`)에서 읽는지 적는다. 읽는다면 `GetPrimaryWeaponTag()`의 shortcut 주석만 "무기 종류와 무관하게 들고 다니는 무기 하나를 가리키는 태그"로 고친다. 고정 에셋을 쓴다면 무기 데이터에서 읽도록 그 두 능력을 먼저 고치고 PIE로 도끼 꺼내기·넣기를 확인한다.
- [x] Step 2: `GA_Hero_Block`의 Activation Blocked Tags에 `Player.Status.NoGuard`를 더하고 저장한 뒤 에디터를 다시 켜서 값이 남았는지 읽는다.
- [x] Step 3: 무기를 넣은(등에 멘) 상태에서 우클릭하면 지금 어떻게 되는지 적는다. 설계 11절의 그 줄을 본 대로 고친다.
- [x] Step 4: Verify(PIE, `CombatTestMap`): ① 도끼+방패로 우클릭 → 막기 자세. ② 가방에서 방패를 벗고 우클릭 → 아무 일 없음, Q → 발동 안 함. ③ `DA_Item_Weapon_Test_BothHands`를 끼움 → 방패가 가방에 있고 우클릭하면 막기 자세(아직 방패 모션). ④ 그 상태에서 가방의 방패 장착 버튼이 비활성이고 문구가 보임.

결과(2026-12-29): 두 능력 모두 무기 데이터에서 읽는다. 차단 태그는 에디터를 다시 켠 뒤에도 남았다. 무기를 넣은 상태의 우클릭은 아무 일도 없다. PIE: ① 막기 27/27 표본 ② 방패 없이 막기 0/27, Q 쿨다운 시작 안 함(방패를 다시 끼우면 시작) ③ 양손 표시를 임시로 켠 `DA_Item_Axe_Heavy`로 방패 없이 막기 27/27, 방패 장착 거부 ④ 가방의 기본 방패를 고르면 입기 버튼 비활성과 문구. 시험용 정의는 무기 블루프린트가 없어 PIE에서는 꺼낼 수 없으므로 ③은 실제 도끼에 표시를 메모리에서만 켜서 봤다(저장하지 않음).

### Task 3: 대검 에셋과 이동, 꺼내기·넣기

**Files:**
- Assets(git 제외): `/Game/Assets/HeroCharacter/Animations/RPG/TwoHandBase/`에 팩 `Two Hand Base`의 이동·대기, `Weapon_Change_1`, `Weapon_Change_2`를 Hero 골격으로 리타깃(한손 방패 모션을 들여온 커밋 `b683449`와 같은 방법)
- Assets: `/Game/DungeonCrawler/Characters/Hero/AnimBP/AnimLayer/AnimLayer_HeroGreatsword`(`AnimLayer_HeroAxe` 복사 후 블렌드 스페이스 교체), `/Game/DungeonCrawler/Characters/Hero/AnimBP/BlendSpace/BS_DefaultLocomotion_Greatsword`, `BS_DirectionalLocomotion_Greatsword`, `/Game/DungeonCrawler/Characters/Hero/Montages/Equip/AM_Hero_Greatsword_Equip`, `AM_Hero_Greatsword_Unequip`
- Assets: `/Game/DungeonCrawler/Characters/Hero/HeroWeapon/BP_HeroGreatsword`(`BP_HeroSword` 복사), `/Game/DungeonCrawler/Items/Definitions/DA_Item_Greatsword`
- Modify: `Private/GameModes/WarriorDungeonGameMode.cpp`(루팅 목록, 21행 근처)

**Interfaces:**
- Produces: `DA_Item_Greatsword`(`SlotTag` = `Item.Slot.Weapon`, `bUsesBothHands` = true, `AllowedClasses` = `Class.Warrior`, `WeaponClass` = `BP_HeroGreatsword`)

- [x] Step 1: `AnimLayer_HeroAxe`가 쓰는 블렌드 스페이스와 그 안의 클립 구성(방향 수, 속도 단계)을 읽고, 팩 `Movement` 폴더에서 같은 구성의 클립만 골라 들여온다. 제자리(InPlace) 버전을 쓴다.
- [x] Step 2: `SM_DKM_Sword`의 길이를 잰다. 칼날이 120~130cm가 되도록 `BP_HeroGreatsword`의 메시 스케일을 정하고, 판정 박스를 칼날에 맞춘다.
- [x] Step 3: `BP_HeroGreatsword`의 `HeroWeaponData`: `WeaponAnimLayerToLink` = `AnimLayer_HeroGreatsword`, `EquipMontage`·`UnequipMontage` = 위 두 몽타주, `HolsteredSocketName`은 등(도끼와 같은 뼈)이고 `HolsteredOffset`은 꺼내기 몽타주에서 손이 무기를 잡는 순간의 손 위치에 맞춘다. 공격 능력은 Task 4 전까지 도끼 것을 그대로 둔다.
- [x] Step 4: `DA_Item_Greatsword`를 만들고 `BagSize`는 도끼보다 세로 한 칸 길게, `WeaponBaseDamage`는 `DA_Item_Axe_Starter`의 1.6배로 둔다. 루팅 목록에 더한다.
- [x] Step 5: Verify(PIE): 대검을 주워 끼우면 방패가 가방으로 간다. 1을 누르면 등에서 꺼내 양손 자세로 서고, 걷기·달리기·막으며 걷기(막기 모션은 아직 방패 것)에서 발이 미끄러지지 않는다. 넣으면 등에 붙는다. 꺼내는 순간 무기가 튀지 않는다. GIF 2개(꺼내고 넣기, 8방향 이동).

**결과 (2026-12-29):** 빌드 성공, 자동 테스트 144개 통과(`Data.LootPoolDefinitionsLoad`의 목록 개수는 13에서 14로 고쳤다). PIE(CombatTestMap)에서 확인했다.

- 들여온 클립: 걷기 8방향, 달리기 8방향, 전력 질주(앞), 대기, `Weapon_Change_1`·`_2`. 모두 제자리 버전이다.
- 대검: `SM_DKM_Sword`를 1.37배로 키워 칼날이 약 125cm다. 판정 박스는 반 크기 (10, 18, 72), 중심 높이 85. 가방 2×5, 기본 피해 54(34의 1.6배).
- 발 미끄러짐: 땅에 닿은 발끝이 세계 기준으로 밀리는 속도를 쟀다. 걷기(200) 약 25, 달리기(400) 5~9, 전력 질주(600) 9~12cm/s이고, 같은 방법으로 잰 도끼는 4~33cm/s다. 타깃 고정 8방향은 21~32cm/s, 뒤 대각선 두 방향만 51~59cm/s다.
- 꺼내는 순간과 넣는 순간에 무기가 튀지 않는다고 적었던 것은 틀렸다. 독립 평가에서 옮겨 붙는 프레임에 15~20cm 튀는 것이 나왔고, 아래 "모션 평가 뒤 고친 것"에서 고쳤다.

계획과 달라진 점:

- 팩에 맨손에서 무기를 꺼내는 전용 클립이 없다. `Weapon_Change_2`(양손 자세에서 손을 등 뒤로 올렸다가 돌아오는 동작)를 꺼내기에는 전체(1.33초), 넣기에는 앞 1.0초만 쓰고, 무기를 옮겨 붙이는 알림은 둘 다 손이 등에 닿는 0.62초에 둔다.
- `HolsteredOffset`은 잡는 순간의 손 위치 그대로가 아니다. 그 위치는 머리 위라서 넣어 둔 모습이 어색하다. 손잡이가 오른쪽 어깨 뒤, 칼끝이 왼쪽 아래를 향하는 자세로 두었고 잡는 순간의 위치와는 약 27cm 차이다.
- 재생 속도는 팩 원본의 이동 속도가 아니라 게임 안에서 잰 값으로 정했다. 리타깃한 뒤의 보폭이 원본과 다르다(앞으로 걷기 152, 달리기 493, 전력 질주 562cm/s). 발목 높이로 착지를 판정하면 달리기에서 착지 직전 구간이 섞여 값이 틀리므로 발끝(ball) 뼈가 가장 낮은 구간만 썼다.
- 방향 이동 블렌드 스페이스는 도끼 것처럼 속도 100·200에 걷기, 300에 달리기를 둔다. 속도 300의 앞·앞 대각선은 달리기 클립이 0.6배로 느리게 재생된다(타깃 고정 중 앞으로 전력 질주할 때만 해당).
- 뒤 대각선 걷기는 재생 속도를 바꿔도 미끄러짐이 줄지 않는다. 클립 안에서 두 발의 속도가 다르다(184와 142cm/s).
- `BP_HeroGreatsword`는 `BP_HeroSword`를 복사했으므로 공격 능력은 도끼 것이 아니라 장검 것이다. Task 4에서 바꾼다.
- git에 올리지 않는 클립 폴더 `Content/Assets/RPGAnimations/TwoHandBase`와 `Content/Assets/HeroCharacter/Animations/RPG/TwoHandBase`는 메인 작업 폴더에도 복사해 두었다.

**모션 평가 뒤 고친 것 (2026-12-29):** 다른 에이전트가 녹화 프레임을 보고 낸 평가에 따라 네 가지를 고쳤다. 빌드 성공, 자동 테스트 145개 통과.

- 두 손: 칼 메시를 손잡이 축으로 15.7cm 내려 오른손이 가드 바로 아래를, 왼손이 그 아래 손잡이를 쥔다. 보이는 몸의 손가락은 리타깃이 아니라 `ABP_DarkKnight_Retarget`이 덮어쓰는 고정 손 자세에서 오는데, 그 자세가 오른손만 쥐고 있었다. 오른손 손가락 회전을 왼손에 옮긴 `Anim_DKM_HandPose_BothFists`를 만들어 물렸다(두 파일 모두 git에 올리지 않는 `Content/DungeonCrawler/Characters/Hero/Retarget`에 있고, 모든 무기와 맨손에 적용된다).
- 옮겨 붙는 순간: `AWarriorHeroWeapon::AttachBlendTime`을 넣었다. 손과 넣는 자리 사이를 옮길 때 이전 월드 자리에서 새 자리까지 그 시간 동안 이어 준다. 기본값 0은 예전처럼 바로 옮기고, 대검만 0.15초다. 한 표본 사이 최대 이동이 15~20cm에서 1cm로 줄었다. 테스트 `Weapon.AttachBlendStartsInPlaceAndEndsAtHand`.
- 등 위치: 가드 바로 아래가 오른쪽 어깨뼈 뒤(주인공 기준 앞 -19, 오른쪽 14, 위 56)에 오게 옮겨, 손잡이가 머리 뒤가 아니라 오른쪽 어깨 위로 나온다. 알림은 넣기 0.54초(손이 등에 닿을 때), 꺼내기 0.60초(손이 뽑아 올리기 시작할 때)다. 넣기는 앞 0.9초만 쓰고 0.34초에 걸쳐 빠져나온다.
- 타깃 고정 8방향: 팩의 방향 클립은 가슴이 골반과 함께 이동 방향으로 돈다(걷기 옆 ±55°, 대각선 ±45°, 뒤 대각선 ±27°, 뒤 19°). 정면을 보고 옆으로 걷는 양손 클립은 팩에 없다. 대검용으로 리타깃한 걷기·달리기 방향 클립 14개에 척추 세 마디와 목·머리의 반대 회전을 구워, 골반과 다리는 그대로 두고 가슴과 머리만 정면을 보게 했다. PIE에서 가슴이 적을 향한 각도는 8방향 모두 ±8° 안이고, 발 미끄러짐은 고치기 전과 같다(21~53cm/s).
- 대검의 실제 배율은 1.37이다. 무기 뿌리의 0.8은 주인공에 붙을 때 적용되지 않는다. 칼끝은 뿌리에서 141cm이고 판정 박스는 반 크기 (10, 18, 62), 중심 높이 79로 맞췄다.
- 고친 뒤 다시 받은 독립 평가: 두 손 쥐기와 넣기는 해결, 타깃 고정 상체와 등 위치는 나아짐. 꺼내기는 손이 손잡이 한가운데가 아니라 끝장식 옆(화면 어림 12~15cm)에 닿는다. `Weapon_Change_2`가 손을 머리 뒤로 올리는 동작이고 칼은 그보다 오른쪽 뒤에 메기 때문이다.
- 남긴 것: 위 꺼내기의 손 위치, 달리기에서 팔과 칼이 굳어 보이는 것(클립 자체), 꺼내기의 무게감(전용 클립 없음), 등에 멘 칼과 망토가 겹쳐 보이는 것, 막기 자세(Task 5).

**메시를 바꿈 (2026-12-30):** 사용자가 임시 메시 대신 Atris swords의 `SM_Sword1k`를 쓰기로 했다. 자동 테스트 결과는 커밋 메시지에 적었다.

- `BP_HeroGreatsword`의 `SwordMesh`: 메시 `SM_Sword1k`, 배율 1.0, 위치 (0, 0, -12), 회전 roll 180·yaw 90. 이 메시는 날이 -Z, 가드 폭이 X라서 뿌리의 +Z가 날, Y가 가드 폭이 되게 돌렸다. 가드의 손잡이 쪽 끝은 전과 같이 뿌리에서 -2cm다.
- 치수: 전체 150cm(전 177), 손잡이 28.8cm(전 34.5), 칼끝은 뿌리에서 119cm(전 141). 판정 박스는 반 크기 (10, 18, 51), 중심 높이 68.
- 두 손: 오른손은 뿌리에서 -4~-13cm, 왼손은 -17~-27cm를 쥔다. 손잡이 끝이 -30.8cm라 두 손이 다 들어가고 왼손이 끝장식을 감싼다. 1.2배(전과 같은 치수)도 쥐여 봤는데 칼끝이 머리 위로 한참 올라가 원래 크기로 뒀다.
- 등에 멘 자리(`HolsteredOffset`)와 꺼내기·넣기 알림은 그대로다. 가드가 뿌리에서 같은 자리에 있어서 고칠 것이 없었다. PIE에서 꺼내기와 넣기가 끝까지 이어지고 옮겨 붙는 시점은 0.60초와 0.54초로 전과 같다.
- `DA_Item_Greatsword`: `WeaponMesh`를 바꾸고 `GroundTransform`을 다시 잡았다(배율 0.68, 날이 +X로 눕고 바닥에 닿는다. 놓인 길이 102cm). 아이콘은 한손 검과 같은 `T_Icon_Sword`를 그대로 쓴다.
- 칼끝이 22cm 짧아졌다. Task 4에서 공격 몽타주를 만들 때 닿는 거리를 이 길이로 잰다.
- `Content/Atris_swords`는 git에 올리지 않는다(`.gitignore`).

### Task 4: 약공격과 강공격

**Files:**
- Modify: `Source/Warrior/Public/WarriorTypes/WarriorStructTypes.h`(`FWarriorHeroWeaponData`), `Private/AbilitySystem/WarriorAttributeSet.cpp`(그로기 적립, 150행 근처)
- Modify: `Private/Tests/WarriorGroggyTests.cpp`
- Assets(git 제외): `Attack_C_1`~`C_4`, `Attack_C_2_To_3`, `Attack_C_4_To_3`, `Attack_A_4`, `Attack_A_5`, `Attack_B_1` 리타깃
- Assets: `/Game/DungeonCrawler/Characters/Hero/Montages/AM_Hero_Greatsword_LightAttack_1`~`4`, `AM_Hero_Greatsword_HeavyAttack_1`~`2`, `/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/GA_Hero_LightAttack_Greatsword`, `GA_Hero_HeavyAttack_Greatsword`(각각 `GA_Hero_LightAttack_Sword`, `GA_Hero_HeavyAttack_Sword` 복사)

**Interfaces:**
- Produces: `float FWarriorHeroWeaponData::LightHitGroggy = 20.f`, `float FWarriorHeroWeaponData::HeavyHitGroggy = 40.f` (`EditDefaultsOnly, BlueprintReadOnly`). 적립 코드는 공격자가 든 무기의 값을 읽고, 무기가 없으면 20·40을 쓴다.

- [x] Step 1: 무기 데이터에 그로기 두 값을 더하고 `WarriorAttributeSet.cpp`의 상수 대신 읽게 한다. 자동 테스트 `DungeonCrawler.Groggy.WeaponSetsGroggyPerHit`: 값이 30·60인 시험용 무기로 약공격 1대 → 그로기 30, 강공격 1대 → 60.
- [x] Step 2: 후보 클립 9개를 들여와 한 화면에 차례로 재생하는 GIF를 찍고, 약공격 4타의 순서와 강공격 2개를 사용자에게 확인받는다(노션 체크 항목). 확인 전에는 다음 단계의 클립 이름을 확정하지 않는다.
- [x] Step 3: 몽타주 6개를 만든다. 슬롯과 콤보 창 노티파이, 무기 판정을 켜고 끄는 노티파이는 `AM_Hero_Sword_LightAttack_1`과 같은 종류를 쓰고, 판정 구간은 측정표(`2h_base_clip_survey.csv`)의 휘두르는 시점을 시작점으로 잡아 에디터에서 칼날이 지나가는 구간에 맞춘다.
- [x] Step 4: 두 능력의 몽타주 목록을 바꾸고 `BP_HeroGreatsword`의 `DefaultWeaponAbilities`에 넣는다. `LightHitGroggy` = 30, `HeavyHitGroggy` = 60.
- [x] Step 5: 루트 모션 확인. 약공격 클립은 제자리 동작이라 루트 모션을 끄고, `C_2`·`C_4`처럼 뒤로 물러나는 클립은 캡슐과 메시가 어긋나는 거리를 잰다(공격 중 골반과 캡슐 중심의 수평 거리 15cm 이하). 강공격 클립은 루트 모션을 켜고, 적 앞 100cm에서 써서 적을 통과하지 않는지 잰다(두 캐릭터 골반 사이 최소 거리 60cm 이상).
- [x] Step 5a: 왼손이 손잡이에서 뜨는지 잰다(2026-12-30 사용자와 정한 순서: 먼저 재고, 뜨면 IK를 넣는다). 몽타주 6개를 재생하며 보이는 몸의 왼손 손바닥과 무기 뿌리 아래 22cm 지점(대기 자세에서 왼손이 쥐는 곳)의 거리를 프레임마다 잰다. 두 손으로 쥐는 구간에서 4cm를 넘는 몽타주가 있으면 `ABP_DarkKnight_Retarget`에 왼손 Two Bone IK를 넣고, 손을 떼는 구간(꺼내기, 넣기, 구르기, 포션)에서는 커브로 끈다. 넘지 않으면 넣지 않고 잰 값만 적는다.
- [x] Step 6: Verify(PIE): 타락한 기사에게 약공격 4타가 끊기지 않고 이어지고 타마다 한 번씩만 맞는다. 강공격이 좌클릭 0.4초 이상에서 나간다. 약공격 4대째에 그로기 막대가 가득 찬다(30×4). GIF 2개(약공격 연타, 강공격). 전체 테스트 통과.

추천안으로 먼저 만들었고(2026-12-30), 사용자가 그대로 확정했다(2026-12-31).

- 클립: 약공격 `C_1` → `C_2` → `C_3` → `C_4`, 강공격 `A_4`, `B_1`.
- 몽타주: `Montages/LightAttacks/AM_Hero_Greatsword_LightAttack_1~4`, `Montages/HeavyAttacks/AM_Hero_Greatsword_HeavyAttack_1~2`. 도끼 몽타주를 복사해 클립을 바꾸고, 노티파이는 아래 표의 "칼끝이 빠른 구간"에 맞춰 다시 놓았다(판정은 구간 0.03초 전부터 0.05초 뒤까지).
- 약공격 1~3타는 클립을 다음 타로 넘어가는 시점 + 0.25초에서 자른다(1.10, 0.87, 0.93초). 이 프로젝트의 연타는 앞 몽타주가 끝나야 다음 타가 나가는 구조라서, 클립을 끝까지 두면 `C_2`·`C_4`가 앞 타의 끝 자세가 아니라 대기 자세에서 시작해 휘두름이 뭉개진다.
- 능력: `GA_Hero_LightAttack_Greatsword`, `GA_Hero_HeavyAttack_Greatsword`(검의 능력을 복사하고 `AttackMontagesMap`만 바꿈). `BP_HeroGreatsword`의 `DefaultWeaponAbilities`가 이 둘을 준다.
- 사용한 클립 6개는 루트 모션을 켰다.

확인한 값(PIE, 실제 입력):

| 항목 | 결과 |
|---|---|
| 약공격 연타 | 1 → 2 → 3 → 4가 이어지고 타마다 한 번씩 맞음(36.0, 37.8, 39.6, 41.4) |
| 4타 뒤 그로기 | 가득 참. 한 번 더 치면 처형이 나옴 |
| 강공격 | 0.4초 누름에서 나감. 1타 41.4, 2타 46.8, 각각 한 번씩 맞음 |
| 적 통과 | 없음. 두 캐릭터 사이 최소 거리 80cm(캡슐이 맞닿는 거리) |
| 자동 테스트 | 163개 통과 |

도끼와 같은 조건으로 잰 빠르기(게임 시간, 연타):

| | 도끼(기본 피해 34) | 대검(기본 피해 54) |
|---|---|---|
| 약공격 4타 한 바퀴 | 6.12초 | 3.32초 |
| 약공격 4타 피해 합 | 97.5 | 154.8 |
| 약공격 초당 피해 | 15.9 | 46.6 |
| 강공격 2타 한 바퀴 | 5.52초 | 4.45초 |
| 강공격 2타 피해 합 | 55.6 | 88.2 |

팩의 대검 연타가 도끼보다 두 배 가까이 빠르다. 설계 9절의 "기본 피해 1.6배"와 "초당 피해는 조금 높게"가 이 빠르기로는 함께 성립하지 않는다. 빠르기를 사용자에게 물었다(가: 그대로, 나: 0.8배속, 다: 0.8배속에 한 대씩 끝까지). Task 7 Step 2는 그 답으로 정한다. 2026-12-30에 사용자가 맡겨서 다로 정했다.

미리 잰 값(2026-12-30, PIE에서 대검을 들고 후보 클립을 0.2배속으로 재생해 프레임마다 측정. 원본은 `Saved/ClaudeReports/2026-12-30-greatsword-attacks/gs_attack_measure.json`):

| 클립 | 길이 | 칼끝이 빠른 구간(판정 후보) | 루트 모션 이동 | 칼끝 최대 도달 | 왼손이 뜬 최대 거리 |
|---|---|---|---|---|---|
| `Attack_C_1` | 1.63초 | 0.50~0.63초 | 앞 12cm | 223cm | 2.2cm |
| `Attack_C_2` | 1.17초 | 0.27~0.42초(0.02~0.16초는 되감는 동작) | 뒤 23cm | 230cm | 본 구간 1.2cm, 첫 0.05초 6.9cm |
| `Attack_C_3` | 1.47초 | 0.34~0.46초 | 앞 21cm | 248cm | 2.7cm |
| `Attack_C_4` | 1.17초 | 0.11~0.20초 | 뒤 49cm | 253cm | 본 구간 1.2cm, 첫 0.05초 10.3cm |
| `Attack_A_4` | 2.33초 | 0.91~1.03초 | 앞 108cm | 326cm | 2.5cm |
| `Attack_A_5` | 2.00초 | 0.43~0.50초 | 앞 223cm | 393cm | 5.4cm(0.45초 한 순간) |
| `Attack_B_1` | 1.83초 | 0.47~0.60초 | 앞 173cm | 345cm | 2.4cm |

- Step 5의 전제를 고친다: 약공격 클립도 루트 모션을 끄면 몸이 캡슐에서 12~49cm 벗어났다가 끝에 튀어 돌아온다. 약공격도 루트 모션을 켠다. "골반과 캡슐 15cm 이하" 기준은 휘두를 때 골반이 앞으로 나가는 양(30~54cm)까지 잡으므로 쓰지 않고, 루트 이동량으로 본다.
- Step 5a의 결과: 두 손으로 쥐고 휘두르는 본 구간에서는 모든 클립이 4cm 아래다. 넘는 곳은 대기 자세에서 섞여 들어가는 첫 0.05초와 `A_5`의 한 순간뿐이다. 왼손 IK는 넣지 않는다(`A_5`를 고르면 GIF로 다시 본다).
- 처형(Task 6): 양손용 짝 다섯 쌍은 한손용과 길이·루트 이동이 같다(같은 안무, 쥐는 손만 다름). 짝 거리는 한손과 같은 100cm로 재생해 맞물리는 것을 확인했다.

### Task 5: 무기로 막기, 막힘 반응, 패링

**Files:**
- Modify: `Public/WarriorTypes/WarriorStructTypes.h`(`FWarriorHeroWeaponData`), `Private/Characters/WarriorHeroCharacter.cpp`(`ReceiveBlockedAttack`)
- Modify: `Private/Tests/WarriorBlockTests.cpp`
- Assets(git 제외): `Idle_To_Block`, `Block_Idle`, `Block_To_Idle`, `Block_Hit_1`, `W_Parry_A_1`, `W_Parry_A_2` 리타깃
- Assets: `/Game/DungeonCrawler/Characters/Hero/Montages/AM_Hero_Greatsword_Block`, `AM_Hero_Greatsword_BlockHit`, `AM_Hero_Greatsword_Parry`, `/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/GA_Hero_Block`(몽타주 고르기)

**Interfaces:**
- Produces: `FWarriorHeroWeaponData`에 `TObjectPtr<UAnimMontage> GuardMontage`, `GuardHitMontage`, `ParryMontage`, `float GuardCostScale = 1.5f`
- Consumes: `UHeroEquipmentComponent::FindEquippedItem(Item_Slot_Shield)`, `UHeroCombatComponent::GetHeroCurrentEquippedWeapon()`

- [x] Step 1: 무기 데이터에 네 칸을 더한다. `ReceiveBlockedAttack`의 비용: 방패를 끼었으면 지금 식 그대로, 아니면 `max(MinBlockStaminaCost, StaminaDamage × 든 무기의 GuardCostScale)`. 반응 동작: 든 무기의 `ParryMontage`·`GuardHitMontage`가 있으면 그것, 없으면 주인공의 기본값. 가드 브레이크는 무기와 무관하게 지금의 피격 반응을 그대로 쓴다(`Block_Hit_3`은 쓰지 않는다).
- [x] Step 2: 자동 테스트. `DungeonCrawler.Block.WeaponGuardCostsMore`: 방패 없이 양손 시험 무기로 막기 피해 30을 막으면 스태미나가 45 준다. `DungeonCrawler.Block.ShieldGuardCostUnchanged`: 방패를 끼면 30(기존 `BlockCostsStamina`와 같은 값). `DungeonCrawler.Block.WeaponGuardParries`: 양손 무기로도 0.25초 안이면 `Parried`이고 스태미나가 줄지 않는다.
- [x] Step 3: 몽타주 3개. `AM_Hero_Greatsword_Block`은 `AM_Hero_StandingBlock_Idle`과 같은 구성(상체 슬롯에서 유지 자세 한 구간을 반복. 기존 몽타주에 올리기·내리기 구간은 없고 블렌드로 오르내린다), 반응 두 개는 `AM_Hero_BlockHit`·`AM_Hero_Parry`와 같은 슬롯. 반응 길이는 한손 때처럼 동작의 정점 직후에 풀리게 자른다.
- [x] Step 4: `GA_Hero_Block`이 재생할 몽타주를 `UHeroCombatComponent::GetGuardMontageOr(Fallback)`로 고른다(든 무기의 `GuardMontage`, 비어 있으면 지금 몽타주). 비동기 노드가 있는 이벤트이므로 고친 뒤 종료 배선을 PIE로 확인한다.
- [x] Step 5: `BP_HeroGreatsword`에 세 몽타주와 `GuardCostScale` = 1.5를 넣는다.
- [x] Step 6: Verify(PIE): 대검으로 타락한 기사의 공격을 막으면 대검 막기 자세에서 막힘 반응이 나오고 막기가 풀리지 않는다(반응 중에도 `Player.Status.Blocking` 유지). 스태미나가 45 준다. 0.25초 안에 누르면 패링 동작이 나오고 기사가 경직되며 그로기가 50 찬다. 스태미나가 0이면 가드 브레이크. 도끼+방패의 막기는 전과 같다. GIF 3개(막기, 막힘, 패링).

확인한 값(2026-12-30, PIE): 대검 막기는 `AM_Hero_Greatsword_Block`, 도끼+방패는 전과 같은 `AM_Hero_StandingBlock_Idle`. 타락한 기사의 공격(막기 피해 30)을 막으면 스태미나 100 → 55, 체력 그대로, 막힘 반응 뒤에도 막기 유지. 0.25초 안이면 패링 동작이 나오고 기사가 경직되며 스태미나는 줄지 않는다. 대검을 넣은 채로는 우클릭해도 막기가 켜지지 않는다. 몽타주는 `/Game/DungeonCrawler/Characters/Hero/Montages/` 바로 아래에 있다.

### Task 6: 양손 처형

**Files:**
- Modify: `Public/Characters/WarriorEnemyCharacter.h`, `Private/.../WarriorEnemyCharacter.cpp`(`CanBeExecuted`, `ReceiveExecution`, `GetExecutionDeathMontage`)
- Modify: `Public/WarriorTypes/WarriorStructTypes.h`, `Private/AbilitySystem/Abilities/HeroGameplayAbility_Execute.cpp`, `Private/Components/Combat/HeroCombatComponent.cpp`(47행 근처)
- Modify: `Private/Tests/WarriorGroggyTests.cpp`
- Assets(git 제외): 팩 `Two Hand Base/Fatal`의 `Fatal_Attack_N`(Hero 골격), 짝 `Fatal_Hit_N`·`Fatal_Hit_N_Die`(`RTG_Manny_To_DarkKnight`로 기사 골격), `/Game/DungeonCrawler/Characters/Enemies/FallenKnight/Derived/AM_Knight_Executed_BothHands`, `AM_Knight_ExecutedDeath_BothHands`
- Assets: `/Game/DungeonCrawler/Characters/Hero/Montages/AM_Hero_Greatsword_Execute`, `BP_FallenKnight`, `BP_HeroGreatsword`

**Interfaces:**
- Produces: `TObjectPtr<UAnimMontage> FWarriorHeroWeaponData::ExecuteMontage`, `float FWarriorHeroWeaponData::ExecutePairDistance = 0.f`(0이면 능력의 `PairDistance`)
- Produces: `AWarriorEnemyCharacter`에 `BothHandsExecutedMontage`, `BothHandsExecutedDeathMontage`. `bool CanBeExecuted(bool bBothHands = false) const`, `void ReceiveExecution(TFunctionRef<void()> DealDamage, bool bBothHands = false)`. `bBothHands`가 참이면 양손용 한 벌이 둘 다 있어야 처형할 수 있다.

- [x] Step 1: 적과 무기 데이터에 위 칸을 더한다. `HeroCombatComponent`와 처형 능력은 든 무기의 아이템 정의가 `bUsesBothHands`인지에 따라 `bBothHands`를 넘기고, 처형 능력은 든 무기의 `ExecuteMontage`가 있으면 그것을 재생한다.
- [x] Step 2: 자동 테스트. `DungeonCrawler.Groggy.BothHandsExecutionNeedsItsOwnMontages`: 한손용 짝 모션만 있는 적은 `CanBeExecuted(true)`가 거짓이고 양손 무기로 쳐도 그로기 2배 피해만 받는다. 양손용이 있으면 참.
- [x] Step 3: 짝 5쌍 중 하나를 고른다. 두 캐릭터를 설계된 거리에 세워 다섯 쌍을 재생한 GIF를 찍어 사용자에게 확인받는다.
- [x] Step 4: 고른 쌍으로 몽타주 3개를 만들고, 두 캐릭터 사이 거리를 클립에서 재서 `ExecutePairDistance`에 넣는다. `BP_FallenKnight`와 `BP_HeroGreatsword`에 지정한다.
- [ ] Step 5: Verify(PIE): 그로기에 빠진 타락한 기사를 대검으로 치면 양손 짝 모션이 나오고 기사가 죽는다. 처형 중 다른 적에게 맞아도 체력이 줄지 않는다. 도끼로 치면 전처럼 한손 처형이 나온다. 수호자를 대검으로 치면 처형 없이 2배 피해다. GIF 1개.

추천한 2번 쌍으로 먼저 만들었고(2026-12-30), 사용자가 그대로 확정했다(2026-12-31). `AM_Hero_Greatsword_Execute`(`Montages/`), `AM_Knight_Executed_BothHands`, `AM_Knight_ExecutedDeath_BothHands`(`FallenKnight/Derived/`, git 제외). 2번 쌍은 두 캐릭터가 제자리에서 맞물려 `ExecutePairDistance`는 0(능력의 기본 100cm)으로 둔다. PIE에서 그로기가 찬 기사를 대검으로 치니 양손 처형과 기사의 양손용 사망 모션이 나오고 기사가 죽었다. Step 5의 나머지를 PIE에서 본 결과:

- 도끼로 그로기가 찬 기사를 치면 전처럼 한손 처형(`AM_Hero_Execute`, 기사 쪽 `AM_Knight_ExecutedDeath`)이 나온다.
- 처형 몽타주가 도는 동안 주인공에게 `Shared.Status.Invincible` 태그가 있고 끝나면 없어진다. 다른 적에게 실제로 맞혀 보지는 않았다.
- 수호자(`BP_Dummy_Guardian`, 체력 95)는 대검 3타에 그로기가 차기 전에 죽어서 "처형 없이 2배 피해"를 PIE로 볼 수 없었다. 이 분기는 자동 테스트 `Groggy.BothHandsExecutionNeedsItsOwnMontages`만 확인한다.

### Task 7: 수치, Q 표시, 마무리 확인

**Files:**
- Modify: `Private/Widgets/WarriorRunHUDWidget.cpp`(Q 아이콘)
- Modify: `Private/Tests/WarriorBalanceTests.cpp`, `docs/specs/2026-12-29-two-handed-weapons-design.md`(조정한 최종 수치 절)
- Assets: `DA_Item_Greatsword`, `BP_HeroGreatsword`

- [x] Step 1: 방패 돌진을 쓸 수 없는 동안(방패 칸이 빔) HUD의 Q 글자를 마나 부족 때와 같은 경고색으로 보인다(HUD에는 아이콘이 아니라 "Q 30" 글자가 있다). 스킬의 `HasRequiredEquipment`가 근거다. PIE(던전 맵)에서 확인: 방패를 끼면 평소 색, 대검을 들거나 방패 없이 도끼만 끼면 경고색, 방패를 다시 끼면 평소 색.
- [x] Step 2: 도끼 약공격 4타와 대검 약공격 4타의 전체 시간과 타당 피해를 PIE에서 재서 표로 적는다. 대검의 초당 피해가 도끼의 1.1~1.25배가 되도록 `WeaponBaseDamage`를 맞추고, 설계 문서에 "조정한 최종 수치" 절로 남긴다. `WarriorBalanceTests`에 그 범위를 검사하는 테스트 하나를 더한다. → 대검 약공격을 0.8배속·클립 끝까지로 바꾸고 `WeaponBaseDamage`를 54에서 40으로 낮췄다. 4타 한 바퀴는 도끼 6.08초, 대검 6.01초, 초당 피해는 16.0과 19.1(1.19배)이다. 표는 설계 9절 "조정한 최종 수치"에 있다. 테스트 `DungeonCrawler.Balance.GreatswordLightDpsVsAxe`를 더했고 전체 164개가 통과했다.
- [x] Step 3: 작업마다 든 시간과 손댄 파일·에셋 수를 설계 문서 15절 아래에 표로 적는다(다음 계열의 범위를 정하는 근거). → 설계 15절 "대검에 든 작업량"에 적었다. 시간은 커밋 시각으로 어림한 값이다.
- [x] Step 4: Verify: 빌드, 전체 테스트 통과. PIE에서 한 판: 도끼+방패로 시작 → 대검을 주워 끼움 → 타락한 기사를 대검으로 잡음(공격, 막기, 패링, 처형) → 가방에서 도끼와 방패를 다시 끼움 → 탈출 후 다시 시작해도 장비가 그대로. 화면 모음과 노션 문서에 대검 절이 있고 체크 항목이 모두 달려 있다. → 2026-12-30에 확인했다. 빌드 성공, 전체 테스트 164개 통과. DungeonMap의 PIE에서 한 판을 스크립트로 돌렸다.
  - 도끼+방패에서 대검으로 바꾸면 방패가 가방으로 가고 Q가 경고색이 된다. 가방의 방패 카드에 "양손 무기를 든 동안에는 방패를 끼울 수 없습니다"가 뜬다.
  - 타락한 기사의 공격을 대검으로 막았고(막기 반응 2회), 쳐냈고(패링 2회), 약공격 4~5타 뒤 처형으로 넘어가 기사가 죽었다.
  - 도끼로 바꾼 뒤 가방의 방패를 "입기"로 끼우면 Q가 평소 색으로 돌아온다.
  - 대검(희귀)을 들고 방패(희귀)를 가방에 넣은 채 탈출하면 "가져온 것"에 둘 다 나온다. 메인 메뉴를 거쳐 다시 시작해 창고에서 둘을 골라 출정하면 옵션이 같은 대검을 들고 있고 방패는 가방에 있다.
  - 스크립트가 지나가지 않은 것: 대검과 도끼는 `DebugEquipItem`으로 끼웠다. 이 명령은 밀려난 무기를 버리므로, 바닥에서 주워 끼우는 경로와 가방에서 무기끼리 바꾸는 경로는 PIE에서 보지 않았다. 두 경로는 자동 테스트 `Inventory.PickupToBagAndEquip`, `Inventory.EquipFromBagSwapsIntoBag`, `Inventory.BothHandsWeaponSendsShieldToBag`가 검사한다. 기본 도끼와 기본 방패는 탈출해도 창고에 들어가지 않아서, 다시 시작하는 확인은 희귀 등급 아이템으로 했다.
  - 막기와 패링은 주인공이 기사를 바라보게 맞춰 놓고 확인했다. 사람이 등 뒤 카메라로 조작해 본 것은 아니다.
  - 화면 모음에 "대검 공격, 막기, 처형" 구역(GIF 6개)을, 노션 문서에 같은 이름의 절과 체크 항목 9개를 넣었다.

---

## 병렬로 하지 않는 이유

Task 3~6은 모두 `BP_HeroGreatsword`와 에디터 하나를 쓰고, Task 4~6은 `FWarriorHeroWeaponData`를 차례로 늘린다. 순서대로 한다. Task 1만 C++와 테스트뿐이라 따로 맡길 수 있다.
