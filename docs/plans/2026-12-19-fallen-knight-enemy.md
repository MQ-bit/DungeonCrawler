# 타락한 기사 적 Implementation Plan

**Goal:** 이미 가진 Dark Knight 에셋으로 정예 적 "타락한 기사"를 만들어 중간·깊은 구역에 배치한다.

**Architecture:**
- 수호자(Guardian)의 AI, 행동 트리, 능력 기반을 그대로 쓴다.
- 몽타주와 이동 애니메이션만 Dark Knight 것으로 바꾼 자식 에셋을 만든다.
- 공격 판정은 메시에 붙은 검 대신 오른손 충돌 상자로 낸다.
- 주인공과 헷갈리지 않게 붉고 검은 재질을 입힌다.

**Engine / stack:** UE 5.9, GAS, 기존 적 블루프린트 계층(`BP_EnemyCharacter_Base`, `ABP_Enemy_Base` 템플릿), Fab Dark Knight(`Content/Dark_Knight`, git 제외)

**Spec:** 설계 12절 "적은 같은 골격 계열(Manny/마네킹)을 먼저 고른다"와 한 판 루프 설계의 깊이별 적 규칙.

## Global Constraints

- Dark Knight에 묶인 파생 에셋(골격, 애니메이션, 재질 값을 담은 것)은 `Content/DungeonCrawler/Characters/Enemies/FallenKnight/Derived/`에 두고 git에서 뺀다. 참조만 갖는 능력, 데이터, 블루프린트는 `Content/DungeonCrawler/Characters/Enemies/FallenKnight/`에 두고 커밋한다.
- 서드파티 폴더 안의 파일은 고치지 않는다.
- 공개 레포라 Co-Authored-By를 넣지 않는다.

## Review Focus

1. 공격이 주인공에게 맞지 않는다(오른손 상자 위치나 노티파이 창) → Task 3 PIE(주인공 체력 감소)
2. 몽타주 슬롯이 없거나 골격이 달라 공격, 피격, 사망 모션이 재생되지 않는다 → Task 3 PIE
3. 주인공과 적이 같은 모습이라 구분되지 않는다 → Task 3 캡처
4. 사망 뒤 액터가 남거나 드롭이 안 나온다 → Task 3 PIE

### Task 1: 파생 에셋 (git 제외 폴더)

**Assets (생성, `/Game/DungeonCrawler/Characters/Enemies/FallenKnight/Derived/`)**
- 블렌드 스페이스
  - `BS_Knight_Default`(1D, GroundSpeed 0–300): Idle_Alert 0, Walk_Alert_Fwd 150, Run_Alert_Fwd 300
  - `BS_Knight_Strafing`(2D, LocomotionDirection −180–180 × GroundSpeed 0–200): 속도 200에서 Walk_Alert Fwd 0, Right 90, Left −90, Bwd ±180. 속도 0에서는 모든 방향이 Idle_Alert다.
- 애니메이션 블루프린트 `ABP_Knight`
  - `ABP_Enemy_Base`의 자식이고, 대상 골격은 `SK_DKM_Full`이다.
  - `DefaultBlendSpace`와 `StrafingBlendSpace`에 위 두 블렌드 스페이스를 넣는다.
- 몽타주(슬롯 DefaultSlot)
  - `AM_Knight_Attack_1/2/3`: `Anim_DKM_Attack_01/02/03`
    - `ANS_ToggleWeaponCollision`(`toggle_damage_type` = RightHand)를 길이의 35~65% 구간에 둔다.
  - `AM_Knight_HitReact`: `Anim_DKM_Hit_Fwd`
  - `AM_Knight_Death`: `Anim_DKM_Death`
- 재질 인스턴스 `MI_DK_Fallen_*`(갑옷 5종과 검): 부모 `M_DKM_*`
  - "Base Color" (0.18, 0.02, 0.02)
  - "Roughness" 0.5, "Metallic" 0.6
- `.gitignore`에 `Content/DungeonCrawler/Characters/Enemies/FallenKnight/Derived/`를 추가한다.

### Task 2: 능력, 시작 데이터, 적 블루프린트, 배치 (커밋)

**Assets (생성, `/Game/DungeonCrawler/Characters/Enemies/FallenKnight/`)**
- 능력
  - `GA_Knight_Melee_1/2/3`: 부모 `GE_Guardian_Melee_1`. `montage_to_play`만 바꾼다.
  - `GA_Knight_HitReact`: 부모 `GA_Guardian_HitReact`. `montages_to_play` = [`AM_Knight_HitReact`]
  - `GA_Knight_Death`: 부모 `GA_Guardian_Death`. `montages_to_play` = [`AM_Knight_Death`]
- `DA_Knight`(DataAsset_EnemyStartUpData)
  - 시작 때 켜는 능력: HitReact, Death, `GA_Guardian_SpawnPotion`. 무기 꺼내기는 없다(검이 메시에 있다).
  - 전투 능력: Melee 1–3
  - 시작 효과: `GE_Enemy_Static`, `GE_Guardian_StartUp`
- `BP_FallenKnight`: 부모 `BP_EnemyCharacter_Base`
  - 메시 `SKM_DKM_Full_With_Sword`(재질 `MI_DK_Fallen_*`), 메시 위치 (0, 0, −92), 회전 yaw −90
  - 애니메이션 `ABP_Knight_C`
  - 캡슐 반지름 38, 반높이 92
  - 이동 속도 300
  - AI 컨트롤러 `AIC_Guardian`, 시작 데이터 `DA_Knight`
  - `RightHandCollisionBoxAttachBoneName` = hand_r, 상자 크기 60×60×60
- 배치와 드롭
  - `BP_DungeonGameMode` 드롭 확률: 기사 0.6
  - DungeonMap 생성기
    - 수로 방, 옆방 2: 기사 0~1
    - 거인 방: 기사 0~1
    - 가장 깊은 방: 기사 1~1

### Task 3: PIE 확인

- 출정한 뒤 수로 방과 깊은 방으로 이동한다. 기사가 붉고 검은 모습으로 서 있고, 주인공(낡은 재질)과 구분된다.
- 기사가 다가와 공격하면 주인공 체력이 준다.
- 기사를 때리면 피격 모션이 나오고, 체력이 0이 되면 사망 모션 뒤 사라진다.
- 확률에 따라 드롭이 나온다(디버그로 여러 번 확인).
- 에디터·게임 빌드와 전체 테스트를 돌린다.

## 남기는 것

- 기사 전용 능력치(지금은 수호자와 같다)
- 걷기 중 견제 이동의 발 미끄러짐 다듬기
- 검 궤적과 피격 위치를 손 상자 대신 검 메시에 맞추기
