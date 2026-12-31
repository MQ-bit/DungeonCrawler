# 한 판 루프 프로토타입 구현 계획

**Goal:** 메뉴 → 창고 → 던전 → 탈출 또는 사망 → 결과 → 메뉴가 끊기지 않고 돌고, 탈출한 아이템이 디스크의 창고에 남는다.

**Architecture:** 판의 규칙은 네 곳에 나눠 둔다.

| 맡는 일 | 클래스 |
|---|---|
| 창고 | `UWarriorStash` (게임 인스턴스가 하나를 들고 있다) |
| 주인공이 들고 있는 것 | `UHeroInventoryComponent` (가방, 입기, 벗기, 버리기) |
| 판의 진행 | `AWarriorDungeonGameMode` (출정, 탈출, 사망, 드롭) |
| 레벨에 놓는 것 | `AWarriorDungeonEnemySpawner`, `AWarriorExtractionZone` |

- 레벨에 놓는 두 액터는 네이티브 델리게이트로만 게임 모드에 알린다. 그래서 게임 모드 없이도 테스트할 수 있다.
- 화면은 C++에서 위젯 트리를 만든다. 게임 모드의 판 상태가 바뀌면 컨트롤러가 화면을 바꾼다.

**Engine / stack:**
- UE 5.9, Win64, C++ 모듈 `Warrior`, 싱글플레이
- GAS, Enhanced Input(태그 기반 `DA_InputConfig`)
- UMG를 C++로 구성
- unreal-mcp(`ModelContextProtocol`, `AllToolsets`): 에디터 단계에서 명령줄로 켠다

**Spec:** `docs/specs/2026-12-18-run-loop-prototype-design.md`

## Global Constraints

- 싱글플레이, 리플리케이션 없음.
- 공개 레포다. 커밋에 AI 공동 작성자 트레일러를 넣지 않는다. 서드파티 에셋(`Content/Assets` 등 `.gitignore` 대상)은 커밋하지 않는다.
- 기존 구조를 따른다.
  - 네이티브 태그는 `WarriorGameplayTags`에 둔다.
  - 폰 컴포넌트는 `UPawnExtensionComponentBase`를 상속한다.
  - 아이템은 `FWarriorItemInstance`와 `UWarriorItemDefinition`(Primary Asset `WarriorItem`)이다.
- 테스트는 실제 세이브 슬롯(`GameData.SaveGame.Slot.1`)을 쓰지 않는다. 테스트 슬롯 `DungeonCrawlerTestSlot`을 쓰고, 테스트 앞뒤로 지운다.
- 8000번 포트의 에디터(다른 프로젝트)는 건드리지 않는다. 이 세션의 unreal-mcp 연결로 재연결하지 않는다. DungeonCrawler 에디터는 8100번으로 띄우고 HTTP로 부른다.
- 에디터가 켜져 있는 동안에는 C++을 빌드하지 않는다. 헤더나 리플렉션을 바꿔야 하면 에디터를 닫고 전체 빌드한 뒤 다시 띄운다.
- 서드파티 에셋은 메인 작업 폴더에서 워크트리로 **복사**한다. 연결 폴더(junction)는 쓰지 않는다.

공통 명령 (`<P>` = 워크트리 `C:/Users/Home/Desktop/unreal_project/DungeonCrawler/.claude/worktrees/equipment-stats-design`):

```
빌드(에디터): "C:/Users/Home/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" WarriorEditor Win64 Development -Project="<P>/Warrior.uproject" -WaitMutex -NoHotReloadFromIDE
빌드(게임):   위와 같고 타깃만 Warrior
자동 테스트:  run-ue-tests.sh <P> DungeonCrawler <기대 개수> <로그 경로>   (작업용 스크립트, 커밋 안 함)
```

테스트는 지금 37개다. 태스크마다 기대 개수를 적는다.

## Review Focus

1. 출정, 탈출, 팔기 사이에서 아이템이 복제되거나 사라진다 → Task 1 Step 3, Task 5 Step 3
2. 레벨이 내려가거나 판이 끝난 뒤 `OnDestroyed`나 델리게이트가 불려 아이템이 생기거나, 사망과 탈출이 둘 다 처리된다 → Task 4 Step 3, Task 5 Step 3
3. 난이도를 저장하면 창고가 지워진다 → Task 1 Step 3 (`DifficultySavePreservesStash`)
4. PIE에서는 되지만 패키지에서 드롭 아이템 정의나 적 블루프린트가 빠지거나, 테스트 아이템이 패키지에 들어간다 → Task 7 Step 4, Task 11 Step 5
5. 카드, 가방, 결과 화면을 닫은 뒤 입력 모드가 UI 전용에 남아 주인공이 움직이지 않는다 → Task 11 Step 3

---

### Task 1: 창고와 세이브

검증: 단위 수준 자동 테스트, 컴파일.

**Files:**
- Create: `Source/Warrior/Public/Items/WarriorStash.h`, `Source/Warrior/Private/Items/WarriorStash.cpp`
- Create: `Source/Warrior/Private/Tests/WarriorStashTests.cpp`
- Modify: `Source/Warrior/Public/SaveGame/WarriorSaveGame.h` (+ 새 `Private/SaveGame/WarriorSaveGame.cpp`)
- Modify: `Source/Warrior/Public/WarriorGameInstance.h`, `Private/WarriorGameInstance.cpp`
- Modify: `Source/Warrior/Private/WarriorFunctionLibrary.cpp` (`SaveCurrentGameDifficulty`)

**Interfaces:**
- Produces:
  - `UWarriorSaveGame`: `UPROPERTY(SaveGame) TArray<FWarriorItemInstance> StashItems; UPROPERTY(SaveGame) int32 Gold = 0;`
  - `static FString UWarriorSaveGame::GetDefaultSlotName();` (태그 `GameData_SaveGame_Slot_1`의 문자열, 지금 함수 라이브러리와 같은 값)
  - `static UWarriorSaveGame* UWarriorSaveGame::LoadOrCreate(const FString& SlotName);`
  - `static bool UWarriorSaveGame::SaveDifficultyToSlot(EWarriorGameDifficulty Difficulty, const FString& SlotName);`
  - `UCLASS() class WARRIOR_API UWarriorStash : public UObject`
    - `void LoadFromSlot(const FString& InSlotName);` (세이브가 없으면 빈 창고, 골드 0)
    - `bool Save() const;` (`LoadOrCreate`로 불러와 창고와 골드만 바꿔 저장하므로 난이도가 남는다)
    - `const TArray<FWarriorItemInstance>& GetItems() const; int32 GetGold() const;`
    - `bool IsStarterWeapon(const FWarriorItemInstance& Item) const;` (`DefinitionId == StarterWeaponId`)
    - `TArray<FWarriorItemInstance> TakeItemsForRun(TConstArrayView<FGuid> ItemIds);` (찾은 것만 빼서 돌려주고 저장. 없는 ID는 건너뜀)
    - `void CompleteRun(bool bExtracted, TConstArrayView<FWarriorItemInstance> CarriedItems);` (탈출이면 기본 도끼와 무효 아이템을 뺀 나머지를 넣고 저장. 사망이면 아무것도 안 함)
    - `bool SellItem(const FGuid& ItemId);` (골드 += 판매가, 빼고 저장. 없으면 false)
    - `static int32 GetSellPrice(EWarriorItemRarity Rarity);` (일반 10, 고급 25, 희귀 60, 영웅 150)
    - `static const FPrimaryAssetId StarterWeaponId;` (`WarriorItem:DA_Item_Axe_Starter`)
  - `UWarriorStash* UWarriorGameInstance::GetStash();` (처음 부를 때 만들고 기본 슬롯에서 불러온다)

- [ ] Step 1: `WarriorStashTests.cpp`에 아래 6개를 쓴다. 모두 `DungeonCrawler.Stash.*`이고, 테스트 슬롯을 앞뒤로 `UGameplayStatics::DeleteGameInSlot`으로 지운다. 아이템은 `DA_Item_Helm_Test`, `DA_Item_Legs_Test`, `DA_Item_Axe_Starter`로 만든다.
  - `SaveLoadRoundTrip`: 아이템 2개(하나는 옵션 2개)와 골드 30을 저장하고 새 `UWarriorStash`로 불러오면 GUID, 등급, 옵션, 골드가 같다.
  - `MissingSaveStartsEmpty`: 아이템 0개, 골드 0.
  - `TakeItemsForRunRemovesAndSaves`: 3개 중 2개 ID와 없는 ID 하나를 넘기면 2개를 돌려주고 창고에 1개가 남는다. 다시 불러와도 1개다.
  - `CompleteRunExtractedSkipsStarter`: [기본 도끼, 투구]로 탈출하면 창고에 투구만 들어가고 저장된다. 같은 목록으로 사망하면 창고가 그대로다.
  - `SellItemAddsGold`: 희귀 아이템을 팔면 골드 +60이고 아이템이 빠지며 저장된다. 없는 ID는 false이고 골드가 그대로다.
  - `DifficultySavePreservesStash`: 아이템 1개를 저장한 슬롯에 `SaveDifficultyToSlot(Hard, 슬롯)`을 하면, 다시 불렀을 때 아이템이 있고 난이도가 Hard다.
- [ ] Step 2: 빌드가 실패하는 것(심볼 없음)을 확인한다. Expected: 컴파일 오류.
- [ ] Step 3: 위 Interfaces대로 구현한다.
  - `SaveCurrentGameDifficulty`는 `SaveDifficultyToSlot(InDifficulty, GetDefaultSlotName())`을 부르게 바꾼다.
  - `TryLoadSavedGameDifficulty`는 그대로 둔다.
  - 빌드 후 테스트를 돌린다. Expected: `summary: success=43 fail=0 expected=43`.

### Task 2: 드롭 굴리기

검증: 단위 수준 자동 테스트.

**Files:**
- Create: `Source/Warrior/Public/Items/WarriorLoot.h`, `Source/Warrior/Private/Items/WarriorLoot.cpp`
- Create: `Source/Warrior/Private/Tests/WarriorLootTests.cpp`
- Modify: `Source/Warrior/Public/WarriorTypes/WarriorEnumTypes.h`

**Interfaces:**
- Produces:
  - `UENUM(BlueprintType) enum class EWarriorDungeonZone : uint8 { Shallow, Middle, Deep };`
  - `USTRUCT(BlueprintType) struct FWarriorRarityWeights { UPROPERTY(EditAnywhere) float Common = 1.f; float Uncommon = 0.f; float Rare = 0.f; float Epic = 0.f; };` (네 필드 모두 `UPROPERTY(EditAnywhere, BlueprintReadOnly)`)
  - `EWarriorItemRarity WarriorLoot::RollRarity(const FWarriorRarityWeights& Weights, FRandomStream& Stream);` (합이 0 이하면 Common)
  - `TOptional<FWarriorItemInstance> WarriorLoot::RollDrop(float DropChance, const FWarriorRarityWeights& Weights, TConstArrayView<FPrimaryAssetId> Pool, TConstArrayView<FWarriorAffixRangeRow> AffixRanges, FRandomStream& Stream);`
    - `Stream.FRand() < DropChance`일 때만 굴린다.
    - 풀이 비었거나 정의를 불러오지 못하면 경고를 남기고 빈 값을 돌려준다.
    - 아이템은 `WarriorItemRolling::MakeItemInstance`로 만든다.
- Consumes: `WarriorItemRolling::MakeItemInstance`, `UWarriorItemDefinition::LoadDefinition`

- [ ] Step 1: 아래 4개를 쓴다. 모두 `DungeonCrawler.Loot.*`이다.
  - `DropChanceZeroAndOne`: 확률 0으로 100번 굴리면 0개, 1로 100번 굴리면 100개다.
  - `RarityFollowsWeights`: 시드 1234, 가중치 70/25/5/0으로 4000번 굴리면 비율이 각각 ±3%p 안이고 영웅이 0개다.
  - `OnlyPoolDefinitions`: 풀 [Helm_Test, Legs_Test]로 200번 굴리면 모든 결과가 풀 안에 있고, 둘 다 한 번 이상 나온다.
  - `EmptyPoolDropsNothing`: 빈 풀에 확률 1이면 빈 값이고 경고가 1번 난다(`AddExpectedMessage`).
- [ ] Step 2: 컴파일 오류를 확인한다(RED).
- [ ] Step 3: 구현하고 테스트를 돌린다. Expected: `success=47 fail=0`.

### Task 3: 가방과 바닥 아이템

검증: 자동 테스트(임시 월드의 네이티브 주인공).

**Files:**
- Create: `Source/Warrior/Public/Components/Inventory/HeroInventoryComponent.h`, `Private/Components/Inventory/HeroInventoryComponent.cpp`
- Create: `Source/Warrior/Public/Items/PickUps/WarriorItemPickup.h`, `Private/Items/PickUps/WarriorItemPickup.cpp`
- Create: `Source/Warrior/Public/Items/WarriorItemDisplay.h`, `Private/Items/WarriorItemDisplay.cpp`
- Create: `Source/Warrior/Private/Tests/WarriorInventoryTests.cpp`
- Modify: `HeroEquipmentComponent.h/.cpp` (`Equip`, `InitializeLoadout`, `GetEquippedItems`)
- Modify: `WarriorHeroCharacter.h/.cpp` (컴포넌트 추가, 게터)

**Interfaces:**
- Produces:
  - `UHeroEquipmentComponent`
    - `Equip`이 저장하는 사본의 `InstanceId`가 비어 있으면 `FGuid::NewGuid()`로 채운다.
    - `TArray<FWarriorItemInstance> GetEquippedItems() const;`
    - `TArray<FWarriorItemInstance> InitializeLoadout(TConstArrayView<FWarriorItemInstance> Items);` (반환값 = 입히지 못한 아이템. 체력을 채우는 동작은 그대로)
  - `FLinearColor WarriorItemDisplay::GetRarityColor(EWarriorItemRarity Rarity);` (일반 (0.9,0.9,0.9), 고급 (0.2,0.8,0.2), 희귀 (0.2,0.4,1.0), 영웅 (0.6,0.2,0.9))
  - `UCLASS() class WARRIOR_API AWarriorItemPickup : public AWarriorPickUpBase`
    - 생성자: 자식 `UStaticMeshComponent`를 붙인다.
      - 메시 `/Engine/BasicShapes/Sphere.Sphere`, 크기 0.3, 충돌 없음
      - 재질 `/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial`
      - 수집 구 반경 100
      - EndOverlap을 묶는다.
    - `static AWarriorItemPickup* SpawnPickup(UWorld* World, const FWarriorItemInstance& Item, const FVector& Location);`
    - `void SetItem(const FWarriorItemInstance& InItem);` (동적 재질 `Color`를 등급 색으로 바꾼다)
    - `const FWarriorItemInstance& GetItem() const;`
    - 겹치면 주인공 인벤토리의 `RegisterNearbyPickup`, 떨어지면 `UnregisterNearbyPickup`을 부른다.
  - `DECLARE_MULTICAST_DELEGATE(FOnHeroInventoryChanged);`
  - `UCLASS() class WARRIOR_API UHeroInventoryComponent : public UPawnExtensionComponentBase`
    - `FOnHeroInventoryChanged OnInventoryChanged;` (아래 함수가 무언가를 바꾸면 한 번 알린다)
    - `void AddToBag(const FWarriorItemInstance& Item);` (GUID가 비어 있으면 채운다)
    - `bool EquipItem(const FWarriorItemInstance& Item);` (입히고, 같은 부위에 입던 장비는 가방으로 보낸다)
    - `bool EquipFromBag(const FGuid& ItemId);` (성공했을 때만 가방에서 뺀다)
    - `bool UnequipToBag(FGameplayTag SlotTag);`
    - `AWarriorItemPickup* DropFromBag(const FGuid& ItemId);` (주인공 앞 100, 발밑 높이에 떨어뜨린다)
    - `bool EquipFromPickup(AWarriorItemPickup* Pickup);` (성공하면 그 아이템을 없앤다)
    - `bool TakePickupToBag(AWarriorItemPickup* Pickup);`
    - `void RegisterNearbyPickup(AWarriorItemPickup* Pickup); void UnregisterNearbyPickup(AWarriorItemPickup* Pickup);`
    - `AWarriorItemPickup* FindNearestPickup() const;` (약한 포인터로 들고, 사라진 것은 건너뛴다)
    - `const TArray<FWarriorItemInstance>& GetBagItems() const;`
    - `TArray<FWarriorItemInstance> GetCarriedItems() const;` (입은 것 다음에 가방)
  - `UHeroInventoryComponent* AWarriorHeroCharacter::GetHeroInventoryComponent() const;`

- [ ] Step 1: 아래 9개를 쓴다. 모두 `DungeonCrawler.Inventory.*`이고 `FHeroTestRig`를 쓴다.
  - `EquipFillsMissingGuid`: GUID가 빈 투구를 `Equip`하면 입은 사본의 GUID가 유효하다.
  - `InitializeLoadoutReturnsRejected`: [마법사 로브, 투구]를 넘기면 [로브]를 돌려준다.
  - `EquipFromBagSwapsIntoBag`: 투구 A를 입고 가방에 투구 B가 있을 때 `EquipFromBag(B)` → B를 입고, 가방에는 A만 있다.
  - `RejectedEquipKeepsBag`: 가방의 마법사 로브에 `EquipFromBag`을 하면 false이고, 가방과 입은 장비가 그대로다.
  - `UnequipToBagMovesArmor`: 투구를 벗으면 가방에 가고 머리 칸이 빈다. 무기 칸을 벗으면 false이고 경고가 1번 난다.
  - `DropFromBagSpawnsPickup`: 같은 GUID를 든 바닥 아이템이 월드에 생기고, 가방이 빈다.
  - `PickupToBagAndEquip`:
    - `TakePickupToBag` 뒤 가방에 그 아이템이 있고, 바닥 아이템은 사라지는 중이다.
    - 두 번째 바닥 아이템에 `EquipFromPickup`을 하면 그것을 입고, 바닥 아이템이 사라진다.
  - `NearestPickupIgnoresDestroyed`: 거리 300과 100에 등록하면 100짜리를 돌려준다. 100짜리를 없애면 300짜리를 돌려준다.
  - `CarriedItemsIncludeEquippedAndBag`: 입은 2개와 가방 1개면 3개다.
- [ ] Step 2: RED를 확인한다.
- [ ] Step 3: 구현하고, 주인공 생성자에서 `HeroInventoryComponent`를 만든다. 테스트를 돌린다. Expected: `success=56 fail=0`.

### Task 4: 적 생성기와 출구

검증: 자동 테스트.

**Files:**
- Create: `Source/Warrior/Public/Dungeon/WarriorDungeonEnemySpawner.h`, `Private/Dungeon/WarriorDungeonEnemySpawner.cpp`
- Create: `Source/Warrior/Public/Dungeon/WarriorExtractionZone.h`, `Private/Dungeon/WarriorExtractionZone.cpp`
- Create: `Source/Warrior/Private/Tests/WarriorDungeonTests.cpp`

**Interfaces:**
- Produces:
  - `DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnDungeonEnemyKilled, AActor* /*Enemy*/, EWarriorDungeonZone /*Zone*/, const FVector& /*Location*/);`
  - `UCLASS() class WARRIOR_API AWarriorDungeonEnemySpawner : public AActor`
    - 속성(`UPROPERTY(EditInstanceOnly, Category = "Spawning")`):
      - `EWarriorDungeonZone Zone = EWarriorDungeonZone::Shallow;`
      - `TArray<FWarriorEnemyWaveSpawnerInfo> Enemies;`
      - `float SpawnRadius = 400.f;`
    - `FOnDungeonEnemyKilled OnEnemyKilled;`
    - `TArray<AWarriorEnemyCharacter*> SpawnEnemies();`
      - 항목마다 `FMath::RandRange(Min, Max)`마리를 만든다. 클래스는 `LoadSynchronous`로 불러온다.
      - 위치는 `K2_GetRandomLocationInNavigableRadius(액터 위치, SpawnRadius)`의 점이고, 실패하면 액터 위치다. 둘 다 Z +150.
      - 충돌 처리는 `AdjustIfPossibleButAlwaysSpawn`이다(서바이벌 모드와 같음).
      - 만든 적의 `OnDestroyed`를 묶는다.
    - 파괴 처리: `World->bIsTearingDown`이면 무시한다. 아니면 `OnEnemyKilled.Broadcast(적, Zone, 적 위치)`를 부른다.
  - `DECLARE_MULTICAST_DELEGATE(FOnExtractionCompleted);`
  - `UCLASS() class WARRIOR_API AWarriorExtractionZone : public AActor`
    - 루트는 `UBoxComponent`다. 크기 (150,150,100), 충돌 없음, 게임 중에도 보이게 한다. 틱은 켠다.
    - `UPROPERTY(EditAnywhere, Category = "Extraction") float HoldSeconds = 3.f;`
    - `FOnExtractionCompleted OnExtractionCompleted;`
    - `void SetZoneActive(bool bActive);` (진행을 0으로 만든다)
    - `void AdvanceHold(float DeltaSeconds);` (`Tick`이 부른다)
      - 비활성, 완료됨, 주인공 없음 중 하나면 진행하지 않는다. 주인공이 `Shared_Status_Dead`이거나 영역 밖이면 진행을 0으로 만든다.
      - 그 밖에는 진행한다. `HoldSeconds`에 닿으면 한 번만 알리고 완료 상태가 된다.
    - `float GetProgress() const;` (0~1)
    - `bool IsActorInside(const AActor* Actor) const;` (박스 회전을 따르는 점 포함 검사. 물리 겹침에 기대지 않는다)
    - 주인공은 처음 찾을 때 `TActorIterator<AWarriorHeroCharacter>`의 첫 번째를 캐시한다. 그때 `CurrentHealth` 변경 델리게이트를 묶고, 새 값이 옛 값보다 작으면 진행을 0으로 만든다. `EndPlay`에서 푼다.

- [ ] Step 1: 아래 테스트를 쓴다.
  - `DungeonCrawler.Spawner.*` (적 클래스 = 네이티브 `AWarriorEnemyCharacter`의 소프트 클래스, 최소 2, 최대 3):
    - `SpawnsWithinRange`: 5번 생성하면 매번 2~3마리다.
    - `KilledEnemyReportsZone`: 구역 Deep에서 하나를 `Destroy`하면 델리게이트가 1번 불리고, 구역은 Deep, 위치는 그 적의 위치다.
    - `TeardownDoesNotReport`: `World->bIsTearingDown = true`에서 `Destroy`하면 0번이다(테스트 끝에 되돌린다).
  - `DungeonCrawler.Extraction.*` (출구는 원점, 주인공도 원점, 체력 기본값 100):
    - `HoldCompletes`: 활성 상태에서 `AdvanceHold(1.01)`을 3번 하면 1번 알린다. 더 진행해도 다시 알리지 않는다.
    - `DamageResetsHold`: 2초 진행한 뒤 체력을 90으로 내리면 진행이 0이 된다. 1.5초를 더 해도 알리지 않는다.
    - `LeavingResetsHold`: 2초 진행한 뒤 주인공을 (500,0,0)으로 옮기고 진행하면 0이다.
    - `InactiveDoesNothing`: 비활성이면 5초를 진행해도 0이고 알리지 않는다.
- [ ] Step 2: RED를 확인한다.
- [ ] Step 3: 구현하고 테스트를 돌린다. Expected: `success=63 fail=0`, 테스트 중 ensure 0개(로그에서 `Ensure condition failed` 0줄).

### Task 5: 던전 게임 모드

검증: 자동 테스트(임시 월드, `UWarriorGameInstance`를 월드에 붙이고 창고는 테스트 슬롯에서 불러옴).

**Files:**
- Create: `Source/Warrior/Public/GameModes/WarriorDungeonGameMode.h`, `Private/GameModes/WarriorDungeonGameMode.cpp`
- Create: `Source/Warrior/Private/Tests/WarriorRunTests.cpp`

**Interfaces:**
- Consumes:
  - Task 1의 `UWarriorStash`, `GetStash()`
  - Task 2의 `WarriorLoot::RollDrop`, `FWarriorRarityWeights`, `EWarriorDungeonZone`
  - Task 3의 인벤토리, `InitializeLoadout`의 반환값, `AWarriorItemPickup::SpawnPickup`
  - Task 4의 두 액터와 델리게이트
- Produces:
  - `UENUM(BlueprintType) enum class EWarriorRunState : uint8 { Preparing, InProgress, Extracted, Died };`
  - `DECLARE_MULTICAST_DELEGATE_OneParam(FOnRunStateChanged, EWarriorRunState);`
  - `USTRUCT(BlueprintType) struct FWarriorDungeonLootSettings`
    - `TArray<FPrimaryAssetId> ItemPool` (`meta = (AllowedTypes = "WarriorItem")`)
    - `TMap<TSoftClassPtr<AWarriorEnemyCharacter>, float> DropChanceByEnemyClass`
    - `TMap<EWarriorDungeonZone, FWarriorRarityWeights> RarityWeightsByZone`
  - `UCLASS() class WARRIOR_API AWarriorDungeonGameMode : public AWarriorBaseGameMode`
    - `FOnRunStateChanged OnRunStateChanged;`
    - `EWarriorRunState GetRunState() const;` (처음은 Preparing)
    - `bool StartRun(TConstArrayView<FGuid> LoadoutItemIds);`
      - Preparing일 때만 동작한다.
      - `TakeItemsForRun`의 결과를 `InitializeLoadout`으로 입히고, 입히지 못한 것은 가방에 넣는다.
      - 모든 생성기를 묶고 `SpawnEnemies`를 부른다. 모든 출구를 묶고 `SetZoneActive(true)`로 켠다.
      - 주인공 ASC의 `Shared_Status_Dead` 태그 이벤트를 묶는다.
      - 드롭 난수는 `FRandomStream(FMath::Rand())`다.
      - InProgress로 바꾼다.
    - `void ExtractRun();`
      - InProgress일 때만 동작한다.
      - 들고 있는 것을 `CompleteRun(true, …)`에 넘긴다.
      - 결과 목록은 그 목록에서 기본 도끼를 뺀 것이다.
      - 출구를 끄고 Extracted로 바꾼다.
    - 사망: InProgress일 때 태그 수가 1 이상이 되면 처리한다.
      - 결과 목록은 들고 있던 것에서 기본 도끼를 뺀 것이다.
      - `CompleteRun(false, …)`를 부르고 출구를 끈 뒤 Died로 바꾼다.
    - 적 처치: InProgress일 때만 굴린다.
      - 확률은 `GetDropChance(적 클래스)`, 가중치는 `RarityWeightsByZone[구역]`이다.
      - 옵션 범위는 게임 인스턴스의 `GetAffixRanges()`이고, 없으면 빈 범위다.
      - 결과가 있으면 그 위치에 `SpawnPickup`을 부른다.
    - `const TArray<FWarriorItemInstance>& GetRunResultItems() const;`
    - `float GetDropChance(const UClass* EnemyClass) const;` (부모 클래스까지 거슬러 찾는다. 없으면 0)
    - `UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot") FWarriorDungeonLootSettings LootSettings;` (public)
    - `InitGame`: 서바이벌 모드처럼 `TryLoadSavedGameDifficulty`를 부른다.
    - 주인공은 `TActorIterator<AWarriorHeroCharacter>`의 첫 번째다.
  - 생성자 기본값 (설계 7절):
    - `ItemPool`: 아래 8개
      - `WarriorItem:DA_Item_Helm_Leather`, `DA_Item_Helm_Iron`
      - `DA_Item_Chest_Padded`, `DA_Item_Chest_Plate`
      - `DA_Item_Legs_Leather`, `DA_Item_Legs_Chain`
      - `DA_Item_Axe_Heavy`, `DA_Item_Axe_Swift`
    - `DropChanceByEnemyClass`:
      - `/Game/DungeonCrawler/Characters/Enemies/Gruntling/Guardian/BP_Gruntling_Guardian.BP_Gruntling_Guardian_C` 0.15
      - `/Game/DungeonCrawler/Characters/Enemies/Gruntling/Glaicer/BP_Gruntling_Glacer.BP_Gruntling_Glacer_C` 0.25
      - `/Game/DungeonCrawler/Characters/Enemies/FrostGiant/BP_FrostGiant.BP_FrostGiant_C` 1.0
    - `RarityWeightsByZone`: Shallow 70/25/5/0, Middle 50/35/13/2, Deep 30/40/24/6
    - 경로 세 개는 구현 전에 메인 작업 폴더 `Content`에 실제 파일이 있는지 확인한다.

- [ ] Step 1: 아래 6개를 쓴다. 모두 `DungeonCrawler.Run.*`이다.
  - `StartRunTakesLoadout`:
    - 창고에 투구가 있을 때 `StartRun([투구])` → 투구를 입고, 창고(다시 불러와도)에 투구가 없고, InProgress다.
    - 두 번째 `StartRun`은 false다.
  - `StartRunRejectedGoesToBag`: 창고의 마법사 로브로 출정하면 로브가 가방에 있다.
  - `ExtractStoresCarried`:
    - 출정 뒤 가방에 다리를 넣고 `ExtractRun`을 하면, 다시 불러온 창고에 투구와 다리가 있고 Extracted다.
    - 상태 알림은 [InProgress, Extracted] 순서다.
  - `DeathLosesCarried`:
    - 출정 뒤 주인공에 `Shared_Status_Dead`를 느슨한 태그로 붙이면 Died다. 다시 불러온 창고에 투구가 없고, 결과 목록에 투구가 있다.
    - 그 뒤의 `ExtractRun`은 아무것도 하지 않는다.
  - `ZoneCompletionExtracts`: 주인공 위치의 출구가 출정 뒤 `AdvanceHold(3.1)`로 Extracted를 만든다.
  - `EnemyKillDropsLoot`: 아래 설정에서 적을 `Destroy`하면 그 위치 근처에 `Helm_Test` 일반 등급 바닥 아이템이 1개 있다.
    - `LootSettings` = 풀 [Helm_Test], 네이티브 적 클래스 확률 1, Shallow 가중치 1/0/0/0
    - 생성기 하나(적 1마리)
- [ ] Step 2: RED를 확인한다.
- [ ] Step 3: 구현하고 테스트를 돌린다. Expected: `success=69 fail=0`, ensure 0개.

### Task 6: 화면, 입력, 디버그 명령

검증: 자동 테스트(텍스트와 선택 목록), 에디터·게임 타깃 컴파일. 화면 자체는 Task 11 PIE에서 확인한다.

**Files:**
- Create: `Source/Warrior/Public/Widgets/WarriorLambdaButton.h/.cpp`
- Create: `Source/Warrior/Public/Widgets/WarriorUIHelpers.h/.cpp`
- Create: `Source/Warrior/Public/Widgets/WarriorStashSelection.h/.cpp`
- Create: `Source/Warrior/Public/Widgets/WarriorItemCardWidget.h/.cpp`
- Create: `Source/Warrior/Public/Widgets/WarriorBagWidget.h/.cpp`
- Create: `Source/Warrior/Public/Widgets/WarriorStashWidget.h/.cpp`
- Create: `Source/Warrior/Public/Widgets/WarriorRunHUDWidget.h/.cpp`
- Create: `Source/Warrior/Public/Widgets/WarriorRunResultWidget.h/.cpp`
- Create: `Source/Warrior/Private/Tests/WarriorUITests.cpp`
- Modify: `WarriorItemDisplay.h/.cpp` (텍스트 함수 추가)
- Modify: `WarriorHeroController.h/.cpp`, `WarriorHeroCharacter.h/.cpp`
- Modify: `WarriorGameplayTags.h/.cpp`: `InputTag_Inventory`("InputTag.Inventory"), `GameData_Level_DungeonMap`("GameData.Level.DungeonMap")
- Modify: `Warrior.Build.cs`: Private 의존성에 `UMG`, `Slate`, `SlateCore`

**Interfaces:**
- Produces:
  - `UCLASS() class UWarriorLambdaButton : public UButton`
    - `TFunction<void()> OnClickedNative;`
    - 생성자에서 자기 `OnClicked`를 `UFUNCTION() HandleClicked`에 묶는다.
  - `WarriorItemDisplay`
    - `FText GetRarityName(EWarriorItemRarity);` (일반, 고급, 희귀, 영웅)
    - `FText GetStatLabel(FGameplayTag StatTag);` (최대 체력, 공격력, 방어력, 이동 속도, 공격 속도)
    - `FText GetItemName(const FWarriorItemInstance&);` (정의의 `DisplayName`. 없으면 ID 이름)
    - `FText DescribeStats(const FWarriorItemInstance&);`
      - 무기면 "기본 데미지 N"을 먼저 쓴다.
      - 기본 스탯과 옵션을 스탯별로 합쳐 한 줄에 하나씩 쓴다.
      - 속도는 %로 쓴다. 예: "최대 체력 +15", "이동 속도 -5%"
  - `WarriorStashSelection::BuildSlotOptions(TConstArrayView<FWarriorItemInstance> StashItems, FGameplayTag SlotTag) -> TArray<TOptional<FWarriorItemInstance>>`
    - 첫 칸은 빈 값이다. 방어구에서는 "없음", 무기에서는 "기본 도끼"를 뜻한다.
    - 그다음에 그 부위의 창고 아이템을 창고 순서대로 둔다.
    - 정의를 찾지 못한 아이템은 건너뛰고 경고를 남긴다.
  - 위젯 다섯 개는 모두 `UUserWidget`을 상속한다.
    - `NativeOnInitialized`에서 `WidgetTree->ConstructWidget`으로 트리를 만들고 `WidgetTree->RootWidget`을 정한다.
    - 버튼은 `UWarriorLambdaButton`이다. 화면 내용은 설계 8~9절을 따른다.
    - `UWarriorItemCardWidget::Setup(AWarriorItemPickup* Pickup)`: 이름(등급 색), 스탯, 같은 부위 입은 장비의 스탯, [입기][가방에 넣기][닫기], 실패 메시지 줄
      - 아이템은 약한 포인터로 든다. 버튼을 눌렀을 때 이미 사라졌으면 아무것도 하지 않고 카드를 닫는다.
    - `UWarriorBagWidget`
      - 입은 장비 네 칸에는 방어구만 [벗기]가 있다. 가방 목록의 각 줄에는 [입기][버리기]가 있다.
      - `OnInventoryChanged`가 오면 다시 그린다.
    - `UWarriorStashWidget`
      - 네 줄은 머리, 몸통, 다리, 무기 순서다. 각 줄은 [◀][이름과 스탯][▶][팔기 (N골드)] 모양이다.
      - 위에 골드를, 아래에 [출정]을 둔다.
      - 출정하면 빈 값이 아닌 선택의 GUID로 `StartRun`을 부른다.
    - `UWarriorRunHUDWidget`: "가방 N", 출구 진행 막대(가장 높은 출구의 진행이 0보다 클 때만 보임). `NativeTick`에서 갱신한다.
    - `UWarriorRunResultWidget::Setup(bool bExtracted, TConstArrayView<FWarriorItemInstance> Items)`
      - 제목은 "탈출 성공" 또는 "사망"이다. 그 아래 "가져온 것" 또는 "잃은 것" 목록을 둔다.
      - [메인 메뉴로]는 `GameData.Level.MainMenuMap` 레벨을 연다.
    - 카드와 가방은 포커스를 받는다. `NativeOnKeyDown`에서 Tab과 Escape를 받으면 닫는다.
  - `AWarriorHeroController`
    - `void OpenItemCard(AWarriorItemPickup* Pickup); void ToggleBag(); void CloseGameplayScreen();`
      - 카드나 가방은 하나만 연다.
      - 열면 `SetInputMode_UIOnlyEx`로 바꾸고 커서를 보인다. 닫으면 GameOnly로 돌리고 커서를 숨긴다.
      - 던전 게임 모드에서 InProgress가 아니면 열지 않는다.
    - `BeginPlay`
      - 던전 게임 모드의 `OnRunStateChanged`를 묶고, 바로 지금 상태를 한 번 적용한다.
      - Preparing이면 창고 화면, InProgress면 HUD를 띄운다.
      - Extracted면 결과 화면을 바로, Died면 `DeathResultDelay`(3초) 뒤에 띄운다.
      - 결과 화면을 띄울 때 열린 화면을 닫고, 게임을 멈추고, UI 입력으로 바꾼다.
    - `UPROPERTY(EditDefaultsOnly, Category = "UI") float DeathResultDelay = 3.f;`
    - 디버그 명령(`UFUNCTION(Exec)`):
      - `DebugStartRun()`: 빈 장비 목록으로 `StartRun`, 창고 화면을 닫는다.
      - `DebugSpawnLoot(int32 RarityIndex)`: 게임 모드 풀에서 그 등급을 확률 1로 굴려 주인공 앞 150에 떨어뜨린다.
      - `DebugExtract()`: `ExtractRun`을 부른다.
  - `AWarriorHeroCharacter`
    - `Input_PickUpPotionStarted`: 지금처럼 이벤트를 보낸 뒤, `FindNearestPickup()`이 있으면 `OpenItemCard`를 부른다.
    - `InputTag_Inventory` Started에 `Input_ToggleInventory`를 묶고, 그 함수가 `ToggleBag()`을 부른다. 태그가 입력 설정에 없으면 바인딩은 조용히 건너뛰므로 에셋보다 먼저 넣어도 된다.

- [ ] Step 1: 아래 2개를 쓴다. 모두 `DungeonCrawler.UI.*`이다.
  - `DescribeStatsText`: 투구 테스트 아이템(기본 스탯)에 옵션 [AttackPower 3, MovementSpeed 0.04]를 붙이면 "공격력 +3"과 "이동 속도 +4%" 줄이 있고, 기본 스탯과 같은 스탯은 합산된다.
  - `StashSlotOptions`: 창고 [투구, 다리, 무거운 테스트 무기]로 만든다.
    - 머리 옵션은 [없음, 투구]다.
    - 무기 옵션은 [기본, 무거운 무기]다.
    - 정의 없는 아이템은 빠지고 경고가 1번 난다.
- [ ] Step 2: RED를 확인한다.
- [ ] Step 3: 구현하고 테스트를 돌린다. 게임 타깃도 빌드한다. Expected: `success=71 fail=0`, 두 타깃 빌드 성공.

### Task 7: 아이템 정의와 설정

검증: 자동 테스트(정의 로드, 쿡 규칙).

**Files:**
- Assets: `Content/DungeonCrawler/Items/Definitions/` 아래 새 정의 7개. 아래 표대로 만들고, 모두 `AllowedClasses = Class.Warrior`, 메시와 아이콘은 비운다.

| 에셋 | 부위 | 이름 | 기본 스탯 |
|---|---|---|---|
| `DA_Item_Helm_Leather` | Head | 가죽 두건 | 최대 체력 15, 방어력 3 |
| `DA_Item_Helm_Iron` | Head | 철 투구 | 최대 체력 25, 방어력 7, 이동 속도 -0.03 |
| `DA_Item_Chest_Padded` | Chest | 누비 갑옷 | 최대 체력 30, 방어력 5 |
| `DA_Item_Chest_Plate` | Chest | 판금 흉갑 | 최대 체력 45, 방어력 12, 이동 속도 -0.05 |
| `DA_Item_Legs_Leather` | Legs | 가죽 바지 | 방어력 3, 이동 속도 0.05 |
| `DA_Item_Legs_Chain` | Legs | 사슬 각반 | 최대 체력 15, 방어력 8, 이동 속도 -0.02 |
| `DA_Item_Axe_Swift` | Weapon | 날랜 도끼 | 기본 데미지 28, 공격 속도 0.10, `WeaponClass` = `DA_Item_Axe_Heavy`와 같음 |

- Modify: `Config/DefaultGame.ini`: `[/Script/Engine.AssetManagerSettings]`에 테스트 아이템 5개의 NeverCook 규칙을 더한다. 형식은 `+PrimaryAssetRules=(PrimaryAssetId="WarriorItem:<이름>",Rules=(CookRule=NeverCook))`이고, 대상은 다음 다섯이다.
  - `DA_Item_Helm_Test`, `DA_Item_Legs_Test`, `DA_Item_Robe_MageOnly`
  - `DA_Item_Weapon_Test`, `DA_Item_Weapon_Test_Heavy`
- Modify: `Config/DefaultEngine.ini`: `GameDefaultMap=/Game/DungeonCrawler/Maps/MainMenuMap.MainMenuMap`
- Create: `Source/Warrior/Private/Tests/WarriorDataTests.cpp`

- [ ] Step 1: 아래 2개를 쓴다. 모두 `DungeonCrawler.Data.*`이다.
  - `LootPoolDefinitionsLoad`: 던전 게임 모드 CDO의 `ItemPool` 8개가 모두 불러와진다. 각각 부위 태그가 있고 전사가 입을 수 있다.
  - `TestItemsNeverCook`: 테스트 아이템 5개의 `UAssetManager::Get().GetPrimaryAssetRules(Id).CookRule`이 `NeverCook`이고, 풀 8개는 `AlwaysCook`이다.
- [ ] Step 2: RED를 확인한다(정의 없음, 규칙 없음).
- [ ] Step 3: 정의 7개를 헤드리스로 만든다.
  - 커밋하지 않을 임시 에디터 테스트에서 `UPackage::SavePackage`로 저장한다. 장비 브랜치 Task 5와 같은 방법이다.
  - 다 만들면 그 임시 파일은 지운다.
- [ ] Step 4: ini를 고치고 테스트를 돌린다. Expected: `success=73 fail=0`.

### Task 8: 에디터 준비 (unreal-mcp)

검증: MCP 읽기 호출의 응답.

- [ ] Step 1: 에디터가 쓸 서드파티 폴더를 메인 작업 폴더에서 워크트리로 `robocopy /E`로 복사한다. 원본은 건드리지 않는다.
  - 대상: `Content/Assets`, `Content/Medieval_Sewer_Dungeon`, `Content/ThirdPerson`, `Content/Lighting`, `Content/__ExternalActors__/ThirdPerson`, `Content/__ExternalObjects__/ThirdPerson`
  - Expected: `git status --short`에 새 파일이 나오지 않는다(모두 gitignore 대상).
- [ ] Step 2: 에디터를 백그라운드로 띄운다.
  - 명령: `UnrealEditor.exe "<P>/Warrior.uproject" -EnablePlugins=ModelContextProtocol,AllToolsets,PythonScriptPlugin -ModelContextProtocolStartServer -ModelContextProtocolPort=8100`
  - Expected: 에디터 로그에 `Starting MCP server on port 8100`이 있다.
- [ ] Step 3: 작업 폴더(`$CLAUDE_JOB_DIR/tmp`)에 MCP HTTP 호출 스크립트를 둔다.
  - `initialize`로 시작해 `Mcp-Session-Id`를 받는다. 그다음 `notifications/initialized`, `tools/call`(`list_toolsets`, `describe_toolset`, `call_tool`) 순서로 부른다.
  - 응답 `_meta`의 `projectDirectory`가 워크트리인지 확인한다. Expected: 워크트리 경로, `list_toolsets`에 Blueprint, Editor, Input, NavMesh 툴셋이 있다.
- [ ] Step 4: `AgentSkillToolset.ListSkills`를 확인하고, 이 작업과 관련 있는 스킬이 있으면 읽는다.

### Task 9: 입력, 메뉴, 게임 모드 에셋 (MCP)

검증: 블루프린트 컴파일 결과, 에셋 속성 읽기.

- [ ] Step 1: 입력 에셋을 만든다.
  - `Content/DungeonCrawler/Characters/Hero/Input/Actions/IA_Inventory`를 만든다. 값 타입은 Digital(bool)이다.
  - `IMC_Default`에 Tab 매핑을 더한다.
  - 입력 설정 데이터 에셋(`DA_InputConfig`, 주인공이 쓰는 것)의 `NativeInputActions`에 {`InputTag.Inventory`, `IA_Inventory`}를 더한다.
- [ ] Step 2: `BP_WarriorGameInstance.GameLevelSets`에 {`GameData.Level.DungeonMap`, `/Game/DungeonCrawler/Maps/DungeonMap`}을 더한다. 맵이 아직 없으면 Task 10 Step 1 뒤에 한다.
- [ ] Step 3: `WBP_MainMenu` 시작 버튼의 `GetGameLevelByTag` 태그 핀을 `GameData.Level.SurvivalGameModeMap`에서 `GameData.Level.DungeonMap`으로 바꾸고 컴파일한다. Expected: 컴파일 오류 0.
- [ ] Step 4: `Content/DungeonCrawler/Core/BP_DungeonGameMode`를 만든다. 부모는 `AWarriorDungeonGameMode`이고, `DefaultPawnClass`, `PlayerControllerClass`, `HUDClass`는 `BP_SurvivalGameMode`와 같은 값이다. 컴파일한다. Expected: 오류 0, 속성을 다시 읽으면 같은 값이다.
- [ ] Step 5: 바꾼 에셋을 모두 저장한다.

### Task 10: 던전 맵 (MCP)

검증: 위에서 내려다본 스크린샷, 내비 경로 질의, 액터 목록.

- [ ] Step 1: `Content/DungeonCrawler/Maps/DungeonMap`을 새로 만든다. 월드 설정의 게임 모드 오버라이드는 `BP_DungeonGameMode`이다.
- [ ] Step 2: 하수도 팩의 터널과 갈림길 블루프린트(`Content/Assets/Medieval_Sewer_Dungeon/Blueprints/Empty_Tunnel`) 후보를 고른다.
  - 후보마다 경계 상자를 읽어 크기와 연결 방향을 적는다.
  - 조각이 맞지 않으면 같은 팩의 바닥, 벽, 천장 메시로 방을 쌓는다(설계 5절).
- [ ] Step 3: 설계 5절의 배치로 방 7개와 통로를 놓는다. 기준 좌표(cm)는 다음과 같고, 조각 크기에 맞춰 늘리거나 줄인다.

| 방 | 좌표 |
|---|---|
| 입구 | (0,0) |
| 홀 | (2500,0) |
| 갈림길 1 | (4200,0) |
| 옆방 1 | (4200,2500) |
| 수로 방 | (6500,0) |
| 갈림길 2 | (8200,0) |
| 옆방 2 | (8200,-2500) |
| 거인 방 | (10500,0) |
| 가장 깊은 방 | (13000,0) |

- [ ] Step 4: 다음을 놓는다.
  - 입구에 PlayerStart
  - 방마다 조명 2~3개, 어둡게(설계: 다크 판타지)
  - 전체를 덮는 NavMeshBoundsVolume
  - 방 6개에 `AWarriorDungeonEnemySpawner`(설계 5절 표의 구역과 적, 반경은 방 크기의 1/3)
  - 입구와 가장 깊은 방에 `AWarriorExtractionZone`
- [ ] Step 5: 내비를 빌드하고 저장한다.
  - Expected: PlayerStart에서 가장 깊은 방 출구와 옆방 두 곳까지 내비 경로가 있다(질의 결과 "부분 경로 아님").
  - Expected: 위에서 본 스크린샷에서 방 7개가 이어져 있다.
- [ ] Step 6: Task 9 Step 2를 아직 하지 않았으면 여기서 하고 저장한다.

### Task 11: PIE 확인과 게임 빌드

검증: PIE 스크린샷과 로그(Claude가 MCP로), 게임 타깃 빌드, 사용자 PIE와 패키지 확인 목록.

- [ ] Step 1: `DungeonMap`에서 PIE를 시작한다. Expected: 창고 화면이 보인다(스크린샷).
- [ ] Step 2: `DebugStartRun`을 실행한다. Expected: 창고 화면이 닫히고, HUD에 "가방 0"이 보이며, 적이 설계 표의 범위로 생긴다(액터 수 질의).
- [ ] Step 3: 아래를 차례로 실행한다.
  - `DebugSpawnLoot 3`을 실행한다. Expected: 보라색 구가 생긴다.
  - 줍기 키로 카드를 열고 가방에 넣는다.
  - Tab으로 가방을 열고 닫는다. Expected: 닫은 뒤 이동 입력이 된다(위치 변화).
  - `DebugExtract`를 실행한다. Expected: "탈출 성공" 결과 화면에 그 아이템이 보인다.
- [ ] Step 4: PIE를 끝내고 에디터를 닫는다. 테스트 전체를 다시 돌리고 게임 타깃을 빌드한다. Expected: `success=73 fail=0`, 빌드 성공.
- [ ] Step 5: 사용자 확인 목록을 Inbox로 보낸다.
  - 한 판을 두 번 해 본다(탈출 한 번, 사망 한 번).
  - 메인 메뉴 시작 버튼이 던전 맵을 여는지 본다.
  - 창고에서 팔기와 골드를 확인한다.
  - 가방에서 입기와 버리기를 확인한다.
  - 출구 버티기 중에 맞으면 끊기는지 본다.
  - 패키지 빌드에서 메인 메뉴로 시작하는지, 드롭 아이템과 적이 나오는지 본다.
