# 무기 종류와 등급 Implementation Plan

**Goal:** 등급이 무기의 기본 피해와 방어구의 방어력을 올리게 하고, 보스가 자기 등급 표를 쓰게 하고, 같은 동작을 쓰는 생김새가 다른 무기를 늘린다. 등급은 넷 그대로 둔다.
**Architecture:** 등급별 규칙(옵션 개수, 기본 수치 배수)은 `WarriorItemRolling` 한 곳에 두고, 장비 수치 계산과 카드 표시가 같은 함수를 부른다. 드롭 등급은 구역 표를 쓰되 적 클래스에 자기 표가 있으면 그 표가 이긴다. 새 무기는 코드 없이 무기 블루프린트와 아이템 정의만 더한다.
**Engine / stack:** UE 5.9, C++ 모듈 `Warrior`, GAS, 자동 테스트(`DungeonCrawler.*`), 에디터 조작은 MCP와 Python.
**Spec:** `docs/specs/2026-12-29-weapon-variety-and-rarity-design.md`

## 전제

- `shield-polish`와 `two-handed-weapons`가 main에 합쳐진 뒤, main에서 새 브랜치를 만들어 시작한다. 이 계획의 줄 번호와 코드 인용은 2026-12-30의 main 기준이다. 시작할 때 `EWarriorItemRarity`, `WeaponBaseDamage`, `BaseStats`를 다시 검색해 대검 작업이 더한 자리가 있는지 본다.
- Task 1~3은 메시가 없어도 된다. Task 4와 5는 `Content/Atris_swords`, `Content/Weapon_Pack`이 작업 폴더에 있어야 한다(2026-12-30에 들여왔다).
- 등급은 넷 그대로 둔다(사용자 결정, 2026-12-30). 등급 열거형, 이름과 색, 판매가, 구역 표, 기본 장비의 등급, 디버그 명령의 등급 번호는 건드리지 않는다.

## Global Constraints

- 싱글플레이. 복제를 고려하지 않는다.
- 공개 레포. 서드파티와 그 파생 에셋은 git에 넣지 않는다. 커밋에 AI 공동 작성자 트레일러를 넣지 않는다.
- 테스트는 실제 세이브 슬롯을 쓰지 않는다(`DungeonCrawlerTestSlot` 가드).
- 에디터가 켜져 있으면 C++을 빌드하지 않는다. `Build.bat ... -NoHotReloadFromIDE`.
- 주석은 '왜'만 한 줄. shortcut은 `shortcut: <한계>, <언제 바꿀지>`.
- 각 작업 끝: 에디터 빌드, 전체 테스트(`DungeonCrawler`), 바꾼 블루프린트 컴파일 오류 0.
- 하지 않는다: 무기 전용 옵션, 부위별 옵션 풀, 무기마다 다른 성격, 공격 스태미나 소모, 무기 칸 둘, 쌍검(설계 2절, 14절).

## 설계와 다르게 정한 것 (Ruling)

1. 방어력 배수의 대상: 설계는 "갑옷과 방패의 기본 스탯 중 방어력"이라고 적었다. 부위를 가리지 않고 `BaseStats`의 `Stat.DefensePower`에 곱한다. 무기에 방어력 기본 스탯이 있으면 그것도 오른다. 틀렸을 때 비용: 조건 한 줄.

## Review Focus

1. 카드에 보이는 수치와 실제로 들어가는 수치가 다른 것(배수를 한 곳에만 곱함) → Task 3 Step 5
2. 블루프린트 게임 모드가 드롭 설정을 덮어써서 보스 표가 안 먹는 것 → Task 2 Step 4
3. 창고에 이미 있는 고급 이상 아이템의 수치가 오르는 것을 모르고 지나치는 것 → Task 3 Step 6
4. 새 무기의 판정 상자가 칼날을 덮지 않거나 손에서 어긋나는 것 → Task 4 Step 6
5. 서드파티 메시가 커밋에 섞이는 것 → Task 4 Step 1

---

### Task 1: 등급 배수

**Files:**
- Modify: `Source/Warrior/Public/Items/WarriorItemRolling.h`, `Private/Items/WarriorItemRolling.cpp`
- Modify: `Private/Tests/WarriorItemTests.cpp`

**Interfaces:**
- Produces: `float WarriorItemRolling::GetBaseStatMultiplier(EWarriorItemRarity Rarity)`

- [ ] Step 1: 테스트를 먼저 쓴다(`DungeonCrawler.Item.RarityRules`). 배수는 일반 1.00, 고급 1.10, 희귀 1.20, 영웅 1.35. 옵션 개수는 지금처럼 0, 1, 2, 3이다.
- [ ] Step 2: `GetBaseStatMultiplier`를 만든다.
- [ ] Step 3: Verify: 전체 테스트 실패 0.

### Task 2: 보스의 드롭 표

**Files:**
- Modify: `Public/GameModes/WarriorDungeonGameMode.h` (`FWarriorDungeonLootSettings`), `Private/GameModes/WarriorDungeonGameMode.cpp` (생성자의 기본값, `HandleEnemyKilled`)
- Modify: `Private/Tests/WarriorLootTests.cpp`, `WarriorRunTests.cpp`
- Assets: 던전 게임 모드 블루프린트(`LootSettings`를 덮어썼는지 확인)

**Interfaces:**
- Produces: `FWarriorDungeonLootSettings::RarityWeightsByEnemyClass` (`TMap<TSoftClassPtr<AWarriorEnemyCharacter>, FWarriorRarityWeights>`)

- [ ] Step 1: 테스트를 먼저 쓴다. 적 클래스에 표가 있으면 구역 표 대신 그 표를 쓰고, 없으면 구역 표를 쓴다. 표의 합이 0이면 지금처럼 일반이다.
- [ ] Step 2: `RarityWeightsByEnemyClass`를 더한다. 찾는 방법은 `GetDropChance`와 같다(적 클래스에 없으면 부모 클래스로 거슬러 찾는다). `HandleEnemyKilled`는 적 표를 먼저 찾고 없으면 구역 표를 쓴다.
- [ ] Step 3: 생성자의 기본값에 프로스트 자이언트의 표 0/0/60/40(일반/고급/희귀/영웅, 제안)을 넣는다. 구역 표는 건드리지 않는다.
- [ ] Step 4: Verify: 에디터에서 던전 게임 모드 블루프린트의 `LootSettings`를 열어 적 표에 프로스트 자이언트가 들어 있는지 본다. 블루프린트가 설정을 덮어써서 비어 있으면 거기에도 넣는다.
- [ ] Step 5: Verify: 전체 테스트 실패 0. 에디터에서 프로스트 자이언트를 세 번 잡아 희귀나 영웅만 떨어지는지 본다.

### Task 3: 배수 적용과 카드

**Files:**
- Modify: `Public/Items/WarriorItemRolling.h`, `Private/Items/WarriorItemRolling.cpp`
- Modify: `Private/Components/Equipment/HeroEquipmentComponent.cpp` (장비 효과에 기본 스탯을 넣는 곳, `GetSlotStat`, `SpawnHolsteredWeapon`)
- Modify: `Private/Items/WarriorItemDisplay.cpp` (`DescribeStats`)
- Modify: `Private/Tests/WarriorEquipmentTests.cpp`, `WarriorItemTests.cpp`

**Interfaces:**
- Consumes: `GetBaseStatMultiplier`
- Produces:
  - `float WarriorItemRolling::GetWeaponBaseDamage(const UWarriorItemDefinition& Definition, EWarriorItemRarity Rarity)`: `WeaponBaseDamage × 배수`
  - `float WarriorItemRolling::GetBaseStat(const UWarriorItemDefinition& Definition, FGameplayTag StatTag, EWarriorItemRarity Rarity)`: `BaseStats`의 값. `Stat.DefensePower`만 배수를 곱한다

- [ ] Step 1: 테스트를 먼저 쓴다. 기본 피해 20인 무기 정의로 일반 20, 고급 22, 희귀 24, 영웅 27. 방어력 10인 투구로 희귀 12, 이동 속도 기본 스탯은 등급과 무관하게 그대로.
- [ ] Step 2: 두 함수를 만든다.
- [ ] Step 3: `HeroEquipmentComponent`의 세 곳을 바꾼다. 장비 효과에 기본 스탯을 더하는 반복문과 `GetSlotStat`은 `GetBaseStat`을, `SpawnHolsteredWeapon`은 `GetWeaponBaseDamage`를 쓴다. `SpawnHolsteredWeapon`은 정의만 받으므로 등급을 인자로 더한다.
- [ ] Step 4: `DescribeStats`의 "기본 데미지" 줄과 기본 스탯 합계가 같은 두 함수를 쓰게 한다.
- [ ] Step 5: 테스트를 더한다. 영웅 등급 무기를 끼면 무기의 `ItemBaseDamage`가 `WeaponBaseDamage × 1.35`이고, `DescribeStats`의 "기본 데미지" 줄의 숫자가 그 값과 같다. 영웅 등급 투구를 끼면 `GetSlotStat`의 방어력과 방어력 속성의 증가분이 같다.
- [ ] Step 6: Verify: 전체 테스트 실패 0. 에디터에서 같은 도끼를 `DebugEquipItem`으로 일반과 영웅으로 번갈아 끼고 카드의 기본 데미지가 1.35배인지, 타락한 기사에게 들어가는 피해가 그만큼 다른지 본다. 기존 세이브로 로비를 열어 창고의 고급 이상 아이템의 카드 수치가 배수만큼 오른 것을 본다.

### Task 4: 한손 무기 생김새

**Files:**
- Modify: `.gitignore` (이미 `Content/Atris_swords/`, `Content/Weapon_Pack/`를 더했다. 확인만 한다)
- Assets (새): `/Game/PlayerCharacter/HeroWeapon/BP_HeroSword_<이름>` 6개, `BP_HeroMace` 1개, `BP_HeroAxe_<이름>` 4개까지
- Assets (새): `/Game/Items/Definitions/DA_Item_Sword_<이름>`, `DA_Item_Mace`, `DA_Item_Axe_<이름>`
- Assets (새, git 제외): `/Game/Items/Icons/`의 아이콘
- Assets: 던전 게임 모드의 `LootSettings.ItemPool`

**Interfaces:**
- Consumes: 없음(코드 변경 없음)
- Produces: 드롭 목록에 든 새 아이템 정의들

메시 (설계 10절): 한손 검은 `SM_Sword1d`(119cm), `1h`(113), `1f`(104), `1g`(97), `1j`(87), `1e`(76). 철퇴는 `Weapon_Pack`의 `SM_Mace`(93cm)에 낡은 재질(`...Dirty`). 도끼는 `Atris_axes`의 7개 중 지금 정의 셋이 쓰지 않는 메시.

- [ ] Step 1: Verify: `git status`에 `Content/Atris_swords`, `Content/Weapon_Pack`의 파일이 나오지 않는다.
- [x] Step 2: 지금 도끼 정의 셋(`DA_Item_Axe_Starter`, `_Heavy`, `_Swift`)이 쓰는 메시를 확인해 남는 메시를 적는다. 2026-12-30에 에셋 파일에서 읽은 결과: 기본 `SM_axe4`, 무거움 `SM_axe3`, 빠름 `SM_axe5`. 남는 메시는 `SM_axe2`, `SM_axe6`, `SM_axe7a`, `SM_axe8`이다.
- [ ] Step 3: 무기마다 `BP_HeroAxe_Starter`를 복제한다(메시는 Step 4의 도구가 바꾼다). 능력, 입력, 동작 레이어는 그대로 둔다(한손 무기는 모두 같은 동작을 쓴다). 기존 검 정의(`DA_Item_Sword`)의 블루프린트 `BP_HeroSword`가 도끼와 다른 능력을 주고 있으면 먼저 사용자에게 알린다. 손에 쥔 위치와 등에 멘 위치가 어긋나면 메시의 상대 위치로 맞춘다. 팩의 원본 메시 파일은 고치지 않는다.
- [ ] Step 4: 메시 위치·회전, 판정 상자, 바닥 배치는 `weapon_fit`으로 넣는다(브랜치 `weapon-fit-tool`의 `Content/Python/weapon_fit.py`, 이 작업 전에 main에 합쳐져 있어야 한다). 에디터 Python 콘솔에서 `weapon_fit.fit('<블루프린트>', '<아이템 정의>', 'sword' 또는 'hafted', mesh_path='<메시>', apply=True)`. 검 6개, 철퇴, 도끼 7개 모두 자동으로 자리를 찾는 것을 2026-12-30에 사진으로 확인했다. 아이템 정의의 `GroundTransform`도 이때 들어가므로 Step 5보다 뒤에 돌리거나 Step 5 뒤에 한 번 더 돌린다.
- [ ] Step 5: 무기마다 아이템 정의를 만든다. `WeaponBaseDamage`, `BaseStats`, `BagSize`, `SlotTag`, `AllowedClasses`는 `DA_Item_Axe_Starter`와 같게 하고 `DisplayName`, `Icon`, `WeaponClass`, `WeaponMesh`, `GroundTransform`만 다르다. 아이콘은 `Content/Items/Icons`의 기존 아이콘과 같은 크기와 배경으로 찍는다.
- [ ] Step 6: Verify: 무기마다 에디터에서 `DebugEquipItem`으로 끼고 본다. 손에 쥔 모습, 등에 멘 모습, 바닥에 놓인 모습, 약공격 세 번과 강공격에서 판정 상자가 날을 덮는지(상자를 보이게 켜고 본다), 타락한 기사가 맞는지.
- [ ] Step 7: 새 정의를 `ItemPool`에 넣는다. Verify: 얕은 곳에서 적을 잡아 새 무기가 떨어지고, 주워서 끼면 카드와 가방 아이콘이 나온다.
- [ ] Step 8: Verify: 던전 조명에서 새 무기와 기존 도끼를 번갈아 들어 보고 그림체가 튀는 것을 적는다. 튀는 것은 드롭 목록에서 뺀다.

### Task 5: 대검 생김새

**Files:**
- Assets: `two-handed-weapons`가 만든 대검 무기 블루프린트와 아이템 정의(이름은 그 브랜치에서 확인)
- Assets (새): 대검 생김새마다 무기 블루프린트와 아이템 정의

**Interfaces:**
- Consumes: 대검 계열의 무기 블루프린트(동작, 막기, 처형이 붙어 있는 것)

- [x] Step 1: 대검의 임시 메시(기사 칼 1.37배)를 `SM_Sword1k`(150cm)로 바꾼다. 2026-12-30에 사용자가 골라서 `two-handed-weapons` 브랜치에서 먼저 했다(커밋 `83c2960`). 원래 크기로 쓴다.
- [x] Step 2: 두 손의 위치를 맞춘다. 두 손이 손잡이에 다 들어가고 왼손이 끝장식을 감싼다. 막는 자세는 대검 막기를 만들 때 본다.
- [x] Step 3: 판정 상자를 날 길이에 맞춘다. 반 크기 (10, 18, 51), 중심 높이 68. 칼끝은 뿌리에서 119cm다.
- [ ] Step 4: `SM_Sword1a`(126cm), `SM_Sword1b`(124cm)를 대검 동작으로 쥐여 본다. 손잡이에 두 손이 들어가면 대검 생김새로, 아니면 Task 4의 한손 검으로 넣는다.
- [ ] Step 5: Verify: 대검 공격 전부와 막기, 처형을 GIF로 찍어 본다. 날이 손이나 몸을 뚫지 않고, 닿는 거리가 메시 길이와 맞는다.

### Task 6: 수치 맞추기

아래의 기준(4분의 3, 영웅)은 제안이다. 재 본 값을 사용자에게 보여 주고 정한다.

**Files:**
- Modify: Task 2의 보스 표, Task 1의 배수(필요할 때만)
- Assets: 적의 체력과 피해 수치(필요할 때만)

- [ ] Step 1: 기본 장비(일반 등급)로 얕은 곳의 가디언과 글레이서를 잡는 데 드는 타수가 배수를 넣기 전과 같은지 센다. 일반은 1.00배라 같아야 한다. 다르면 배수가 잘못 곱해진 것이다.
- [ ] Step 2: 영웅 무기로 프로스트 자이언트를 잡는 시간을 잰다. 일반 무기의 4분의 3보다 짧으면 보스의 체력을 올린다.
- [ ] Step 3: 한 판(얕은 곳에서 깊은 곳까지)에 떨어지는 아이템 수와 등급을 세 번 적는다. 깊은 곳에 닿기 전에 영웅이 나오면 중간 구역의 표를 낮춘다.
- [ ] Step 4: Verify: 고친 수치로 전체 테스트 실패 0, 한 판을 끝까지 돌아 탈출한다.
