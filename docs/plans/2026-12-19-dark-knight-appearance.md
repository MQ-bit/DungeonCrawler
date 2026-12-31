# Dark Knight 장비 겉모습 Implementation Plan

**Goal:** 주인공을 Dark Knight 모듈식 메시로 보이게 하고, 머리, 몸통, 다리 장비를 입고 벗을 때 그 부위 메시와 재질이 바뀌게 한다.

**Architecture:**
- 강의 주인공 메시(`GetMesh()`)는 숨긴 채 지금처럼 애니메이션, 몽타주, 소켓을 맡는다.
- 그 아래에 붙인 숨은 리더 메시(Dark Knight 골격)가 `ABP_DarkKnight_Retarget`으로 포즈를 매 프레임 옮겨 받는다.
- 부위 메시 다섯 개(투구, 갑옷, 건틀릿, 바지, 장화)가 리더 포즈를 따른다.
- 장비 컴포넌트가 입기, 벗기, 시작 때 슬롯마다 아이템 부위 또는 기본(낡은 재질) 부위를 그 컴포넌트에 넣는다.

**Engine / stack:** UE 5.9, C++ 모듈 `Warrior`, GAS, UMG(C++), IK Rig/IK Retargeter, Fab 에셋 Dark Knight - Male and Female(`Content/Dark_Knight`, git 제외)

**Spec:** `docs/specs/2026-12-18-equipment-and-stats-design.md` 5.3절, 12절

## Global Constraints

- 공개 레포다. 서드파티 에셋은 커밋하지 않고 `.gitignore`에 넣은 폴더에 둔다. 그 폴더 안의 파일은 직접 고치지 않는다. 재질 인스턴스처럼 파생 에셋은 우리 폴더(`/Game/DungeonCrawler/Characters/Hero/Appearance`)에 만든다.
- 커밋에 Co-Authored-By 트레일러를 넣지 않는다.
- 에디터가 켜져 있으면 C++을 빌드하지 않는다. 빌드는 `Build.bat … -NoHotReloadFromIDE`로 한다.
- 테스트는 실제 세이브 슬롯을 쓰지 않는다.

## Review Focus

1. 숨긴 강의 메시가 애니메이션을 멈춰 Dark Knight가 굳는다 → Task 2 PIE(달리기, 공격)
2. 부위 메시가 리더 포즈를 따르지 않아 T 포즈로 남는다 → Task 1 코드(`SetLeaderPoseComponent`), Task 2 PIE
3. 벗은 뒤에도 아이템 메시가 남거나, 부위가 적은 아이템이 이전 부위를 남긴다 → Task 1 테스트
4. 재질 슬롯이 여러 개인 메시(갑옷은 2개)에 재질이 일부만 바뀐다 → Task 1 코드(모든 슬롯), Task 2 PIE
5. 패키지 빌드에서 아이템의 소프트 참조 메시가 빠진다 → 사용자 확인 목록(패키지 빌드)

### Task 1: 부위 메시 컴포넌트와 입기·벗기 연결 (C++)

**Files:**
- Modify: `Source/Warrior/Public/Items/WarriorItemDefinition.h` (`ArmorMesh` → `ArmorParts`)
- Modify: `Source/Warrior/Public/Characters/WarriorHeroCharacter.h`, `Private/Characters/WarriorHeroCharacter.cpp`
- Modify: `Source/Warrior/Public/Components/Equipment/HeroEquipmentComponent.h`, `Private/Components/Equipment/HeroEquipmentComponent.cpp`
- Modify: `Source/Warrior/Private/Tests/WarriorEquipmentTests.cpp`
- Assets: `/Game/DungeonCrawler/Items/Definitions/DA_Item_Helm_Test`, `DA_Item_Legs_Test` (테스트 아이템, NeverCook)

**Interfaces:**
- Produces:
  - `USTRUCT(BlueprintType) FWarriorArmorPart { TSoftObjectPtr<USkeletalMesh> Mesh; TSoftObjectPtr<UMaterialInterface> Material; }`. Material이 비면 메시의 원래 재질을 쓴다.
  - `UWarriorItemDefinition::ArmorParts` (`TArray<FWarriorArmorPart>`, Category "Armor"). 슬롯의 부위 컴포넌트 순서대로 대응한다.
  - `TArray<USkeletalMeshComponent*> AWarriorHeroCharacter::GetArmorPartComponents(FGameplayTag SlotTag) const`
    - 머리: 투구
    - 몸통: 갑옷, 건틀릿
    - 다리: 바지, 장화
    - 다른 슬롯은 빈 배열
  - `UHeroEquipmentComponent::DefaultArmorParts` (`TMap<FGameplayTag, FWarriorArmorPartList>`, EditDefaultsOnly). `FWarriorArmorPartList { TArray<FWarriorArmorPart> Parts; }`

- [ ] Step 1: 아이템 정의의 `ArmorMesh`를 `ArmorParts`로 바꾸고, `FWarriorArmorPart`와 `FWarriorArmorPartList`를 같은 헤더에 둔다.
- [ ] Step 2: 주인공 생성자에 컴포넌트 여섯 개를 만든다. 충돌은 모두 끈다.
  - `AppearanceLeaderMesh`
    - `GetMesh()`에 붙인다.
    - `SetVisibility(false)`
    - `VisibilityBasedAnimTickOption = AlwaysTickPoseAndRefreshBones`
  - `HelmetMesh`, `ChestMesh`, `GauntletsMesh`, `PantsMesh`, `BootsMesh`: 모두 `AppearanceLeaderMesh`에 붙인다.
  - `PostInitializeComponents`에서 부위 다섯 개에 `SetLeaderPoseComponent(AppearanceLeaderMesh)`를 건다.
  - `GetArmorPartComponents`를 위 대응대로 만든다.
- [ ] Step 3: 테스트를 쓴다(유닛 수준 자동화 테스트, `DungeonCrawler.Equipment.*`).
  - `ArmorPartsFollowEquip`
    - `DA_Item_Helm_Test`를 입히면 머리 컴포넌트의 메시가 `/Engine/EngineMeshes/SkeletalCube`이고 보인다.
    - 벗기면 메시가 기본값(테스트 주인공에서는 nullptr)으로 돌아가고 숨는다.
  - `ArmorPartsClearUnusedSlotParts`
    - 부위가 하나인 `DA_Item_Legs_Test`를 입히면 다리 첫 컴포넌트만 메시를 받는다.
    - 두 번째 컴포넌트는 메시가 nullptr이고 숨는다.
- [ ] Step 4: 에디터에서 테스트 아이템 두 개의 `ArmorParts`를 `[{Mesh: /Engine/EngineMeshes/SkeletalCube}]`로 저장한다. 테스트를 돌려 두 테스트가 "메시가 바뀌지 않음"으로 실패하는 것을 본다(RED).
- [ ] Step 5: 장비 컴포넌트에 `void ApplySlotAppearance(FGameplayTag SlotTag)`(private)를 만든다.
  - 그 슬롯에 입은 아이템 정의의 `ArmorParts`가 있으면 그것을, 없으면 `DefaultArmorParts[SlotTag]`를 고른다.
  - 고른 부위를 `GetArmorPartComponents` 순서대로 넣는다.
    - 메시: `LoadSynchronous` 후 `SetSkeletalMeshAsset`
    - 재질: 지정됐으면 모든 재질 슬롯에 `SetMaterial`. 아니면 메시 기본 재질(`EmptyOverrideMaterials`)
  - 부위가 모자란 컴포넌트는 메시를 nullptr로 하고 숨긴다. 메시가 있는 컴포넌트는 보인다.
  - `Equip` 성공 끝과 `Unequip` 성공 끝에서 부른다.
  - `BeginPlay`에서 머리, 몸통, 다리에 한 번씩 부른다.
  - 동기 로드에는 `shortcut:` 주석을 단다.
- [ ] Step 6: Verify
  - 에디터 빌드 성공
  - 새 테스트 2개 RED→GREEN
  - `DungeonCrawler` 전체 통과

### Task 2: 낡은 기본 재질, 주인공 블루프린트, 아이템 데이터 (에디터)

**Files:**
- Assets (생성): `/Game/DungeonCrawler/Characters/Hero/Appearance/MI_DK_Worn_Helmet`, `MI_DK_Worn_Armor`, `MI_DK_Worn_Gauntlets`, `MI_DK_Worn_Pants`, `MI_DK_Worn_Boots`
  - 부모는 각각 `M_DKM_Helmet/Armor/Gauntlets/Pants/Boots`
  - 이름에 "Base Color"가 든 벡터 파라미터는 모두 (0.06, 0.055, 0.05)
  - "Roughness"가 든 스칼라는 0.85, "Metallic"이 든 스칼라는 0.25
- Assets (수정): `/Game/DungeonCrawler/Characters/Hero/BP_HeroCharacter`
  - `Mesh`
    - Visible = false
    - VisibilityBasedAnimTickOption = AlwaysTickPoseAndRefreshBones
  - `AppearanceLeaderMesh`
    - SkeletalMeshAsset = `SKM_DKM_Full`
    - AnimClass = `ABP_DarkKnight_Retarget_C`
  - `HeroEquipmentComponent.DefaultArmorParts` (메시는 `/Game/Dark_Knight/Dark_Knight_Male/Meshes/Parts/`의 것)

    | 슬롯 | 부위 (메시 + 재질) |
    |---|---|
    | 머리 | `SKM_DKM_Helmet` + `MI_DK_Worn_Helmet` |
    | 몸통 | `SKM_DKM_Armor` + `MI_DK_Worn_Armor`, `SKM_DKM_Gauntlets` + `MI_DK_Worn_Gauntlets` |
    | 다리 | `SKM_DKM_Pants` + `MI_DK_Worn_Pants`, `SKM_DKM_Boots` + `MI_DK_Worn_Boots` |

- Assets (수정): 아이템 정의. 재질은 비워 원래 Dark Knight 재질을 쓴다.

  | 아이템 | `ArmorParts` |
  |---|---|
  | `DA_Item_Helm_Leather`, `DA_Item_Helm_Iron` | 투구 |
  | `DA_Item_Chest_Padded`, `DA_Item_Chest_Plate`, `DA_Item_Robe_MageOnly` | 갑옷, 건틀릿 |
  | `DA_Item_Legs_Chain`, `DA_Item_Legs_Leather` | 바지, 장화 |

- [ ] Step 1: 재질 인스턴스 다섯 개를 만들고 저장한다.
- [ ] Step 2: 주인공 블루프린트를 위 값으로 바꾸고 컴파일·저장한다. 컴파일 경고가 0개다.
- [ ] Step 3: 아이템 정의 일곱 개의 `ArmorParts`를 채우고 저장한다.
- [ ] Step 4: Verify (PIE, DungeonMap). 각 결과를 캡처로 남긴다.
  - 창고에서 아무것도 들지 않고 출정한다 → 주인공이 낡은 재질의 기사다. 강의 메시는 보이지 않는다.
  - 걷기, 달리기, 도끼 꺼내기, 약공격을 한다 → 부위 다섯 개가 함께 움직이고, T 포즈인 부위가 없다.
  - `DebugEquipItem DA_Item_Helm_Iron 3 1` → 투구만 원래 재질로 바뀐다.
  - 가방 벗기 → 투구가 낡은 재질로 돌아간다.
  - `DebugEquipItem DA_Item_Chest_Plate 3 1` → 갑옷과 건틀릿이 함께 바뀐다. 갑옷의 두 재질 슬롯이 모두 바뀐다.
- [ ] Step 5: Verify: 게임 타깃 빌드 성공, `DungeonCrawler` 전체 통과

## 남기는 것 (이 계획 밖)

- **등급 색:** 등급별로 재질 색을 바꾸는 것. 어느 "Part"를 칠할지 보고 정해야 한다.
- **같은 부위 아이템의 모양 차이:** 갑옷 세트가 하나뿐이다.
- **여성 버전 선택**
- **적에 Dark Knight 재사용**
- **무기를 Dark Knight 손 뼈에 붙이기:** 지금은 숨은 강의 메시의 소켓을 쓴다.
