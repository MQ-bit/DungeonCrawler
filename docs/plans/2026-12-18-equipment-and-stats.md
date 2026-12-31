# 장비와 스탯 구현 계획

**Goal:** 주인공이 등급과 랜덤 옵션이 붙은 아이템을 입고 벗으면 스탯, 겉모습, 무기가 바뀌고, 새 데미지 공식과 이동·공격 속도가 적용된다.

**Architecture:** 아이템은 Primary Asset 정의(`UWarriorItemDefinition`)와 저장용 인스턴스(`FWarriorItemInstance`)로 나눈다. 주인공에 붙는 `UHeroEquipmentComponent`가 부위별 인스턴스를 들고, 세 가지를 바꾼다.
- 스탯: 공용 Infinite GE(SetByCaller)
- 겉모습: Leader Pose로 몸을 따라 움직이는 부위 메시
- 무기: 지금 있는 `UPawnCombatComponent` 무기 등록

**Engine / stack:** UE 5.9, Win64, C++ 모듈 `Warrior`, GAS, Enhanced Input(태그 기반 `DA_InputConfig`), MotionWarping. 싱글플레이.

**Spec:** `docs/specs/2026-12-18-equipment-and-stats-design.md`

## Global Constraints

- 싱글플레이, 리플리케이션 없음.
- 기존 구조를 따른다.
  - GAS: `UWarriorAbilitySystemComponent`, `UWarriorAttributeSet`
  - 게임플레이 태그: `WarriorGameplayTags`의 네이티브 태그
  - 폰에 붙는 컴포넌트: `UPawnExtensionComponentBase` 상속
  - 시작 데이터: `UDataAsset_StartUpDataBase` 계열
- 공개 레포다. 새로 받는 메시와 애니메이션은 `.gitignore`에 넣은 폴더에 두고, 직접 만든 코드, 데이터 에셋, 블루프린트만 커밋한다.
- 아이템 정의는 Primary Asset으로 Asset Manager에 등록한다.
- **워크트리에는 `.gitignore`로 뺀 서드파티 에셋(`Content/Assets` 등)이 없다.** C++ 빌드와 자동 테스트는 어디서나 되지만, 에디터, PIE, 에셋 작업은 그 에셋이 있는 메인 작업 폴더(`C:\Users\Home\Desktop\unreal_project\DungeonCrawler`)에서 이 브랜치를 체크아웃한 뒤에 한다.
- 헤더나 리플렉션을 바꾼 뒤에는 Live Coding을 쓰지 말고, 에디터를 닫고 전체 빌드한다.

공통 명령 (`<P>` = 작업 폴더):

```
빌드(에디터): "C:/Users/Home/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" WarriorEditor Win64 Development -Project="<P>/Warrior.uproject" -WaitMutex -NoHotReloadFromIDE
빌드(게임):   위와 같고 타깃만 Warrior
자동 테스트:  "C:/Users/Home/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "<P>/Warrior.uproject" -ExecCmds="Automation RunTests DungeonCrawler;Quit" -unattended -nullrhi -nosplash -nosound -log
```

자동 테스트는 `Saved/Logs/Warrior.log`에서 `Test Completed. Result={Success}`가 테스트 수만큼 있고 `Result={Fail}`이 없으면 통과다.

이 계획의 범위 밖: 궁수와 마법사의 시작 데이터, 활과 지팡이 무기, 고유 능력(④ 직업 능력, ⑥ 에셋 교체), 창고와 출정 준비(②), 드롭(③, ⑤). 직업 태그 세 개는 이 계획에서 만든다.

## Review Focus

1. 장비를 벗거나 바꾼 뒤 GE 핸들이나 무기 능력이 남아서 스탯이나 능력이 중복된다 → Task 3 Step 9, Task 5 Step 10
2. 데미지 공식이 바뀌어 전투 수치가 크게 달라진다 → Task 2 Step 1, Step 8
3. PIE에서는 되지만 패키지 빌드에서 소프트 참조한 아이템 정의, 무기 클래스, 메시가 빠진다 → Task 5 Step 12
4. 타겟 락 중에 장비를 바꾸면 락을 풀 때 이동 속도가 옛 값으로 돌아간다 → Task 6 Step 6
5. SetByCaller 값이 빠져 에러가 나거나, 최대 체력이 줄 때 현재 체력 처리가 틀린다 → Task 3 Step 8, Step 10

---

### Task 1: 아이템 데이터 타입, 옵션 굴리기, Asset Manager 등록

검증: 단위 수준 자동 테스트(C++ Automation), 컴파일.

**Files:**
- Create: `Source/Warrior/Public/Items/WarriorItemTypes.h`
- Create: `Source/Warrior/Public/Items/WarriorItemDefinition.h`, `Source/Warrior/Private/Items/WarriorItemDefinition.cpp`
- Create: `Source/Warrior/Public/Items/WarriorItemRolling.h`, `Source/Warrior/Private/Items/WarriorItemRolling.cpp`
- Create: `Source/Warrior/Private/Tests/WarriorItemTests.cpp`
- Modify: `Source/Warrior/Public/WarriorGameplayTags.h`, `Source/Warrior/Private/WarriorGameplayTags.cpp`
- Modify: `Config/DefaultGame.ini`
- Assets: `Content/DungeonCrawler/Items/DT_AffixRanges` (행 구조체 `FWarriorAffixRangeRow`)

**Interfaces (Produces):**

```cpp
// WarriorItemTypes.h
UENUM(BlueprintType) enum class EWarriorItemRarity : uint8 { Common, Uncommon, Rare, Epic };

USTRUCT(BlueprintType) struct FWarriorItemAffix
{   // UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame)
    FGameplayTag StatTag;   // meta=(Categories="Stat")
    float Value = 0.f;      // 이동 속도와 공격 속도는 비율(0.03 = +3%)
};

USTRUCT(BlueprintType) struct FWarriorItemInstance
{   // UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame)
    FGuid InstanceId;
    FPrimaryAssetId DefinitionId;   // meta=(AllowedTypes="WarriorItem")
    EWarriorItemRarity Rarity = EWarriorItemRarity::Common;
    TArray<FWarriorItemAffix> Affixes;
    bool IsValid() const;           // DefinitionId.IsValid()
};

USTRUCT(BlueprintType) struct FWarriorAffixRangeRow : public FTableRowBase
{   FGameplayTag StatTag; float MinValue = 0.f; float MaxValue = 0.f; };

// WarriorItemDefinition.h
UCLASS(BlueprintType) class UWarriorItemDefinition : public UPrimaryDataAsset
{
    static const FPrimaryAssetType ItemAssetType;          // "WarriorItem"
    FText DisplayName;  TSoftObjectPtr<UTexture2D> Icon;
    FGameplayTag SlotTag;                                  // Categories="Item.Slot"
    FGameplayTagContainer AllowedClasses;                  // Categories="Class"
    TMap<FGameplayTag, float> BaseStats;                   // 키 Categories="Stat"
    float WeaponBaseDamage = 0.f;                          // 무기 부위만
    TSoftClassPtr<AWarriorHeroWeapon> WeaponClass;         // 무기 부위만
    TSoftObjectPtr<USkeletalMesh> ArmorMesh;               // 방어구 부위만
    virtual FPrimaryAssetId GetPrimaryAssetId() const override;   // (ItemAssetType, GetFName())
    bool IsEquippableBy(FGameplayTag ClassTag) const;      // AllowedClasses.HasTagExact
    static UWarriorItemDefinition* LoadDefinition(const FPrimaryAssetId& Id);  // 못 찾으면 nullptr + 경고 로그
};

// WarriorItemRolling.h
namespace WarriorItemRolling
{
    int32 GetAffixCountForRarity(EWarriorItemRarity Rarity);   // 0, 1, 2, 3
    TArray<FWarriorItemAffix> RollAffixes(EWarriorItemRarity Rarity, TConstArrayView<FWarriorAffixRangeRow> Ranges, FRandomStream& Stream);
    FWarriorItemInstance MakeItemInstance(const UWarriorItemDefinition& Definition, EWarriorItemRarity Rarity, TConstArrayView<FWarriorAffixRangeRow> Ranges, FRandomStream& Stream);
}
```

새 네이티브 태그:
- `Item.Slot.Weapon`, `Item.Slot.Head`, `Item.Slot.Chest`, `Item.Slot.Legs`
- `Stat.MaxHealth`, `Stat.AttackPower`, `Stat.DefensePower`, `Stat.MovementSpeed`, `Stat.AttackSpeed`
- `Class.Warrior`, `Class.Ranger`, `Class.Mage`

변수 이름은 기존 규칙을 따른다 (`Item_Slot_Weapon` 식).

- [ ] Step 1: 태그 12개를 `WarriorGameplayTags.h/.cpp`에 추가한다.
- [ ] Step 2: `WarriorItemTypes.h`의 타입 네 개를 위 시그니처대로 만든다.
- [ ] Step 3: `WarriorItemTests.cpp`에 테스트를 먼저 쓴다. 파일 전체를 `#if WITH_DEV_AUTOMATION_TESTS`로 감싸고, 테스트 이름은 `DungeonCrawler.Items.*`로 한다. 테스트용 범위 행 다섯 개(스탯 다섯 개, 범위는 아무 값)를 코드 안에서 만든다.
  - `AffixCountByRarity`: 등급별 개수가 0/1/2/3이다.
  - `NoDuplicateStats`: 영웅 등급을 시드 0~99로 굴렸을 때 한 아이템 안에 같은 `StatTag`가 없다.
  - `ValuesInRange`: 모든 값이 해당 행의 최소~최대 안에 있다.
  - `SameSeedSameResult`: 같은 시드면 결과가 같다.
  - `PoolSmallerThanCount`: 행이 두 개뿐일 때 영웅 등급은 옵션이 두 개다.
  - `EquippableByClass`: `AllowedClasses = {Class.Mage}`인 정의(`NewObject`)는 Warrior이면 false, Mage이면 true다.
  - `MissingDefinitionReturnsNull`: 없는 ID를 `LoadDefinition`에 넘기면 nullptr이고 크래시가 없다.
  - `SaveRoundTrip`: 옵션 세 개짜리 인스턴스를 `FObjectAndNameAsStringProxyArchive`(`UGameplayStatics::SaveGameToMemory`와 같은 아카이브)로 `FMemoryWriter`에 직렬화하고 `FMemoryReader`로 되읽으면 모든 필드가 같다.
- [ ] Step 4: `UWarriorItemDefinition`을 구현한다. `LoadDefinition`은 `UAssetManager::GetIfInitialized()`의 `GetPrimaryAssetPath`로 경로를 얻어 동기 로드한다. `// shortcut: 동기 로드, 판 시작 때 장비 몇 개만 불러서 충분. 드롭이 많아지면 비동기로` 주석을 단다.
- [ ] Step 5: `WarriorItemRolling`을 구현한다.
  - 행 처리: `StatTag`가 비었거나 `MinValue > MaxValue`인 행은 경고를 남기고 뺀다.
  - 옵션 개수: `min(등급별 개수, 남은 행 수)`
  - 스탯 고르기: `Stream`으로 행을 섞어 앞에서부터 고르고, 값은 `Stream.FRandRange(Min, Max)`로 정한다.
  - `MakeItemInstance`: `InstanceId = FGuid::NewGuid()`, `DefinitionId = Definition.GetPrimaryAssetId()`
- [ ] Step 6: `Config/DefaultGame.ini`의 `[/Script/Engine.AssetManagerSettings]` 섹션에 아래 한 줄을 넣는다. 나중에 Task 5 Step 12의 패키지 빌드에서 확인한다.

  ```
  +PrimaryAssetTypesToScan=(PrimaryAssetType="WarriorItem",AssetBaseClass="/Script/Warrior.WarriorItemDefinition",bHasBlueprintClasses=False,bIsEditorOnly=False,Directories=((Path="/Game/DungeonCrawler/Items/Definitions")),Rules=(CookRule=AlwaysCook))
  ```
- [ ] Step 7: (에디터) `Content/DungeonCrawler/Items/DT_AffixRanges`를 만든다. 초기값(조정 가능):

  | 스탯 | 범위 |
  |---|---|
  | `Stat.MaxHealth` | 5 ~ 20 |
  | `Stat.AttackPower` | 1 ~ 5 |
  | `Stat.DefensePower` | 2 ~ 10 |
  | `Stat.MovementSpeed` | 0.02 ~ 0.06 |
  | `Stat.AttackSpeed` | 0.03 ~ 0.08 |
- [ ] Step 8: Verify: 에디터 타깃 빌드 성공 → 자동 테스트 명령 → `DungeonCrawler.Items` 8개 모두 Success.

### Task 2: 스탯 추가, 데미지 공식, 주인공 레벨 고정, 수치 다시 맞추기

검증: 자동 테스트(데미지 계산), 컴파일, PIE 수치 비교.

**Files:**
- Modify: `Source/Warrior/Public/AbilitySystem/WarriorAttributeSet.h`, `Private/AbilitySystem/WarriorAttributeSet.cpp`
- Create: `Source/Warrior/Public/AbilitySystem/WarriorDamageMath.h`
- Modify: `Source/Warrior/Private/AbilitySystem/GEExecCalc/GEExecCalc_DamageTaken.cpp` (`Execute_Implementation`)
- Modify: `Source/Warrior/Private/Characters/WarriorHeroCharacter.cpp` (`PossessedBy`)
- Create: `Source/Warrior/Private/Tests/WarriorDamageTests.cpp`
- Assets: `Content/DungeonCrawler/Characters/Hero/GamePlayEffect/CT_HeroStats`, `Content/DungeonCrawler/Characters/Hero/HeroWeapon/CT_HeroWeaponStats`, `Content/DungeonCrawler/Characters/Enemies/Gruntling/GameplayEffect/CT_GlacerStats`, `CT_GuardianStats`, `Content/DungeonCrawler/Characters/Enemies/FrostGiant/GameplayEffect/CT_FrostGiant`

**Interfaces (Produces):**

```cpp
// UWarriorAttributeSet에 추가 (ATTRIBUTE_ACCESSORS 포함)
FGameplayAttributeData MovementSpeed;   // 초기값 1.0, 클램프 0.5~1.5
FGameplayAttributeData AttackSpeed;     // 초기값 1.0, 클램프 0.5~2.0
FGameplayAttributeData CurrentMana;     // 초기값 0
FGameplayAttributeData MaxMana;         // 초기값 0
virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

// WarriorDamageMath.h
namespace WarriorDamageMath
{
    // (BaseDamage + AttackPower) × ComboMultiplier × 100 ÷ (100 + max(TargetDefensePower, 0))
    float ComputeFinalDamage(float BaseDamage, float AttackPower, float ComboMultiplier, float TargetDefensePower);
}
```

- [ ] Step 1: (코드를 바꾸기 전, 메인 작업 폴더) 기존 수치를 기록한다.
  - `GEExecCalc_DamageTaken.cpp`의 `//Debug::Print(TEXT("FinalDamageDone"), ...)` 주석을 잠깐 풀고 빌드한다.
  - 난이도 Normal로 `CombatTestMap`을 PIE로 열고, 아래 세 값을 적어 둔다.
    - 주인공 약공격 1타가 Guardian과 Glacer에게 주는 데미지
    - Guardian과 Glacer의 근접 공격이 주인공에게 주는 데미지
    - FrostGiant의 근접 공격이 주인공에게 주는 데미지
  - 다 적으면 주석을 되돌린다. Step 8에서 다시 같은 방법으로 비교한다.
- [ ] Step 2: `WarriorDamageTests.cpp`에 테스트를 먼저 쓴다 (`DungeonCrawler.Damage.*`).
  - `KnownValue`: (10, 5, 1, 100) → 7.5
  - `ZeroDefenseFinite`: 방어력 0 → (Base + Atk) × Combo
  - `HigherDefenseLowerDamage`: 방어력이 오르면 데미지가 줄어든다.
  - `NegativeDefenseClamped`: 방어력 −50은 0과 같은 결과다.
- [ ] Step 3: `WarriorDamageMath::ComputeFinalDamage`를 구현한다.
- [ ] Step 4: `Execute_Implementation`에서 콤보 계산을 하나로 합친다. 약공격 `(콤보 − 1) × 0.05 + 1`, 강공격 `콤보 × 0.15 + 1`, 없으면 1을 `ComboMultiplier` 하나로 구하고, 마지막 줄을 `ComputeFinalDamage(BaseDamage, SourceAttackPower, ComboMultiplier, TargetDefensePower)`로 바꾼다.
- [ ] Step 5: 속성 네 개를 추가하고 생성자에서 초기화한다.
  - `PreAttributeChange`: 이동 속도는 0.5~1.5, 공격 속도는 0.5~2.0으로 자르고, 방어력은 0 이상으로 맞춘다.
  - `PostAttributeChange`: `MaxHealth`가 바뀌었을 때 `CurrentHealth > NewValue`이면 현재 체력을 `FMath::Max(NewValue, 1.f)`로 줄인다. 줄였든 아니든 체력 UI에 비율을 알린다. UI 컴포넌트는 `PostGameplayEffectExecute`가 캐시하는 방식을 그대로 쓴다.
- [ ] Step 6: `AWarriorHeroCharacter::PossessedBy`에서 난이도 `switch`를 지우고 `AbilityApplyLevel = 1`로 고정한다. 적 쪽(`AWarriorEnemyCharacter`)은 건드리지 않는다.
- [ ] Step 7: (에디터) 커브를 다시 맞춘다. 맞추는 기준은 "Normal 난이도에서 Step 1의 값과 ±10% 안"이다.
  - `CT_HeroStats`와 `CT_HeroWeaponStats`의 레벨 1 값을 지금 레벨 3(Normal) 값으로 바꾼다.
  - 적 커브의 공격력과 방어력은 새 공식 기준으로 고친다. 출발점(제안): 적 방어력은 0으로 두고 피해량은 공격력으로 맞춘다. 적끼리 맞는 데미지 차이가 필요하면 그때 방어력을 올린다.
- [ ] Step 8: Verify:
  - 빌드 성공
  - `DungeonCrawler.Damage` 4개 Success
  - Step 1과 같은 방법으로 다섯 값을 다시 재서 모두 기존 값의 ±10% 안
  - `showdebug abilitysystem`에 `MovementSpeed`와 `AttackSpeed`가 1.0으로 보임

### Task 3: 장비 컴포넌트, 방어구 스탯 적용

검증: 컴파일, PIE 콘솔 확인.

**Files:**
- Create: `Source/Warrior/Public/Components/Equipment/HeroEquipmentComponent.h`, `Source/Warrior/Private/Components/Equipment/HeroEquipmentComponent.cpp`
- Modify: `Source/Warrior/Public/Characters/WarriorHeroCharacter.h/.cpp` (컴포넌트 생성, 게터, `PossessedBy`)
- Modify: `Source/Warrior/Public/DataAssets/StartUpData/DataAsset_HeroStartUpData.h`
- Modify: `Source/Warrior/Public/WarriorGameInstance.h`
- Modify: `Source/Warrior/Public/Controllers/WarriorHeroController.h/.cpp`
- Assets:
  - `Content/DungeonCrawler/Items/GE_Hero_Equipment`
  - `Content/DungeonCrawler/Items/Definitions/DA_Item_Helm_Test`, `DA_Item_Robe_MageOnly`
  - `Content/DungeonCrawler/Characters/Hero/DA_Hero`, `BP_HeroCharacter`
  - `Content/DungeonCrawler/Core/BP_WarriorGameInstance`

**Interfaces:**
- Consumes: Task 1의 타입, `LoadDefinition`, `MakeItemInstance`, 태그
- Produces:

```cpp
// DataAsset_HeroStartUpData
UPROPERTY(EditDefaultsOnly, Category="Class", meta=(Categories="Class")) FGameplayTag ClassTag;
FGameplayTag GetClassTag() const;

// UWarriorGameInstance
UPROPERTY(EditDefaultsOnly, Category="Items") TSoftObjectPtr<UDataTable> AffixRangeTable;
TArray<FWarriorAffixRangeRow> GetAffixRanges() const;   // 테이블이 없으면 빈 배열과 경고

UCLASS() class UHeroEquipmentComponent : public UPawnExtensionComponentBase
{
public:
    bool CanEquip(const FWarriorItemInstance& Item) const;     // 정의 로드 성공, 직업 허용, 부위 태그가 Item.Slot.* 중 하나
    bool Equip(const FWarriorItemInstance& Item);              // 실패하면 false와 로그, 아무것도 바꾸지 않음. 같은 부위에 있으면 먼저 Unequip
    bool Unequip(FGameplayTag SlotTag);
    void InitializeLoadout(TConstArrayView<FWarriorItemInstance> Items);   // 모두 Equip 후 CurrentHealth = MaxHealth
    const TArray<FWarriorItemInstance>& GetDefaultLoadout() const;
    const FWarriorItemInstance* FindEquippedItem(FGameplayTag SlotTag) const;
private:
    UPROPERTY(EditDefaultsOnly, Category="Equipment") TSubclassOf<UGameplayEffect> EquipmentEffectClass;
    UPROPERTY(EditDefaultsOnly, Category="Equipment") TArray<FWarriorItemInstance> DefaultLoadout;
    UPROPERTY() TMap<FGameplayTag, FWarriorItemInstance> EquippedItems;
    TMap<FGameplayTag, FActiveGameplayEffectHandle> EquippedEffectHandles;
};

// AWarriorHeroController (콘솔 명령)
UFUNCTION(Exec) void DebugEquipItem(FName DefinitionName, int32 RarityIndex, int32 Seed);
UFUNCTION(Exec) void DebugUnequipSlot(FName SlotTagName);
```

- [ ] Step 1: `DataAsset_HeroStartUpData`에 `ClassTag`와 게터를 추가한다.
- [ ] Step 2: `UHeroEquipmentComponent`를 만든다.
  - **Equip이 거절되는 경우:** 주인공이 바쁘면 거절한다. 바쁜 상태는 둘 중 하나다.
    - 소유 태그 `Player.Status.Rolling`, `Player.Status.Blocking`, `Shared.Status.HitReact.*` 중 하나가 있다.
    - `Player.Ability.Attack` 태그를 가진 능력이 실행 중이다.
  - **스탯 적용:** `EquipmentEffectClass`로 스펙을 만들고, `Stat.*` 태그 다섯 개 모두에 SetByCaller 값을 넣는다. 값은 정의의 `BaseStats`와 옵션의 합이고, 없는 스탯은 0이다. 자기 자신에게 적용하고 핸들을 부위별로 보관한다.
  - **Unequip:** 보관한 핸들을 제거한다.
  - **`DefaultLoadout`:** 위에 `// shortcut: ② 출정 준비가 장비 목록을 넘기기 전까지 쓰는 시작 장비` 주석을 단다.
- [ ] Step 3: `AWarriorHeroCharacter`에 `HeroEquipmentComponent`(`CreateDefaultSubobject`)와 `GetHeroEquipmentComponent()`를 추가한다. `PossessedBy`에서 `GiveToAbilitySystemComponent` 다음에 `InitializeLoadout(GetDefaultLoadout())`를 부른다. 직업 태그는 `CharacterStartUpData`를 `UDataAsset_HeroStartUpData`로 캐스트해서 읽는다.
- [ ] Step 4: `UWarriorGameInstance`에 `AffixRangeTable`과 `GetAffixRanges`를 추가한다.
- [ ] Step 5: 두 콘솔 명령을 구현한다.
  - `DebugEquipItem`: `FPrimaryAssetId("WarriorItem", DefinitionName)`을 로드하고, 시드로 `FRandomStream`을 만들어 `MakeItemInstance`를 부른다. 등급과 옵션을 로그에 남긴 뒤 `Equip` 결과를 로그에 남긴다.
  - `DebugUnequipSlot`: `FGameplayTag::RequestGameplayTag(SlotTagName)`으로 `Unequip`을 부른다.
- [ ] Step 6: (에디터) 에셋을 만든다.
  - `GE_Hero_Equipment`: Duration Infinite. 수정자 다섯 개를 `MaxHealth`, `AttackPower`, `DefensePower`, `MovementSpeed`, `AttackSpeed`에 둔다. 모두 Add이고, 크기는 SetByCaller로 각각 해당 `Stat.*` 태그를 쓴다.
  - `DA_Item_Helm_Test`: Head, Class.Warrior, `MaxHealth 20`, `DefensePower 5`
  - `DA_Item_Robe_MageOnly`: Chest, Class.Mage, `MaxHealth 10`
  - `DA_Hero`: `ClassTag = Class.Warrior`
  - `BP_HeroCharacter`의 장비 컴포넌트: `EquipmentEffectClass = GE_Hero_Equipment`, 확인용으로 `DefaultLoadout = [DA_Item_Helm_Test, Common]`
  - `BP_WarriorGameInstance`: `AffixRangeTable = DT_AffixRanges`
- [ ] Step 7: Verify (빌드): 에디터 타깃 빌드 성공, `BP_HeroCharacter` 컴파일 에러 0.
- [ ] Step 8: Verify (PIE `CombatTestMap`, 콘솔): 체력 처리를 확인한다.
  - `showdebug abilitysystem`에서 `MaxHealth`가 기본값 + 20, `CurrentHealth`가 그와 같다.
  - `DebugUnequipSlot Item.Slot.Head`를 하면 `MaxHealth`가 20 줄고, `CurrentHealth`도 새 최대값으로 깎인다.
- [ ] Step 9: Verify: `DebugEquipItem DA_Item_Helm_Test 3 7`을 하면 로그에 Epic과 옵션 세 개가 보이고, 스탯이 기본 스탯과 옵션 합만큼 오른다. 입고 벗기를 다섯 번 반복한 뒤 벗으면 스탯이 장비 없는 값과 정확히 같고, `showdebug abilitysystem`의 활성 효과에 `GE_Hero_Equipment`가 없다.
- [ ] Step 10: Verify: `DebugEquipItem DA_Item_Robe_MageOnly 0 1`은 거절 로그가 남고 스탯이 그대로다. 이 과정 전체에서 Output Log에 SetByCaller 관련 에러가 0개다.

### Task 4: 겉모습, 부위 메시와 Leader Pose

검증: 컴파일, PIE 눈으로 확인.

**Files:**
- Modify: `Source/Warrior/Public/Characters/WarriorHeroCharacter.h/.cpp`
- Modify: `Source/Warrior/Public/DataAssets/StartUpData/DataAsset_HeroStartUpData.h`
- Modify: `Source/Warrior/Private/Components/Equipment/HeroEquipmentComponent.cpp`
- Assets:
  - `Content/Assets/Placeholders/`(이미 `.gitignore`에 포함된 경로)에 지금 주인공 스켈레톤을 쓰는 임시 스켈레탈 메시 1개
  - `DA_Item_Helm_Test`, `DA_Hero`

**Interfaces (Produces):**

```cpp
// AWarriorHeroCharacter
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Equipment") USkeletalMeshComponent* HeadMeshComponent;   // Chest, Legs도 같은 형태
USkeletalMeshComponent* GetPartMeshComponent(FGameplayTag SlotTag) const;   // 방어구 부위가 아니면 nullptr

// DataAsset_HeroStartUpData
UPROPERTY(EditDefaultsOnly, Category="Class") TMap<FGameplayTag, TSoftObjectPtr<USkeletalMesh>> DefaultPartMeshes;  // 키 Categories="Item.Slot"
TSoftObjectPtr<USkeletalMesh> GetDefaultPartMesh(FGameplayTag SlotTag) const;
```

- [ ] Step 1: 생성자에서 부위 메시 컴포넌트 세 개를 만들고 `GetMesh()`에 붙인다. `BeginPlay`에서 각각 `SetLeaderPoseComponent(GetMesh())`를 부른다.
- [ ] Step 2: `DefaultPartMeshes`와 게터를 추가한다.
- [ ] Step 3: 장비 컴포넌트를 고친다.
  - 방어구를 `Equip`하면 해당 부위 컴포넌트에 `ArmorMesh`를 동기 로드해서 넣는다.
  - `Unequip`하면 직업 기본 메시로 되돌리고, 기본 메시가 없으면 비운다.
  - `InitializeLoadout`은 시작할 때 세 부위를 먼저 기본 메시로 맞춘다.
- [ ] Step 4: (에디터) 임시 메시를 만들고 `DA_Item_Helm_Test.ArmorMesh`로 지정한다. 맨몸과 구분되게 다른 머티리얼을 쓴다.
- [ ] Step 5: Verify: PIE에서 시작하자마자 임시 메시가 보인다. 서기, 달리기, 구르기, 약공격과 강공격 콤보, 막기 동안 몸과 어긋나지 않고 T포즈도 없다. `DebugUnequipSlot Item.Slot.Head`를 하면 사라지고, `DebugEquipItem DA_Item_Helm_Test 0 1`을 하면 다시 보인다.

### Task 5: 무기를 아이템으로 바꾸기

검증: 컴파일(에디터와 게임 타깃), 블루프린트 컴파일, PIE, 패키지 빌드.

**Files:**
- Modify: `Source/Warrior/Public/WarriorTypes/WarriorStructTypes.h` (`FWarriorHeroWeaponData`)
- Modify: `Source/Warrior/Public/Items/Weapons/WarriorHeroWeapon.h`
- Modify: `Source/Warrior/Public/Components/Combat/PawnCombatComponent.h/.cpp`
- Modify: `Source/Warrior/Private/Components/Combat/HeroCombatComponent.cpp` (`GetHeroCurrentEquippWeaponDamageAtLevel`)
- Modify: `Source/Warrior/Public/WarriorGameplayTags.h`, `Source/Warrior/Private/WarriorGameplayTags.cpp`
- Modify: `Config/DefaultGameplayTags.ini`
- Modify: `Source/Warrior/Private/Components/Equipment/HeroEquipmentComponent.cpp`
- Assets:
  - `GA_Hero_EquipAxe`, `GA_Hero_UnequipAxe`, `BP_HeroAxe`, `DA_Hero`, `BP_HeroCharacter`
  - `Content/DungeonCrawler/Items/Definitions/DA_Item_Axe_Starter`, `DA_Item_Axe_Heavy`

**Interfaces (Produces):**

```cpp
// FWarriorHeroWeaponData에 추가
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TObjectPtr<UAnimMontage> EquipMontage;
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) TObjectPtr<UAnimMontage> UnequipMontage;
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FName EquippedSocketName;    // 도끼: AxeRightHandSocket
UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) FName HolsteredSocketName;   // 도끼: AxeBackSocket

// AWarriorHeroWeapon
UPROPERTY(BlueprintReadOnly, Category="WeaponData") float ItemBaseDamage = 0.f;   // 장비 컴포넌트가 스폰할 때 넣음

// UPawnCombatComponent
UFUNCTION(BlueprintCallable, Category="Warrior|Combat") void UnregisterSpawnedWeapon(FGameplayTag InWeaponTag);  // 맵에서 빼고, 현재 무기였으면 CurrentEquippedWeaponTag를 비움
```

태그 이름 바꾸기 (옛 이름 → 새 이름):

| 변수 | 옛 이름 | 새 이름 |
|---|---|---|
| `InputTag_EquipWeapon` | `InputTag.EquipAxe` | `InputTag.EquipWeapon` |
| `InputTag_UnequipWeapon` | `InputTag.UnequipAxe` | `InputTag.UnequipWeapon` |
| `Player_Ability_Equip_Weapon` | `Player.Ability.Equip.Axe` | `Player.Ability.Equip.Weapon` |
| `Player_Ability_Unequip_Weapon` | `Player.Ability.Unequip.Axe` | `Player.Ability.Unequip.Weapon` |
| `Player_Weapon_Primary` | `Player.Weapon.Axe` | `Player.Weapon.Primary` |
| `Player_Event_Equip_Weapon` | `Player.Event.Equip.Axe` | `Player.Event.Equip.Weapon` |
| `Player_Event_Unequip_Weapon` | `Player.Event.Unequip.Axe` | `Player.Event.Unequip.Weapon` |

옛 이름을 쓰는 곳은 C++에는 태그 정의 파일뿐이고, 나머지는 블루프린트와 데이터 에셋이다.

- [ ] Step 1: 태그 일곱 개의 이름을 바꾸고, `DefaultGameplayTags.ini`에 `+GameplayTagRedirects=(OldTagName="...",NewTagName="...")`를 일곱 줄 넣는다. 그래서 기존 블루프린트와 입력 설정은 고치지 않아도 된다.
- [ ] Step 2: `FWarriorHeroWeaponData`에 필드 네 개, `AWarriorHeroWeapon`에 `ItemBaseDamage`, `UPawnCombatComponent`에 `UnregisterSpawnedWeapon`을 추가한다.
- [ ] Step 3: `GetHeroCurrentEquippWeaponDamageAtLevel`이 `ItemBaseDamage`를 돌려주게 바꾼다. 시그니처는 블루프린트가 부르고 있어서 그대로 두고, `InLevel`은 쓰지 않는다.
- [ ] Step 4: 장비 컴포넌트의 무기 부위를 구현한다.
  - **스폰:** `WeaponClass`를 동기 로드해서 스폰한다. Owner와 Instigator는 주인공이다. `GetMesh()`의 `HolsteredSocketName`에 붙이고, `ItemBaseDamage = WeaponBaseDamage`로 넣은 뒤 `RegisterSpawnedWeapon(Player_Weapon_Primary, Weapon, false)`로 등록한다.
  - **바꾸기:** 무기를 꺼내 든 상태(`CurrentEquippedWeaponTag`가 유효)에서는 거절한다. 넣어 둔 상태면 이전 무기를 `UnregisterSpawnedWeapon`으로 빼고 `Destroy`한 다음 새 무기를 스폰한다.
  - **Unequip:** 넣어 둔 상태에서만 같은 방식으로 무기를 제거한다.
- [ ] Step 5: (에디터) `GA_Hero_EquipAxe`와 `GA_Hero_UnequipAxe`를 일반화한다.
  - 몽타주: 고정된 `AM_Hero_Axe_Equip`과 `AM_Hero_Axe_Unequip` 대신 들고 있는 무기의 `HeroWeaponData.EquipMontage`와 `UnequipMontage`를 쓴다.
  - 소켓: 고정된 `AxeRightHandSocket`과 `AxeBackSocket` 대신 `EquippedSocketName`과 `HolsteredSocketName`을 쓴다.
  - 무기가 없을 때: `GetHeroCarriedWeaponByTag(Player.Weapon.Primary)`가 유효하지 않으면 바로 `EndAbility`한다.
- [ ] Step 6: (에디터) `BP_HeroAxe`에 `EquipMontage`, `UnequipMontage`, 두 소켓 이름을 위 값으로 넣는다. `DA_Hero`의 `ActivateOnGivenAbilities`에서 `GA_Hero_SpawnAxe`를 뺀다.
- [ ] Step 7: (에디터) 도끼 아이템 두 개를 만든다. 둘 다 Weapon 부위, Class.Warrior이고 `WeaponClass`는 `BP_HeroAxe`다.
  - `DA_Item_Axe_Starter`: `WeaponBaseDamage`는 Task 2에서 맞춘 `CT_HeroWeaponStats` 레벨 1 값
  - `DA_Item_Axe_Heavy`: `WeaponBaseDamage`는 Starter의 1.5배, `BaseStats`에 `MovementSpeed −0.05`
- [ ] Step 8: (에디터) `BP_HeroCharacter`의 `DefaultLoadout`를 `[DA_Item_Axe_Starter, Common]`으로 바꾼다. Task 3의 투구는 뺀다.
- [ ] Step 9: Verify (빌드): 에디터와 게임 타깃 빌드 성공. 아래 블루프린트와 그 자식 블루프린트를 컴파일했을 때 에러 0.
  - `GA_Hero_EquipAxe`, `GA_Hero_UnequipAxe`, `BP_HeroAxe`, `BP_HeroCharacter`
  - 공격 능력 네 개: `GA_Hero_LightAttackMaster`, `GA_Hero_HeavyAttackMaster`, `GA_Hero_LightWeaponAbility_Axe`, `GA_Hero_HeavyWeaponAbility_Axe`
- [ ] Step 10: Verify (PIE `CombatTestMap`):
  1. 시작하면 도끼가 등에 있다. 꺼내기 키로 손에 들고 약공격과 강공격이 된다. 넣기 키로 등으로 돌아간다.
  2. 넣어 둔 상태에서 `DebugEquipItem DA_Item_Axe_Heavy 0 1`을 하면, 월드 아웃라이너에 `BP_HeroAxe`가 하나만 있고 꺼내 들고 치면 데미지가 Starter보다 크다.
  3. 꺼내 든 상태에서 같은 명령을 하면 거절 로그가 남는다.
  4. 무기를 세 번 바꾸고 꺼내 든 뒤 `showdebug abilitysystem`을 보면 도끼 공격 능력이 각각 하나뿐이다.
- [ ] Step 11: Verify: 넣어 둔 상태에서 `DebugUnequipSlot Item.Slot.Weapon`을 한 뒤 꺼내기와 공격 키를 눌러도 아무 일이 없다. Output Log에 `Accessed None`이 0개다.
- [ ] Step 12: Verify (패키지 빌드): Development Win64로 패키징한다(Platforms > Windows > Package Project). 실행해서 메인 메뉴에서 게임에 들어가면 도끼가 등에 있고, 꺼내 들고 공격하면 데미지가 PIE와 같다. 로그에 `LoadDefinition` 경고가 없다.

### Task 6: 이동 속도와 공격 속도 반영, 타겟 락 연동

검증: 컴파일, PIE 콘솔 확인.

**Files:**
- Modify: `Source/Warrior/Public/Characters/WarriorHeroCharacter.h/.cpp`
- Modify: `Source/Warrior/Public/AbilitySystem/Abilities/HeroGameplayAbility_TargetLock.h/.cpp` (`InitTargetLockMovement`, `ResetTargetLockMovement`, `CachedDefaultMaxWalkSpeed` 제거)
- Assets:
  - `GA_Hero_LightAttackMaster`, `GA_Hero_HeavyAttackMaster`, `GA_Hero_LightWeaponAbility_Axe`, `GA_Hero_HeavyWeaponAbility_Axe`
  - `GA_Hero_TargetLock`(확인만)
  - `Content/DungeonCrawler/Items/Definitions/DA_Item_Legs_Test`

**Interfaces (Produces):**

```cpp
// AWarriorHeroCharacter
UPROPERTY(EditDefaultsOnly, Category="Movement") float DefaultWalkSpeedBase = 400.f;
void SetWalkSpeedBase(float NewBase);    // 타겟 락이 부름
void ResetWalkSpeedBase();               // DefaultWalkSpeedBase로
void RefreshMaxWalkSpeed();              // MaxWalkSpeed = CurrentWalkSpeedBase × MovementSpeed
void OnMovementSpeedChanged(const FOnAttributeChangeData& Data);
```

- [ ] Step 1: 위 함수들을 추가한다. `PossessedBy`에서 `GetGameplayAttributeValueChangeDelegate(UWarriorAttributeSet::GetMovementSpeedAttribute())`에 `OnMovementSpeedChanged`를 연결하고, `RefreshMaxWalkSpeed()`를 한 번 부른다.
- [ ] Step 2: `HeroGameplayAbility_TargetLock`을 고친다. `InitTargetLockMovement`는 `SetWalkSpeedBase(TargetLockMaxWalkSpeed)`를, `ResetTargetLockMovement`는 `ResetWalkSpeedBase()`를 부른다. `CachedDefaultMaxWalkSpeed`는 지운다.
- [ ] Step 3: (에디터) `GA_Hero_TargetLock`이 캐릭터 무브먼트의 `MaxWalkSpeed`를 직접 쓰는 노드가 있는지 확인하고, 있으면 `SetWalkSpeedBase`로 바꾼다. 바이너리에서 찾은 문자열은 `TargetLockMaxWalkSpeed` 속성일 가능성이 높다.
- [ ] Step 4: (에디터) 공격 능력 네 개의 `PlayMontageAndWait` Rate에 `Get Float Attribute(아바타, AttackSpeed)` 값을 연결한다.
- [ ] Step 5: (에디터) `DA_Item_Legs_Test`를 만든다. Legs 부위, Class.Warrior, `MovementSpeed 0.2`, `AttackSpeed 0.5`, `ArmorMesh`는 Task 4의 임시 메시다.
- [ ] Step 6: Verify (PIE, 콘솔 `DisplayAll CharacterMovementComponent MaxWalkSpeed`):
  1. `DebugEquipItem DA_Item_Legs_Test 0 1` → 480
  2. 타겟 락을 켬 → 180
  3. 락을 켠 채 `DebugUnequipSlot Item.Slot.Legs` → 150
  4. 락을 끔 → 400
- [ ] Step 7: Verify: 다리 장비를 입으면 공격 속도가 1.5가 되어 약공격 4타 콤보가 눈에 띄게 빨라진다. 타격 판정과 데미지는 그대로다. 클램프 확인을 위해 `DA_Item_Legs_Test`의 `MovementSpeed`를 잠깐 2.0으로 바꿔 입히면 `showdebug abilitysystem`에 1.5가 보이고 `MaxWalkSpeed`는 600이다. 확인한 뒤 값을 0.2로 되돌린다.

---

## 자체 점검 결과

- **설계 대비:** 설계 문서 5장의 항목은 모두 위 작업에 들어갔다.
  - 스탯과 클램프, 데미지 공식, 레벨 고정: Task 2
  - 직업 태그: Task 1, Task 3
  - 겉모습: Task 4
  - 무기 하나, 꺼내기와 넣기 일반화: Task 5
  - 아이템 데이터와 옵션 굴리기: Task 1
  - 장비 컴포넌트: Task 3~5
  - 타겟 락 충돌: Task 6
- **예외 표의 처리:**
  - 정의를 못 찾음: Task 1 테스트
  - 범위 행 누락: Task 1 테스트
  - 직업 제한: Task 3 Step 10
  - 행동 중 교체: Task 3 Step 2와 Task 5 Step 10
  - 최대 체력 감소: Task 3 Step 8
  - 방어력 음수: Task 2 테스트
  - 무기 없음: Task 5 Step 11
- **범위 밖으로 넘긴 것:** 사망 시 장비 손실(②), 궁수와 마법사 데이터(④)
- **확인하지 못한 것:** 행동 중 교체 거절(구르기 도중 명령 입력)은 콘솔로 타이밍을 맞추기 어려워 코드 리뷰로 확인한다.
