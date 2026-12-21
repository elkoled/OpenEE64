// C:\EEX\Empire Earth\Units\EEUnitClass.cpp (__FILE__ 0x2358b1's string). The unit class base: its `$E` globals, the
// ctor 0x22f317 (copies a dbunits record), dtor 0x2305ee and members, the class factory 0x2358b1 (one inline ctor per
// EEUC* subclass), the EEUC* inline dtors and slots emitted with their vtables (0x2362e3..0x23649e), more EEUnitClass
// members and the EEFOFindNewTarget* functors to 0x23a5bf (EEUnitClassImprovement.cpp follows).
// Range 0x22f272..0x23a5bf. Unit flags: the exe's module set.
#include <windows.h>
#include <stdio.h>
#include "ee/EEModManager.h"
#include "ee/EEModSaveLayout.h"   // DEVIATION (AoC as a mod): EEModOwnEpochCount
#include "ee/EEUCUpgradeTable.h"
#include "lle/LowLevelEngine.h"
#include "EEDataText.h"   // EEDbFindFile: the db tables' text forms
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/USingleton.h"
#include "lle/SESoundManager.h"
#include "lle/FSFileSpec.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/UResourceFile.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "lle/FSPersistent.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEAEManager.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEMiniMap.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEWheel.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicObject.h"
#include "ee/EESoundObject.h"
#include "ee/EEButtonObject.h"
#include "ee/EEEffectManager.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGLocation.h"
#include "ee/EEAIContinentManager.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEGameSound.h"
#include "ee/EEPhysics.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEAnimal.h"
#include "ee/EmpireEarth.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitClassRecord.h"
#include "ee/EEDbObject.h"
#include "ee/EEDatabase.h"
#include "ee/EEUCAirAnimal.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCAmbient.h"
#include "ee/EEUCBasicCitizen.h"
#include "ee/EEUCBasicPriest.h"
#include "ee/EEUCBomb.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCFortress.h"
#include "ee/EEUCGate.h"
#include "ee/EEUCHelicopter.h"
#include "ee/EEUCHelicopterPriest.h"
#include "ee/EEUCHelicopterTransport.h"
#include "ee/EEUCLand.h"
#include "ee/EEUCLandCitizen.h"
#include "ee/EEUCLandMilitaryHero.h"
#include "ee/EEUCLandPriest.h"
#include "ee/EEUCLandTransport.h"
#include "ee/EEUCMiningBuilding.h"
#include "ee/EEUCMissile.h"
#include "ee/EEUCNaval.h"
#include "ee/EEUCNavalBuilding.h"
#include "ee/EEUCNavalCitizen.h"
#include "ee/EEUCNavalPriest.h"
#include "ee/EEUCNavalTransport.h"
#include "ee/EEUCProjectile.h"
#include "ee/EEUCResource.h"
#include "ee/EEUCSeaAnimal.h"
#include "ee/EEUCSubmergedNaval.h"
#include "ee/EEUCTorpedo.h"
#include "ee/EEUCTransport.h"
#include "ee/EEFOFindNewTargetInMeleeRange.h"
#include "ee/EEMathInline.h"
#include <algorithm>
#include "lle/GESurface.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GERasterizer.h"
#include "lle/TSCriticalSection.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE

void EEComputeSoundParameters(float inVolume, const GE3DPoint& inLocation, float& outVolume, float& outPan,
                              float& outPitch, float inFactor);

static const float kHeadingUnset = -10000.0f;    // 0x447ac0
static const float kSoundDistanceFactor = 4.0f;  // 0x447ac4 (Virtual2C)
static const float kMaxLineOfSight = 32.0f;      // 0x447ac8 (the ctor: the largest line of sight)
static const float kBuildingZOffset = 0.01f;     // 0x447acc
static const float kCloakFadeTime = 750.0f;      // 0x447ad0
static const float kCloakFadeMaxOpacity = 1.0f;  // 0x447ad4
static const float kCloakFadeMinOpacity = 0.6f;  // 0x447ad8
static const float k447ADC = 0.40824828f;        // 0x447adc (1 / sqrt(6))
static const float kFacingTolerance = 0.043633234f;  // 0x447ae0
extern EEToHitTable gToHitTable;           // 0x5318e8 (Empire Earth.cpp; as EECPAttackSubGroupUnit.cpp declares it)
static const float k447AE4 = 0.1f;               // 0x447ae4
static const float kFleeDistanceScale = 1.5f;    // 0x447ae8
static const float kCallForHelpRadius = 5.0f;    // 0x447aec
static const float k447AF0 = 0.01f;              // 0x447af0
static const float kLargeUnitScale = 1.5f;       // 0x447af4
static const float kMinConstructionScale = 0.1f;  // 0x447af8
static const float k447AFC = 10.0f;              // 0x447afc
static const float kMinWaypointDistanceSquared = 36.0f;  // 0x447b00
static const float kMinDamageRoll = 0.05f;       // 0x447b04
static const float kMaxDamageRoll = 0.2f;        // 0x447b08
// the wall pieces' yaws (0x446dc0, one object shared with EEGhostUnit.cpp and EEUCBuilding.cpp; ReplantFarm)
static const float kWallRotations[4] = {0.0f, 3.1415927f, -1.5707964f, 1.5707964f};

// SYNTHETIC: EXE 0x62f272
// SYNTHETIC: EXE 0x62f277
float sCloakFadeRate = 1.0f / kCloakFadeTime;  // 0x5636a8: the cloak fade per millisecond (provisional name)

// SYNTHETIC: EXE 0x62f286
// SYNTHETIC: EXE 0x62f28b
float gF5636A4 = kCloakFadeMaxOpacity - kCloakFadeMinOpacity;  // 0x5636a4: the cloak fade's opacity range (provisional name)

// SYNTHETIC: EXE 0x62f29e
// SYNTHETIC: EXE 0x62f2a3
static float gF5636A0 = k447ADC * 0.5f;          // 0x5636a0 (provisional name)

// SYNTHETIC: EXE 0x62f2b6
// SYNTHETIC: EXE 0x62f2bb
static float gF56369C = k447ADC * 4.0f;          // 0x56369c (provisional name)

// 0x5636ac..0x564448 (871; loops end at 0x964448, sUnitTypes follows): every unit class by index (provisional name);
// constant-index reads like [827] (0x241419) are elements (ee/EEUnit.h)
// DEVIATION (AoC as a mod): the original's table is the store the table starts in (EEGrowUnitClassTable)
static EEUnitClass* gUnitClassStore[EE_AOC_VALUE(768, 871)];
EEUnitClass** gUnitClassTable = gUnitClassStore;
unsigned long gUnitClassTableSize = sizeof(gUnitClassStore) / sizeof(gUnitClassStore[0]);
// .data 0x4cc9fc/0x4cca00 (= 0.7, 1.5; this unit's data follows: ee/EERenderLists.h, EERenderObject.cpp reads them)
float gSpaceTurretHeight = 0.7f;
float gSpaceStationHeight = 1.5f;

// 0x564448: the unit types registered in gUnitClassTable (Register 0x236a9c push_backs; the vector right after the
// table, guarded dtor bit 1 of 0x563698: a class static).
std::vector<unsigned long> EEUnitClass::sUnitTypes;
// SYNTHETIC: EXE 0x62f2ce   (wrapper)
// SYNTHETIC: EXE 0x62f2d8   (ctor)
// SYNTHETIC: EXE 0x62f2f0   (registrar)
// SYNTHETIC: EXE 0x62f2fc   (dtor)

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x61c35b
// Creates a unit class from its dbunits record: stats, sounds and effects (referenced), terrain table, movement
// domains and kind flags (terrain slot 5 copies slot 0's record byte; the animal id is looked up twice)
// DEVIATION (AoC as a mod): opened for override: an expansion reads a unit record by its own layout and rules (Art of
// Conquest: its record's fields, its categories' domains and kinds, its towers)
EE_OVERRIDABLE(simulation)
EEUnitClass::EEUnitClass(long inIsComplex, EEUnitClassRecord* inRecord, EEPhysicsModel* inPhysicsModel)
{
    this->mPhysicsModel = inPhysicsModel;
    // DEVIATION (AoC as a mod): the record's first mNumAttributes ids, as Art of Conquest's ctor keeps them (Empire
    // Earth: a memcpy of all 200 and the count kept beside them)
    // port: the record's ids are 32 bits each and a long is 64 on Linux and macOS: each id is read as 32 bits
    // port: guard: a mod's row may count below 0 or past the record's 200 ids; the count is held to 0 to 200
    long theNumTechs = inRecord->mNumAttributes < 0 ? 0 : inRecord->mNumAttributes > 200 ? 200 : inRecord->mNumAttributes;
    this->mResearchTechnologies.resize(theNumTechs);
    for (unsigned long theTech = 0; theTech < (unsigned long)theNumTechs; theTech++)
        this->mResearchTechnologies[theTech] = (int32_t)inRecord->mAttributes[theTech];
    for (unsigned long theIndex = 0; theIndex < 7; theIndex++)
        this->mGatherTimes[theIndex] = 0;
    this->mIsMediaLoaded = false;
    this->mIsCyber = false;
    this->mIsHorse = false;
    this->mNumUnits = 0;
    this->mLastUnitGoneTime = 0;
    this->mIsComplex = inIsComplex;
    this->mCategory = inRecord->mCategory;
    this->mUnitType = inRecord->mUnitType;
    this->mResourceType = inRecord->mResourceType;
    this->mFamily = inRecord->mFamily;
    this->mL208 = inRecord->mUnusedUnitGroup;
    this->mL294 = inRecord->mUnusedSelectionValue;
    this->mTechnology = inRecord->mTechnology;
    this->mButton = EEButtonObject::Get(inRecord->mButton);
    this->mModel = (EEModel*)EEMedia::Get(inRecord->mGraphic);
    this->mCreationSound = EESoundObject::Get(inRecord->mCreationSound);
    this->mAcknowledgeSounds[0] = EESoundObject::Get(inRecord->mAcknowledgeSound1);
    this->mAcknowledgeSounds[1] = EESoundObject::Get(inRecord->mAcknowledgeSound2);
    this->mSelectionSounds[0] = EESoundObject::Get(inRecord->mSelectionSound1);
    this->mSelectionSounds[1] = EESoundObject::Get(inRecord->mSelectionSound2);
    this->mDeathSound = EESoundObject::Get(inRecord->mDeathSound);
    this->mMinRange = inRecord->mMinRange;
    this->mRange = inRecord->mRange;
    this->mLineOfSight = inRecord->mLineOfSight;
    if (this->mLineOfSight > kMaxLineOfSight) {
        this->mLineOfSight = kMaxLineOfSight;
        ESDebugOut("EEUnitClass::EEUnitClass: unit %s has an LOS of %f.\n", inRecord->mName, inRecord->mLineOfSight);
    }
    this->mAreaEffect = inRecord->mAreaEffect;
    this->mScale = inRecord->mScale > 0.0001f ? inRecord->mScale : 0.0f;
    this->mAcceleration = inRecord->mAcceleration;
    this->mMaxVelocity = inRecord->mMaxVelocity;
    this->mF138 = 0.0f;
    this->mMaxAngularVelocity = inRecord->mMaxAngularVelocity;
    this->mAngularAcceleration = inRecord->mAngularAcceleration;
    this->mTurretMaxAngularVelocity = inRecord->mTurretMaxAngularVelocity;
    this->mResourceAmount = (long)inRecord->mResourceAmount;
    this->mCarryAmount = (long)inRecord->mCarryAmount;
    this->mWorkRate = (long)inRecord->mWorkRate;
    this->mGatherTimes[0] = (long)inRecord->mWoodGatherTime;
    this->mGatherTimes[1] = (long)inRecord->mStoneGatherTime;
    this->mGatherTimes[2] = (long)inRecord->mGoldGatherTime;
    this->mGatherTimes[3] = (long)inRecord->mIronGatherTime;
    this->mGatherTimes[4] = (long)inRecord->mHuntGatherTime;
    this->mGatherTimes[6] = (long)inRecord->mFarmGatherTime;
    this->mGatherTimes[5] = (long)inRecord->mForageGatherTime;
    this->mReloadTime = (long)(inRecord->mReloadTime * 1000.0f);
    this->mFacingOffset = inRecord->mFacingOffset;
    this->mFiringArc = inRecord->mFiringArc;
    if (inRecord->mFiringArc == 0.0f)
        this->mFiringArc = 0.34906587f;
    this->mWeapon = inRecord->mWeapon;
    this->mAttack = inRecord->mAttack;
    this->mArmor[0] = inRecord->mShockArmor;
    this->mArmor[1] = inRecord->mArrowArmor;
    this->mArmor[2] = inRecord->mPierceArmor;
    this->mArmor[3] = inRecord->mGunArmor;
    this->mArmor[4] = inRecord->mLaserArmor;
    this->mArmor[5] = inRecord->mMissileArmor;
    this->mFlightTime = inRecord->mFlightTime * 1000;
    this->mLeadership = inRecord->mLeadership;
    this->mMaxObjectCarry = inRecord->mMaxObjectCarry;
    this->mRottingTime = (long)(inRecord->mRottingTime * 1000.0f);
    this->mBuildTimeScale = 1.0f;
    this->mCostScale = 1.0f;
    this->mAreaEffectScale = 1.0f;
    this->mAmmoType = inRecord->mAmmoType;
    this->mRepairRate = inRecord->mRepairRate;
    this->mHitPoints = inRecord->mHitPoints;
    this->mCombatReaction = 0;
    this->mIsPlayerPlaceable = inRecord->mIsPlayerPlaceable;
    this->mIsVital = inRecord->mIsVital;
    this->mTileSize = inRecord->mTileSize;
    this->mWaterKind = inRecord->mWaterKind;
    this->mIsWall = false;
    this->mIsHuman = false;
    this->mLoadRange = inRecord->mLoadRange;
    this->mUnloadRange = inRecord->mUnloadRange;
    // DEVIATION (AoC as a mod): the table cleared first, as Art of Conquest's ctor does: the unit's terrain mask is
    // made from all of it (EEUnitClassUpgrade::Init)
    memset(this->mTerrainTypes, 0, sizeof(this->mTerrainTypes));
    this->mTerrainTypes[0] = inRecord->mCanMoveOnLand;
    this->mTerrainTypes[kTerrainDeepWater] = inRecord->mCanMoveOnDeepWater;
    this->mTerrainTypes[2] = inRecord->mCanMoveOnRock;
    this->mTerrainTypes[3] = inRecord->mCanMoveOnTerrainType3;
    this->mTerrainTypes[4] = inRecord->mCanMoveOnMud;
    this->mTerrainTypes[kTerrainSnow] = inRecord->mCanMoveOnLand;
    this->mTerrainTypes[6] = inRecord->mCanMoveOnRoughGrass;
    this->mTerrainTypes[7] = inRecord->mCanMoveOnTerrainType7;
    this->mTerrainTypes[8] = inRecord->mCanMoveOnPavement;
    this->mTerrainTypes[kTerrainCliff] = inRecord->mCanMoveOnCliffs;
    this->mTerrainTypes[kTerrainShallowWater] = inRecord->mCanMoveOnShallowWater;
    this->mTerrainTypes[11] = inRecord->mCanMoveOnSand;
    this->mCanCrossForest = inRecord->mCanCrossForest;
    this->mIsDecoration = inRecord->mIsDecoration;
    this->mFiresBroadside = inRecord->mFiresBroadside;
    this->mCanFireOverWalls = inRecord->mCanFireOverWalls;
    this->mCanAttackGround = inRecord->mCanAttackGround;
    this->mIsMelee = inRecord->mIsMelee;
    this->mCanDisband = inRecord->mCanDisband;
    this->mIsScenarioSelectable = inRecord->mIsScenarioSelectable;
    this->mIsEnabled = inRecord->mIsEnabled;
    this->mFacesCamera = inRecord->mFacesCamera;
    this->mFiresWhileMoving = inRecord->mFiresWhileMoving;
    this->mCanFly = inRecord->mCanFly;
    this->mB2FA = inRecord->mUnusedFlag6;
    this->mBuildsOnElevation = inRecord->mBuildsOnElevation;
    this->mTransportCapacity = inRecord->mTransportCapacity;
    this->mWeight = inRecord->mTransportSize;
    this->mPitchesWithTerrain = inRecord->mPitchesWithTerrain;
    this->mRollsWithTerrain = inRecord->mRollsWithTerrain;
    this->mUpgradesAreaEffect = inRecord->mCanUpgradeAreaEffect;
    this->mUpgradesArrowArmor = inRecord->mCanUpgradeArrowArmor;
    this->mUpgradesGunArmor = inRecord->mCanUpgradeGunArmor;
    this->mUpgradesMissileArmor = inRecord->mCanUpgradeMissileArmor;
    this->mUpgradesRange = inRecord->mCanUpgradeRange;
    this->mUpgradesLaserArmor = inRecord->mCanUpgradeLaserArmor;
    this->mUpgradesPierceArmor = inRecord->mCanUpgradePierceArmor;
    this->mUpgradesRepair = inRecord->mCanUpgradeRepair;
    this->mUpgradesShockArmor = inRecord->mCanUpgradeShockArmor;
    this->mAIScriptName.Copy(inRecord->mAIScriptName, 0, strlen(inRecord->mAIScriptName), 0, true);
    this->mF19C = inRecord->mUnusedDefaultedValue;
    if (this->mF19C == 0.0f)
        this->mF19C = -20.0f;
    this->mMaxRoll = inRecord->mMaxRoll;
    this->mCruiseAltitude = inRecord->mCruiseAltitude;
    this->mTargetSearchInterval = inRecord->mTargetSearchInterval;
    this->mNameStringID = inRecord->mNameStringID;
    this->mHealingPoints = inRecord->mHealingPoints;
    this->mRegeneration = inRecord->mRegeneration;
    this->mCanEnterAirTransports = inRecord->mCanEnterAirTransports;
    this->mCanEnterLandTransports = inRecord->mCanEnterLandTransports;
    // DEVIATION (AoC as a mod): a unit that boards a sea transport boards a space transport, as Art of Conquest's ctor
    // sets it (Empire Earth left the member unset; no base unit is a space transport)
    this->mCanEnterSpaceTransports = this->mCanEnterSeaTransports = inRecord->mCanEnterSeaTransports;
    this->mCanEnterFortresses = inRecord->mCanEnterFortresses;
    this->mSelectionSize = inRecord->mSelectionSize;
    this->mL170 = inRecord->mUnusedShadowOffset;
    this->mShadowScale = inRecord->mShadowScale;
    this->mOuterCollisionSphere = inRecord->mOuterCollisionSphere;
    this->mInnerCollisionSphere = inRecord->mInnerCollisionSphere;
    this->mIsCollidable = inRecord->mIsCollidable;
    this->mAmmunition = inRecord->mAmmunition;
    this->mUsesAmmunition = inRecord->mUsesAmmunition;
    this->mIsAffectedByGravity = inRecord->mIsAffectedByGravity;
    this->mShootsHigh = inRecord->mShootsHigh;
    this->mL284 = inRecord->mUnusedReference;
    this->mL180 = inRecord->mUnusedValue;
    if (this->mCategory == kUnitCategoryMissile)
        ESDebugOut("found a missile\n");
    this->mMissileDelayTime = (long)(inRecord->mMissileDelayTime * 1000.0f);
    this->mLaunchPitch = inRecord->mLaunchPitch * 0.017453292f;  // NEAR: the original multiplies by DAT_446094 (a named const)
    this->mCanSetRallyPoint = inRecord->mCanSetRallyPoint;
    this->mAIKind = inRecord->mAIKind;
    this->mCounterKind1 = inRecord->mCounterKind1;
    this->mCounterKind2 = inRecord->mCounterKind2;
    this->mCounterKind3 = inRecord->mCounterKind3;
    this->mB305 = inRecord->mUnusedGroundFlag;
    this->mIsGaiaPlaceable = inRecord->mIsGaiaPlaceable;
    this->mConvertsBuildings = false;
    this->mConvertsPriests = false;
    this->mName.Copy(inRecord->mName, 0, strlen(inRecord->mName), 0, true);
    this->mConversionResistance = inRecord->mConversionResistance;
    this->mConversionRate = (float)inRecord->mConversionRate * 0.01f;
    this->mPopLimitBonus = inRecord->mPopLimitBonus;
    this->mSlopeSpeedPenalty = inRecord->mSlopeSpeedPenalty;
    this->mBobHeight = inRecord->mBobHeight;
    this->mBobPitch = inRecord->mBobPitch * 0.017453292f;
    this->mIsCloakable = inRecord->mIsCloakable;
    this->mCloakRadius = inRecord->mCloakRadius;
    this->mIsExpansionUnit = inRecord->mIsExpansionUnit;
    this->mCanEnterCarriers = inRecord->mCanEnterCarriers;
    this->mCanEnterAirports = inRecord->mCanEnterAirports;
    this->mMiniMapColor = inRecord->mMiniMapColor;
    this->mAirTrafficType = inRecord->mAirTrafficType;
    this->mIsDeletable = inRecord->mIsDeletable;
    this->mWonderBonus = inRecord->mWonderBonus;
    this->mWonderUnitSet = inRecord->mWonderUnitSet;
    this->mIsInactive = inRecord->mIsInactive;
    this->mIsDefenseUnit = inRecord->mIsDefenseUnit;
    this->mIsAttackUnit = inRecord->mIsAttackUnit;
    this->mWaterKind = inRecord->mWaterKind;
    this->mPowerRegeneration = inRecord->mPowerRegeneration;
    this->mPower = inRecord->mPower;
    this->mHealThreshold = inRecord->mHealThreshold;
    this->mHealRange = inRecord->mHealRange;
    this->mHealDelay = inRecord->mHealDelay;
    this->mMinConversionTime = inRecord->mMinConversionTime;
    this->mSkipsLineOfFireCheck = false;
    // DEVIATION (AoC as a mod): AoC's members, unused by the base game: mHasSpecialAttack false (Art of Conquest's
    // reads its record's byte, which Empire Earth's record lacks), mCanEnterNavyYards from the role enters_navy_yards
    // (the roles RegisterUnitClass gives the class), where Art of Conquest's ctor tests the one unit type it names
    this->mHasSpecialAttack = false;
    this->mCanEnterNavyYards = (EEUnitRolesOf(this->mUnitType, this->mCategory) >> kUnitRoleEntersNavyYards & 1) != 0;
    if (this->mUnitType == kUnitTypeGuardTowerPaleo || (this->mUnitType > kUnitTypeAmbStarfish3 && this->mUnitType <= kUnitTypeGuardTowerDigital))
        this->mIsTower = true;
    else
        this->mIsTower = false;
    this->mDomains = 0;
    if (this->mCategory == kUnitCategoryLand || this->mCategory == kUnitCategoryLandCitizen || this->mCategory == kUnitCategoryLandPriest || this->mCategory == kUnitCategoryLandTransport || this->mCategory == kUnitCategoryLandMilitaryHero
        || (this->mCategory == kUnitCategoryBuilding && (this->mIsTower || this->mUnitType == kUnitTypeMissileBase)))
        this->mDomains = kMovementLand;
    if (this->mCategory == kUnitCategoryAirplane || this->mCategory == kUnitCategoryHelicopter || this->mCategory == kUnitCategoryHelicopterTransport || this->mCategory == kUnitCategoryHelicopterPriest || this->mCategory == kUnitCategoryAirAnimal)
        this->mDomains |= kMovementAir;
    if (this->mCategory == kUnitCategoryNaval || this->mCategory == kUnitCategoryNavalCitizen || this->mCategory == kUnitCategoryLand8 || this->mCategory == kUnitCategorySubmergedNaval || this->mCategory == kUnitCategoryNavalPriest
        || this->mCategory == kUnitCategoryNavalTransport || this->mCategory == kUnitCategoryNavalBuilding || this->mCategory == kUnitCategorySeaAnimal)
        this->mDomains |= kMovementSea;
    if (this->mUnitType == kUnitTypeResShark || this->mUnitType == kUnitTypeResDolphin)
        this->mIsCollidable = false;
    EEAnimal* theAnimal = EEAnimal::Find(this->mUnitType);
    if (theAnimal != NULL)
        this->mAnimalID = theAnimal->mAnimalID;
    else
        this->mAnimalID = 1000;
    theAnimal = EEAnimal::Find(this->mUnitType);
    if (theAnimal != NULL)
        this->mAnimalID = theAnimal->mAnimalID;
    else
        this->mAnimalID = 1000;
    this->mInfluence = inRecord->mInfluence;
    if (this->mInfluence == 0 && inRecord->mAttack > 0)
        this->mInfluence = 1;
    this->mCanGarrison = inRecord->mCanGarrison;
    this->mGarrisonCapacity = inRecord->mGarrisonCapacity;
    this->mInitialGarrisonCount = inRecord->mInitialGarrisonCount;
    this->mGarrisonTechnology = inRecord->mGarrisonTechnology;
    this->mGarrisonBonus = inRecord->mGarrisonBonus;
    EETechTreeNode* theNode = gTechTree.Get(this->mTechnology);
    if (theNode != NULL)
        this->mEpoch = theNode->mEpoch;
    else
    // DEVIATION: the record names the epoch by its stable id; its value counts from 1, 0 for none
    // DEVIATION (AoC as a mod): the value read as counting from 1, where it was read as the id itself
    this->mEpoch = inRecord->mEpoch > 0 ? EEEpochNumber(inRecord->mEpoch - 1) + 1 : inRecord->mEpoch;
    // DEVIATION (the epochs are a chain): the techs researched here that are epochs are named by stable id; an epoch
    // a mod added is researched where the epoch it was made from is
    for (unsigned long j = 0; j < (unsigned long)this->GetNumResearchTechnologies(); j++) {
        long& theEpochID = this->mResearchTechnologies[j];
        if (theEpochID > 0 && theEpochID < gEpochCount)
            theEpochID = EEEpochNumber(theEpochID);
    }
    // (every epoch: one of the game's own has no source, so the added ones are the epochs a running mod made, whatever
    // the game's own files count)
    // DEVIATION (AoC as a mod): an epoch of the game's own (below EEModOwnEpochCount: Art of Conquest's Space under its
    // mod) is the records' own, not added where its source is
    for (long theAdded = EEModOwnEpochCount(); theAdded < gEpochCount; theAdded++) {
        long theSource = EEModGetEpochSource(theAdded);
        if (theSource < 0)
            continue;
        bool theHasSource = false;
        for (unsigned long j = 0; j < (unsigned long)this->GetNumResearchTechnologies(); j++)
            theHasSource = theHasSource || this->mResearchTechnologies[j] == EEEpochNumber(theSource);
        if (theHasSource)
            if (this->mResearchTechnologies.size() < 200)
                this->mResearchTechnologies.push_back(EEEpochNumber(theAdded));
    }
    this->mHasCalamityPowers = false;
    if (this->GetNumResearchTechnologies() != 0) {
        for (unsigned long j = 0; j < this->GetNumResearchTechnologies() && !this->mHasCalamityPowers; j++) {
            long& theID = this->mResearchTechnologies[j];
            EETechTreeNode* theTechnology = gTechTree.Get(theID);
            this->mHasCalamityPowers = theTechnology != NULL && theTechnology->mData->mKind == 5;
        }
    }
    this->mIsProjectile = this->mCategory == kUnitCategoryProjectile || this->mCategory == kUnitCategoryBomb || this->mCategory == kUnitCategoryMissile || this->mCategory == kUnitCategoryTorpedo;
    this->mAreaEffectTemplates[0] = inRecord->mAreaEffectTemplate0;
    this->mAreaEffectTemplates[1] = inRecord->mAreaEffectTemplate1;
    this->mAreaEffectTemplates[2] = inRecord->mAreaEffectTemplate2;
    this->mAreaEffectTemplates[3] = inRecord->mAreaEffectTemplate3;
    EEUnitClassImprovementTable* theTable = reinterpret_cast<EEUnitClassImprovementTable*>(EEUCUpgradeTable::sTable[inRecord->mUpgradeTableIndex]);
    if (theTable != NULL)
        this->mImprovements = theTable;
    else
        this->mImprovements = NULL;
    this->mOverlapUnitSet = inRecord->mOverlapUnitSet;
    switch (this->mCategory) {
    case kUnitCategoryAmbient:
        if (this->mUnitType == kUnitTypePathPoint)
            this->mKindFlags = kUnitKindPathPoint;
        else
            this->mKindFlags = 0;
        break;
    case kUnitCategoryLandCitizen:
        this->mKindFlags = kUnitKindCitizen;
        break;
    case kUnitCategoryNavalCitizen:
        this->mKindFlags = kUnitKindNavalCitizen;
        break;
    case kUnitCategoryBuilding:
    case kUnitCategoryBuilding19:
    case kUnitCategoryNavalBuilding:
    case kUnitCategoryMiningBuilding:
    case kUnitCategoryGate:
        if (this->mIsTower || this->mUnitType == kUnitTypeMissileBase || this->mUnitType == kUnitTypeS11EnterpriseAircraftCarrier
            || this->mUnitType == 0x7f || this->mUnitType == kUnitTypeAirport || this->mUnitType == kUnitTypePillbox)
            this->mKindFlags = kUnitKindMilitary;
        else
            this->mKindFlags = 0x10;
        break;
    case kUnitCategoryAirplane:
    case kUnitCategoryNaval:
    case kUnitCategoryLand:
    case kUnitCategoryHelicopter:
    case kUnitCategoryLand8:
    case kUnitCategorySubmergedNaval:
    case kUnitCategoryLand15:
    case kUnitCategoryLandMilitaryHero:
        this->mKindFlags = kUnitKindMilitary;
        if (this->mRange > this->mLineOfSight)
            this->mKindFlags = kUnitKindLongRangeMilitary;
        break;
    case kUnitCategoryLandPriest:
    case kUnitCategoryNavalPriest:
    case kUnitCategoryHelicopterPriest:
        if (this->mUnitType == kUnitTypeProphet)
            this->mKindFlags = kUnitKindMilitary;
        else
            this->mKindFlags = 4;
        break;
    case kUnitCategoryLandTransport:
        this->mKindFlags = kUnitKindLandTransport;
        break;
    case kUnitCategoryFortress:
        this->mKindFlags = kUnitKindFortress;
        break;
    case kUnitCategoryHelicopterTransport:
        this->mKindFlags = kUnitKindHelicopterTransport;
        break;
    case kUnitCategoryNavalTransport:
        this->mKindFlags = kUnitKindNavalTransport;
        break;
    case kUnitCategoryResource:
        this->mKindFlags = kUnitKindResource;
        break;
    default:
        this->mKindFlags = 0;
        break;
    }
    if (this->mCanEnterAirTransports)
        this->mKindFlags |= kUnitKindCanEnterAirTransports;
    if (this->mCanEnterLandTransports)
        this->mKindFlags |= kUnitKindCanEnterLandTransports;
    if (this->mCanEnterSeaTransports)
        this->mKindFlags |= kUnitKindCanEnterSeaTransports;
    if (this->mCanEnterFortresses)
        this->mKindFlags |= kUnitKindCanEnterFortresses;
    this->mDeathEffect = EEGraphicEffect::Get(inRecord->mDeathEffect);
    if (this->mDeathEffect != NULL)
        this->mDeathEffect->Reference();
    this->mDamageEffect = EEGraphicEffect::Get(inRecord->mDamageEffect);
    if (this->mDamageEffect != NULL)
        this->mDamageEffect->Reference();
    this->mHealEffect = EEGraphicEffect::Get(inRecord->mHealEffect);
    if (this->mHealEffect != NULL)
        this->mHealEffect->Reference();
    this->mFireTrailEffect = EEGraphicEffect::Get(inRecord->mUnusedFireTrailEffect);
    if (this->mFireTrailEffect != NULL)
        this->mFireTrailEffect->Reference();
    this->mTrailEffect = EEGraphicEffect::Get(inRecord->mTrailEffect);
    if (this->mTrailEffect != NULL)
        this->mTrailEffect->Reference();
    this->mMuzzleFlashEffect = EEGraphicEffect::Get(inRecord->mMuzzleFlashEffect);
    if (this->mMuzzleFlashEffect != NULL)
        this->mMuzzleFlashEffect->Reference();
    this->mRippleEffect = EEGraphicEffect::Get(inRecord->mRippleEffect);
    if (this->mRippleEffect != NULL)
        this->mRippleEffect->Reference();
    this->mSplashEffect = EEGraphicEffect::Get(inRecord->mSplashEffect);
    if (this->mSplashEffect != NULL)
        this->mSplashEffect->Reference();
    this->mImpactSparksEffect = EEGraphicEffect::Get(inRecord->mImpactSparksEffect);
    if (this->mImpactSparksEffect != NULL)
        this->mImpactSparksEffect->Reference();
    this->mImpactBloodEffect = EEGraphicEffect::Get(inRecord->mImpactBloodEffect);
    if (this->mImpactBloodEffect != NULL)
        this->mImpactBloodEffect->Reference();
    this->mAttachedEffect = EEGraphicEffect::Get(inRecord->mAttachedEffect);
    if (this->mAttachedEffect != NULL)
        this->mAttachedEffect->Reference();
    this->mEffect090 = EEGraphicEffect::Get(inRecord->mUnusedEffect1);
    if (this->mEffect090 != NULL)
        this->mEffect090->Reference();
    this->mCreationEffect = EEGraphicEffect::Get(inRecord->mCreationEffect);
    if (this->mCreationEffect != NULL)
        this->mCreationEffect->Reference();
    this->mEffect098 = EEGraphicEffect::Get(inRecord->mUnusedEffect2);
    if (this->mEffect098 != NULL)
        this->mEffect098->Reference();
    this->mEffect09C = EEGraphicEffect::Get(inRecord->mUnusedEffect3);
    if (this->mEffect09C != NULL)
        this->mEffect09C->Reference();
    this->mEffect0A0 = EEGraphicEffect::Get(inRecord->mUnusedEffect4);
    if (this->mEffect0A0 != NULL)
        this->mEffect0A0->Reference();
    this->mEffect0A4 = EEGraphicEffect::Get(inRecord->mUnusedEffect5);
    if (this->mEffect0A4 != NULL)
        this->mEffect0A4->Reference();
    this->mEffect0A8 = EEGraphicEffect::Get(inRecord->mUnusedEffect6);
    if (this->mEffect0A8 != NULL)
        this->mEffect0A8->Reference();
    this->mSpecialAttackEffect = EEGraphicEffect::Get(inRecord->mSpecialAttackEffect);
    if (this->mSpecialAttackEffect != NULL)
        this->mSpecialAttackEffect->Reference();
    this->mEffect0B0 = EEGraphicEffect::Get(inRecord->mUnusedEffect7);
    if (this->mEffect0B0 != NULL)
        this->mEffect0B0->Reference();
    this->mShotEffect = EEGraphicEffect::Get(inRecord->mShotEffect);
    if (this->mShotEffect != NULL)
        this->mShotEffect->Reference();
    this->mLeprosyEffect = EEGraphicEffect::Get(inRecord->mLeprosyEffect);
    if (this->mLeprosyEffect != NULL)
        this->mLeprosyEffect->Reference();
    this->mPlagueEffect = EEGraphicEffect::Get(inRecord->mPlagueEffect);
    if (this->mPlagueEffect != NULL)
        this->mPlagueEffect->Reference();
    this->mPulseCannonEffect = EEGraphicEffect::Get(inRecord->mPulseCannonEffect);
    if (this->mPulseCannonEffect != NULL)
        this->mPulseCannonEffect->Reference();
    this->mMoraleEffect = EEGraphicEffect::Get(inRecord->mMoraleEffect);
    if (this->mMoraleEffect != NULL)
        this->mMoraleEffect->Reference();
    this->mBattleCryEffect = EEGraphicEffect::Get(inRecord->mBattleCryEffect);
    if (this->mBattleCryEffect != NULL)
        this->mBattleCryEffect->Reference();
    // DEVIATION (AoC as a mod): Art of Conquest's members, set to NULL: the one-text destructor releases them
    this->mShellHoleEffect = NULL;
    this->mEffect0D0 = NULL;
    this->mBloodStainEffect = NULL;
    this->mFriendlyDamageFactor = inRecord->mFriendlyDamageFactor;
    this->mB2D1 = true;
    this->mProjectileClass = NULL;
    this->mScaffoldingClass = NULL;
    this->mDeathClass = NULL;
    this->mDeathSpawnClass = NULL;
    // DEVIATION (AoC as a mod): Art of Conquest's members, set to NULL as its ctor sets them
    this->mPackedClass = NULL;
    this->mRemainsClass = NULL;
    this->mBlocksTile = inRecord->mBlocksTile;
    if (this->mAIScriptName.GetLength() > 0)
        this->mAIScript = EEUnitAction::GetScript(this->mAIScriptName);
    else
        this->mAIScript = NULL;
    this->mCommands[0] = inRecord->mCommand0;
    this->mCommands[1] = inRecord->mCommand1;
    this->mCommands[2] = inRecord->mCommand2;
    this->mCommands[3] = inRecord->mCommand3;
    this->mCommands[4] = inRecord->mCommand4;
    this->mCommands[5] = inRecord->mCommand5;
    this->mCommands[6] = inRecord->mCommand6;
    this->mCommands[7] = inRecord->mCommand7;
    this->mCommands[8] = inRecord->mCommand8;
    this->mCanChangeBehavior = false;
    for (unsigned long k = 0; k < 8; k++) {
        if (this->mCommands[k] == 0x1d) {
            this->mCanChangeBehavior = true;
            break;
        }
    }
    this->mCanPatrol = false;
    for (unsigned long m = 0; m < 8; m++) {
        if (this->mCommands[m] == 0x12 && this->FindAction(kActionGetNextPatrolPoint) != NULL) {
            this->mCanPatrol = true;
            break;
        }
    }
    this->mIsObstacle = inRecord->mIsObstacle;
    this->mIsTree = this->mResourceType == kResourceWood;
    this->mBehavior = EEUnitBehavior::sTable[inRecord->mBehavior];
}
#endif   // EE_AOC

// SYNTHETIC: EXE 0x6305d2
// (the scalar deleting destructor, emitted with the vtable; slot EEUnitClass+0x0)

// FUNCTION: EXE 0x6305ee
// Destroys the unit class, releasing its graphic effects and its projectile, scaffolding, death and remains classes
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x61d4fe)
EEUnitClass::~EEUnitClass()
{
    if (this->mAttachedEffect != NULL)
        this->mAttachedEffect->Dereference();
    if (this->mDeathEffect != NULL)
        this->mDeathEffect->Dereference();
    if (this->mDamageEffect != NULL)
        this->mDamageEffect->Dereference();
    if (this->mHealEffect != NULL)
        this->mHealEffect->Dereference();
    if (this->mFireTrailEffect != NULL)
        this->mFireTrailEffect->Dereference();
    if (this->mTrailEffect != NULL)
        this->mTrailEffect->Dereference();
    if (this->mMuzzleFlashEffect != NULL)
        this->mMuzzleFlashEffect->Dereference();
    if (this->mRippleEffect != NULL)
        this->mRippleEffect->Dereference();
    if (this->mSplashEffect != NULL)
        this->mSplashEffect->Dereference();
    if (this->mImpactSparksEffect != NULL)
        this->mImpactSparksEffect->Dereference();
    if (this->mImpactBloodEffect != NULL)
        this->mImpactBloodEffect->Dereference();
    if (this->mEffect090 != NULL)
        this->mEffect090->Dereference();
    if (this->mCreationEffect != NULL)
        this->mCreationEffect->Dereference();
    if (this->mEffect098 != NULL)
        this->mEffect098->Dereference();
    if (this->mEffect09C != NULL)
        this->mEffect09C->Dereference();
    if (this->mEffect0A0 != NULL)
        this->mEffect0A0->Dereference();
    if (this->mEffect0A4 != NULL)
        this->mEffect0A4->Dereference();
    if (this->mEffect0A8 != NULL)
        this->mEffect0A8->Dereference();
    if (this->mSpecialAttackEffect != NULL)
        this->mSpecialAttackEffect->Dereference();
    if (this->mEffect0B0 != NULL)
        this->mEffect0B0->Dereference();
    if (this->mShotEffect != NULL)
        this->mShotEffect->Dereference();
    if (this->mLeprosyEffect != NULL)
        this->mLeprosyEffect->Dereference();
    if (this->mPlagueEffect != NULL)
        this->mPlagueEffect->Dereference();
    if (this->mPulseCannonEffect != NULL)
        this->mPulseCannonEffect->Dereference();
    if (this->mMoraleEffect != NULL)
        this->mMoraleEffect->Dereference();
    if (this->mBattleCryEffect != NULL)
        this->mBattleCryEffect->Dereference();
    if (this->mShellHoleEffect != NULL)
        this->mShellHoleEffect->Dereference();
    if (this->mEffect0D0 != NULL)
        this->mEffect0D0->Dereference();
    if (this->mBloodStainEffect != NULL)
        this->mBloodStainEffect->Dereference();
    this->mAIScript = NULL;
    if (this->mProjectileClass != NULL) {
        this->mProjectileClass->Dereference();
        this->mProjectileClass = NULL;
    }
    if (this->mScaffoldingClass != NULL) {
        this->mScaffoldingClass->Dereference();
        this->mScaffoldingClass = NULL;
    }
    if (this->mDeathClass != NULL) {
        this->mDeathClass->Dereference();
        this->mDeathClass = NULL;
    }
    if (this->mDeathSpawnClass != NULL) {
        this->mDeathSpawnClass->Dereference();
        this->mDeathSpawnClass = NULL;
    }
    if (this->mPackedClass != NULL) {
        this->mPackedClass->Dereference();
        this->mPackedClass = NULL;
    }
    if (this->mRemainsClass != NULL) {
        this->mRemainsClass->Dereference();
        this->mRemainsClass = NULL;
    }
}

// FUNCTION: EXE 0x63086c
// Adds a waypoint at a map point, inZ above the tile's ground (on water at inZ); off the map it snaps or is dropped
void EEUnitClass::AddWaypointAt(EEComplexUnit* inUnit, float inX, float inY, float inZ, bool inSnapToMap)
{
    GE3DPoint theLocation;
    long theX = UMFloor(inX);
    long theY = UMFloor(inY);
    EEMapTile* theTile = ::gWorld.mMap->GetTile(theX, theY);
    if (theTile == NULL) {
        if (inSnapToMap != true)
            return;
        GE3DPoint thePoint(inX, inY, inZ);
        theTile = ::gWorld.mMap->GetClosestTile(&thePoint, &theX, &theY);
        if (theTile == NULL)
            return;
    }
    theLocation.SetX(inX);
    theLocation.SetY(inY);
    float theHeight = theTile->mHeight;
    if (theHeight >= 0.0f)
        theLocation.SetZ(theHeight + inZ);
    else
        theLocation.SetZ(inZ);
    inUnit->AddWaypoint(theLocation, inSnapToMap);
}

// FUNCTION: EXE 0x63094b
// Returns a new building's height and flattens the ground under multi-tile land buildings to their lowest corner
// (granaries take the average; space turrets and orbital stations sit higher)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x61d80b): a space turret and an
// orbital space station sit higher by their heights (no unit of Empire Earth's is of those types, tools/adopt_facts.py)
// NEAR: the original calls the map's GetTile out of line (0x2f85) at the top; loop counters in swapped slots
// port: theZ, theSum are doubles: the original keeps them on the x87 stack, unrounded
void EEUnitClass::LevelGround(GETerrainMesh* inMesh, unsigned long inX, unsigned long inY, float* outZ)
{
    static const float kSpaceTurretLift = 0.7f;        // 0x4cc9fc (unit type 0x302, the space turret)
    static const float kSpaceStationLift = 1.5f;       // 0x4cca00 (unit type 0x31f, the orbital space station)
    EEMap* theMap = ::gWorld.GetMap();
    float theMinimum = 3.4028235e38f;
    if (theMap == NULL || theMap->GetTile(inX, inY) == NULL)
        return;
    unsigned long y;
    unsigned long x;
    if (this->GetUnitType() == kUnitTypeGranaryImproved || this->GetUnitType() == kUnitTypeGranary) {
        double theSum = 0.0f;
        unsigned long theCount = 0;
        for (x = inX; x <= inX + this->GetTileSize(); x++) {
            for (y = inY; y <= inY + this->GetTileSize(); y++) {
                theSum += inMesh->GetZ(x, y);
                theCount++;
            }
        }
        *outZ = theSum / theCount + kBuildingZOffset;
    } else if (this->IsLandBuilding() && this->GetTileSize() > 1 && this->GetUnitType() != kUnitTypeFarm && this->GetUnitType() != kUnitTypeVolcano) {
        for (x = inX; x <= inX + this->GetTileSize(); x++) {
            for (y = inY; y <= inY + this->GetTileSize(); y++) {
                double theZ = inMesh->GetZ(x, y);
                if (theZ < theMinimum && theZ >= 0.0f)
                    theMinimum = theZ;
            }
        }
        if (theMinimum == 3.4028235e38f)
            theMinimum = 0.0f;
        for (x = inX; x <= inX + this->GetTileSize(); x++) {
            for (y = inY; y <= inY + this->GetTileSize(); y++) {
                if (inMesh->GetZ(x, y) >= 0.0f)
                    inMesh->SetZ(x, y, theMinimum);
            }
        }
        for (x = inX; x < inX + this->GetTileSize(); x++) {
            for (y = inY; y < inY + this->GetTileSize(); y++) {
                EEMapTile* theTile = theMap->GetTile(x, y);
                if (theTile != NULL && theTile->mHeight >= 0.0f)
                    theTile->mHeight = theMinimum;
            }
        }
        *outZ = kBuildingZOffset + theMinimum;
        gCameraFollowing = false;
    } else if (this->IsLandBuilding() && this->GetTileSize() == 1 && this->GetUnitType() != kUnitTypeFarm && this->GetUnitType() != kUnitTypeVolcano && this->GetUnitType() != kUnitTypeCameraObject) {
        *outZ = inMesh->GetZ(inX, inY);
    }
    if (this->GetUnitType() == kUnitTypeSpaceTurret)
        *outZ = kSpaceTurretLift + *outZ;
    else if (this->GetUnitType() == kUnitTypeOrbitalSpaceStation)
        *outZ = kSpaceStationLift + *outZ;
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x61dae6
// Deals splash damage to every unit within inRadius of the attacker that it may target, counting kills and
// cutting the food of a hunted animal it kills
// inTarget's unit is counted first, so it is not hit twice. Each unit takes the to-hit factor times inDamage less its
// armour, scaled by the height factor (at least one point more or less) and, for the own player's units, by the
// class's friendly damage factor at
// +0x198; the 0x16f class only plays its effect on them
// DEVIATION (AoC as a mod): opened for override: an expansion chooses the units an area damage reaches by its own
// targetable test (Art of Conquest: with the attacker)
EE_OVERRIDABLE(simulation)
void EEUnitClass::ApplyAreaDamage(EEComplexUnit* inUnit, float inRadius, float inDamage, long inKind, long inColumn,
                           EEUnit* inTarget)
{
    std::vector<EEComplexUnit*> theHit;
    float theRadiusSquared = inRadius * inRadius;
    EEGraphicEffect* theEffect = NULL;
    long theX = inUnit->GetTileX();
    long theY = inUnit->GetTileY();
    EEMap* theMap = ::gWorld.mMap;
    EEUnitClass* theClass = inUnit->mLauncherClass != NULL ? inUnit->mLauncherClass : this;
    if (inTarget != NULL && inTarget->GetComplexUnit() != NULL)
        theHit.push_back(inTarget->GetComplexUnit());
    long theRange = UMCeil(inRadius);
    for (long x = theX - theRange; x <= theX + theRange; x++) {
        for (long y = theY - theRange; y <= theY + theRange; y++) {
            EEMapTile* theTile = theMap->GetTile(x, y);
            if (theTile == NULL)
                continue;
            for (RTSTileUnitNode* theNode = theTile->mUnits; theNode != NULL; theNode = theNode->mNext) {
                EEComplexUnit* theUnit = theNode->mUnit->GetComplexUnit();
                if (theUnit == NULL)
                    continue;
                if (std::find(theHit.begin(), theHit.end(), theUnit) != theHit.end())
                    continue;
                if (inUnit->DistanceSquaredTo(theUnit) > theRadiusSquared)
                    continue;
                if (!EEUUGetIsUnitClassTargetable(theUnit->GetUnitClass()))
                    continue;
                if (theUnit->GetPlayer() == inUnit->GetPlayer() && !(theClass->mFriendlyDamageFactor > 0.0f))
                    continue;
                theHit.push_back(theUnit);
                if (inUnit->GetUnitClass()->GetUnitType() == kUnitTypeVolcanoProjectile && theUnit->GetEffect(3, theEffect)) {
                    if (theEffect != NULL)
                        gEffectManager->CreateUnitEffect(theUnit, theEffect, NULL, false, 0, 0);
                    continue;
                }
                float theFactor = gWeaponToHitFactors[theUnit->GetUnitClass()->mWeapon][inColumn];
                // port: theToHit is theDamage on the x87 stack: the original stores it only once the armour is off
                double theToHit = gToHitTable.GetAttackFactor(inKind, theUnit->GetUnitClass(), inUnit->GetPlayer()->GetPlayerID(),
                                                       theUnit->GetPlayer()->GetPlayerID()) * theFactor;
                if (theToHit <= 0.0f)
                    continue;
                float theDamage = theToHit * inDamage - theUnit->GetStats()->mArmor[inColumn];
                float theModifier = this->GetElevationFactor(inUnit, theUnit);
                if (theModifier != 1.0f) {
                    if (theModifier > 1.0f) {
                        theModifier = theModifier * theDamage;
                        if (theModifier < theDamage + 1.0f)
                            theDamage = theDamage + 1.0f;
                        else
                            theDamage = theModifier;
                    } else if (theModifier < 1.0f) {
                        theModifier = theModifier * theDamage;
                        if (theModifier > theDamage - 1.0f)
                            theDamage = theDamage - 1.0f;
                        else
                            theDamage = theModifier;
                    }
                }
                if (theUnit->GetPlayer() == inUnit->GetPlayer())
                    theDamage = theClass->mFriendlyDamageFactor * theDamage;
                long theAmount = UMFloatToLong(theDamage);
                if (theAmount < 1)
                    theAmount = 1;
                long theHitPoints = theUnit->GetHitPoints();
                theUnit->TakeHit(inUnit, theAmount, inUnit->GetPlayer()->GetPlayerID(), 1);
                if (theUnit->GetHitPoints() <= 0)
                    inUnit->mExperience++;
                if (theClass->GetCategory() == kUnitCategoryLandCitizen || theHitPoints == 0 || theUnit->GetHitPoints() != 0
                    || theUnit->GetUnitClass()->GetCategory() != kUnitCategoryLand || theUnit->mResourceType != kResourceFood)
                    continue;
                long theRemaining = UMCeil(theUnit->mResourceAmount * 0.25f);
                if (theUnit->mResourceAmount != theRemaining)
                    theUnit->mResourceAmount = theRemaining;
            }
        }
    }
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x61de61
// Applies inUnit's hit on inTarget: splash damage, then the direct damage, the target's reaction and the kill count
// (the volcano projectile only plays its effect)
// Damage comes from the player's upgrade of the weapon class: the to-hit factor times the damage less the armour, the height factor's at least one point more or
// less; against an own or allied unit nothing, or a tenth (rounded up) for herd animals
// port: theRadius, theHit are doubles: the original keeps them on the x87 stack, unrounded
// DEVIATION (AoC as a mod): opened for override: an expansion deals a hit's damage by its own rule (Art of Conquest:
// more from a cloaked attacker, a capital ship's special weapon, the target's class told)
EE_OVERRIDABLE(simulation)
void EEUnitClass::ApplyHit(EEComplexUnit* inUnit, EEUnit* inTarget)
{
    EEComplexUnit* theTarget = NULL;
    EEGraphicEffect* theEffect = NULL;
    if (inTarget != NULL)
        theTarget = inTarget->GetComplexUnit();
    if (inUnit->mUnitClass->GetUnitType() == kUnitTypeVolcanoProjectile && theTarget != NULL && theTarget->GetEffect(3, theEffect)) {
        if (theEffect != NULL)
            gEffectManager->CreateUnitEffect(theTarget, theEffect, NULL, false, 0, 0);
        return;
    }
    EEUnitClass* theClass = inUnit->mLauncherClass == NULL ? this : inUnit->mLauncherClass;
    EEUnitClassUpgrade* theUpgrade = inUnit->mPlayer->GetUpgrade(theClass->mUnitType);
    float theDamage = theUpgrade->GetAttack();
    double theRadius = theUpgrade->mAreaEffect;
    if (theRadius != 0.0f)
        this->ApplyAreaDamage(inUnit, theRadius, theDamage, theClass->mAmmoType, theClass->mWeapon, inTarget);
    if (inTarget == NULL)
        return;
    long theHitPoints = inTarget->mHitPoints;
    double theHit;
    if (theDamage > 0.0f) {
        long theTargetPlayer = inTarget->mPlayer->GetPlayerID();
        long theUnitPlayer = inUnit->mPlayer->GetPlayerID();
        float theFactor = gWeaponToHitFactors[inTarget->mUnitClass->mWeapon][theClass->mWeapon];
        theHit = gToHitTable.GetAttackFactor(theClass->mAmmoType, inTarget->GetUnitClass(), theUnitPlayer, theTargetPlayer)
                 * theFactor;
    } else {
        theHit = 0.0f;
    }
    if (theHit <= 0.0f)
        return;
    theDamage = theHit * theDamage - inTarget->mStats->mArmor[theClass->mWeapon];
    float theModifier = this->GetElevationFactor(inUnit, inTarget->GetComplexUnit());
    if (theModifier != 1.0f) {
        if (theModifier > 1.0f) {
            theModifier = theModifier * theDamage;
            if (theModifier >= theDamage + 1.0f)
                theDamage = theModifier;
            else
                theDamage = theDamage + 1.0f;
        } else if (theModifier < 1.0f) {
            theModifier = theModifier * theDamage;
            if (theModifier <= theDamage - 1.0f)
                theDamage = theModifier;
            else
                theDamage = theDamage - 1.0f;
        }
    }
    long theAmount = UMFloatToLong(theDamage);
    if (theAmount < 1)
        theAmount = 1;
    if (inTarget->mPlayer == inUnit->mPlayer || inUnit->mPlayer->mEnemies[inTarget->mPlayer->GetPlayerID()] == 0) {
        if (inUnit->mHerd != NULL)
            theAmount = UMCeil(theAmount * k447AE4);
        else
            theAmount = 0;
    }
    // DEVIATION (AoC as a mod): the hook damage_dealt (ee/EEModEvents.h): a mod may change the hit's damage
    if (gModHandlers[kModEventDamageDealt] != NULL)
        theAmount = EEModAskDamageDealt(inUnit, inTarget, theAmount);
    inTarget->TakeHit(inUnit, theAmount, inUnit->mPlayer->GetPlayerID(), 1);
    if (inTarget->mHitPoints <= 0)
        inUnit->mExperience++;
    if (theAmount <= 0 || theClass->mCategory == kUnitCategoryLandCitizen || theTarget == NULL || theHitPoints == 0 || theTarget->mHitPoints != 0
        || theTarget->mUnitClass->mCategory != kUnitCategoryLand || theTarget->mResourceType != kResourceFood)
        return;
    long theRemaining = UMFloatToLong(theTarget->mResourceAmount * 0.25f);
    if (theTarget->mResourceAmount != theRemaining)
        theTarget->mResourceAmount = theRemaining;
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x61e11c
// Fires one shot of inUnit's attack (a direct hit or a projectile), then plays the muzzle effects, uses up ammunition
// and moves to the next weapon tag point
// The shot's target and drop point come from EEFindDropLocation; a direct shot checks the line for a blocker
// (EEIsLineToUnitBlocked: a friendly blocker only flashes, an enemy one takes the hit, open ground gets a puff); a
// projectile class launches by its turret parts
// DEVIATION (AoC as a mod): opened for override: an expansion fires a unit's shot by its own rules (Art of Conquest:
// reload variation, missile bases, special attacks)
EE_OVERRIDABLE(simulation)
void EEUnitClass::FireShot(EEComplexUnit* inUnit)
{
    GE3DPoint thePoint;
    EEUnit* theBlocker = NULL;
    EEModel* theModel = inUnit->GetModel();
    long theBlockX = 0;
    long theBlockY = 0;
    unsigned long theCount;
    theCount = theModel->mTagPoints[inUnit->GetAnimation()] != NULL ? theModel->mTagPoints[inUnit->GetAnimation()]->GetNumTagPoints() : 0;
    unsigned long theNext = 0;
    // DEVIATION (Age of AI, 2026-12-10): the two stores through StartReloadTimer (opened for override)
    if (inUnit->mReloadTimer == 0)
        inUnit->StartReloadTimer(inUnit->mStats->mReloadTime);
    if (inUnit->mStats->mCanFireOverWalls && inUnit->mIsFiringHigh)
        inUnit->StartReloadTimer(UMFloatToLong(inUnit->mReloadTimer * 1.5f));
    EEUnit* theTarget;
    EEFindDropLocation(inUnit, &theTarget, &thePoint, NULL);
    if (this->mProjectileClass == NULL) {
        if (inUnit->mStats->mRange > 1.0f && theTarget != NULL && !inUnit->mStats->mCanFireOverWalls &&
            EEIsLineToUnitBlocked(inUnit, theTarget, &theBlocker, &theBlockX, &theBlockY)) {
            if (theBlocker != NULL) {
                theTarget = theBlocker;
                if (theBlocker->mPlayer == inUnit->mPlayer ||
                    inUnit->mPlayer->mEnemies[theBlocker->mPlayer->GetPlayerID()] == 0) {
                    if (theBlocker->mUnitClass->mImpactSparksEffect != NULL)
                        gWorld.GetEffectManager()->CreateUnitEffect(theBlocker, theBlocker->mUnitClass->mImpactSparksEffect, NULL, 0, 0, 0);
                } else {
                    this->ApplyHit(inUnit, theTarget);
                }
            } else {
                GE3DPoint theSpot((float)theBlockX + 0.5f, (float)theBlockY + 0.5f,
                                  gWorld.mMap->GetTile(theBlockX, theBlockY)->mHeight);
                gWorld.GetEffectManager()->CreatePlacedEffect(theSpot, EEGraphicEffect::Get(kGraphicEffectImpactSparks), NULL);
            }
        } else {
            this->ApplyHit(inUnit, theTarget);
        }
    } else {
        if (theModel->mTurretParts.size() == 0)
            this->LaunchShot(inUnit, theTarget, thePoint, NULL);
        else
            this->LaunchFromTurret(inUnit, theTarget, thePoint);
    }
    // DEVIATION (AoC as a mod): the hook shot_fired (ee/EEModEvents.h)
    if (gModHandlers[kModEventShotFired] != NULL)
        EEModAnnounceShotFired(inUnit, theTarget);
    if (theCount != 0) {
        if (this->mMuzzleFlashEffect != NULL)
            gWorld.GetEffectManager()->CreateUnitEffect(inUnit, this->mMuzzleFlashEffect, NULL, 0, 0, 0);
        if (this->mShotEffect != NULL) {
            if (theTarget != NULL)
                gWorld.GetEffectManager()->CreateEffectBetweenUnits(inUnit, theTarget, this->mShotEffect, NULL);
            else
                gWorld.GetEffectManager()->CreateEffect(inUnit, thePoint, this->mShotEffect, NULL, 0);
        }
    }
    if (this->mUsesAmmunition) {
        if (inUnit->mAmmunition > 1) {
            inUnit->SetAmmunition(inUnit->mAmmunition - 1);
        } else {
            inUnit->SetAmmunition(0);
            inUnit->SetFlightTime(0);
        }
    }
    if (theCount != 0)
        theNext = (inUnit->mWeaponTagPoint + 1) % theCount;
    if (inUnit->mWeaponTagPoint != theNext)
        inUnit->mWeaponTagPoint = theNext;
}
#endif   // EE_AOC

// FUNCTION: EXE 0x631723
// Returns whether units of this class may board a container of inClass (transport, fortress, carrier, airport ...)
bool EEUnitClass::CanEnter(EEUnitClass* inClass)
{
    // the role enters_navy_yards: the original read mCanEnterNavyYards, which Art of Conquest's class ctor sets for
    // one unit type; a planet spaceship enters a space building: Art of Conquest named both unit types
    return (this->mCanEnterAirTransports && inClass->mCategory == kUnitCategoryHelicopterTransport) || (this->mCanEnterLandTransports && inClass->mCategory == kUnitCategoryLandTransport) ||
           (this->mCanEnterSeaTransports && inClass->mCategory == kUnitCategoryNavalTransport) || (this->mCanEnterSpaceTransports && inClass->mCategory == kUnitCategorySpaceTransport) ||
           (this->mCanEnterFortresses && inClass->mCategory == kUnitCategoryFortress) || (this->mCanEnterCarriers && inClass->mAIKind == kAIKindAircraftCarrier) ||
           (this->mCanEnterAirports && inClass->mUnitType == kUnitTypeAirport) || (this->HasRole(kUnitRoleEntersNavyYards) && inClass->mUnitType == kUnitTypeNavyYard) ||   // DEVIATION (AoC as a mod)
           (this->mCategory == kUnitCategoryPlanetSpaceship && inClass->mCategory == kUnitCategorySpaceBuilding);
}

// FUNCTION: EXE 0x6317d7
// Returns whether the class is in the unit set of the calamity flag (plague, leprosy, fire, AE damage, mind control)
bool EEUnitClass::IsAffectedByCalamity(unsigned long inFlag)
{
    bool theResult = false;
    EECalamityClass* theClass = NULL;
    switch (inFlag) {
    case 1:
        theClass = USingleton<EECalamityManager>::GetInstance()->GetCalamityClass(kCalamityPlague);
        break;
    case 2:
        theClass = USingleton<EECalamityManager>::GetInstance()->GetCalamityClass(kCalamityLeprosy);
        break;
    case 4:
        theClass = USingleton<EECalamityManager>::GetInstance()->GetCalamityClass(kCalamityFire);
        break;
    case 8:
        theClass = USingleton<EECalamityManager>::GetInstance()->GetCalamityClass(kCalamityAEExtraDamage);
        break;
    case 0x10:
        theClass = USingleton<EECalamityManager>::GetInstance()->GetCalamityClass(kCalamityAEMindControl);
        break;
    }
    if (theClass != NULL) {
        EEUnitSet* theSet = gUnitSetManager.GetSet(theClass->GetUnitSet());
        if (theSet != NULL && theSet->Contains(this->mUnitType))
            theResult = true;
        else
            theResult = false;
    }
    return theResult;
}

// FUNCTION: EXE 0x63187a
// Returns the high-ground damage factor of a land attacker (or a projectile's launcher) on a land unit or building
// port: theResult, theDifference are doubles: the original keeps them on the x87 stack, unrounded
double EEUnitClass::GetElevationFactor(EEComplexUnit* inUnit, EEComplexUnit* inTarget)
{
    long theCategory = this->mCategory;
    long theTargetCategory = inTarget->mUnitClass->mCategory;
    bool theOwnHeight;
    if (theCategory == kUnitCategoryProjectile || theCategory == kUnitCategoryBomb || theCategory == kUnitCategoryMissile || theCategory == kUnitCategoryTorpedo) {
        theCategory = inUnit->mLauncherClass->mCategory;
        theOwnHeight = false;
    } else
        theOwnHeight = true;
    bool theIsLand = theCategory == kUnitCategoryLand || theCategory == kUnitCategoryLandCitizen;
    bool theIsTarget = theTargetCategory == kUnitCategoryLand || theTargetCategory == kUnitCategoryLandCitizen ||
                       theTargetCategory == kUnitCategoryLandPriest || theTargetCategory == kUnitCategoryLand15 ||
                       theTargetCategory == kUnitCategoryLandMilitaryHero || theTargetCategory == kUnitCategoryLandTransport || theTargetCategory == kUnitCategoryFortress ||
                       (inTarget->mUnitClass->IsBuilding() && inTarget->mUnitClass->IsLandBuilding());   // DEVIATION (AoC as a mod): a land building by its class kind (the original named the categories)
    double theResult;
    if (theIsLand && theIsTarget && inTarget != NULL) {
        double theDifference = (theOwnHeight ? inUnit->mPhysicalModel.GetLocation().GetZ() : inUnit->mHeight) -
                              inTarget->mPhysicalModel.GetLocation().GetZ();
        if (theDifference >= gWorldTable.GetFloatValue(53) * k447ADC) {
            float theBonus = inUnit->mPlayer->mHighGroundBonus;
            theResult = theBonus + gWorldTable.GetFloatValue(55);
        } else if (theDifference <= -(gWorldTable.GetFloatValue(54) * k447ADC))
            theResult = gWorldTable.GetFloatValue(56);
        else
            theResult = 1.0f;
    } else
        theResult = 1.0f;
    return theResult;
}

// FUNCTION: EXE 0x63198b
// Fills the AI's per-tile-kind passability flags for the unit or class (an air unit passes everything)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x61e60c)
void EEUnitClass::GetTerrainFlags(EEComplexUnit* inUnit, EECPASGFlags& outFlags)
{
    EEUnitSet* theSet = gUnitSetManager.GetSet(0x62);
    memset(outFlags.mFlags, 0, sizeof(outFlags.mFlags));
    if (!(this->mDomains & kMovementAir)) {
        // DEVIATION (AoC as a mod): the unit's own terrain (EEUnitClass::CanMoveOnTerrain) (here and in the tests
        // below)
        bool theWater = this->CanMoveOnTerrain(inUnit, 0xa);
        outFlags.mFlags[kAITileLand] = this->CanMoveOnTerrain(inUnit, 0);
        outFlags.mFlags[kAITileShallowsShore] = theWater;
        outFlags.mFlags[kAITileShallowsNearShore] = theWater;
        outFlags.mFlags[kAITileShallows] = theWater;
        outFlags.mFlags[kAITileCliff] = this->CanMoveOnTerrain(inUnit, 9);
        outFlags.mFlags[kAITileWater] = this->CanMoveOnTerrain(inUnit, 1);
        if (this->CanMoveOnTerrain(inUnit, 1)) {
            outFlags.mFlags[kAITileShore] = this->mWaterKind != 1 && this->mWaterKind != 2;
            outFlags.mFlags[kAITileShallowsShore] = theWater && this->mWaterKind != 1 && this->mWaterKind != 2;
            outFlags.mFlags[kAITileNearShore] = this->mWaterKind != 2;
            outFlags.mFlags[kAITileShallowsNearShore] = theWater && this->mWaterKind != 2;
        }
        if (inUnit != NULL)
            outFlags.mFlags[kAITileForest] = (inUnit->mStats->mTerrainMask >> 14) & 1;
        else if (this->mCanCrossForest)
            outFlags.mFlags[kAITileForest] = true;
        if (theSet->Contains(this->mUnitType))
            outFlags.mFlags[kAITileGate] = true;
    } else
        memset(outFlags.mFlags, 1, sizeof(outFlags.mFlags));
    outFlags.mFlags[kAITileSpace] = this->CanMoveOnTerrain(inUnit, 0xc);
}

// FUNCTION: EXE 0x634ad8
// Returns whether the unit (by its stats) or the class may move on a terrain type
// DEVIATION (AoC as a mod): Art of Conquest's function, in both games: the unit's own terrain (its player's copy of
// the class, EEUnitClassUpgrade::mTerrainMask) or the class's
bool EEUnitClass::CanMoveOnTerrain(EEUnit* inUnit, long inTerrainType)
{
    bool theResult;
    if (inUnit != NULL)
        theResult = (inUnit->mStats->mTerrainMask & (1 << inTerrainType)) != 0;
    else
        theResult = this->mTerrainTypes[inTerrainType];
    return theResult;
}

// FUNCTION: EXE 0x631ad2
// Computes the volume, pan and pitch of a sound played at the unit's position
void EEUnitClass::GetSoundParameters(EEUnit* inUnit, EESoundObject* inSound, float* outVolume, float* outPan,
                            float* outPitch)
{
    GE3DPoint theLocation;
    EEComplexUnit* theOwner = inUnit->GetComplexUnit();
    if (theOwner != NULL) {
        theLocation.SetX(theOwner->mPhysicalModel.GetLocation().GetX());
        theLocation.SetY(theOwner->mPhysicalModel.GetLocation().GetY());
        theLocation.SetZ(theOwner->mPhysicalModel.GetLocation().GetZ());
    } else {
        theLocation.SetX((float)inUnit->GetTileX());
        theLocation.SetY((float)inUnit->GetTileY());
        theLocation.SetZ(inUnit->mTile->mHeight);
    }
    EEComputeSoundParameters(inSound != NULL ? inSound->mVolume : 1.0f, theLocation, *outVolume, *outPan, *outPitch,
                             kSoundDistanceFactor);
}

// FUNCTION: EXE 0x63241c
// Creates a unit of the class for a player at a tile's centre with a heading, grounded when a map is given, and
// queues it in the player's pending units
EEUnit* EEUnitClass::CreateUnitAtTile(EEPlayer* inPlayer, long inX, long inY, EEMap* inMap, float inHeading)
{
    GETransformation theTransformation;
    GE3DPoint thePoint((float)(unsigned long)inX + 0.5f, (float)(unsigned long)inY + 0.5f, 0.0f);
    GE3DPoint theGround;
    float thePitch = 0.0f;
    float theRoll = 0.0f;
    float theZ = 0.0f;
    EEUnit* theUnit;
    if (this->mIsComplex == 0 && this->mUnitType != kUnitTypePathPoint) {
        theUnit = EEUnit::Create(this, inX, inY, inPlayer);
        if (inMap != NULL)
            this->SimpleUnitCreated(theUnit);
    } else {
        theTransformation.SetX(thePoint.GetX());
        theTransformation.SetY(thePoint.GetY());
        theTransformation.SetZ(0.0f);
        if (inMap != NULL) {
            inMap->GetGroundPoint(thePoint, theGround);
            this->GroundLocation(theGround);
            theTransformation.SetX(theGround.GetX());
            theTransformation.SetY(theGround.GetY());
            theTransformation.SetZ(theGround.GetZ());
            if (this->mCategory != kUnitCategoryBuilding && this->mCategory != kUnitCategoryMiningBuilding && this->mCategory != kUnitCategoryGate && this->mCategory != kUnitCategoryFortress) {
                theTransformation.SetOrientationYPR(inHeading, 0.0f, 0.0f);
                if (this->mPitchesWithTerrain)
                    thePitch = inMap->GetTerrainPitch(theTransformation);
                if (this->mRollsWithTerrain)
                    theRoll = inMap->GetTerrainRoll(theTransformation);
                theTransformation.SetOrientationYPR(inHeading, thePitch, theRoll);
            }
        }
        unsigned long theGoalCount = this->GetNumGoalQueues();
        if (inMap != NULL) {
            theZ = theTransformation.GetZ();
            this->LevelGround(&inMap->mTerrainMesh, inX, inY, &theZ);
            theTransformation.SetZ(theZ);
        }
        EEComplexUnit* theComplexUnit = EEComplexUnit::Create(this, theTransformation, inPlayer, theGoalCount);
        theUnit = theComplexUnit;
        if (inMap != NULL)
            this->UnitCreated(theComplexUnit);
    }
    {
        RTSUnit* theEntry = theUnit;
        inPlayer->mPendingUnits.push_back(theEntry);
        theEntry->Reference();
    }
    ++this->mNumUnits;
    theUnit->Dereference();
    return theUnit;
}

// FUNCTION: EXE 0x6325fd
// Creates a unit of the class for a player at a map point with a heading, grounded when a map is given, and queues it
// in the player's pending units
EEUnit* EEUnitClass::CreateUnitAtPoint(EEPlayer* inPlayer, float inX, float inY, EEMap* inMap, float inHeading)
{
    GETransformation theTransformation;
    GE3DPoint thePoint(inX, inY, 0.0f);
    GE3DPoint theGround;
    float thePitch = 0.0f;
    float theRoll = 0.0f;
    float theZ = 0.0f;
    unsigned long theX = UMFloorUnsigned(inX);
    unsigned long theY = UMFloorUnsigned(inY);
    EEUnit* theUnit;
    if (this->mIsComplex == 0 && this->mUnitType != kUnitTypePathPoint) {
        theUnit = EEUnit::Create(this, theX, theY, inPlayer);
        if (inMap != NULL)
            this->SimpleUnitCreated(theUnit);
    } else {
        theTransformation.SetX(thePoint.GetX());
        theTransformation.SetY(thePoint.GetY());
        theTransformation.SetZ(thePoint.GetZ());
        if (inMap != NULL) {
            inMap->GetGroundPoint(thePoint, theGround);
            this->GroundLocation(theGround);
            theTransformation.SetX(theGround.GetX());
            theTransformation.SetY(theGround.GetY());
            theTransformation.SetZ(theGround.GetZ());
            if (this->mCategory != kUnitCategoryBuilding && this->mCategory != kUnitCategoryMiningBuilding && this->mCategory != kUnitCategoryGate && this->mCategory != kUnitCategoryFortress) {
                theTransformation.SetOrientationYPR(inHeading, 0.0f, 0.0f);
                if (this->mPitchesWithTerrain)
                    thePitch = inMap->GetTerrainPitch(theTransformation);
                if (this->mRollsWithTerrain)
                    theRoll = inMap->GetTerrainRoll(theTransformation);
                theTransformation.SetOrientationYPR(inHeading, thePitch, theRoll);
            }
        }
        unsigned long theGoalCount = this->GetNumGoalQueues();
        if (inMap != NULL) {
            theZ = theTransformation.GetZ();
            this->LevelGround(&inMap->mTerrainMesh, theX, theY, &theZ);
            theTransformation.SetZ(theZ);
        }
        EEComplexUnit* theComplexUnit = EEComplexUnit::Create(this, theTransformation, inPlayer, theGoalCount);
        theUnit = theComplexUnit;
        if (inMap != NULL)
            this->UnitCreated(theComplexUnit);
    }
    {
        RTSUnit* theEntry = theUnit;
        inPlayer->mPendingUnits.push_back(theEntry);
        theEntry->Reference();
    }
    ++this->mNumUnits;
    theUnit->Dereference();
    return theUnit;
}

// FUNCTION: EXE 0x6327ff
// Creates a unit of the class at a transformation for a player and adds it to the world (an airport gets its runways)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x61eb9d)
EEUnit* EEUnitClass::CreateUnitAt(GETransformation& inTransformation, long inPlayer, bool inIsFoundation, EEUnit* inCreator)
{
    GETransformation theTransformation(inTransformation);
    float theZ = 0.0f;
    EEComplexUnit* theComplexUnit = NULL;
    EEPlayer* thePlayer = ::gWorld.mPlayers[inPlayer];
    long theY;
    long theX;
    EEUnit* theUnit;
    if (!this->IsLandBuilding() && !gFreeCamera)
        thePlayer->CheckButtonsPreloaded(this->mUnitType);
    if (this->mIsComplex != 1 && this->mUnitType != kUnitTypePathPoint) {
        theX = UMFloor(theTransformation.GetX());
        theY = UMFloor(theTransformation.GetY());
        theUnit = EEUnit::Create(this, theX, theY, thePlayer);
        this->SimpleUnitCreated(theUnit);
    } else {
        unsigned long theID = this->GetNumGoalQueues();
        theX = UMFloor(theTransformation.GetX());
        theY = UMFloor(theTransformation.GetY());
        theZ = theTransformation.GetZ();
        this->LevelGround(&::gWorld.mMap->mTerrainMesh, theX, theY, &theZ);
        theTransformation.SetZ(theZ);
        theUnit = theComplexUnit = EEComplexUnit::Create(this, theTransformation, thePlayer, theID);
        this->UnitCreated(theComplexUnit);
        // DEVIATION (AoC as a mod): the role orbits_planet (Art of Conquest named the unit types)
        if ((this->mDomains & kMovementAir) || this->HasRole(kUnitRoleOrbitsPlanet))
            theComplexUnit->mPlanetID = EEGetLandContinentOf(theComplexUnit);
        theComplexUnit->FnE123D();
    }
    if (!inIsFoundation)
        thePlayer->LoadUnitClassMedia(this->mUnitType);
    theUnit->LoadMedia(inIsFoundation);
    {
        RTSUnit* theEntry = theUnit;
        thePlayer->mPendingUnits.push_back(theEntry);
        theEntry->Reference();
    }
    ::gWorld.AddUnitEntry(theUnit, inCreator);
    if (this->mUnitType == kUnitTypeAirport)
        this->CreateRunways(theComplexUnit, thePlayer, inIsFoundation);
    if (this->mAttachedEffect != NULL)
        gEffectManager->CreateUnitEffect(theUnit, this->mAttachedEffect, NULL, 1, 0, 0);
    this->mNumUnits++;
    theUnit->Dereference();
    return theUnit;
}

// FUNCTION: EXE 0x6329f7
// Creates a unit of the class at a tile for a player (yaw pi) and adds it to the world (an airport gets its runways)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x61ed60)
EEUnit* EEUnitClass::CreateUnit(long inX, long inY, long inPlayer, bool inIsFoundation, EEUnit* inCreator)
{
    GETransformation theTransformation;
    EEMap* theMap = ::gWorld.mMap;
    GE3DPoint thePoint((float)inX, (float)inY, 0.0f);
    GE3DPoint theGround;
    float thePitch = 0.0f;
    float theRoll = 0.0f;
    float theZ = 0.0f;
    EEComplexUnit* theComplexUnit = NULL;
    if (inX != -10000 && inY != -10000) {
        thePoint.SetX(thePoint.GetX() + 0.5f);
        thePoint.SetY(thePoint.GetY() + 0.5f);
    }
    EEPlayer* thePlayer = ::gWorld.mPlayers[inPlayer];
    if (!this->IsLandBuilding() && !gFreeCamera)
        thePlayer->CheckButtonsPreloaded(this->mUnitType);
    EEUnit* theUnit;
    if (this->mIsComplex == 0 && this->mUnitType != kUnitTypePathPoint) {
        theUnit = EEUnit::Create(this, inX, inY, thePlayer);
        this->SimpleUnitCreated(theUnit);
    } else {
        ::gWorld.mMap->GetGroundPoint(thePoint, theGround);
        theTransformation.SetX(theGround.GetX());
        theTransformation.SetY(theGround.GetY());
        theTransformation.SetZ(theGround.GetZ());
        if (this->mCategory != kUnitCategoryBuilding && this->mCategory != kUnitCategoryMiningBuilding && this->mCategory != kUnitCategoryGate && this->mCategory != kUnitCategoryFortress) {
            theTransformation.SetOrientationYPR(3.1415927f, 0.0f, 0.0f);
            if (this->mPitchesWithTerrain)
                thePitch = theMap->GetTerrainPitch(theTransformation);
            if (this->mRollsWithTerrain)
                theRoll = theMap->GetTerrainRoll(theTransformation);
            theTransformation.SetOrientationYPR(3.1415927f, thePitch, theRoll);
        }
        unsigned long theGoalCount = this->GetNumGoalQueues();
        theZ = theTransformation.GetZ();
        this->LevelGround(&::gWorld.mMap->mTerrainMesh, inX, inY, &theZ);
        theTransformation.SetZ(theZ);
        theUnit = theComplexUnit = EEComplexUnit::Create(this, theTransformation, thePlayer, theGoalCount);
        this->UnitCreated(theComplexUnit);
        // DEVIATION (AoC as a mod): the role orbits_planet (Art of Conquest named the unit types)
        if ((this->mDomains & kMovementAir) || this->HasRole(kUnitRoleOrbitsPlanet))
            theComplexUnit->mPlanetID = EEGetLandContinentOf(theComplexUnit);
        theComplexUnit->FnE123D();
        theComplexUnit->mOrientation = GEOrientation(3.1415927f, thePitch, theRoll);
    }
    if (!inIsFoundation)
        thePlayer->LoadUnitClassMedia(this->mUnitType);
    theUnit->LoadMedia(inIsFoundation);
    {
        RTSUnit* theEntry = theUnit;
        thePlayer->mPendingUnits.push_back(theEntry);
        theEntry->Reference();
    }
    ::gWorld.AddUnitEntry(theUnit, inCreator);
    if (this->mUnitType == kUnitTypeAirport)
        this->CreateRunways(theComplexUnit, thePlayer, inIsFoundation);
    if (this->mAttachedEffect != NULL)
        gEffectManager->CreateUnitEffect(theUnit, this->mAttachedEffect, NULL, 0, 0, 0);
    ++this->mNumUnits;
    theUnit->Dereference();
    return theUnit;
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x61efd9
// Plants the player's farms on the free plots of the 3x3 grid around the unit, each with one hit point
// DEVIATION (AoC as a mod): opened for override: an expansion replants a granary's farms by its own rule (Art of
// Conquest: the player's farm type, the robotic farm's pieces turned as wall pieces)
EE_OVERRIDABLE(simulation)
void EEUnitClass::ReplantFarm(EEComplexUnit* inUnit, EEPlayer* inPlayer)
{
    EEUnitClass* theClass = gUnitClassTable[kUnitTypeFarm];
    long theCenterX = inUnit->GetTileX();
    long theCenterY = inUnit->GetTileY();
    long theSize = theClass->mTileSize;
    long thePlayerID = inPlayer->GetPlayerID();
    if (!inPlayer->CanProduce(theClass->GetTechnology(), 0x20, 1, false, 3, NULL))
        return;
    long theOffset = 0;
    switch (theSize) {
    case 1: theOffset = 1; break;
    case 2: theOffset = 2; break;
    case 3: theOffset = 3; break;
    case 4: theOffset = 4; break;
    case 5: theOffset = 10; break;
    }
    long theLeft = theCenterX - theOffset;
    long theX = theLeft;
    long theY = theOffset + theCenterY;
    for (long theRow = 0; theRow < 9; theRow += 3) {
        for (long theColumn = 0; theColumn < 3; theColumn++) {
            if ((theX != theCenterX || theY != theCenterY) &&
                EEPlayerBlockTakes(inPlayer, kUnitTypeFarm, theX, theY, theSize, theSize, 0)) {
                EEUnit* theWall = theClass->CreateUnit(theX, theY, thePlayerID, false, NULL);
                theWall->SetHitPoints(1);
                theWall->MoveTo(theX, theY, true);
            }
            theX += theSize;
        }
        theY -= theSize;
        theX = theLeft;
    }
}
#endif   // EE_AOC

// FUNCTION: EXE 0x632e4a
// Builds the airport's three runway pieces in its facing direction on levelled ground and links them to it
void EEUnitClass::CreateRunways(EEComplexUnit* inUnit, EEPlayer* inPlayer, bool inIsFoundation)
{
    // Original 0x563a6c is entry 0xf0 of the genuine complete unit-class table.
    long theHeading = inUnit->mFacing;
    long theX = inUnit->GetTileX();
    long theY = inUnit->GetTileY();
    long theSize = this->GetTileSize();
    EEUnitClass* theClass = gUnitClassTable[kUnitTypeAirportRunway];
    long thePlayer = inPlayer->GetPlayerID();
    EEComplexUnit* theFirst;
    EEComplexUnit* theSecond;
    EEComplexUnit* theThird;
    switch (theHeading) {
    case 0:
        EEUnitClass::LevelRunwayPosY(inUnit);
        theY += theSize;
        theFirst = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, inUnit)->mComplexUnit;
        theY += theSize;
        theSecond = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, theFirst)->mComplexUnit;
        theThird = theClass->CreateUnit(theX, theY + theSize, thePlayer, inIsFoundation, theSecond)->mComplexUnit;
        break;
    case 1:
        EEUnitClass::LevelRunwayNegY(inUnit);
        theY -= theSize;
        theFirst = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, inUnit)->mComplexUnit;
        theY -= theSize;
        theSecond = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, theFirst)->mComplexUnit;
        theThird = theClass->CreateUnit(theX, theY - theSize, thePlayer, inIsFoundation, theSecond)->mComplexUnit;
        break;
    case 2:
        EEUnitClass::LevelRunwayPosX(inUnit);
        theX += theSize;
        theFirst = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, inUnit)->mComplexUnit;
        theX += theSize;
        theSecond = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, theFirst)->mComplexUnit;
        theThird = theClass->CreateUnit(theX + theSize, theY, thePlayer, inIsFoundation, theSecond)->mComplexUnit;
        break;
    default:
        EEUnitClass::LevelRunwayNegX(inUnit);
        theX -= theSize;
        theFirst = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, inUnit)->mComplexUnit;
        theX -= theSize;
        theSecond = theClass->CreateUnit(theX, theY, thePlayer, inIsFoundation, theFirst)->mComplexUnit;
        theThird = theClass->CreateUnit(theX - theSize, theY, thePlayer, inIsFoundation, theSecond)->mComplexUnit;
        break;
    }
    theThird->LinkPart(theSecond);
    theSecond->LinkPart(theFirst);
    theFirst->LinkPart(inUnit);
    theFirst->SetFacing(theHeading);
    theSecond->SetFacing(theHeading);
    theThird->SetFacing(theHeading);
    gCameraFollowing = false;
}

// FUNCTION: EXE 0x63302d
// Flattens the ground on the +X side of the airport (four airport lengths) to the airport tile's height
void EEUnitClass::LevelRunwayPosX(EEComplexUnit* inUnit)
{
    long theSize = inUnit->mUnitClass->mTileSize;
    long theY = inUnit->GetTileY();
    EEMap* theMap = ::gWorld.mMap;
    long theLength = theSize * 4;
    long theX = inUnit->GetTileX();
    if (theMap == NULL)
        return;
    EEMapTile* theTile = theMap->GetTile(theX, theY);
    if (theTile == NULL)
        return;
    float theHeight = theTile->mHeight;
    long y;
    for (y = theY; y <= theY + theSize; y++)
        for (long x = theX; x <= theX + theLength; x++)
            theMap->mTerrainMesh.SetZ(x, y, theHeight);
    for (y = theY; y < theY + theSize; y++)
        for (long x = theX; x < theX + theLength; x++)
            theMap->GetTile(x, y)->mHeight = theHeight;
}

// FUNCTION: EXE 0x633122
// Flattens the ground on the +Y side of the airport (four airport lengths) to the airport tile's height
void EEUnitClass::LevelRunwayPosY(EEComplexUnit* inUnit)
{
    long theSize = inUnit->mUnitClass->mTileSize;
    long theX = inUnit->GetTileX();
    EEMap* theMap = ::gWorld.mMap;
    long theY = inUnit->GetTileY();
    if (theMap == NULL)
        return;
    EEMapTile* theTile = theMap->GetTile(theX, theY);
    if (theTile == NULL)
        return;
    float theHeight = theTile->mHeight;
    long y;
    for (y = theY; y <= theY + theSize * 4; y++)
        for (long x = theX; x <= theX + theSize; x++)
            theMap->mTerrainMesh.SetZ(x, y, theHeight);
    for (y = theY; y < theY + theSize * 4; y++)
        for (long x = theX; x < theX + theSize; x++)
            theMap->GetTile(x, y)->mHeight = theHeight;
}

// FUNCTION: EXE 0x633210
// Flattens the ground on the -Y side of the airport (three lengths, to its first row) to the airport's height
void EEUnitClass::LevelRunwayNegY(EEComplexUnit* inUnit)
{
    long theX = inUnit->GetTileX();
    EEMap* theMap = ::gWorld.mMap;
    long theSize = inUnit->mUnitClass->mTileSize;
    long theY = inUnit->GetTileY();
    if (theMap == NULL)
        return;
    EEMapTile* theTile = theMap->GetTile(theX, theY);
    if (theTile == NULL)
        return;
    float theHeight = theTile->mHeight;
    long theStart = theY - theSize * 3;
    long y;
    for (y = theStart; y <= theY + 1; y++)
        for (long x = theX; x <= theX + theSize; x++)
            theMap->mTerrainMesh.SetZ(x, y, theHeight);
    for (y = theStart; y < theY + 1; y++)
        for (long x = theX; x < theX + theSize; x++)
            theMap->GetTile(x, y)->mHeight = theHeight;
}

// FUNCTION: EXE 0x633306
// Flattens the ground on the -X side of the airport (three lengths, to its first column) to the airport's height
void EEUnitClass::LevelRunwayNegX(EEComplexUnit* inUnit)
{
    long theSize = inUnit->mUnitClass->mTileSize;
    long theY = inUnit->GetTileY();
    EEMap* theMap = ::gWorld.mMap;
    long theLength = theSize * 3;
    long theX = inUnit->GetTileX();
    if (theMap == NULL)
        return;
    EEMapTile* theTile = theMap->GetTile(theX, theY);
    if (theTile == NULL)
        return;
    float theHeight = theTile->mHeight;
    long y;
    for (y = theY; y <= theY + theSize; y++)
        for (long x = theX - theLength; x <= theX + 1; x++)
            theMap->mTerrainMesh.SetZ(x, y, theHeight);
    for (y = theY; y < theY + theSize; y++)
        for (long x = theX - theLength; x < theX + 1; x++)
            theMap->GetTile(x, y)->mHeight = theHeight;
}

// FUNCTION: EXE 0x6333fb
// Releases every unit class in the class table
void EEUnitClass::ReleaseUnitClasses()
{
    // DEVIATION (AoC as a mod): the class table's size (the original: 0x300; Art of Conquest's 0x367)
    for (unsigned long i = 0; i < gUnitClassTableSize; i++)
        EEUnitClass::ReleaseUnitClass(i);
}

// FUNCTION: EXE 0x633410
// Returns the unit a projectile hits: its attack target first, then the units of its region in storage order (walls,
// enemies); a hit on a non-target wall makes the launcher fire high
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x61f6a4): three projectiles of
// Art of Conquest's look no further than their target, a paratrooper bomber is not hit by its own kind's shot, a
// meteor hits buildings
// port: theHealth is a double: the original keeps it on the x87 stack, unrounded
EEUnit* EEUnitClass::FindImpactUnit(EEComplexUnit* inUnit)
{
    GE3DPoint thePosition;
    GE3DLine theLine;
    GEVector theDirection;
    EEUGAttackUnit* theAttack = dynamic_cast<EEUGAttackUnit*>(inUnit->mGoalState);
    EEComplexUnit* theResult = NULL;
    const GETransformation& theLocation = inUnit->mPhysicalModel.GetLocation();
    thePosition.SetX(theLocation.GetX());
    thePosition.SetY(theLocation.GetY());
    thePosition.SetZ(theLocation.GetZ());
    const GE3DPoint& theGoal = inUnit->mInitialContactLocation;
    theDirection.SetX(theGoal.GetX() - thePosition.GetX());
    theDirection.SetY(theGoal.GetY() - thePosition.GetY());
    theDirection.SetZ(theGoal.GetZ() - thePosition.GetZ());
    bool theSegment = theDirection.GetMagnitudeSquared() >
        inUnit->mPhysicalModel.GetScale() * inUnit->mPhysicalModel.GetScale();
    if (theSegment) {
        theLine.SetStart(thePosition);
        theLine.SetDirection(theDirection);
    }
    if (theAttack != NULL && theAttack->mTarget != NULL) {
        EEComplexUnit* theTarget = theAttack->mTarget->GetComplexUnit();
        if (theTarget != NULL && theTarget->mPhysicalModel.GetModel() != NULL) {
            if (inUnit->mPhysicalModel.GetLocation().DistanceSquaredTo(theTarget->mPhysicalModel.GetLocation()) <=
                (inUnit->GetStats()->GetScale() + theTarget->GetStats()->GetScale()) *
                (inUnit->GetStats()->GetScale() + theTarget->GetStats()->GetScale())) {
                unsigned long theLOD = theTarget->GetStats()->GetScale() < kLargeUnitScale ? 1 : 2;
                if (!(theTarget->mIsBuilt)) {
                    double theHealth = (float)theTarget->GetHitPoints() / (float)theTarget->GetStats()->mMaxHitPoints;
                    if (theHealth != 0.0f) {
                        if (theHealth < kMinConstructionScale)
                            theHealth = kMinConstructionScale;
                        if (inUnit->mPhysicalModel.Intersects(&theTarget->mPhysicalModel, theLine,
                            theSegment, theLOD, 1.0f, 1.0f, theHealth))
                            theResult = theTarget;
                    }
                } else {
                    if (inUnit->mPhysicalModel.Intersects(&theTarget->mPhysicalModel, theLine,
                        theSegment, theLOD, 1.0f, 1.0f, 1.0f))
                        theResult = theTarget;
                }
            }
        }
    }
    if (theResult == NULL) {
        if (inUnit->mUnitClass->GetUnitType() == kUnitTypeFlamingArrow || inUnit->mUnitClass->GetUnitType() == kUnitTypePilum ||
            inUnit->mUnitClass->GetUnitType() == kUnitTypeCpICBM)
            return theResult;
        RTSRegionTable<EEComplexUnit*>* theTable = ::gWorld.mMap->mUnitRegions;
        long theRegionX = inUnit->GetTileX() / theTable->mRegionSize;
        long theRegionY = inUnit->GetTileY() / theTable->mRegionSize;
        std::vector<EEComplexUnit*>* theRegion = theTable->GetRegion(theRegionX, theRegionY);
        if (theRegion == NULL)
            return theResult;
        unsigned long theCount = theRegion->size();
        for (unsigned long i = 0; i < theCount && theResult == NULL; ++i) {
            EEComplexUnit* theCandidate = (*theRegion)[i];
            // DEVIATION (AoC as a mod): the narrower test, what the original's wider one given no attacker (NULL) asks
            if (!EEUUGetIsUnitClassTargetable(theCandidate->mUnitClass) || theCandidate == inUnit->mOwner)
                continue;
            EEUnitClass* theClass = theCandidate->mUnitClass;
            if ((theClass->mIsParatrooperBomber && inUnit->mOwner->mUnitClass->mIsParatrooperBomber) ||
                theCandidate->mPhysicalModel.GetModel() == NULL)
                continue;
            unsigned long theLOD = 1;
            if (theCandidate->GetStats()->GetScale() >= kLargeUnitScale)
                theLOD = 2;
            if (theClass->mIsWall) {
                if (theCandidate->IsPassableBy(inUnit))
                    continue;
                EEComplexUnit* theGoalCarrier;
                if (theAttack != NULL && (theGoalCarrier = theAttack->mTarget->GetComplexUnit()) != 0) {
                    EEComplexUnit* theNext;
                    while ((theNext = theGoalCarrier->mPreviousPart) != 0)
                        theGoalCarrier = theNext;
                } else
                    theGoalCarrier = NULL;
                EEComplexUnit* theCarrier = theCandidate;
                while (theCarrier->mPreviousPart != NULL)
                    theCarrier = theCarrier->mPreviousPart;
                if (theGoalCarrier != theCarrier && inUnit->mOwner->GetStats()->mCanFireOverWalls && inUnit->mOwner->mIsFiringHigh)
                    continue;
                if (theCandidate->mIsBuilt) {
                    if (inUnit->mPhysicalModel.Intersects(&theCandidate->mPhysicalModel, theLine,
                        theSegment, theLOD, 1.0f, 1.0f, 1.0f))
                        theResult = theCandidate;
                } else {
                    double theHealth = (float)theCandidate->GetHitPoints() / (float)theCandidate->GetStats()->mMaxHitPoints;
                    if (theHealth == 0.0f)
                        continue;
                    if (theHealth < kMinConstructionScale)
                        theHealth = kMinConstructionScale;
                    if (inUnit->mPhysicalModel.Intersects(&theCandidate->mPhysicalModel, theLine,
                        theSegment, theLOD, 1.0f, 1.0f, theHealth))
                        theResult = theCandidate;
                }
            } else {
                if (theCandidate->GetPlayer() == inUnit->GetPlayer() ||
                    inUnit->GetPlayer()->mEnemies[theCandidate->GetPlayer()->GetPlayerID()] == 0 ||
                    theCandidate->GetHitPoints() <= 0 || theClass->mIsProjectile)
                    continue;
                unsigned long theCategory = theClass->GetCategory();
                if ((inUnit->mUnitClass->GetCategory() != kUnitCategoryBomb && inUnit->mUnitClass->GetUnitType() != kUnitTypeMeteor &&
                    (theCategory == kUnitCategoryBuilding || theCategory == kUnitCategoryBuilding19 || theCategory == kUnitCategoryMiningBuilding || theCategory == kUnitCategoryFortress)) ||
                    theClass->GetUnitType() == kUnitTypeResFish)
                    continue;
                if (theCandidate->mIsBuilt) {
                    if (inUnit->mPhysicalModel.Intersects(&theCandidate->mPhysicalModel, theLine,
                        theSegment, theLOD, 1.0f, 1.0f, 1.0f))
                        theResult = theCandidate;
                } else {
                    double theHealth = (float)theCandidate->GetHitPoints() / (float)theCandidate->GetStats()->mMaxHitPoints;
                    if (theHealth == 0.0f)
                        continue;
                    if (theHealth < kMinConstructionScale)
                        theHealth = kMinConstructionScale;
                    if (inUnit->mPhysicalModel.Intersects(&theCandidate->mPhysicalModel, theLine,
                        theSegment, theLOD, 1.0f, 1.0f, theHealth))
                        theResult = theCandidate;
                }
            }
        }
    }
    if (theResult != NULL && theAttack != NULL && inUnit->mOwner != NULL && theResult != theAttack->mTarget &&
        gUnitSetManager.Contains(theResult->mUnitClass->GetUnitType(), 0x2a) && inUnit->mOwner->mIsFiringHigh != true)
        inUnit->mOwner->mIsFiringHigh = true;
    return theResult;
}

// FUNCTION: EXE 0x633a14
// Returns whether the unit faces the target unit (or its tile's centre)
bool EEUnitClass::FacesTarget(EEComplexUnit* inUnit, EEUnit* inTarget, bool inUseTolerance)
{
    GE3DPoint theLocation;
    EEComplexUnit* theOwner = inTarget->GetComplexUnit();
    if (theOwner != NULL) {
        theLocation.SetX(theOwner->mPhysicalModel.GetLocation().GetX());
        theLocation.SetY(theOwner->mPhysicalModel.GetLocation().GetY());
    } else {
        theLocation.SetX(inTarget->GetTileX() + 0.5f);
        theLocation.SetY(inTarget->GetTileY() + 0.5f);
    }
    return this->FacesPoint(inUnit, theLocation, inUseTolerance);
}

// FUNCTION: EXE 0x633a72
// Returns whether the unit (or its turrets) faces a point within its firing arc or the fixed tolerance; broadside
// ships also count the opposite side
// port: theDot, theAngle are doubles: the original keeps them on the x87 stack, unrounded
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x61fcaf)
bool EEUnitClass::FacesPoint(EEComplexUnit* inUnit, const GE3DPoint& inLocation, bool inUseTolerance)
{
    GETransformation theLocation(inUnit->mPhysicalModel.GetLocation());
    GE3DPoint thePosition(theLocation.GetX(), theLocation.GetY(), theLocation.GetZ());
    GE3DPoint theTarget(inLocation);
    GEVector theUp(0.0f, 1.0f, 0.0f);
    GEVector theRotated;
    GEVector theForward;
    GEVector theDirection;
    EEGraphicObject* theModel = inUnit->GetModel();
    float theTolerance = this->mFiringArc;
    // DEVIATION (AoC as a mod): the role special_attack_main_gun (Art of Conquest named the unit types)
    if (inUnit->mUnitClass->HasRole(kUnitRoleSpecialAttackMainGun) && inUnit->mIsSpecialAttack)
        theTolerance = 0.5235988f;
    if (theModel->GetNumParts() > 0)
        return this->TurretsFacePoint(inUnit, theTarget, inUseTolerance);
    if ((theTarget.GetX() == thePosition.GetX() && theTarget.GetY() == thePosition.GetY()) ||
        theTolerance == 6.2831855f)
        return true;
    GETransformation theRotation;
    theDirection.SetX(theTarget.GetX() - thePosition.GetX());
    theDirection.SetY(theTarget.GetY() - thePosition.GetY());
    theDirection.Normalize();
    theRotation.SetOrientationYPR(this->mFacingOffset, 0.0f, 0.0f);
    theRotation.Apply(theUp, theRotated);
    theLocation.Apply(theRotated, theForward);
    theForward.SetZ(0.0f);
    theForward.Normalize();
    double theDot = theForward.DotProduct(theDirection);
    if (theDot > 1.0f)
        theDot = 1.0f;
    else if (theDot < -1.0f)
        theDot = -1.0f;
    double theAngle = UMAbs(UMArcCos(theDot));
    if (!this->mFiresBroadside) {
        if (inUseTolerance)
            return theAngle <= theTolerance * 0.5f;
        return theAngle <= kFacingTolerance;
    }
    float theOppositeAngle = UMAbs(theAngle - 3.1415927f);
    if (inUseTolerance) {
        float theHalfTolerance = theTolerance * 0.5f;
        return theAngle <= theHalfTolerance || theOppositeAngle <= theHalfTolerance;
    }
    return theAngle <= kFacingTolerance || theOppositeAngle <= kFacingTolerance;
}

// FUNCTION: EXE 0x633ccc
// Returns whether every turret of the unit faces a point within the firing arc or the fixed tolerance
// port: theAngle is a double: the original keeps it on the x87 stack, unrounded
bool EEUnitClass::TurretsFacePoint(EEComplexUnit* inUnit, const GE3DPoint& inPoint, bool inFlag)
{
    GE3DPoint theOffset;
    GE3DPoint theWorldPosition;
    GEVector theForward(0.0f, 1.0f, 0.0f);
    GEVector theRotated, thePartFacing, theWorldFacing, theDirection;
    GETransformation theRotation;
    EEUnitClassUpgrade* theStats = inUnit->mStats;
    EEModel* theModel = inUnit->GetModel();
    unsigned long theCount = theModel->mTurretParts.size();
    bool theResult = true;
    for (unsigned long i = 0; i < theCount; ++i) {
        if (!theResult) return false;
        EETurretPart* thePart = *(theModel->mTurretParts.begin() + i);
        theOffset = thePart->mPosition;
        theOffset.SetX(theStats->GetScale() * theOffset.GetX());
        theOffset.SetY(theStats->GetScale() * theOffset.GetY());
        theOffset.SetZ(theStats->GetScale() * theOffset.GetZ());
        inUnit->mPhysicalModel.GetLocation().Apply(theOffset, theWorldPosition);
        theDirection.SetX(inPoint.GetX() - theWorldPosition.GetX());
        theDirection.SetY(inPoint.GetY() - theWorldPosition.GetY());
        theDirection.SetZ(0.0f);
        theDirection.Normalize();
        GEModel* thePartModel = theModel->GetTurretPartModel(i);   // unused: the original makes the call (0x233e02) and drops the result
        theRotation.SetOrientationYPR(inUnit->mTurretAngles[i], 0.0f, 0.0f);
        theRotation.Apply(theForward, theRotated);
        theModel->GetTurretPartTransformation(i).Apply(theRotated, thePartFacing);
        inUnit->mPhysicalModel.GetLocation().Apply(thePartFacing, theWorldFacing);
        theWorldFacing.SetZ(0.0f);
        theWorldFacing.Normalize();
        float theDot = theWorldFacing.GetZ() * theDirection.GetZ() +
            theWorldFacing.GetY() * theDirection.GetY() + theDirection.GetX() * theWorldFacing.GetX();
        if (theDot > 1.0f) theDot = 1.0f;
        else if (!(theDot >= -1.0f)) theDot = -1.0f;
        double theAngle = UMArcCos(theDot);
        if (!(theAngle >= 0.0f)) theAngle = -theAngle;
        if (inFlag) theResult = !(theAngle > this->mFiringArc * 0.5f);
        else theResult = !(theAngle > kFacingTolerance);
    }
    return theResult;
}

// FUNCTION: EXE 0x633f0e
// Starts a unit's death: spawns the death class, plays the death effect and sound (not for a unit that dies without
// them), the dying animation, and makes it uncommandable
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x620122)
void EEUnitClass::UnitDied(EEComplexUnit* inUnit)
{
    if (this->mDeathClass != NULL && inUnit->mTile != NULL)
        this->mDeathClass->CreateUnit(inUnit->GetTileX(), inUnit->GetTileY(), ::gWorld.mPlayers[0]->GetPlayerID(), 0, NULL);
    // DEVIATION (AoC as a mod): the role dies_without_effects (Art of Conquest named the unit)
    if (!inUnit->mUnitClass->HasRole(kUnitRoleDiesWithoutEffects)) {
        if (this->mDeathEffect != NULL)
            gEffectManager->CreateUnitEffect(inUnit, this->mDeathEffect, NULL, 0, 0, 0);
        EESoundObject* theSound = inUnit->mStats->mDeathSound;
        if (theSound != NULL) {
            float theVolume;
            float thePan;
            float thePitch;
            this->GetSoundParameters(inUnit, theSound, &theVolume, &thePan, &thePitch);
            gSoundManager->Play(theSound->mSampleID, theVolume, thePan, thePitch, theSound->mLooping, NULL);
        }
    }
    inUnit->SetCurrentPhysicsAction(2);
    if (!inUnit->mUnitClass->mIsWall)
        inUnit->SetAnimation(4, -1, 0);
    inUnit->SetIsCommandable(false);
    inUnit->DropPath();
}

// FUNCTION: EXE 0x634000
// Sends a computer player's unit to an escape point, when one is found
void EEUnitClass::FindSafeLocation(EEComplexUnit* inUnit)
{
    GE2DPoint theLocation;
    if (inUnit->mPlayer->mComputerPlayer == NULL || !EEGetEscapePoint(inUnit, theLocation))
        return;
    inUnit->DropPath();
    inUnit->SetGoal(new EEUGLocation(theLocation, false, true, false, 0.0f, false, false), 0, 0);
    inUnit->StartAction(kActionPrepareToMove);
    inUnit->mUnitClass->ActionChanged(inUnit);
}

// FUNCTION: EXE 0x634084
// Plays the class's creation effect on the unit
void EEUnitClass::PlayCreationEffect(EEUnit* inUnit)
{
    if (this->mCreationEffect != NULL)
        gEffectManager->CreateUnitEffect(inUnit, this->mCreationEffect, NULL, 0, 0, 0);
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x62028b
// Launches a projectile from the unit's weapon tag point toward the target or ground point; the
// idle-after-launch test compares the category with 0x16e and never passes
// port: theDifference is a double: the original keeps it on the x87 stack, unrounded
// DEVIATION (AoC as a mod): opened for override: an expansion launches a shot by its own rules (Art of Conquest: the
// capital ships' last tag point, the Flaming Arrows power's projectile, a paratrooper bomber's passengers)
// DEVIATION (AoC as a mod): Art of Conquest's argument list (the cargo a paratrooper bomber drops), which this text
// does not read: an override of the mark has it
EE_OVERRIDABLE(simulation)
void EEUnitClass::LaunchShot(EEComplexUnit* inUnit, EEUnit* inTarget, GE3DPoint& inLocation, EEComplexUnit*)
{
    GE3DPoint theOffset;
    GE3DPoint thePosition;
    GEVector theForward(0.0f, 1.0f, 0.0f);
    GEVector theFacing;
    GEVector theDirection;
    GETransformation theTransform(inUnit->mPhysicalModel.GetLocation());
    EEUnitClassUpgrade* theStats = inUnit->mStats;
    EETagPointList* thePoints = inUnit->GetModel()->mTagPoints[inUnit->mAnimation];
    if (thePoints != NULL && thePoints->GetNumTagPoints() != 0) {
        thePoints->GetTagPoint(inUnit->mWeaponTagPoint)->GetOffset(inUnit->mPhysicalModel.GetFrame(), theOffset);
    } else {
        theOffset.SetX(0.0f);
        theOffset.SetY(0.0f);
        theOffset.SetZ(0.5f);
    }
    theOffset.SetX(theStats->GetScale() * theOffset.GetX());
    theOffset.SetY(theStats->GetScale() * theOffset.GetY());
    theOffset.SetZ(theStats->GetScale() * theOffset.GetZ());
    theTransform.Apply(theOffset, thePosition);
    theTransform.SetPosition(thePosition);
    if (this->mCategory == kUnitCategoryBuilding) {
        theDirection.SetX(inLocation.GetX() - theTransform.GetX());
        theDirection.SetY(inLocation.GetY() - theTransform.GetY());
        theDirection.SetZ(0.0f);
        theDirection.Normalize();
        float theYaw = UMArcTan2(-theDirection.GetX(), theDirection.GetY());
        theTransform.SetOrientationYPR(theYaw, 0.0f, 0.0f);
    } else if (this->mProjectileClass == NULL || this->mProjectileClass->mCategory != kUnitCategoryBomb) {
        theDirection.SetX(inLocation.GetX() - theTransform.GetX());
        theDirection.SetY(inLocation.GetY() - theTransform.GetY());
        theDirection.SetZ(0.0f);
        theDirection.Normalize();
        float theYaw = UMArcTan2(-theDirection.GetX(), theDirection.GetY());
        theTransform.Apply(theForward, theFacing);
        double theDifference = theYaw - UMArcTan2(-theFacing.GetX(), theFacing.GetY());
        if (theDifference < -3.1415927f) theDifference += 6.2831855f;
        else if (theDifference > 3.1415927f) theDifference -= 6.2831855f;
        theTransform.Revolve(theDifference, 0.0f, 0.0f);
    }
    long theX = UMFloor(theTransform.GetX());
    long theY = UMFloor(theTransform.GetY());
    if (::gWorld.mMap->GetTile(theX, theY) == NULL) {
        thePosition.SetX(theTransform.GetX());
        thePosition.SetY(theTransform.GetY());
        thePosition.SetZ(theTransform.GetZ());
        ::gWorld.mMap->GetClosestTile(&thePosition, &theX, &theY);
    }
    EEUnit* theCreated = this->mProjectileClass->CreateUnit(theX, theY, inUnit->GetPlayer()->GetPlayerID(), false, inUnit);
    theCreated->GetComplexUnit()->mPhysicalModel.SetLocation(theTransform);
    if (this->mCreationEffect != NULL)
        ::gWorld.GetEffectManager()->CreateUnitEffect(theCreated, this->mCreationEffect, NULL, false, 0, 0);
    theCreated->GetComplexUnit()->SetLauncherClass(this);
    theCreated->GetComplexUnit()->SetOwner(inUnit);
    EEUnitGoal* theGoal;
    if (inTarget != NULL) theGoal = new EEUGAttackUnit(theCreated->GetComplexUnit(), inTarget, false);
    else theGoal = new EEUGAttackGround(inLocation, false);
    theCreated->GetComplexUnit()->SetGoal(theGoal, false, false);
    theCreated->GetComplexUnit()->SetVelocity(inUnit->GetVelocity());
    theCreated->GetComplexUnit()->SetHeight(inUnit->mPhysicalModel.GetLocation().GetZ());
    this->mProjectileClass->LaunchProjectile(theCreated->GetComplexUnit(), inLocation);
    if (inUnit->GetUnitClass()->GetCategory() == 0x16e)
        inUnit->StartAction(kActionIdle);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x6345d2
// Moves the unit away from its pursuer to the first standable spot of eight directions (Gaia animals only 1-2 tiles);
// else idles
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x620687)
void EEUnitClass::Flee(EEComplexUnit* inUnit)
{
    GE2DPoint theDestination;
    EEUnitGoal* theOldGoal = inUnit->mGoalState;
    EEComplexUnit* theEnemy = EEGetPursuerOf(inUnit);
    if (theEnemy != NULL) {
        long theDistance;
        long theDirection;
        if (inUnit->mPlayer->GetPlayerID() != 0) {
            // DEVIATION (AoC as a mod): the unit's line of sight with its sight bonus (Art of Conquest's text;
            // the bonus is 0 in Empire Earth)
            theDistance = UMFloatToLong(inUnit->GetLineOfSight() * kFleeDistanceScale);
            theDirection = EEGetDirectionTo(inUnit, theEnemy);
            theDirection = EETurnAway(theDirection, true);
        } else {
            theDistance = gPhysics->GetRandom(1L, 2L);
            theDirection = EEGetDirectionTo(inUnit, theEnemy);
            theDirection = EETurnAway(theDirection, false);
        }
        long theCount = 0;
        do {
            GE2DPoint theOrigin(inUnit->mPhysicalModel.GetLocation().GetX(), inUnit->mPhysicalModel.GetLocation().GetY());
//
            EEMoveInDirection(theOrigin, theDestination, theDirection, theDistance);
            theDirection = (theDirection + 1) % 8;
            ++theCount;
            if (theCount > 7)
                break;
            EETileCoordinate theTile(UMFloor(theDestination.GetX()), UMFloor(theDestination.GetY()));
            if (EECanStandOn(theTile, inUnit))
                break;
        } while (true);
        if (theCount <= 7) {
            EEUnitGoal* theGoal = new EEUGLocation(theDestination, true, true, false, 0.0f, false, 0);
            inUnit->SetGoal(theGoal, theOldGoal != NULL && theOldGoal->mKind == kGoalExplore, 0);
            inUnit->StartAction(kActionPrepareToMove);
            this->ActionChanged(inUnit);
            return;
        }
    }
    inUnit->StartAction(kActionIdle);
    inUnit->mUnitClass->ActionChanged(inUnit);
}

// FUNCTION: EXE 0x634779
// Plays the class's ripple effect at the model's ripple tag points that are under water, when the player sees the unit
void EEUnitClass::CreateRipples(EEComplexUnit* inUnit)
{
    GE3DPoint theLocation;
    GETransformation theEffect;
    GETransformation theModel(false);
    EETagPointList* theTags = inUnit->GetModel()->GetTagPoints(inUnit->GetAnimation(), 0x22);
    if (theTags == NULL || theTags->mPoints.size() == 0 ||
        !EEIsSeenBy(inUnit, ::gWorld.GetCurrentPlayer(), true))
        return;
    theModel = inUnit->mPhysicalModel.GetLocation();
    theTags->Scale(theModel, inUnit->mPhysicalModel.GetScale());
    for (unsigned long i = 0; i < theTags->mPoints.size(); i++) {
        unsigned long theFrame = inUnit->mPhysicalModel.GetFrame();
        theTags->GetTagPoint(i)->GetPoint(theFrame, theModel, theLocation);
        long theY = UMFloor(theLocation.GetY());
        long theX = UMFloor(theLocation.GetX());
        EEMapTile* theTile = ::gWorld.mMap->GetTile(theX, theY);
        if (theTile == NULL || !(theTile->mHeight < 0.0f) || !(theLocation.GetZ() < 0.0f))
            continue;
        theEffect.SetOrientationYPR(UMArcTan2(theModel.GetElement(1, 0), theModel.GetElement(0, 0)), 0.0f, 0.0f);
        theEffect.SetPosition(theLocation);
        gEffectManager->CreateTransformationEffect(theEffect, this->mRippleEffect, NULL);
    }
}

// FUNCTION: EXE 0x634965
// Lists the ring of tiles around the unit's footprint (optionally with corners, appending or replacing)
void EEUnitClass::GetSurroundingTiles(EEComplexUnit* inUnit, std::vector<EETileCoordinate>& outTiles, long inCorners, bool inAppend)
{
    if (!inAppend && outTiles.size() > 0)
        outTiles.clear();
    EEGetSquareBlockRing(inCorners, inUnit->GetTileX(), inUnit->GetTileY(), this->GetTileSize(), outTiles, inAppend);
}

// FUNCTION: EXE 0x634a05
// Finds a unit within range (default: line of sight) that the unit can heal and reach; returns whether one was found
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x620a68)
bool EEUnitClass::FindTargetNear(EEComplexUnit* inUnit, float inRange, EEUnit** outTarget)
{
    std::vector<EEUnit*> theUnits;
    bool theResult = false;
    GE3DPoint thePosition;
    // DEVIATION (AoC as a mod): the unit's line of sight with its sight bonus (Art of Conquest's text; the bonus
    // is 0 in Empire Earth)
    float theRange = inRange == 0.0f ? inUnit->GetLineOfSight() : inRange;
    inUnit->GetPosition(thePosition);
    *outTarget = NULL;
    if ((unsigned long)EEGetUnitsNear(thePosition, theRange, theUnits) > 0) {
        for (long i = theUnits.size() - 1; i >= 0; i--) {
            EEUnit* theUnit = theUnits[i];
            if (!EECanHeal(inUnit, static_cast<EEComplexUnit*>(theUnit)) || !inUnit->CanReachUnit(theUnit))
                continue;
            *outTarget = theUnit;
            theResult = true;
            break;
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x634b05
// Returns a land continent beside the unit (the target's, when given); with no match, the last continent examined
EEAIContinent* EEUnitClass::GetContainerContinent(EEComplexUnit* inUnit, EEComplexUnit* inTarget)
{
    std::vector<EETileCoordinate> theTiles;
    bool theFound = false;
    EEAIContinent* theContinent = NULL;
    EEAIContinent* theTargetContinent = NULL;
    if (inTarget != NULL)
        theTargetContinent = gContinentManager.GetContinentAt(inTarget);
    this->GetSurroundingTiles(inUnit, theTiles, 1, false);
    if (theTiles.size() > 0) {
        for (long i = theTiles.size() - 1; i >= 0 && !theFound; i--) {
            theContinent = gContinentManager.GetContinentAt(theTiles[i].GetX(), theTiles[i].GetY());
            EETile* theTile = gWorld.mMap->GetTileAtLocation(theTiles[i]);
            if (theContinent != NULL && theTile != NULL && theContinent->mCategory == kContinentCategoryLand && theTile->mTerrainType != kTerrainCliff &&
                (theTargetContinent == NULL || theContinent == theTargetContinent))
                theFound = true;
            else
                theFound = false;
        }
    }
    return theContinent;
}

// FUNCTION: EXE 0x634be6
// Advances the unit to its next waypoint, first marking a land unit blocked when the next tile (or both corners of a
// diagonal step) holds an impassable unit
void EEUnitClass::NextWaypoint(EEComplexUnit* inUnit)
{
    bool theFirstCorner = false;
    bool theSecondCorner = false;
    GE3DPoint theNextPosition;
    EEUnit* theBlocker = NULL;
    bool theBlocked = false;
    if ((this->mDomains & kMovementLand) != 0 && inUnit->GetSecondWaypoint(theNextPosition) == 0) {
        long theY = UMFloor(theNextPosition.GetY());
        long theX = UMFloor(theNextPosition.GetX());
        EEMapTile* theTile = ::gWorld.mMap->GetTile(theX, theY);
        if (theTile != NULL) {
            for (RTSTileUnitNode* theNode = theTile->mUnits; theNode != NULL && !theBlocked; theNode = theNode->mNext) {
                theBlocker = theNode->mUnit;
                if (theBlocker != NULL && !theBlocker->IsPassableBy(inUnit))
                    theBlocked = true;
            }
        }
        if (!theBlocked) {
            long theDX = UMFloor(inUnit->mPhysicalModel.GetLocation().GetX()) - UMFloor(theNextPosition.GetX());
            if (theDX < 0)
                theDX = -theDX;
            if (theDX == 1) {
                long theDY = UMFloor(inUnit->mPhysicalModel.GetLocation().GetY()) - UMFloor(theNextPosition.GetY());
                if (theDY < 0)
                    theDY = -theDY;
                if (theDY == 1) {
                    theY = UMFloor(theNextPosition.GetY());
                    theX = UMFloor(inUnit->mPhysicalModel.GetLocation().GetX());
                    theTile = ::gWorld.mMap->GetTile(theX, theY);
                    if (theTile != NULL) {
                        for (RTSTileUnitNode* theNode = theTile->mUnits; theNode != NULL && !theFirstCorner; theNode = theNode->mNext) {
                            theBlocker = theNode->mUnit;
                            if (theBlocker != NULL && !theBlocker->IsPassableBy(inUnit))
                                theFirstCorner = true;
                        }
                    } else
                        theFirstCorner = true;
                    if (theFirstCorner) {
                        theY = UMFloor(inUnit->mPhysicalModel.GetLocation().GetY());
                        theX = UMFloor(theNextPosition.GetX());
                        theTile = ::gWorld.mMap->GetTile(theX, theY);
                        if (theTile != NULL) {
                            for (RTSTileUnitNode* theNode = theTile->mUnits; theNode != NULL && !theSecondCorner; theNode = theNode->mNext) {
                                theBlocker = theNode->mUnit;
                                if (theBlocker != NULL && !theBlocker->IsPassableBy(inUnit))
                                    theSecondCorner = true;
                            }
                        } else
                            theSecondCorner = true;
                    }
                }
            }
        }
        if (theBlocked || theFirstCorner && theSecondCorner) {
            inUnit->SetBlockingUnit(theBlocker);
            if (inUnit->mCollisionState != 2)
                inUnit->mCollisionState = 2;
        }
    }
    inUnit->NextWaypoint();
}

// FUNCTION: EXE 0x634ea2
// Returns the number of goal queues: airport 4 (Art of Conquest: 5), navy yard 2 (Art of Conquest: 3), aircraft
// carriers, buildings and airplanes 2, else 1
// DEVIATION (AoC as a mod): one text of both games (Empire Earth.exe 0x620eed), Art of Conquest's: its navy yard's line
// answers Empire Earth's as its building rule did (2: unit type 0x41 is a building, tools/data_facts.py
// navy_yard_building); the count a mod's data gives the class first (goal_queues: ee/EEModManager.h)
long EEUnitClass::GetNumGoalQueues()
{
    const double theCount = EEModGetUnitNumber(this->mUnitType, kModUnitGoalQueues);
    if (theCount > 0.0)
        return (long)theCount;
    if (this->mUnitType == kUnitTypeAirport)
        return EE_AOC_VALUE(4, 5);
    if (this->mUnitType == kUnitTypeNavyYard)
        return EE_AOC_VALUE(2, 3);
    if ((this->IsAirBase() && !this->IsLandBuilding()) || this->mCategory == kUnitCategoryBuilding ||   // DEVIATION (AoC as a mod): a carrier, an air base that is not a land building (the original named the units or categories)
        this->HasRole(kUnitRoleAirplane))   // DEVIATION (AoC as a mod): the role airplane (the original named the categories)
        return 2;
    return 1;
}

// FUNCTION: EXE 0x634ee7
// Lists every unit class whose unit type is in a unit set
void EEUnitClass::GetClassesInSet(unsigned long inSet, std::vector<EEUnitClass*>& outClasses)
{
    outClasses.clear();
    // DEVIATION (AoC as a mod): the class table's size (the original: 0x300; Art of Conquest's 0x367)
    for (long i = 0; i < (long)gUnitClassTableSize; i++) {
        EEUnitClass* theClass = gUnitClassTable[i];
        if (theClass != NULL && gUnitSetManager.Contains(theClass->GetUnitType(), inSet) == true)
            outClasses.push_back(theClass);
    }
}

// FUNCTION: EXE 0x634f34
// Returns whether a building of another unit type shares this one's rally point (military, town centre, dock)
bool EEUnitClass::SharesRallyPoint(unsigned long inUnitType)
{
    bool theResult = false;
    switch (this->mUnitType) {
    case kUnitTypeBarracks:
    case kUnitTypeArcheryRange:
    case kUnitTypeSiegeFactory:
    case kUnitTypeStable:
    case kUnitTypeTankFactory:
    case kUnitTypeCyberFactory:
    case kUnitTypeCyberLaboratory:
        switch (inUnitType) {
        case kUnitTypeBarracks:
        case kUnitTypeArcheryRange:
        case kUnitTypeSiegeFactory:
        case kUnitTypeStable:
        case kUnitTypeTankFactory:
        case kUnitTypeCyberFactory:
        case kUnitTypeCyberLaboratory:
            theResult = true;
            break;
        }
        break;
    case kUnitTypeTownCenter:
    case kUnitTypeCapitol:
        if (inUnitType == kUnitTypeTownCenter || inUnitType == kUnitTypeCapitol)
            theResult = true;
        break;
    case kUnitTypeDock:
    case kUnitTypeNavyYard:
        if (inUnitType == kUnitTypeDock || inUnitType == kUnitTypeNavyYard)
            theResult = true;
        break;
    }
    return theResult;
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x620ff4
// Returns whether another unit type shares this one's research (town centers and capitols)
// DEVIATION (AoC as a mod): opened for override: an expansion names the units that share their research (Art of
// Conquest: also the male and the female citizen)
EE_OVERRIDABLE(simulation)
bool EEUnitClass::SharesResearch(long inUnitType)
{
    bool theResult = false;
    switch (this->mUnitType) {
    case kUnitTypeTownCenter:
    case kUnitTypeCapitol:
        if (inUnitType == kUnitTypeTownCenter || inUnitType == kUnitTypeCapitol)
            theResult = true;
        break;
    }
    return theResult;
}
#endif   // EE_AOC

// IsImportantUnit reads the heal goal (included here, after the unit's init chains: its class static would renumber them)
#include "ee/EEUGHealUnit.h"

// FUNCTION: EXE 0x634fff
// Heals the heal goal's target when in range: plays the healing animation and the class's heal effect
// The heal effect is drawn between the two units or on the target, by the graphic effect's kind
void EEUnitClass::Heal(EEComplexUnit* inUnit)
{
    EEEffectHandle theHandle;
    theHandle.mValue = 0;
    EEUGHealUnit* theGoal = static_cast<EEUGHealUnit*>(inUnit->GetGoal());
    inUnit->DropPath();
    if (theGoal == NULL || !theGoal->IsInRange(inUnit, theGoal->GetTarget()))
        return;
    inUnit->SetAnimation(3, -1, 0);
    EEGraphicEffect* theEffect = inUnit->mUnitClass->mHealEffect;
    if (theEffect == NULL)
        return;
    switch (static_cast<unsigned long>(theEffect->mKind)) {
    case 0x14:
    case 0x16:
    case 0x21:
    case 0x26:
    case 0x40:
        if (::gWorld.GetEffectManager()->CreateEffectBetweenUnits(inUnit, theGoal->GetTarget(), theEffect, &theHandle) != 0)
            return;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 0xa:
    case 0xd:
    case 0xe:
    case 0xf:
    case 0x10:
    case 0x12:
    case 0x1e:
    case 0x23:
    case 0x24:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2b:
    case 0x2c:
    case 0x3a:
    case 0x3b:
        if (::gWorld.GetEffectManager()->CreateUnitEffect(theGoal->GetTarget(), theEffect, &theHandle, false, 0, 0) != 0)
            return;
        break;
    }
    if (inUnit->mHealEffect != theHandle)
        inUnit->mHealEffect = theHandle;
}

// FUNCTION: EXE 0x63511e
// Sets up a new unit: full hit points, ammunition, behaviour, heal timer, standing still and idle
void EEUnitClass::UnitCreated(EEComplexUnit* inUnit)
{
    inUnit->SetHealSearchTimer(this->mHealDelay);
    inUnit->SetHitPoints(inUnit->mStats->mMaxHitPoints);
    inUnit->SetLastHitPoints(inUnit->mStats->mMaxHitPoints);
    inUnit->SetVelocity(0.0f);
    inUnit->SetAmmunition(this->mAmmunition);
    inUnit->SetBehavior(this->mBehavior);
    inUnit->StartAction(kActionIdle);
    this->ActionChanged(inUnit);
}

// FUNCTION: EXE 0x6351ba
// Gives a new simple unit its full hit points
void EEUnitClass::SimpleUnitCreated(EEUnit* inUnit)
{
    inUnit->SetHitPoints(inUnit->mStats->mMaxHitPoints);
}

// FUNCTION: EXE 0x6351cf
// Adds a placed unit (not a path marker) to the map's unit region of its tile
void EEUnitClass::AddToRegion(EEUnit* inUnit)
{
    EEMap* theMap = ::gWorld.mMap;
    U2DPoint<long> theRegion(0, 0);
    RTSRegionTable<EEComplexUnit*>* theTable = theMap->mUnitRegions;
    if (inUnit->mTileNode == NULL || inUnit->IsPathMarker())
        return;
    theRegion = U2DPoint<long>(inUnit->GetTileX() / theTable->mRegionSize, inUnit->GetTileY() / theTable->mRegionSize);
    EEComplexUnit* theUnit = inUnit->GetComplexUnit();
    std::vector<EEComplexUnit*>* theList = theTable->GetRegion(theRegion);
    if (theList != NULL)
        theList->push_back(theUnit);
}

// FUNCTION: EXE 0x63523c
// Adds the unit to its tile's unit list
void EEUnitClass::AddToTile(EEUnit* inUnit)
{
    RTSTile* theTile = inUnit->mTile;
    if (theTile != NULL)
        theTile->mUnits = theTile->AddUnit(inUnit, theTile->mUnits);
}

// FUNCTION: EXE 0x63525a
// Adds waypoints along the line to a point at turning-radius steps and cruise altitude (a near point: one waypoint)
// port: theHeight is a double: the original keeps it on the x87 stack, unrounded
void EEUnitClass::PathToward(EEComplexUnit* inUnit, GE3DPoint& inFrom, GE3DPoint& inTo, bool inSnapToMap)
{
    GE3DPoint theFrom(inFrom.GetX(), inFrom.GetY(), inFrom.GetZ());
    GE3DPoint theTo(inTo.GetX(), inTo.GetY(), inTo.GetZ());
    GEVector theDirection;
    std::vector<GE3DPoint> thePoints;
    float theStep = inUnit->GetMaxVelocity() * 2.0f / inUnit->GetMaxAngularVelocity();
    double theHeight = inUnit->mUnitClass->GetCruiseAltitude();
    theDirection.SetX(theTo.GetX() - theFrom.GetX());
    theDirection.SetY(theTo.GetY() - theFrom.GetY());
    theDirection.SetZ(0.0f);
    if (theDirection.GetMagnitudeSquared() > k447AF0 * k447AF0) {
        inFrom.InterpolateTo(inTo, theStep, thePoints);
        unsigned long theCount = thePoints.size();
        for (unsigned long i = 1; i < theCount; i++)
            this->AddWaypointAt(inUnit, (thePoints[i]).GetX(),
                     (thePoints[i]).GetY(), theHeight, inSnapToMap);
    } else
        this->AddWaypointAt(inUnit, inTo.GetX(), inTo.GetY(), inTo.GetZ(), inSnapToMap);
}

// FUNCTION: EXE 0x6353bb
// Returns whether the unit has reached its current waypoint, given the distance left
bool EEUnitClass::HasArrived(EEComplexUnit* inUnit, float inValue)
{
    GE3DPoint theLocation;
    bool theResult = false;
    if (inUnit->mCollisionState == 8)
        theResult = true;
    else {
        unsigned long theCount = inUnit->mWaypoints.size();
        inUnit->GetNextWaypointPoint(theLocation);
        theLocation.SetZ(0.0f);
        if (theCount > 1 || (inUnit->mGoalState != NULL &&
                             ((inUnit->GetQueueGoals(0).size() > 1 && inUnit->mGoalState->mKind == kGoalLocation) ||
                              inUnit->mGoalState->mKind == kGoalExplore))) {
            if (inValue <= this->mInnerCollisionSphere) {
                if (inUnit->GetTileX() == UMFloor(theLocation.GetX()) && inUnit->GetTileY() == UMFloor(theLocation.GetY()))
                    theResult = true;
                else if (inValue < 0.05f)
                    theResult = true;
                else
                    theResult = false;
            } else
                theResult = false;
        } else if (theCount == 1) {
            if (!(inValue < 0.05f))
                theResult = false;
            else
                theResult = true;
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x6354ae
// Loads the class's sounds and model and acquires its button
void EEUnitClass::LoadClassMedia()
{
    long i;
    for (i = 0; i < 2; i++)
        if (this->mAcknowledgeSounds[i] != NULL)
            this->mAcknowledgeSounds[i]->LoadMedia();
    for (i = 0; i < 2; i++)
        if (this->mSelectionSounds[i] != NULL)
            this->mSelectionSounds[i]->LoadMedia();
    if (this->mDeathSound != NULL)
        this->mDeathSound->LoadMedia();
    if (this->mCreationSound != NULL)
        this->mCreationSound->LoadMedia();
    if (this->mModel != NULL)
        this->mModel->LoadMedia();
    if (this->mButton != NULL)
        this->mButton->Acquire();
}

// FUNCTION: EXE 0x635527
// Loads the buttons of the class's research and commands for a human player, and its calamities' media
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x621544)
void EEUnitClass::LoadButtons(EEPlayer* inPlayer)
{
    EETechTree* theTree = inPlayer->mTechnologies;
    if (theTree != NULL) {
        // DEVIATION (AoC as a mod): the count both games' classes answer (Art of Conquest's text: the list's size)
        for (long i = 0; i < this->GetNumResearchTechnologies(); i++) {
            EETechTreeNode* theNode = theTree->Get(this->mResearchTechnologies[i]);
            if (theNode == NULL)
                continue;
            if (inPlayer->IsHuman() == true)
                theNode->mButton->Acquire();
            RTSTechTreeNodeData* theData = theNode->mData;
            if (theData->mKind == 5) {
                EECalamityEnum theEnum = (EECalamityEnum)theData->mCalamity;
                USingleton<EECalamityManager>::GetInstance()->LoadMedia(inPlayer, theEnum);
            }
        }
    }
    for (long j = 0; j < 9; j++)
        if (this->mCommands[j] >= 2 && this->mCommands[j] < 0x32 && inPlayer->IsHuman() == true)
            EEButtonObject::Get(this->mCommands[j])->Acquire();
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x621605
// Loads the class's graphic effects and marks its related classes (projectile, death, farms, runways ...) for loading
// DEVIATION (AoC as a mod): opened for override: an expansion loads a class's media by its own list (Art of Conquest:
// the paratrooper rally flag, the remains class, three effects more)
EE_OVERRIDABLE(simulation)
void EEUnitClass::LoadMedia(EEPlayer* inPlayer)
{
    if (this->mUnitType == kUnitTypeAirport) {
        inPlayer->SetUnitClassMedia(0xf0, 0x7f);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagFighter)->Load(false);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagBomber)->Load(false);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagAtomicBomber)->Load(false);
    }
    if (this->mUnitType == kUnitTypeGranaryImproved || this->mUnitType == kUnitTypeGranary)
        inPlayer->SetUnitClassMedia(0x2a, 0x7f);
    if (this->mProjectileClass != NULL)
        inPlayer->SetUnitClassMedia(this->mProjectileClass->mUnitType, 0x7f);
    if (this->mScaffoldingClass != NULL)
        inPlayer->SetUnitClassMedia(this->mScaffoldingClass->mUnitType, 0x7f);
    if (this->mDeathClass != NULL)
        inPlayer->SetUnitClassMedia(this->mDeathClass->mUnitType, 0x7f);
    if (this->mDeathSpawnClass != NULL)
        inPlayer->SetUnitClassMedia(this->mDeathSpawnClass->mUnitType, 0x7f);
    if (this->mAttachedEffect != NULL)
        this->mAttachedEffect->Load(false);
    if (this->mDeathEffect != NULL)
        this->mDeathEffect->Load(false);
    if (this->mDamageEffect != NULL)
        this->mDamageEffect->Load(false);
    if (this->mHealEffect != NULL)
        this->mHealEffect->Load(false);
    if (this->mFireTrailEffect != NULL)
        this->mFireTrailEffect->Load(false);
    if (this->mTrailEffect != NULL)
        this->mTrailEffect->Load(false);
    if (this->mMuzzleFlashEffect != NULL)
        this->mMuzzleFlashEffect->Load(false);
    if (this->mRippleEffect != NULL)
        this->mRippleEffect->Load(false);
    if (this->mSplashEffect != NULL)
        this->mSplashEffect->Load(false);
    if (this->mImpactSparksEffect != NULL)
        this->mImpactSparksEffect->Load(false);
    if (this->mImpactBloodEffect != NULL)
        this->mImpactBloodEffect->Load(false);
    if (this->mEffect090 != NULL)
        this->mEffect090->Load(false);
    if (this->mCreationEffect != NULL)
        this->mCreationEffect->Load(false);
    if (this->mEffect098 != NULL)
        this->mEffect098->Load(false);
    if (this->mEffect09C != NULL)
        this->mEffect09C->Load(false);
    if (this->mEffect0A0 != NULL)
        this->mEffect0A0->Load(false);
    if (this->mEffect0A4 != NULL)
        this->mEffect0A4->Load(false);
    if (this->mEffect0A8 != NULL)
        this->mEffect0A8->Load(false);
    if (this->mSpecialAttackEffect != NULL)
        this->mSpecialAttackEffect->Load(false);
    if (this->mEffect0B0 != NULL)
        this->mEffect0B0->Load(false);
    if (this->mShotEffect != NULL)
        this->mShotEffect->Load(false);
    if (this->mLeprosyEffect != NULL)
        this->mLeprosyEffect->Load(false);
    if (this->mPlagueEffect != NULL)
        this->mPlagueEffect->Load(false);
    if (this->mPulseCannonEffect != NULL)
        this->mPulseCannonEffect->Load(false);
    if (this->mMoraleEffect != NULL)
        this->mMoraleEffect->Load(false);
    if (this->mBattleCryEffect != NULL)
        this->mBattleCryEffect->Load(false);
    this->mIsMediaLoaded = true;
}
#endif   // EE_AOC

// The EEUC* ctors the class factory builds (inline, declared in the EEUC*.h headers; defined here, where their only
// user is: an inline body in the headers would renumber every includer's `$E`, e.g. EEUGGather.cpp's chains).
// Where the original's budget refused them, their out-of-line copies follow the factory (0x6361e3..0x6363ce).
inline EEUCAirAnimal::EEUCAirAnimal(EEUnitClassRecord* inRecord) : EEUCAirplane(inRecord, gPhysicsModels[10]) {}
#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// NO MARK (AoC as a mod): the module's own class: with the mod running the game's airplane is not the class made (Art
//   of Conquest's airplane family is registered for its categories: Mod/EEAoCAirplaneClasses.cpp); this is the game's
//   own text
inline EEUCAirplane::EEUCAirplane(EEUnitClassRecord* inRecord) : EEUnitClass(1, inRecord, gPhysicsModels[1]) {}
#endif   // EE_AOC
#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// NO MARK (AoC as a mod): the module's own class: with the mod running the game's airplane is not the class made (Art
//   of Conquest's airplane family is registered for its categories: Mod/EEAoCAirplaneClasses.cpp); this is the game's
//   own text
inline EEUCAirplane::EEUCAirplane(EEUnitClassRecord* inRecord, EEPhysicsModel* inModel) : EEUnitClass(1, inRecord, inModel) {}
#endif   // EE_AOC
inline EEUCAmbient::EEUCAmbient(EEUnitClassRecord* inRecord) : EEUnitClass(0, inRecord, 0) {}
inline EEUCBasicCitizen::EEUCBasicCitizen(EEUnitClassRecord* inRecord, int inIndex) : EEUnitClass(1, inRecord, gPhysicsModels[inIndex]) {}
inline EEUCBomb::EEUCBomb(EEUnitClassRecord* inRecord) : EEUCProjectile(inRecord) {}
inline EEUCBuilding::EEUCBuilding(EEUnitClassRecord* inRecord, EEPhysicsModel* inModel) : EEUnitClass(1, inRecord, inModel) {}
inline EEUCFortress::EEUCFortress(EEUnitClassRecord* inRecord) : EEUCLandTransport(inRecord, 8) {}
inline EEUCGate::EEUCGate(EEUnitClassRecord* inRecord) : EEUCBuilding(inRecord, gPhysicsModels[8]) {}
inline EEUCHelicopter::EEUCHelicopter(EEUnitClassRecord* inRecord) : EEUnitClass(1, inRecord, gPhysicsModels[2]) {}
inline EEUCHelicopterPriest::EEUCHelicopterPriest(EEUnitClassRecord* inRecord) : EEUCBasicPriest(inRecord, gPhysicsModels[2]) {}
inline EEUCHelicopterTransport::EEUCHelicopterTransport(EEUnitClassRecord* inRecord) : EEUCTransport(inRecord, 2) {}
inline EEUCLand::EEUCLand(EEUnitClassRecord* inRecord) : EEUnitClass(1, inRecord, gPhysicsModels[0]) {}
inline EEUCLandCitizen::EEUCLandCitizen(EEUnitClassRecord* inRecord) : EEUCBasicCitizen(inRecord, 0) {}
inline EEUCLandMilitaryHero::EEUCLandMilitaryHero(EEUnitClassRecord* inRecord) : EEUCLand(inRecord) {}
inline EEUCLandTransport::EEUCLandTransport(EEUnitClassRecord* inRecord) : EEUCTransport(inRecord, 0) {}
inline EEUCLandTransport::EEUCLandTransport(EEUnitClassRecord* inRecord, int inIndex) : EEUCTransport(inRecord, inIndex) {}
inline EEUCMiningBuilding::EEUCMiningBuilding(EEUnitClassRecord* inRecord) : EEUCBuilding(inRecord, gPhysicsModels[0]) {}
inline EEUCMissile::EEUCMissile(EEUnitClassRecord* inRecord) : EEUnitClass(1, inRecord, gPhysicsModels[7]) {}
inline EEUCNaval::EEUCNaval(EEUnitClassRecord* inRecord) : EEUnitClass(1, inRecord, gPhysicsModels[4]) {}
inline EEUCNavalBuilding::EEUCNavalBuilding(EEUnitClassRecord* inRecord) : EEUCBuilding(inRecord, gPhysicsModels[4]) {}
inline EEUCNavalCitizen::EEUCNavalCitizen(EEUnitClassRecord* inRecord) : EEUCBasicCitizen(inRecord, 4) {}
inline EEUCNavalTransport::EEUCNavalTransport(EEUnitClassRecord* inRecord) : EEUCTransport(inRecord, 4) {}
inline EEUCProjectile::EEUCProjectile(EEUnitClassRecord* inRecord) : EEUnitClass(1, inRecord, gPhysicsModels[6]) {}
inline EEUCResource::EEUCResource(EEUnitClassRecord* inRecord) : EEUnitClass(0, inRecord, 0) {}
inline EEUCSeaAnimal::EEUCSeaAnimal(EEUnitClassRecord* inRecord) : EEUCSubmergedNaval(inRecord, gPhysicsModels[9]) {}
inline EEUCSubmergedNaval::EEUCSubmergedNaval(EEUnitClassRecord* inRecord, EEPhysicsModel* inModel) : EEUnitClass(1, inRecord, inModel) {}
inline EEUCTorpedo::EEUCTorpedo(EEUnitClassRecord* inRecord) : EEUCMissile(inRecord) {}
inline EEUCTransport::EEUCTransport(EEUnitClassRecord* inRecord, int inIndex) : EEUnitClass(1, inRecord, gPhysicsModels[inIndex]) {}

// The order sUnitTypes is sorted in: the unit names (gResource strings of the classes' +0x260); its operator() is
// emitted out of line among the std::sort COMDATs (0x63a19c) (provisional name)
struct EEUnitClassNameLess {
    bool operator()(long inType1, long inType2) const
    {
        UWideString theName1;
        UWideString theName2;
        gResource->GetString(gUnitClassTable[inType1]->mNameStringID, theName1);
        gResource->GetString(gUnitClassTable[inType2]->mNameStringID, theName2);
        return theName1 < theName2;
    }
};

// DEVIATION (AoC as a mod): the unit classes the running mods make by category (ee/EEUnit.h; CreateUnitClasses)
EEClassRegistryOf<EEUnitCategoryFunction> gUnitCategoryClasses;

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// NO MARK (AoC as a mod): a registry and the mod's data: the base text asks gUnitCategoryClasses first (the module's
//   classes), sizes its table by the data and links the packed and remains classes from the mod's unit numbers
// FUNCTION: EE 0x62188d
// Builds every unit class from dbobjects by category, links the related classes and set flags, sorts sUnitTypes by
// name (the linking pass pairs class table slot i with database record i)
// The cases are in the order the original lays their bodies out
void EEUnitClass::CreateUnitClasses()
{
    FSFileSpec* theDbFile = NULL;
    long theResult = EEDbFindFile(gDataPath, kDbObjectsFile, theDbFile);
    ESVERIFY_AT(theResult == keseOK, 4730);
    ESVERIFY_AT(theDbFile != NULL, 4731);
    theResult = gDatabaseObjects.Load(theDbFile);
    ESVERIFY_AT(theResult == keseOK, 4733);
    if (theDbFile != NULL)
        delete theDbFile;
    // DEVIATION (AoC as a mod): the class table holds an entry per row (the linking pass below pairs entry i with row
    // i) and is cleared by its size (the original: 0x300)
    EEGrowUnitClassTable(gDatabaseObjects.GetCount());
    for (unsigned long theIndex = 0; theIndex < gUnitClassTableSize; theIndex++)
        gUnitClassTable[theIndex] = NULL;
    unsigned long theCounts[0x1e];
    for (unsigned long theCategory = 0; theCategory < 0x1e; theCategory++)
        theCounts[theCategory] = 0;
    unsigned long theCount = gDatabaseObjects.GetCount();
    unsigned long i;
    for (i = 0; i < theCount; i++) {
        EEUnitClassRecord* theRecord = (EEUnitClassRecord*)gDatabaseObjects.GetEntry(i)->mRecord;
        if (!theRecord->mIsEnabled || theRecord->mUnitType == -1)
            continue;
        EEUnitClass* theClass;
        // DEVIATION (AoC as a mod): a running mod's class for the category (gUnitCategoryClasses), else the game's
        // own (the switch); a mod's is not counted (theCounts holds the game's own categories)
        EEUnitCategoryFunction theFunction = gUnitCategoryClasses.Find(theRecord->mCategory);
        if (theFunction != NULL)
            theClass = theFunction(theRecord);
        else switch (theRecord->mCategory) {
        case kUnitCategoryAmbient:
            theClass = new EEUCAmbient(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryResource:
            theClass = new EEUCResource(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryBuilding:
        case kUnitCategoryBuilding19:
            theClass = new EEUCBuilding(theRecord, gPhysicsModels[8]);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryAirplane:
            theClass = new EEUCAirplane(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryNaval:
            theClass = new EEUCNaval(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryLand:
        case kUnitCategoryLand8:
        case kUnitCategoryLand15:
            theClass = new EEUCLand(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryLandCitizen:
            theClass = new EEUCLandCitizen(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryNavalCitizen:
            theClass = new EEUCNavalCitizen(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryHelicopter:
            theClass = new EEUCHelicopter(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryProjectile:
            theClass = new EEUCProjectile(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryBomb:
            theClass = new EEUCBomb(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryMissile:
            theClass = new EEUCMissile(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryLandPriest:
            theClass = new EEUCLandPriest(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryNavalPriest:
            theClass = new EEUCNavalPriest(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryNavalBuilding:
            theClass = new EEUCNavalBuilding(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryTorpedo:
            theClass = new EEUCTorpedo(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategorySubmergedNaval:
            theClass = new EEUCSubmergedNaval(theRecord, gPhysicsModels[5]);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryLandTransport:
            theClass = new EEUCLandTransport(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryHelicopterTransport:
            theClass = new EEUCHelicopterTransport(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryNavalTransport:
            theClass = new EEUCNavalTransport(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryFortress:
            theClass = new EEUCFortress(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryLandMilitaryHero:
            theClass = new EEUCLandMilitaryHero(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryMiningBuilding:
            theClass = new EEUCMiningBuilding(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryGate:
            theClass = new EEUCGate(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryHelicopterPriest:
            theClass = new EEUCHelicopterPriest(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategorySeaAnimal:
            theClass = new EEUCSeaAnimal(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryAirAnimal:
            theClass = new EEUCAirAnimal(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        default:
            theClass = NULL;
            break;
        }
        EEUnitClass::RegisterUnitClass(theClass);
        if (theClass != NULL)
            theClass->Dereference();
    }
    EEUnitClass** theEntry = gUnitClassTable;
    for (i = 0; i < theCount; i++, theEntry++) {
        EEUnitClass* theClass = *theEntry;
        if (theClass == NULL)
            continue;
        EEDbObject* theObject = gDatabaseObjects.GetEntry(i);
        EEUnitClassRecord* theRecord = (EEUnitClassRecord*)theObject->mRecord;
        if (theRecord->mProjectileType > 0) {
            theClass->mProjectileClass = gUnitClassTable[theRecord->mProjectileType];
            theClass->mProjectileClass->Reference();
        }
        if (theRecord->mScaffoldingType > 0) {
            theClass->mScaffoldingClass = gUnitClassTable[theRecord->mScaffoldingType];
            theClass->mScaffoldingClass->Reference();
        }
        if (theRecord->mDeathType > 0) {
            theClass->mDeathClass = gUnitClassTable[theRecord->mDeathType];
            theClass->mDeathClass->Reference();
        }
        if (theRecord->mDeathSpawnType > 0) {
            theClass->mDeathSpawnClass = gUnitClassTable[theRecord->mDeathSpawnType];
            theClass->mDeathSpawnClass->Reference();
        }
        // DEVIATION (AoC as a mod): the class a unit of this one packs into and the one it leaves as its remains, Art of
        // Conquest's two lines; the types are numbers of the unit a mod's data gives (packed_type, remains_type:
        // EEUnitClassRecord::GetPackedType, GetRemainsType), 0 for every unit with no mod, so the base game links none
        if (theRecord->GetPackedType() > 0) {
            theClass->mPackedClass = gUnitClassTable[theRecord->GetPackedType()];
            theClass->mPackedClass->Reference();
        }
        if (theRecord->GetRemainsType() > 0) {
            theClass->mRemainsClass = gUnitClassTable[theRecord->GetRemainsType()];
            theClass->mRemainsClass->Reference();
        }
        theClass->mIsWall = gUnitSetManager.Contains(theClass->mUnitType, 9);
        theClass->mIsCyber = gUnitSetManager.Contains(theClass->mUnitType, 0x38);
        theClass->mIsHorse = gUnitSetManager.Contains(theClass->mUnitType, 0x6e);
        theClass->mIsHuman = gUnitSetManager.Contains(theClass->mUnitType, 0x71);
        theClass->mIsMedic = gUnitSetManager.Contains(theClass->mUnitType, 0x81);
        theClass->mIsFlare = gUnitSetManager.Contains(theClass->mUnitType, 0x8a);
        // DEVIATION (AoC as a mod): the flags Art of Conquest sets from its unit sets (Art of Conquest's lines; Empire
        // Earth left them unset, and its table has no set 0x96 or 0x97)
        theClass->mIsBoobyTrap = gUnitSetManager.Contains(theClass->mUnitType, 0x97);
        theClass->mIsParatrooperBomber = gUnitSetManager.Contains(theClass->mUnitType, 0x96);
        theClass->mSkipsLineOfFireCheck = gUnitSetManager.Contains(theClass->mUnitType, 0x86);
    }
    unsigned long theTotal = 0;
    for (unsigned long theKind = 0; theKind < 0x1e; theKind++)
        theTotal += theCounts[theKind];
    gDatabaseObjects.Clear();
    USort(EEUnitClass::sUnitTypes.begin(), EEUnitClass::sUnitTypes.end(), EEUnitClassNameLess());
}
#endif   // EE_AOC

// SYNTHETIC: EXE 0x636165
// (the scalar deleting destructor, emitted with the vtable; slot EEUCAmbient+0x0, stores EEUCAmbient vtable)

// FUNCTION: EXE 0x636187
// Returns 2 for a resource class (EEUCResource::Virtual70)
// (inline in ee/EEUCResource.h, emitted with the vtable; slot EEUCResource+0x70)

// SYNTHETIC: EXE 0x63618b
// (the scalar deleting destructor, emitted with the vtable; slot EEUCResource+0x0, stores EEUCResource vtable)

// FUNCTION: EXE 0x6361ad
// Returns whether a building can be picked: not a flare and not the volcano (EEUCBuilding::IsPickable)
// (inline in ee/EEUCBuilding.h, emitted with the vtable; slot +0x60 of EEUCBuilding and its subclasses)

// FUNCTION: EXE 0x6361c7
// Returns whether a player may select the building: not a flare and not the volcano (EEUCBuilding::IsSelectable)
// (inline in ee/EEUCBuilding.h, emitted with the vtable; slot +0x64 of EEUCBuilding and its subclasses)

// FUNCTION: EXE 0x6361e3
// Creates a building class from its database record and physics model (EEUCBuilding ctor, out of line)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// FUNCTION: EXE 0x636201
// Returns 1 for a building class (EEUCBuilding::Virtual70)
// (inline in ee/EEUCBuilding.h, emitted with the vtable; slot +0x70 of EEUCBuilding and its subclasses; folded
// by ICF with EEGlobalCalamityClass::GetTargetKind, slot +0x14 of EECCCloaking and EECCLineOfSight)

// FUNCTION: EXE 0x636205
// Creates a landable (aircraft) class from its record with the physics model of the given index (EEUCLandable ctor)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// FUNCTION: EXE 0x63622a
// Creates a landable (aircraft) class from its record and a given physics model (EEUCLandable ctor)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// SYNTHETIC: EXE 0x636248
// (the scalar deleting destructor, emitted with the vtable; slot EEUCNaval+0x0, stores EEUCNaval vtable)

// SYNTHETIC: EXE 0x63626a
// (the scalar deleting destructor, emitted with the vtable; slot EEUCSpaceBuilding+0x0, slot EEUCBuildingPriest+0x0, slot EEUCGate+0x0, slot EEUCMiningBuilding+0x0, slot EEUCNavalBuilding+0x0, slot EEUCBuilding+0x0, stores EEUCBuilding vtable)

// FUNCTION: EXE 0x63628c
// Returns the string id 0x7c38 of the transport's unload-failed message
// (inline in ee/EEUCTransport.h, emitted with the vtable; slot +0xec of EEUCTransport and its subclasses)

// FUNCTION: EXE 0x636292
// Returns whether the transport flies (its class has the air movement domain)
// (inline in ee/EEUCTransport.h, emitted with the vtable; slot +0x5c of EEUCTransport, its subclasses and EEUCFortress)

// FUNCTION: EXE 0x63629e
// Creates a transport class from its record with the physics model of the given index (EEUCTransport ctor)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// FUNCTION: EXE 0x6362c3
// Creates a land unit class from its record with the land physics model (EEUCLand ctor)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// FUNCTION: EXE 0x6362e3
// Creates a citizen class from its record with the physics model of the given index (EEUCBasicCitizen ctor)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// SYNTHETIC: EXE 0x636308
// (the scalar deleting destructor, emitted with the vtable; slot EEUCNavalCitizen+0x0, slot EEUCLandCitizen+0x0, slot EEUCBasicCitizen+0x0, stores EEUCBasicCitizen vtable)

// FUNCTION: EXE 0x63632a
// Creates a priest class from its record and a given physics model (EEUCBasicPriest ctor)
// (out-of-line copy of the inline ctor in ee/EEUCBasicPriest.h)

// SYNTHETIC: EXE 0x636348
// (the scalar deleting destructor, emitted with the vtable; slot EEUCBomb+0x0, slot EEUCProjectile+0x0, stores EEUCProjectile vtable)

// FUNCTION: EXE 0x63636a
// Creates a missile class from its record with the missile physics model (EEUCMissile ctor)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// SYNTHETIC: EXE 0x63638a
// (the scalar deleting destructor, emitted with the vtable; slot EEUCHelicopter+0x0, stores EEUCHelicopter vtable)

// SYNTHETIC: EXE 0x6363ac
// (the scalar deleting destructor, emitted with the vtable; slot EEUCTorpedo+0x0, slot EEUCMissile+0x0, stores EEUCMissile vtable)

// FUNCTION: EXE 0x6363ce
// Creates a submerged naval class from its record and a given physics model (EEUCSubmergedNaval ctor)
// (out-of-line copy of the inline ctor defined above CreateUnitClasses)

// SYNTHETIC: EXE 0x6363ec
// (the scalar deleting destructor, emitted with the vtable; slot EEUCSeaAnimal+0x0, slot EEUCSubmergedNaval+0x0, stores EEUCSubmergedNaval vtable)

// FUNCTION: EXE 0x63640e
// Returns the string id 0x7c39 of the fortress's unload-failed message
// (inline in ee/EEUCFortress.h, emitted with the vtable; slot EEUCFortress+0xec)

// SYNTHETIC: EXE 0x636414
// (the scalar deleting destructor, emitted with the vtable; slot EEUCLandMilitaryHero+0x0, slot EEUCLand+0x0, stores EEUCLand vtable)

// SYNTHETIC: EXE 0x63647c
// (the scalar deleting destructor, emitted with the vtable; slot EEUCSpaceTransport+0x0, slot EEUCFortress+0x0, slot EEUCNavalTransport+0x0, slot EEUCHelicopterTransport+0x0, slot EEUCLandTransport+0x0, slot EEUCTransport+0x0, stores EEUCTransport vtable)

// SYNTHETIC: EXE 0x63649e
// (the scalar deleting destructor, emitted with the vtable; slot EEUCPlanetSpaceship+0x0, slot EEUCAirAnimal+0x0, slot EEUCAirplane+0x0, slot EEUCLandable+0x0, stores EEUCLandable vtable)

// FUNCTION: EXE 0x6364c0
// Returns the class's AI script action for a key, or NULL when the class has no script or no such action
EEUnitAction* EEUnitClass::FindAction(long inKey)
{
    EEUnitAction* theResult = NULL;
    if (this->mAIScript != NULL) {
        std::map<long, EEUnitAction*>::iterator theEntry = this->mAIScript->find(inKey);
        if (theEntry != this->mAIScript->end())
            theResult = theEntry->second;
    }
    return theResult;
}

// FUNCTION: EXE 0x6364f3
// Turns each turret of a living unit back toward straight ahead by at most its turn rate for this tick
// port: theValue is a double: the original keeps it on the x87 stack, unrounded
void EEUnitClass::TurnTurretsBack(EEComplexUnit* inUnit)
{
    float theStep = inUnit->mStats->mTurretMaxAngularVelocity;
    theStep *= gPhysics->GetTickSeconds();
    unsigned long theCount = inUnit->GetModel()->GetNumParts();
    if (!(inUnit->mHitPoints > 0))
        return;
    for (unsigned long i = 0; i < theCount; i++) {
        double theValue = inUnit->mTurretAngles[i];
        if (theValue > 0.0f) {
            theValue -= theStep;
            if (theValue < 0.0f)
                theValue = 0.0f;
        } else if (theValue < 0.0f) {
            theValue += theStep;
            if (theValue > 0.0f)
                theValue = 0.0f;
        }
        if (inUnit->mTurretAngles[i] != theValue)
            inUnit->mTurretAngles[i] = theValue;
    }
}

// FUNCTION: EXE 0x63658b
// Sends a goalless unit to the centre of its tile; with a goal, faces the unit to the centre and places it there
// port: theDX, theDepth are doubles: the original keeps them on the x87 stack, unrounded
void EEUnitClass::MoveToTileCentre(EEComplexUnit* inUnit)
{
    GETransformation theTransformation;
    GE3DPoint theLocation(0.0f, 0.0f, 0.0f);
    if (inUnit->mGoalState == NULL) {
        inUnit->SetCurrentPhysicsAction(0);
        inUnit->DropPath();
        theLocation.SetX(inUnit->mTileX + 0.5f);
        theLocation.SetY(inUnit->GetTileY() + 0.5f);
        theLocation.SetZ(inUnit->mUnitClass->mCanFly == true ? inUnit->mHeight : inUnit->mTile->mHeight);
        inUnit->SetGoal(new EEUGLocation(&theLocation, false, true, false, 0.0f, false, false), 0, 0);
    } else {
        GE3DPoint theTarget(inUnit->mTileX + 0.5f, inUnit->GetTileY() + 0.5f,
                            inUnit->mPhysicalModel.GetLocation().GetZ());
        const GETransformation& theCurrent = inUnit->mPhysicalModel.GetLocation();
        theLocation.SetX(theCurrent.GetX());
        theLocation.SetY(theCurrent.GetY());
        theLocation.SetZ(theCurrent.GetZ());
        double theDX = theTarget.GetX() - theLocation.GetX();
        float theHeading = UMArcTan2(-theDX, theTarget.GetY() - theLocation.GetY());
        theTransformation.SetPosition(theTarget);
        theTransformation.SetOrientationYPR(theHeading, 0.0f, 0.0f);
        inUnit->mOrientation = GEOrientation(theHeading, 0.0f, 0.0f);
        double theDepth = 1.0f - gWorldTable.GetFloatValue(0x4e);
        theTarget.SetX(0.0f);
        theTarget.SetY(theDepth);
        theTarget.SetZ(0.0f);
        theTransformation.Apply(theTarget, theLocation);
        theTransformation.SetX(theLocation.GetX());
        theTransformation.SetY(theLocation.GetY());
        theTransformation.SetZ(theLocation.GetZ());
        long theX;
        long theY;
        EEUpdateUnitTile(&theTransformation, inUnit, &theX, &theY);
    }
}

#include "ee/EEPathManager.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEAIPathGoalModifierBase.h"
#include "ee/EEAIBoundedPathGoalModifierBase.h"
#include "ee/EEAIPathGoalModifiers.h"
#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x6222a8
// Requests a path from the unit's tile to its goal (cancelling its paths when it already stands there), setting
// its start heading when unset and an enemy-avoidance modifier for players that avoid enemies; idles when pathless
// A location goal's group path state and auto-waypoint flag pick the revisions and the graph; a unit without
// waypoints afterwards goes to physics action 4
// DEVIATION (AoC as a mod): opened for override: an expansion asks for a unit's path its own way (Art of Conquest:
// space units, its path request's own flag)
EE_OVERRIDABLE(simulation)
void EEUnitClass::PathToGoal(EEComplexUnit* inUnit)
{
    EEAIGPModifierEnemyAvoidance* theModifier = NULL;
    GE3DPoint theGoalPoint;
    EEUnitGoal* theGoal = inUnit->mGoalState;
    bool theUseGraph;
    inUnit->DropPath();
    theGoal->GetDestination(inUnit, theGoalPoint);
    if (this->mDomains & kMovementSea)
        inUnit->UpdateWaterState(true);
    if (inUnit->mStats->mMaxVelocity > 0.0f) {
        GE3DPoint thePosition;
        GEVector theForward(0.0f, 1.0f, 0.0f);
        GEVector theDirection;
        const GETransformation& theLocation = inUnit->mPhysicalModel.GetLocation();
        if (theLocation.GetX() == theGoalPoint.mX && theLocation.GetY() == theGoalPoint.GetY() &&
            theLocation.GetZ() == theGoalPoint.GetZ()) {
            gPathManager.CancelPaths(inUnit, true);
        } else {
            thePosition.mX = theLocation.GetX();
            thePosition.mY = theLocation.GetY();
            thePosition.mZ = 0.0f;
            if (inUnit->mInitialContactHeading == kHeadingUnset) {
                theLocation.Apply(theForward, theDirection);
                float theHeading = UMArcTan2(-theDirection.mX, theDirection.GetY());
                if (inUnit->mInitialContactLocation != thePosition)
                    inUnit->mInitialContactLocation = thePosition;
                if (inUnit->mInitialContactHeading != theHeading)
                    inUnit->mInitialContactHeading = theHeading;
            }
            long theRevs = -1;
            EEUGLocation* theLocationGoal = theGoal->mKind == kGoalLocation ? static_cast<EEUGLocation*>(theGoal) : 0;
            if (theLocationGoal != NULL) {
                theUseGraph = !theLocationGoal->mIsAutoWaypoint && !theGoal->mB1D;
                if (theLocationGoal->mGroupPathState == 1) {
                    theRevs = 15;
                    theLocationGoal->mGroupPathState = 2;
                }
            } else {
                theUseGraph = !theGoal->mB1D;
            }
            if (inUnit->mPlayer->AvoidsEnemies(inUnit))
                theModifier = new EEAIGPModifierEnemyAvoidance(inUnit->mPlayer->GetPlayerID());
            theGoal->mPathAttempts++;
            EETileCoordinate theTo(UMFloor(theGoalPoint.mX), UMFloor(theGoalPoint.GetY()));
            // DEVIATION (AoC as a mod): RequestUnitPath's wider argument list (false: Empire Earth's request)
            gPathManager.RequestUnitPath(inUnit, inUnit->GetTile(), theTo, false, theRevs, theUseGraph, theModifier, false);
            if (theModifier != NULL)
                theModifier->Dereference();
        }
    }
    if (inUnit->mWaypoints.size() == 0)
        inUnit->SetCurrentPhysicsAction(4);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x636a83
// Counts one unit of the class gone and records the time when the last one goes
void EEUnitClass::UnitRemoved()
{
    if (--this->mNumUnits == 0)
        this->mLastUnitGoneTime = TMGetTime();
}

// (new) Gives the class table a store of inSize entries when it holds fewer: the classes it holds stay at their unit
// types, the rest are NULL. The original's store is never freed
void EEGrowUnitClassTable(unsigned long inSize)
{
    if (inSize <= gUnitClassTableSize)
        return;
    EEUnitClass** theStore = new EEUnitClass*[inSize]();
    for (unsigned long i = 0; i < gUnitClassTableSize; i++)
        theStore[i] = gUnitClassTable[i];
    if (gUnitClassTable != gUnitClassStore)
        delete[] gUnitClassTable;
    gUnitClassTable = theStore;
    gUnitClassTableSize = inSize;
}

// FUNCTION: EXE 0x636a9c
// Adds a unit class to the class table under its unit type and to the list of unit types, keeping a reference
void EEUnitClass::RegisterUnitClass(EEUnitClass* inClass)
{
    if (inClass == NULL)
        return;
    inClass->Reference();
    // DEVIATION (AoC as a mod): a unit type past the class table's end gets the table grown to hold it
    EEGrowUnitClassTable(inClass->mUnitType + 1);
    gUnitClassTable[inClass->mUnitType] = inClass;
    inClass->mRoles = EEUnitRolesOf(inClass->mUnitType, inClass->mCategory);   // DEVIATION (AoC as a mod): its roles (ee/EEUnitRoles.h)
    EEUnitClass::sUnitTypes.push_back(inClass->mUnitType);
}

// FUNCTION: EXE 0x636ac6
// Removes a placed unit (not a path marker) from the map's unit region that holds its tile
// NEAR: the original calls a vector remove helper 0x239ee2 (find + erase; a COMDAT of this unit)
void EEUnitClass::RemoveFromRegion(EEUnit* inUnit)
{
    EEMap* theMap = ::gWorld.mMap;
    U2DPoint<long> theRegion(0, 0);
    RTSRegionTable<EEComplexUnit*>* theTable = theMap->mUnitRegions;
    if (inUnit->mTileNode == NULL || inUnit->IsPathMarker())
        return;
    theRegion = U2DPoint<long>(inUnit->GetTileX() / theTable->mRegionSize, inUnit->GetTileY() / theTable->mRegionSize);
    EEComplexUnit* theUnit = inUnit->GetComplexUnit();
    RTSRegion<EEComplexUnit*>* theList = theTable->GetRegion(theRegion);
    if (theList != NULL)
        theList->Remove(theUnit);
}

// FUNCTION: EXE 0x636b33
// Releases the class table's entry for a unit type and clears it
void EEUnitClass::ReleaseUnitClass(unsigned long inUnitType)
{
    EEUnitClass*& theEntry = gUnitClassTable[inUnitType];
    if (theEntry != NULL)
        theEntry->Dereference();
    theEntry = NULL;
}

// FUNCTION: EXE 0x636b55
// Removes a unit from the tile it stands on, if any
void EEUnitClass::RemoveFromTile(EEUnit* inUnit)
{
    RTSTile* theTile = inUnit->mTile;
    if (theTile != NULL)
        theTile->RemoveUnit(inUnit);
}

// FUNCTION: EXE 0x636b69
// Moves a unit on along its path: a melee attacker closing in retargets or sidesteps to the less crowded side;
// otherwise merges a short bounded path toward the goal into its waypoints, or stops when it is already there
// The sidestep counts the units on the side tiles of the unit and of the goal; a diagonal squeeze counts as blocked.
// The bounded path runs to the goal or a waypoint further on, avoiding mBoundedPathTiles
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x6225e7)
// port: theScale is a double: the original keeps it on the x87 stack, unrounded
void EEUnitClass::FindPath(EEComplexUnit* inUnit)
{
    std::vector<GE3DPoint> thePath;
    std::vector<U2DPoint<long> > theLine;
    std::vector<U2DPoint<long> > theTiles;
    GE3DPoint theGoalPoint;
    EEUnitGoal* theGoal = inUnit->GetGoal();
    EEUnitGoal* theAttack = inUnit->mActiveGoal;
    bool theReached = false;
    GE3DPoint thePosition;
    U2DPoint<long> theTile;
    U2DPoint<long> theSideTile;
    EEUnit* theDummy;
    inUnit->GetPosition(thePosition);
    if (theGoal != NULL) {
        theGoal->GetGoalLocation(theGoalPoint);
        theTile = U2DPoint<long>(UMFloor(theGoalPoint.GetX()), UMFloor(theGoalPoint.GetY()));
        if (inUnit->mUnitClass->mIsMelee && inUnit->mVelocity > 0.0f && theAttack != NULL && theAttack->mKind == kGoalAttackUnit) {
            float theRange = inUnit->mUnitClass->mInnerCollisionSphere + inUnit->mUnitClass->mInnerCollisionSphere + 5.0f;
            bool theFirst;
            if (theGoalPoint.GetX() > 0.1f && thePosition.DistanceToSquared(theGoalPoint) < theRange * theRange) {
                theFirst = static_cast<EEUGAttackUnit*>(theAttack)->mSidestepCount < 1;
                inUnit->DropPath();
            } else {
                theFirst = false;
            }
            if (theFirst) {
                EEComplexUnit* theTarget = static_cast<EEUGAttackUnit*>(theAttack)->mTarget->GetComplexUnit();
                if (theTarget->mUnitClass->mIsWall || !theGoal->mB1C) {
                    inUnit->IgnoreTarget(theTarget);
                    EETileCoordinate theUnitTile = inUnit->GetTile();
                    EEFOFindNewTargetInMeleeRange theScreen(inUnit, theTarget);
                    if (EEFindNewTarget(&theScreen, theAttack, inUnit, &theUnitTile, 1,
                                   theTarget != NULL ? theTarget->mUnitClass->mIsWall : false, 1)) {
                        static_cast<EEUGAttackUnit*>(theAttack)->mSidestepCount = 0;
                        return;
                    }
                }
                inUnit->mCollisionResolutionCount = 0.0f;
                inUnit->SetBlockingUnit(NULL);
                inUnit->GetPosition(thePosition);
                float theRadius = inUnit->mUnitClass->mInnerCollisionSphere;
                GEVector theSide(-(theGoalPoint.GetY() - thePosition.GetY()), theGoalPoint.GetX() - thePosition.GetX(), 0.0f);
                long theLeft = 0;
                long theRight = 0;
                theSide.Normalize();
                double theScale = theRadius + theRadius;
                theSide.mX *= theScale;
                theSide.mY *= theScale;
                theSide.mZ *= theScale;
                // the left side: beside the unit, then beside the goal
                thePosition.mY += theSide.GetY();
                thePosition.mX += theSide.GetX();
                theSideTile = U2DPoint<long>(UMFloor(thePosition.GetX()), UMFloor(thePosition.GetY()));
                if (EECanStandOn(theSideTile, inUnit)) {
                    if (UMAbs(theSideTile.GetX() - inUnit->GetTileX()) == 1 && UMAbs(theSideTile.GetY() - inUnit->GetTileY()) == 1 &&
                        EEIsTileTopAbove(theSideTile.GetX(), inUnit->GetTileY(), 0.0f, &theDummy, true) &&
                        EEIsTileTopAbove(inUnit->GetTileX(), theSideTile.GetY(), 0.0f, &theDummy, true)) {
                        theLeft = 0x7fffffff;
                    } else {
                        for (RTSTileUnitNode* theNode = gWorld.mMap->GetTile(theSideTile.GetX(), theSideTile.GetY())->mUnits;
                             theNode != NULL; theNode = theNode->mNext)
                            theLeft++;
                    }
                }
                theGoalPoint.mY += theSide.GetY();
                theGoalPoint.mX += theSide.GetX();
                theTile = U2DPoint<long>(UMFloor(theGoalPoint.GetX()), UMFloor(theGoalPoint.GetY()));
                if (EECanStandOn(theTile, inUnit)) {
                    if (UMAbs(theTile.GetX() - inUnit->GetTileX()) == 1 && UMAbs(theTile.GetY() - inUnit->GetTileY()) == 1 &&
                        EEIsTileTopAbove(theTile.GetX(), inUnit->GetTileY(), 0.0f, &theDummy, true) &&
                        EEIsTileTopAbove(inUnit->GetTileX(), theTile.GetY(), 0.0f, &theDummy, true)) {
                        theLeft = 0x7fffffff;
                    } else {
                        for (RTSTileUnitNode* theNode = gWorld.mMap->GetTile(theTile.GetX(), theTile.GetY())->mUnits;
                             theNode != NULL; theNode = theNode->mNext)
                            theLeft = static_cast<int32_t>(static_cast<uint32_t>(theLeft) + 1u);   // preserve retail 32-bit signed wrap from 0x7fffffff for cross-OS lockstep parity
                    }
                }
                // the right side (a squeeze beside the unit settles it)
                thePosition.mY -= theSide.GetY() + theSide.GetY();
                thePosition.mX -= theSide.GetX() + theSide.GetX();
                theSideTile = U2DPoint<long>(UMFloor(thePosition.GetX()), UMFloor(thePosition.GetY()));
                bool theSqueezed = false;
                if (EECanStandOn(theSideTile, inUnit)) {
                    if (UMAbs(theSideTile.GetX() - inUnit->GetTileX()) == 1 && UMAbs(theSideTile.GetY() - inUnit->GetTileY()) == 1 &&
                        EEIsTileTopAbove(theSideTile.GetX(), inUnit->GetTileY(), 0.0f, &theDummy, true) &&
                        EEIsTileTopAbove(inUnit->GetTileX(), theSideTile.GetY(), 0.0f, &theDummy, true)) {
                        theRight = 0x7fffffff;
                        theSqueezed = true;
                    } else {
                        for (RTSTileUnitNode* theNode = gWorld.mMap->GetTile(theSideTile.GetX(), theSideTile.GetY())->mUnits;
                             theNode != NULL; theNode = theNode->mNext)
                            theRight++;
                    }
                }
                if (!theSqueezed) {
                    theGoalPoint.mY -= theSide.GetY() + theSide.GetY();
                    theGoalPoint.mX -= theSide.GetX() + theSide.GetX();
                    theTile = U2DPoint<long>(UMFloor(theGoalPoint.GetX()), UMFloor(theGoalPoint.GetY()));
                    if (EECanStandOn(theTile, inUnit)) {
                        if (UMAbs(theTile.GetX() - inUnit->GetTileX()) == 1 && UMAbs(theTile.GetY() - inUnit->GetTileY()) == 1 &&
                            EEIsTileTopAbove(theTile.GetX(), inUnit->GetTileY(), 0.0f, &theDummy, true) &&
                            EEIsTileTopAbove(inUnit->GetTileX(), theTile.GetY(), 0.0f, &theDummy, true)) {
                            theRight = 0x7fffffff;
                        } else {
                            for (RTSTileUnitNode* theNode = gWorld.mMap->GetTile(theTile.GetX(), theTile.GetY())->mUnits;
                                 theNode != NULL; theNode = theNode->mNext)
                                theRight++;
                        }
                    }
                }
                if (theRight < theLeft && theRight != 0x7fffffff) {
                    inUnit->AddWaypoint(thePosition, false);
                } else {
                    if (theLeft != 0x7fffffff) {
                        thePosition.mY += theSide.GetY() + theSide.GetY();
                        thePosition.mX += theSide.GetX() + theSide.GetX();
                        inUnit->AddWaypoint(thePosition, false);
                        theGoalPoint.mY += theSide.GetY() + theSide.GetY();
                        theGoalPoint.mX += theSide.GetX() + theSide.GetX();
                    } else {
                        static_cast<EEUGAttackUnit*>(theAttack)->mSidestepCount = 1;
                        this->FindPath(inUnit);
                        return;
                    }
                }
                inUnit->AddWaypoint(theGoalPoint, false);
                theGoal->mPathAttempts += 8;
                static_cast<EEUGAttackUnit*>(theAttack)->mSidestepCount++;
                return;
            }
        }
    }
    if (theAttack != NULL && theAttack->mKind == kGoalAttackUnit)
        static_cast<EEUGAttackUnit*>(theAttack)->mSidestepCount = 0;
    if (inUnit->mWaypoints.size() != 0 && (!(inUnit->mUnitClass->mDomains & kMovementSea) || (long)inUnit->mWaypoints.size() >= 3)) {
        theGoalPoint = inUnit->mWaypoints[0].mLocation;
    } else {
        if (theGoal != NULL)
            theGoal->GetDestination(inUnit, theGoalPoint);
        else
            inUnit->GetPosition(theGoalPoint);
    }
    theTile = U2DPoint<long>(UMFloor(theGoalPoint.GetX()), UMFloor(theGoalPoint.GetY()));
    if (theTile.GetX() == inUnit->GetTileX() && theTile.GetY() == inUnit->GetTileY()) {
        inUnit->SetHasArrived(true);
        inUnit->mCollisionResolutionCount = 0.0f;
        inUnit->SetBlockingUnit(NULL);
        if (inUnit->mCollisionState != 8)
            inUnit->mCollisionState = 8;
        return;
    }
    inUnit->mBoundedPathTiles.clear();
    long theIndex;
    if (!(this->mDomains & kMovementAirOrSea)) {
        if ((long)inUnit->mWaypoints.size() > 7)
            theIndex = 7;
        else
            theIndex = inUnit->mWaypoints.size() - 1;
    } else {
        theIndex = inUnit->mWaypoints.size() - 1;
        for (long i = 0; i < (long)inUnit->mWaypoints.size(); i++) {
            if (inUnit->DistanceSquared3D(inUnit->mWaypoints[i].mLocation) >= kMinWaypointDistanceSquared) {
                theIndex = i;
                break;
            }
        }
    }
    EEUnit* theCarrier = static_cast<EEUnit*>(inUnit->mBlockingUnit);
    if (theCarrier != NULL) {
        if (theCarrier->mUnitClass->mInnerCollisionSphere >= 2.0f) {
            EEGetUnitTiles(theCarrier, theTiles, 0.0f);
            for (unsigned long i = 0; i < theTiles.size(); i++)
                inUnit->mBoundedPathTiles.push_back(theTiles[i]);
        } else {
            inUnit->mBoundedPathTiles.push_back(theCarrier->GetTile());
        }
    }
    inUnit->mCollisionResolutionCount = 0.0f;
    inUnit->SetBlockingUnit(NULL);
    long theFromX = UMFloorUnsigned(thePosition.GetX());
    long theFromY = UMFloorUnsigned(thePosition.GetY());
    long theToX = UMFloorUnsigned(theGoalPoint.GetX());
    long theToY = UMFloorUnsigned(theGoalPoint.GetY());
    EEGetTileLine(theFromX, theFromY, theToX, theToY, &theLine, 0, 1);
    if (abs(theFromX - theToX) == 1 && abs(theFromY - theToY) == 1) {
        theLine.push_back(U2DPoint<long>(theFromX, theToY));
        theLine.push_back(U2DPoint<long>(theToX, theFromY));
    }
    if ((long)inUnit->mWaypoints.size() > 1)
        theLine.push_back(U2DPoint<long>(UMFloor(inUnit->mWaypoints[0].mLocation.GetX()), UMFloor(inUnit->mWaypoints[0].mLocation.GetY())));
    if (theIndex >= 0)
        theGoalPoint = inUnit->mWaypoints[theIndex].mLocation;
    else
        inUnit->GetPosition(theGoalPoint);
    theTile = U2DPoint<long>(UMFloor(theGoalPoint.GetX()), UMFloor(theGoalPoint.GetY()));
    for (unsigned long i = 0; i < theLine.size(); i++) {
        if ((theLine[i]).GetX() != theTile.GetX() || (theLine[i]).GetY() != theTile.GetY())
            inUnit->mBoundedPathTiles.push_back(theLine[i]);
    }
    long theType;
    // DEVIATION (AoC as a mod): the movement domain space (kMovementSpace)
    if (!(inUnit->GetUnitClass()->mDomains & kMovementSea))
        theType = (inUnit->GetUnitClass()->mDomains & kMovementSpace) ? 16 : 1;
    else
        theType = 2;
    gPathManager.FindBoundedPath(inUnit, gWorld.mMap, theType, inUnit->GetTile(), theTile, thePath, 50, true, &theReached);
    if (thePath.size() > 1) {
        if (UMFloor(thePath.back().GetX()) == theTile.GetX() && UMFloor(thePath.back().GetY()) == theTile.GetY()) {
            thePath.pop_back();
            thePath.push_back(theGoalPoint);
            EEPathManager::MergeWaypoints(thePath, inUnit->mWaypoints, 0);
            inUnit->DropPath();
            for (unsigned long i = UMFloor(thePath[0].GetX()) == inUnit->GetTileX() && UMFloor(thePath[0].GetY()) == inUnit->GetTileY();
                 i < thePath.size() - 1; i++)
                inUnit->AddWaypoint(thePath[i], false);
            inUnit->SetHasArrived(false);
            if (inUnit->mCollisionState != 1)
                inUnit->mCollisionState = 1;
            return;
        }
        if ((long)inUnit->mWaypoints.size() > 1 &&
            UMFloor((*(inUnit->mWaypoints.end() - 2)).mLocation.GetX()) == theTile.GetX() &&
            UMFloor((*(inUnit->mWaypoints.end() - 2)).mLocation.GetY()) == theTile.GetY()) {
            EEPathManager::MergeWaypoints(thePath, inUnit->mWaypoints, 0);
            inUnit->DropPath();
            for (unsigned long i = 0; i < thePath.size(); i++)
                inUnit->AddWaypoint(thePath[i], false);
            inUnit->SetHasArrived(false);
            if (inUnit->mCollisionState != 1)
                inUnit->mCollisionState = 1;
            return;
        }
    }
    if (inUnit->mCollisionState == 2) {
        inUnit->SetBlockingUnit(NULL);
        inUnit->mCollisionResolutionCount = 0.0f;
        inUnit->SetVelocity(0.0f);
        inUnit->SetCurrentPhysicsAction(6);
        EEUGGather* theGather = dynamic_cast<EEUGGather*>(theGoal);
        if (theGather != NULL && theGather->mResource != NULL && theGather->mResource->mResourceType == kResourceWood)
            inUnit->StartAction(kActionFindNewResource);
        else
            inUnit->StartAction(kActionIdle);
        inUnit->mUnitClass->ActionChanged(inUnit);
        if (inUnit->mCollisionState != 0)
            inUnit->mCollisionState = 0;
    } else {
        inUnit->mCollisionState = 2;
    }
}

// FUNCTION: EXE 0x63795f
// Creates a target screen that accepts units closer to the attacker than its current target
EEFOFindNewTargetInMeleeRange::EEFOFindNewTargetInMeleeRange(EEComplexUnit* inUnit, EEUnit* inTarget)
    : mUnit(inUnit), mTarget(inTarget)
{
    this->mRange = EEGetHitDistanceSquared(inUnit, inTarget, -10000.0f, -10000.0f);
}

// FUNCTION: EXE 0x63799d
// Returns whether a candidate is alive and closer to the attacker than its current target
bool EEFOFindNewTargetInMeleeRange::Virtual04(EEComplexUnit* inUnit)
{
    return inUnit->mHitPoints > 0 && EEGetHitDistanceSquared(this->mUnit, inUnit, -10000.0f, -10000.0f) < this->mRange;
}

bool EEFOFindNewTargetInMeleeRange::Virtual08(EEComplexUnit* inUnit)
{
    return inUnit->mHitPoints > 0 && EEGetHitDistanceSquared(this->mUnit, inUnit, -10000.0f, -10000.0f) < this->mRange;
}

// FUNCTION: EXE 0x6379dd
// Turns an attacked unit on its attacker (or to its location when unseen) and calls idle nearby soldiers to help
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x623450)
void EEUnitClass::Attacked(EEComplexUnit* inUnit)
{
    GE3DPoint thePosition;
    std::vector<EEUnit*> theUnits;
    U2DPoint<long> theTile;
    EEComplexUnit* theTarget = inUnit->mLastAttacker;
    EEUnitGoal* theGoal;
    if (!EEIsSeenByOwnerOf(theTarget, inUnit) && inUnit->GetStats()->mMaxVelocity != 0.0f) {
        theGoal = new EEUGLocation(theTarget->mPhysicalModel.GetLocation().GetX(),
            theTarget->mPhysicalModel.GetLocation().GetY(), 0.0f, false, false, false, 0.0f, false, 0);
    } else {
        theGoal = new EEUGAttackUnit(inUnit, theTarget, false, false);
    }
    inUnit->SetGoal(theGoal, 1, 0);
    if (inUnit->GetPlayer()->GetPlayerID() != 0 &&
        ((inUnit->GetUnitClass()->GetCategory() != kUnitCategoryLandCitizen && inUnit->GetUnitClass()->GetCategory() != kUnitCategoryNavalCitizen) || theTarget->GetPlayer()->GetPlayerID() != 0)) {
        const GETransformation& theLocation = inUnit->mPhysicalModel.GetLocation();
        thePosition.SetX(theLocation.GetX());
        thePosition.SetY(theLocation.GetY());
        thePosition.SetZ(theLocation.GetZ());
        EEGetUnitsNear(thePosition, kCallForHelpRadius, theUnits);
        for (long i = (long)theUnits.size() - 1; i >= 0; --i) {
            // The original uses the returned object as an EEComplexUnit directly.
            EEComplexUnit* theUnit = static_cast<EEComplexUnit*>(theUnits[i]);
            if (!(theUnit->GetHitPoints() > 0) || theUnit->GetPlayer() != inUnit->GetPlayer() ||
                !theUnit->mBehavior->mCanTargetEnemies || !theUnit->mBehavior->CanMoveFreely(theUnit) || theUnit->GetUnitClass()->mIsProjectile ||
                theUnit->GetUnitClass()->GetCategory() == kUnitCategoryLandCitizen || !theUnit->CanAttackClass(theTarget->GetUnitClass()) ||
                theUnit->IsTargetIgnored(theTarget, true))
                continue;
            EEUnitGoal* theCurrent = theUnit->mGoalState;
            if (theCurrent != NULL) {
                if (theCurrent->GetB1C() || theCurrent->mKind != kGoalAttackUnit)
                    continue;
                if (!static_cast<EEUGAttackUnit*>(theCurrent)->mTarget->GetUnitClass()->IsLandBuilding() || static_cast<EEUGAttackUnit*>(theUnit->mGoalState)->mTarget->GetStats()->mAttack != 0.0f)
                    continue;
            }
            if (!(!EEIsAttackReachable(theUnit, theTarget, &theTile))) {
                EEUnitGoal* theCopy = theGoal->Clone();
                if (theUnit->GetClass()->FindAction(theCopy->GetStartAction()) != NULL) {
                    theUnit->SetGoal(theCopy, 1, 0);
                    theUnit->StartAction(theCopy->GetStartAction());
                    theUnit->GetUnitClass()->ActionChanged(theUnit);
                }
            } else {
                theUnit->IgnoreTarget(theTarget);
            }
        }
        theUnits.clear();
    }
    if (inUnit->mLastAttacker != NULL)
        inUnit->mLastAttacker->Dereference();
    inUnit->mLastAttacker = NULL;
}

// FUNCTION: EXE 0x637ca6
// Sends a unit running away from its attacker or pursuer to the first standable spot of up to 8 directions
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x62371e)
void EEUnitClass::FleeAttacker(EEComplexUnit* inUnit)
{
    GE2DPoint theDestination;
    EEUnitGoal* theOldGoal = inUnit->mGoalState;
    EEComplexUnit* theEnemy = inUnit->mLastAttacker;
    if (theEnemy == NULL)
        theEnemy = EEGetPursuerOf(inUnit);
    if (theEnemy != NULL) {
        long theDistance;
        long theDirection;
        if (inUnit->mPlayer->GetPlayerID() != 0) {
            // DEVIATION (AoC as a mod): the unit's line of sight with its sight bonus (Art of Conquest's text;
            // the bonus is 0 in Empire Earth)
            theDistance = UMFloatToLong(inUnit->GetLineOfSight() * kFleeDistanceScale);
            theDirection = EEGetDirectionTo(inUnit, theEnemy);
            theDirection = EETurnAway(theDirection, true);
        } else {
            theDistance = gPhysics->GetRandom(1L, 2L);
            theDirection = EEGetDirectionTo(inUnit, theEnemy);
            theDirection = EETurnAway(theDirection, false);
        }
        long theCount = 0;
        do {
            GE2DPoint theOrigin(inUnit->mPhysicalModel.GetLocation().GetX(), inUnit->mPhysicalModel.GetLocation().GetY());
            EEMoveInDirection(theOrigin, theDestination, theDirection, theDistance);
            theDirection = (theDirection + 1) % 8;
            ++theCount;
            if (theCount > 7)
                break;
            EETileCoordinate theTile(UMFloor(theDestination.GetX()), UMFloor(theDestination.GetY()));
            if (EECanStandOn(theTile, inUnit))
                break;
        } while (true);
        if (theCount <= 7) {
            EEUnitGoal* theGoal = new EEUGLocation(theDestination, true, true, false, 0.0f, false, 0);
            inUnit->SetGoal(theGoal, theOldGoal != NULL && theOldGoal->mKind == kGoalExplore, 0);
            inUnit->StartAction(kActionPrepareToMove);
            this->ActionChanged(inUnit);
        } else {
            inUnit->StartAction(kActionIdle);
            inUnit->mUnitClass->ActionChanged(inUnit);
        }
    } else {
        this->Flee(inUnit);
    }
    if (inUnit->mLastAttacker != NULL)
        inUnit->mLastAttacker->Dereference();
    inUnit->mLastAttacker = NULL;
}

// FUNCTION: EXE 0x637f2f
// Spawns the class's death unit where the unit (or its container) was and launches it at that ground point
void EEUnitClass::CreateDeathUnit(EEComplexUnit* inUnit)
{
    EEUnitClass* theClass = this->mDeathSpawnClass;
    if (theClass == NULL)
        return;
    GETransformation theTransformation(false);
    long theX, theY;
    if (inUnit->mContainer == NULL) {
        theTransformation = inUnit->mPhysicalModel.GetLocation();
        theX = inUnit->GetTileX();
        theY = inUnit->GetTileY();
    } else {
        theTransformation = inUnit->mContainer->mPhysicalModel.GetLocation();
        theX = inUnit->mContainer->GetTileX();
        theY = inUnit->mContainer->GetTileY();
    }
    if (!(theTransformation.GetZ() > 0.0f))
        theTransformation.SetZ(0.3f);
    EEUnit* theCreated = theClass->CreateUnit(theX, theY, inUnit->mPlayer->GetPlayerID(), false, NULL);
    EEComplexUnit* theComplex = theCreated->GetComplexUnit();
    EEUnitGoal* theGoal = new EEUGAttackGround(GE3DPoint(theTransformation.GetX(), theTransformation.GetY(),
                                                         theTransformation.GetZ()), false);
    theComplex->SetVelocity(0.0f);
    theComplex->SetLauncherClass(theCreated->GetUnitClass());
    // The shipping routine gives the newly created unit itself as owner.
    theComplex->SetOwner(theComplex);
    theComplex->SetProjectileStart(GE3DPoint(theTransformation.GetX(), theTransformation.GetY(),
                                      theTransformation.GetZ()));
    theComplex->SetGoal(theGoal, 0, 0);
    theComplex->StartAction(kActionAdvance);
    theComplex->mUnitClass->ActionChanged(theComplex);
    if (theComplex->mUnitClass->mMuzzleFlashEffect != NULL) {
        gEffectManager->CreatePlacedEffect(GE3DPoint(theTransformation.GetX(), theTransformation.GetY(),
                                                     theTransformation.GetZ()), theComplex->mUnitClass->mMuzzleFlashEffect, NULL);
    }
}

// FUNCTION: EXE 0x638087
// Fires the class's projectile from the unit's turret weapon point at a target or ground location;
// without a turret part, fires a plain shot
// The launch point is the weapon tag point mWeaponTagPoint scaled by the stats' scale and turned by the turret's
// yaw, under the unit's transformation; the shot is owned by inUnit
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x623a53): a pure rewrite: the
// attack goal's last argument written out (false, its default) and LaunchShot's cargo, NULL, which Empire Earth's text
// of it does not read
void EEUnitClass::LaunchFromTurret(EEComplexUnit* inUnit, EEUnit* inTarget, GE3DPoint& inLocation)
{
    GE3DPoint thePoint;
    GE3DPoint theWorld;
    GETransformation theLocation(inUnit->mPhysicalModel.GetLocation());
    GETransformation theOrientation;
    EEUnitClassUpgrade* theStats = inUnit->mStats;
    EEModel* theModel = inUnit->GetModel();
    EETagPointList* theList = theModel->mTagPoints[inUnit->GetAnimation()];
    unsigned long thePart = 0;
    unsigned long theIndex = inUnit->mWeaponTagPoint;
    if (theModel->FindTurretPart(theList->GetTagPoint(theIndex)->mModel, thePart) == 0) {
        theOrientation.SetOrientationYPR(inUnit->mTurretAngles[thePart], 0.0f, 0.0f);
        unsigned long theFrame = inUnit->mPhysicalModel.GetFrame();
        theList->GetTagPoint(theIndex)->GetOffset(theFrame, theOrientation, thePoint);
        thePoint.mX = theStats->mScale * thePoint.mX;
        thePoint.mY = theStats->mScale * thePoint.GetY();
        thePoint.mZ = theStats->mScale * thePoint.mZ;
        theLocation.Apply(thePoint, theWorld);
        GETransformation theLaunch(false);
        (theList->mPoints[theIndex])->GetTransformation(inUnit->mPhysicalModel.GetFrame(), theLocation,
                                                                  theOrientation, theLaunch);
        theLaunch.mMatrix[0][3] = theWorld.mX;
        theLaunch.mMatrix[1][3] = theWorld.GetY();
        theLaunch.mMatrix[2][3] = theWorld.mZ;
        EEUnit* theShot = this->mProjectileClass->CreateUnitAt(theLaunch, inUnit->mPlayer->GetPlayerID(), false, inUnit);
        if (this->mCreationEffect != NULL)
            gEffectManager->CreateUnitEffect(theShot, this->mCreationEffect, NULL, false, 0, 0);
        theShot->GetComplexUnit()->SetLauncherClass(this);
        theShot->GetComplexUnit()->SetOwner(inUnit);
        EEUnitGoal* theGoal;
        if (inTarget != NULL)
            theGoal = new EEUGAttackUnit(theShot->GetComplexUnit(), inTarget, false, false);
        else
            theGoal = new EEUGAttackGround(inLocation, false);
        theShot->GetComplexUnit()->SetGoal(theGoal, 0, 0);
        theShot->GetComplexUnit()->SetVelocity(inUnit->mVelocity);
        theShot->GetComplexUnit()->SetHeight(inUnit->mPhysicalModel.GetLocation().GetZ());
        this->mProjectileClass->LaunchProjectile(theShot->GetComplexUnit(), inLocation);
    } else
        this->LaunchShot(inUnit, inTarget, inLocation, NULL);
}

// FUNCTION: EXE 0x6382fd
// Unloads the class's acknowledge, selection, death and creation sounds, its model and its button
void EEUnitClass::UnloadClassMedia()
{
    long i;
    for (i = 0; i < 2; i++)
        if (this->mAcknowledgeSounds[i] != NULL)
            this->mAcknowledgeSounds[i]->UnloadMedia();
    for (i = 0; i < 2; i++)
        if (this->mSelectionSounds[i] != NULL)
            this->mSelectionSounds[i]->UnloadMedia();
    if (this->mDeathSound != NULL)
        this->mDeathSound->UnloadMedia();
    if (this->mCreationSound != NULL)
        this->mCreationSound->UnloadMedia();
    if (this->mModel != NULL)
        this->mModel->UnloadMedia();
    if (this->mButton != NULL)
        this->mButton->Release();
}

// FUNCTION: EXE 0x638376
// Releases a human player's buttons for the class's research technologies and commands, and calamity media
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x623d3e)
void EEUnitClass::UnloadButtons(EEPlayer* inPlayer)
{
    EETechTree* theTree = inPlayer->mTechnologies;
    if (theTree != NULL) {
        // DEVIATION (AoC as a mod): the count both games' classes answer (Art of Conquest's text: the list's size)
        for (long i = 0; i < this->GetNumResearchTechnologies(); i++) {
            EETechTreeNode* theNode = theTree->Get(this->mResearchTechnologies[i]);
            // a technology missing from the player's tree has nothing to release (its data used to be read
            // through NULL)
            if (theNode == NULL)
                continue;
            if (inPlayer->IsHuman() == true)
                theNode->mButton->Release();
            RTSTechTreeNodeData* theData = theNode->mData;
            if (theData->mKind == 5) {
                EECalamityEnum theEnum = (EECalamityEnum)theData->mCalamity;
                USingleton<EECalamityManager>::GetInstance()->UnloadMedia(inPlayer, theEnum);
            }
        }
    }
    for (long j = 0; j < 9; j++)
        if (this->mCommands[j] >= 2 && this->mCommands[j] < 0x32 && inPlayer->IsHuman() == true)
            EEButtonObject::Get(this->mCommands[j])->Release();
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x623dff
// Unloads a player's media for the classes this class spawns and for all its effects, and marks it unloaded
// DEVIATION (AoC as a mod): opened for override: an expansion unloads a class's media by its own list (Art of
// Conquest: the paratrooper rally flag, the remains class, three effects more)
EE_OVERRIDABLE(simulation)
void EEUnitClass::UnloadMedia(EEPlayer* inPlayer)
{
    if (this->mUnitType == kUnitTypeAirport) {
        inPlayer->UnloadUnitClassMedia(0xf0);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagFighter)->Unload();
        EEGraphicEffect::Get(kGraphicEffectRallyFlagBomber)->Unload();
        EEGraphicEffect::Get(kGraphicEffectRallyFlagAtomicBomber)->Unload();
    }
    if (this->mUnitType == kUnitTypeGranaryImproved || this->mUnitType == kUnitTypeGranary)
        inPlayer->UnloadUnitClassMedia(0x2a);
    if (this->mProjectileClass != NULL)
        inPlayer->UnloadUnitClassMedia(this->mProjectileClass->mUnitType);
    if (this->mScaffoldingClass != NULL)
        inPlayer->UnloadUnitClassMedia(this->mScaffoldingClass->mUnitType);
    if (this->mDeathClass != NULL)
        inPlayer->UnloadUnitClassMedia(this->mDeathClass->mUnitType);
    if (this->mDeathSpawnClass != NULL)
        inPlayer->UnloadUnitClassMedia(this->mDeathSpawnClass->mUnitType);
    if (this->mAttachedEffect != NULL)
        this->mAttachedEffect->Unload();
    if (this->mDeathEffect != NULL)
        this->mDeathEffect->Unload();
    if (this->mDamageEffect != NULL)
        this->mDamageEffect->Unload();
    if (this->mHealEffect != NULL)
        this->mHealEffect->Unload();
    if (this->mFireTrailEffect != NULL)
        this->mFireTrailEffect->Unload();
    if (this->mTrailEffect != NULL)
        this->mTrailEffect->Unload();
    if (this->mMuzzleFlashEffect != NULL)
        this->mMuzzleFlashEffect->Unload();
    if (this->mRippleEffect != NULL)
        this->mRippleEffect->Unload();
    if (this->mSplashEffect != NULL)
        this->mSplashEffect->Unload();
    if (this->mImpactSparksEffect != NULL)
        this->mImpactSparksEffect->Unload();
    if (this->mImpactBloodEffect != NULL)
        this->mImpactBloodEffect->Unload();
    if (this->mEffect090 != NULL)
        this->mEffect090->Unload();
    if (this->mCreationEffect != NULL)
        this->mCreationEffect->Unload();
    if (this->mEffect098 != NULL)
        this->mEffect098->Unload();
    if (this->mEffect09C != NULL)
        this->mEffect09C->Unload();
    if (this->mEffect0A0 != NULL)
        this->mEffect0A0->Unload();
    if (this->mEffect0A4 != NULL)
        this->mEffect0A4->Unload();
    if (this->mEffect0A8 != NULL)
        this->mEffect0A8->Unload();
    if (this->mSpecialAttackEffect != NULL)
        this->mSpecialAttackEffect->Unload();
    if (this->mEffect0B0 != NULL)
        this->mEffect0B0->Unload();
    if (this->mShotEffect != NULL)
        this->mShotEffect->Unload();
    if (this->mLeprosyEffect != NULL)
        this->mLeprosyEffect->Unload();
    if (this->mPlagueEffect != NULL)
        this->mPlagueEffect->Unload();
    if (this->mPulseCannonEffect != NULL)
        this->mPulseCannonEffect->Unload();
    if (this->mMoraleEffect != NULL)
        this->mMoraleEffect->Unload();
    if (this->mBattleCryEffect != NULL)
        this->mBattleCryEffect->Unload();
    this->mIsMediaLoaded = false;
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x62405b
// Fires a shot when an attacking unit's animation steps across its attack set's first sound frame
// DEVIATION (AoC as a mod): opened for override: an expansion fires on more frames of an attack (Art of Conquest: on
// the second sound frame too)
EE_OVERRIDABLE(simulation)
void EEUnitClass::FireOnAttackFrame(EEComplexUnit* inUnit, long inArg, long inFrame)
{
    long theIndex = (inUnit->mStats->mCanFireOverWalls && inUnit->mIsFiringHigh) ? 8 : 0;
    unsigned long theFirst = inUnit->GetModel()->mSound1Frames[theIndex];
    unsigned long theOld = inUnit->mPhysicalModel.GetFrame();
    unsigned long theFrame = inFrame;
    if (inUnit->GetAnimation() == theIndex && inArg != 0 && !inUnit->mIsAnimationPaused &&
        ((theFirst > theFrame && (theOld >= theFirst || theOld <= theFrame)) ||
         (theFrame > theFirst && (theOld <= theFrame && theOld >= theFirst))))
        this->FireShot(inUnit);
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x6240d8
// Uncloaks a unit while an enemy is within its cloak radius and moves it on the minimap when that changes
// DEVIATION (AoC as a mod): opened for override: an expansion cloaks and uncovers by its own rule (Art of Conquest:
// along the part chain, a camouflage radius, no search at radius 0)
EE_OVERRIDABLE(simulation)
void EEUnitClass::UpdateCloakDetection(EEComplexUnit* inUnit)
{
    std::vector<EEUnit*> theUnits;
    GE3DPoint thePosition;
    EEPlayer* thePlayer = inUnit->mPlayer;
    long theRadius = 0;
    bool theOldConcealed = inUnit->mIsCloakable ? inUnit->mIsCloaked : false;
    bool theConcealed = true;
    if (!(inUnit->mHitPoints > 0))
        return;
    inUnit->GetPosition(thePosition);
    bool theOldVisible = EEIsCloakedEnemyOf(inUnit, ::gWorld.GetCurrentPlayer());
    if (inUnit->mIsCloaked != true)
        inUnit->mIsCloaked = true;
    if (inUnit->HasEffect(8)) {
        long theInput = theRadius;
        inUnit->mAffectingAreaEffects.ApplyModifiers(3, theInput, theRadius, inUnit);
        theRadius = max(theRadius, this->mCloakRadius);
    } else
        theRadius = this->mCloakRadius;
    if (EEGetUnitsNear(thePosition, (float)theRadius + 0.5f, theUnits) > 0) {
        for (std::vector<EEUnit*>::iterator it = theUnits.begin(); it != theUnits.end(); ++it) {
            EEUnit* theOther = *it;
            if (theOther == inUnit || !(theOther->mHitPoints > 0) || theOther->mPlayer->GetPlayerID() == 0 ||
                theOther->mUnitClass->mIsProjectile || theOther->mPlayer == thePlayer ||
                thePlayer->mEnemies[theOther->mPlayer->GetPlayerID()] == 0)
                continue;
            if (inUnit->mIsCloaked)
                inUnit->mIsCloaked = false;
            theConcealed = false;
            break;
        }
    }
    bool theVisible = EEIsCloakedEnemyOf(inUnit, ::gWorld.GetCurrentPlayer());
    if (theOldConcealed == theConcealed)
        return;
    if (theOldConcealed && theOldVisible && !theVisible)
        gMiniMap->MoveUnit(inUnit, -10000, -10000, inUnit->GetTileX(), inUnit->GetTileY());
    else if (theConcealed && !theOldVisible && theVisible)
        gMiniMap->MoveUnit(inUnit, inUnit->GetTileX(), inUnit->GetTileY(), -10000, -10000);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x638948
// Turns each turret toward the unit's attack, heal or calamity target by its turn rate; else turns them back
// port: theAngle is a double: the original keeps it on the x87 stack, unrounded
void EEUnitClass::TurnTurrets(EEComplexUnit* inUnit)
{
    GE3DPoint theOffset;
    GE3DPoint theWorldPosition;
    GE2DPoint theTarget;
    GE3DPoint theGoalPosition;
    GETransformation theTransform(inUnit->mPhysicalModel.GetLocation());
    GETransformation theRotation;
    GEVector theDirection;
    GEVector theForward(0.0f, 1.0f, 0.0f);
    GEVector theRotated;
    GEVector thePartFacing;
    GEVector theWorldFacing;
    EEUnitClassUpgrade* theStats = inUnit->mStats;
    EEModel* theModel = inUnit->GetModel();
    float theStep = theStats->mTurretMaxAngularVelocity * gPhysics->mTickSeconds;
    unsigned long theCount = theModel->mTurretParts.size();
    EEUnitGoal* theGoal = inUnit->mGoalState;
    if (theGoal == NULL || (theGoal->mKind != kGoalAttackUnit && theGoal->mKind != kGoalAttackGround && theGoal->mKind != kGoalCastCalamity && theGoal->mKind != kGoalHealUnit)) {
        this->TurnTurretsBack(inUnit);
        return;
    }
    if (theGoal->mKind == kGoalAttackUnit) {
        EEUnit* theUnit = static_cast<EEUGAttackUnit*>(theGoal)->mTarget;
        if (theUnit->GetComplexUnit() != NULL) {
            theTarget.SetX(theUnit->GetComplexUnit()->mPhysicalModel.GetLocation().GetX());
            theTarget.SetY(theUnit->GetComplexUnit()->mPhysicalModel.GetLocation().GetY());
        } else {
            theTarget.SetX((float)theUnit->GetTileX());
            theTarget.SetY((float)theUnit->GetTileY());
        }
    } else if (theGoal->mKind == kGoalHealUnit || theGoal->mKind == kGoalAttackGround || theGoal->mKind == kGoalCastCalamity) {
        theGoal->GetGoalLocation(theGoalPosition);
        theTarget.SetX(theGoalPosition.GetX());
        theTarget.SetY(theGoalPosition.GetY());
    }
    for (unsigned long i = 0; i < theCount; ++i) {
        EETurretPart* thePart = theModel->mTurretParts[i];
        theOffset = thePart->mPosition;
        theOffset.SetX(theStats->GetScale() * theOffset.GetX());
        theOffset.SetY(theStats->GetScale() * theOffset.GetY());
        theOffset.SetZ(theStats->GetScale() * theOffset.GetZ());
        theTransform.Apply(theOffset, theWorldPosition);
        theDirection.SetX(theTarget.GetX() - theWorldPosition.GetX());
        theDirection.SetY(theTarget.GetY() - theWorldPosition.GetY());
        theDirection.SetZ(0.0f);
        theDirection.Normalize();
        float theHeading = UMArcTan2(-theDirection.GetX(), theDirection.GetY());
        float theOld = inUnit->mTurretAngles[i];
        theRotation.SetOrientationYPR(theOld, 0.0f, 0.0f);
        theRotation.Apply(theForward, theRotated);
        (theModel->mTurretParts[i])->mTransformation.Apply(theRotated, thePartFacing);
        theTransform.Apply(thePartFacing, theWorldFacing);
        theWorldFacing.SetZ(0.0f);
        theWorldFacing.Normalize();
        double theAngle = theHeading - UMArcTan2(-theWorldFacing.GetX(), theWorldFacing.GetY());
        if (theAngle < -3.1415927f) theAngle += 6.2831855f;
        else if (theAngle > 3.1415927f) theAngle -= 6.2831855f;
        if (theAngle > 0.0f) {
            if (theAngle > theStep) theAngle = theOld + theStep;
            else theAngle += theOld;
        } else if (theAngle < 0.0f) {
            theAngle = -theAngle;
            if (theAngle > theStep) theAngle = theOld - theStep;
            else theAngle = theOld - theAngle;
        } else theAngle = theOld;
        if (theAngle < -3.1415927f) theAngle += 6.2831855f;
        else if (theAngle > 3.1415927f) theAngle -= 6.2831855f;
        if (theAngle != inUnit->mTurretAngles[i]) inUnit->mTurretAngles[i] = theAngle;
    }
}

// FUNCTION: EXE 0x638ce7
// Advances a unit's animation by this tick, plays the frame sounds and returns the number of frames stepped
// port: theSpeed is a double: the original keeps it on the x87 stack, unrounded
long EEUnitClass::Animate(EEComplexUnit* inUnit)
{
    EESoundObject* theSound = NULL;
    unsigned long theSteps = 0;
    unsigned long theFrame;
    if (inUnit->mIsAnimationPaused) {
        unsigned long theTime = gPhysics->mTickTimeMs + inUnit->mAnimationTime;
        unsigned long theState = inUnit->GetAnimation();
        if (theTime < inUnit->GetModel()->mHoldTimes[theState]) {
            inUnit->SetAnimationTime(theTime);
        } else {
            EEGraphicObject* theObject = inUnit->GetModel();
            theState = inUnit->GetAnimation();
            if (theObject->mLoops[theState]) {
                if (theState != 7 && (inUnit->mStats->mCanFireOverWalls || theState != 8)) {
                    theFrame = theObject->mStartFrames[theState];
                    inUnit->SetIsAnimationPaused(false);
                    inUnit->SetAnimationFrame(theFrame);
                    inUnit->SetAnimationTime(0);
                    if (theFrame == theObject->mSound1Frames[theState])
                        theSound = theObject->mSounds1[theState];
                    else if (theFrame == theObject->mSound2Frames[theState])
                        theSound = theObject->mSounds2[theState];
                } else {
                    if (!(gPhysics->GetRandom() >= 0.5f) || inUnit->mStats->mCanFireOverWalls)
                        inUnit->SetAnimation(7, -1, 0);
                    else
                        inUnit->SetAnimation(8, -1, 0);
                    if (this->mIsHorse && theObject->GetTagPoints(theState, 0x16) != NULL) {
                        bool theAllowed = true;
                        RTSTile* theTile = inUnit->mTile;
                        if (gWorld.mTimeOfDay < 0.45f && gWorld.mTimeOfDay > 0.075f &&
                            (theTile == NULL || theTile->mTerrainType != kTerrainSnow)) {
                            U2DPoint<long> theTile(inUnit->GetTileX(), inUnit->GetTileY());
                            theAllowed = gWorld.mEnvironmentManager->IsInStorm(theTile, false, true);
                        }
                        if (theAllowed && EEIsSeen(inUnit)) {
                            EEEffectManager* theManager = gEffectManager;
                            theManager->CreateEffectBetweenUnits(inUnit, inUnit, EEGraphicEffect::Get(kGraphicEffectHorseBreathUnits), NULL);
                        }
                    }
                }
            } else {
                SESMInstanceNode* theInstance = inUnit->mSound;
                if (theInstance != NULL) {
                    gSoundManager->Stop(theInstance, !gSoundManager->GetIsLooping(theInstance));
                    inUnit->ReleaseSound();
                }
            }
        }
    } else {
        EEGraphicObject* theObject = inUnit->GetModel();
        unsigned long theState = inUnit->GetAnimation();
        float theFraction = 0.0f;
        unsigned long theCount = theObject->mFrameCounts[theState];
        unsigned long theTime = gPhysics->mTickTimeMs + inUnit->mAnimationTime;
        bool theLoop = theObject->mLoops[theState];
        unsigned long theStart = theObject->mStartFrames[theState];
        unsigned long theLast = theObject->mLastFrames[theState];
        unsigned long theOldFrame = inUnit->mPhysicalModel.GetFrame();
        theFrame = theOldFrame;
        unsigned long theFrameTime;
        if (!theObject->mIsSpeedScaled[theState]) {
            theFrameTime = theObject->mFrameTimes[theState];
        } else {
            double theSpeed = inUnit->GetVelocity() / this->GetMaxVelocity();
            if (!(theSpeed >= 0.5f))
                theSpeed = 0.5f;
            float theTurn = inUnit->mAngularVelocity.GetYaw();
            theTurn = (theTurn >= 0.0f ? theTurn : -theTurn) / this->mMaxAngularVelocity;
            if (!(theSpeed >= 0.5f))
                theSpeed = 0.5f;
            if (!(theTurn >= 0.5f))
                theTurn = 0.5f;
            if (theSpeed > theTurn)
                theFrameTime = UMFloatToLong((float)theObject->mFrameTimes[theState] / theSpeed);
            else
                theFrameTime = UMFloatToLong((float)theObject->mFrameTimes[theState] / theTurn);
        }
        unsigned long theRemainder;
        if (theTime < theFrameTime) {
            inUnit->SetAnimationTime(theTime);
            theRemainder = theTime;
        } else {
            if (theFrameTime > 0) {
                theSteps = theTime / theFrameTime;
                theRemainder = theTime - theFrameTime * theSteps;
            } else {
                theRemainder = 0;
                theSteps = 1;
            }
            if (theLoop) {
                // port: in 32 bits: a new unit's frame 0 is below its animation's start frame, and the difference wraps
                // at 2^32 as the original's unsigned long does (a 64-bit long leaves another remainder)
                theFrame = (uint32_t)(theOldFrame - theStart + theSteps) % theCount + theStart;
                if (theFrame > theOldFrame || theObject->mHoldTimes[theState] == 0) {
                    inUnit->SetAnimationFrame(theFrame);
                    inUnit->SetAnimationTime(theRemainder);
                    if (theFrame == theObject->mSound1Frames[theState])
                        theSound = theObject->mSounds1[theState];
                    else if (theFrame == theObject->mSound2Frames[theState])
                        theSound = theObject->mSounds2[theState];
                } else {
                    inUnit->SetIsAnimationPaused(true);
                    inUnit->SetAnimationFrame(theStart);
                    inUnit->SetAnimationTime(0);
                    SESMInstanceNode* theInstance = inUnit->mSound;
                    if (theInstance != NULL) {
                        gSoundManager->Stop(theInstance, !gSoundManager->GetIsLooping(theInstance));
                        inUnit->ReleaseSound();
                    }
                }
            } else if (!inUnit->IsFoundation()) {
                unsigned long theOffset = theOldFrame - theStart + theSteps;
                theFrame = theStart + theOffset;
                if (theOffset < theCount) {
                    inUnit->SetAnimationFrame(theFrame);
                    inUnit->SetAnimationTime(theRemainder);
                    if (theFrame == theObject->mSound1Frames[theState])
                        theSound = theObject->mSounds1[theState];
                    else if (theFrame == theObject->mSound2Frames[theState])
                        theSound = theObject->mSounds2[theState];
                } else {
                    inUnit->SetIsAnimationPaused(true);
                    inUnit->SetAnimationFrame(theLast);
                    inUnit->SetAnimationTime(0);
                    theFrame = theLast;
                    SESMInstanceNode* theInstance = inUnit->mSound;
                    if (theInstance != NULL) {
                        gSoundManager->Stop(theInstance, !gSoundManager->GetIsLooping(theInstance));
                        inUnit->ReleaseSound();
                    }
                }
            }
        }
        if (theFrameTime != 0)
            theFraction = (float)theRemainder / (float)(long)theFrameTime;
        unsigned long theNext;
        if (theStart == theLast)
            theNext = theStart;
        else if (theFrame == theLast)
            theNext = theLoop ? theStart : theFrame;
        else
            theNext = theFrame + 1;
        if (theCount > 4 && theObject->mSharesFrames[theState]) {
            bool theEven = (~theCount & 1) != 0;
            if (theFrame == theLast) {
                theNext = theLoop ? theStart : theFrame;
            } else {
                theNext = theFrame + 1;
                if (theNext != theLast) {
                    theNext = theFrame + 2;
                } else {
                    if (theEven && theLoop)
                        theNext = theStart;
                }
            }
            if (theFrame != theLast || theEven)
                theFraction *= 0.5f;
            if (((theFrame - theStart) & 1) == 1)
                theFraction += 0.5f;
        }
        if (inUnit->mAnimationFraction != theFraction)
            inUnit->mAnimationFraction = theFraction;
        inUnit->SetNextFrame(theNext);
    }
    if (theSound == NULL)
        return theSteps;
    SESMInstanceNode* theInstance = inUnit->mSound;
    unsigned long theSample = theSound->GetSampleID();
    float theVolume, thePan, thePitch;
    if (theSample == gSoundManager->GetSampleID(theInstance)) {
        this->GetSoundParameters(inUnit, theSound, &theVolume, &thePan, &thePitch);
        if (gSoundManager->GetIsLooping(theInstance)) {
            gSoundManager->SetSoundParameters(theInstance, theVolume, thePan, thePitch);
            return theSteps;
        }
    } else {
        if (theInstance != NULL) {
            gSoundManager->Stop(theInstance, !gSoundManager->GetIsLooping(theInstance));
            inUnit->ReleaseSound();
        }
        this->GetSoundParameters(inUnit, theSound, &theVolume, &thePan, &thePitch);
    }
    theInstance = gSoundManager->PlayAndReturnReferencedNode(theSound->GetSampleID(), theVolume, thePan, thePitch,
        theSound->GetLooping(), const_cast<char*>((const char*)this->mName));
    inUnit->SetSound(theInstance);
    if (theInstance != NULL)
        theInstance->Dereference();
    return theSteps;
}

// FUNCTION: EXE 0x6393a9
// Counts down a unit's trail timer and creates the class's trail effect each time it runs out
void EEUnitClass::UpdateTrail(EEComplexUnit* inUnit)
{
    long theTime = inUnit->mTrailEffectTimer;
    if (theTime > 0) {
        long theLeft = theTime - gPhysics->mTickTimeMs;
        if (theLeft < 0)
            theLeft = 0;
        inUnit->SetTrailEffectTimer(theLeft);
    } else {
        gEffectManager->CreateUnitEffect(inUnit, this->mTrailEffect, NULL, 0, 0, 0);
        inUnit->SetTrailEffectTimer(this->mTrailEffect->mTime1);
    }
}

// FUNCTION: EXE 0x6393ff
// Creates ripples behind a unit on water at a rate that grows with its speed
// port: theProgress, theRate are doubles: the original keeps them on the x87 stack, unrounded
void EEUnitClass::UpdateRipples(EEComplexUnit* inUnit)
{
    if (inUnit->mTile == NULL || (inUnit->mTile->mTerrainType != kTerrainDeepWater && inUnit->mTile->mTerrainType != kTerrainShallowWater))
        return;
    long theTime = inUnit->mWakeTimer;
    double theProgress = inUnit->GetVelocity();
    double theRate = inUnit->GetInverseMaxVelocity() * theProgress;
    unsigned long theMaximum = this->mRippleEffect->mTime2;
    if (theTime < theMaximum - (theMaximum - this->mRippleEffect->mTime1) * theRate) {
        long theNewTime = theTime + gPhysics->mTickTimeMs;
        if (inUnit->mWakeTimer != theNewTime)
            inUnit->mWakeTimer = theNewTime;
    } else {
        this->CreateRipples(inUnit);
        if (inUnit->mWakeTimer != 0)
            inUnit->mWakeTimer = 0;
    }
}

// FUNCTION: EXE 0x6394b0
// Returns one over the unit's top speed, its active group's when it moves in one
// DEVIATION (Age of AI, 2026-12-05): opened for override: a mod gives one over a unit's top speed, which times its
// ripples, its own way (Age of AI: one over the unit's speed when it moves faster than its top speed)
EE_OVERRIDABLE(simulation)
float EEComplexUnit::GetInverseMaxVelocity()
{
    if (this->mActiveGroup != NULL)
        return this->mActiveGroup->GetInverseMaxVelocity(this);
    return this->mStats->mInverseMaxVelocity;
}

extern bool& gInCinematic;                   // 0x5318e0 (EECameraControl.cpp's free-camera flag; provisional name)

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x624df8
// Ticks a building: finishes its production countdown (a technology, or a unit: an airplane is loaded into the
// building when the player's air traffic has room, else tried again in a second; any other unit is placed toward the
// rally point and handed the queued goals, and tried again in 5 seconds at the population cap or with no room), then
// its orbitals, an aircraft carrier's cloak, effects, rotting, production queue and garrison healing
// EEUCBuilding::Update; production is instant under the player's mInstantBuild
// DEVIATION (AoC as a mod): opened for override: an expansion ticks a building by its own rules (Art of Conquest: a
// disabled building stops, its own production and camouflage)
EE_OVERRIDABLE(simulation)
void EEUnitClass::UpdateBuilding(EEComplexUnit* inUnit)
{
    if (inUnit->mProductionTime > 0 && inUnit->mHitPoints > 0 && !gInCinematic) {
        GETransformation thePlacement;
        GETransformation theAdjusted;
        GEOrientation theOrientation;
        GE3DPoint theGoalPosition;
        GE3DPoint theGoalPoint;
        std::vector<EETileCoordinate> theLineTiles;
        EEComplexUnit* theCreated = NULL;
        unsigned long theQueue = 1;
        bool theLoaded = false;
        bool theHaveGoalPoint = false;
        long theStep = gPhysics->mTickTimeMs;
        if (theStep == 0)
            theStep = 1;
        EEPlayer* thePlayer = inUnit->mPlayer;
        long theLeft = inUnit->mProductionTime - theStep;
        if (thePlayer->mInstantBuild && theLeft >= 0)
            theLeft = -1;
        if (theLeft <= 0) {
            theLeft = 0;
            RTSTechTreeNodeData* theData = thePlayer->mTechnologies->Get(inUnit->mCurrentResearch)->mData;
            if (theData->mMakesUnit) {
                EEUnitClass* theClass = gUnitClassTable[theData->mUnitClass];
                if (!theClass->IsLandBuilding()) {
                    long theLimit = thePlayer->GetExtraPopulation(theData->mUnitClass);
                    theLimit += thePlayer->GetPopulationLimit(0);
                    long theNeeded = thePlayer->GetTotalPopulation(true, false);
                    theNeeded += theClass->GetPopulationCost();
                    if (theNeeded > theLimit) {
                        theLeft = 5000;
                    } else {
                        if (theClass->GetCategory() == kUnitCategoryAirplane) {
                            EEAirTrafficControl* theTraffic = thePlayer->mAirTraffic[theClass->mAirTrafficType - 1];
                            if (theTraffic->mUsedCargo + theClass->mWeight <= theTraffic->mMaxCargo) {
                                thePlacement.SetX(-10000.0f);
                                thePlacement.SetY(-10000.0f);
                                theCreated = theClass->CreateUnitAt(thePlacement, thePlayer->GetPlayerID(), false, inUnit)->mComplexUnit;
                                // DEVIATION (AoC as a mod): LoadCargo's wider argument list (its third argument false: Empire Earth's load)
                                inUnit->LoadCargo(theCreated, true, 0);
                                theLoaded = true;
                            } else {
                                theLeft = 1000;
                            }
                        } else {
                            theQueue = theClass->mFamily == kUnitFamilyHelicopter && inUnit->GetUnitClass()->GetUnitType() != kUnitTypeNavyYard ? 2 : 1;
                            long theRings = 1;
                            if (!thePlayer->IsHuman())
                                theRings = 5;
                            if (inUnit->GetQueuedGoal(theQueue) != NULL) {
                                if (this->mUnitType != kUnitTypeAirport) {
                                    inUnit->GetQueuedGoal(theQueue)->GetGoalLocation(theGoalPoint);
                                    theHaveGoalPoint = true;
                                } else {
                                    EEUnitGoal* theGoal = inUnit->GetQueuedGoal(theQueue);
                                    if (theGoal->mKind != kGoalAttackUnit) {
                                        // The original does not set the flag on this branch.
                                        theGoal->GetGoalLocation(theGoalPoint);
                                    } else {
                                        EEUnit* theTarget = dynamic_cast<EEUGAttackUnit*>(theGoal)->mTarget;
                                        if (theTarget == NULL) {
                                            theHaveGoalPoint = false;
                                        } else {
                                            theTarget->GetPosition(theGoalPoint);
                                            theHaveGoalPoint = true;
                                        }
                                    }
                                }
                            }
                            bool thePlaced;
                            if ((theClass->mDomains & kMovementSea) != 0)
                                thePlaced = EEGetDockShipFacing(&theGoalPoint, theClass, inUnit, theHaveGoalPoint, &thePlacement);
                            else
                                thePlaced = EEFindPlacement(&theGoalPoint, theClass, inUnit->GetTileX(), inUnit->GetTileY(),
                                    this->GetTileSize(), theRings, !thePlayer->IsHuman(), theHaveGoalPoint, false, &thePlacement, inUnit);
                            if (!thePlaced) {
                                theLeft = 5000;
                            } else {
                                theCreated = theClass->CreateUnitAt(thePlacement, thePlayer->GetPlayerID(), false, inUnit)->mComplexUnit;
                                if ((theClass->mDomains & kMovementSea) != 0) {
                                    theAdjusted = theCreated->mPhysicalModel.GetLocation();
                                    thePlacement.ConvertToOrientation(theOrientation);
                                    theAdjusted.SetOrientationYPR(theOrientation.GetYaw(), 0.0f, 0.0f);
                                    theCreated->SetTransformation(theAdjusted, true);
                                }
                                if (theClass->FliesOver()) {
                                    theAdjusted = theCreated->mPhysicalModel.GetLocation();
                                    thePlacement.ConvertToOrientation(theOrientation);
                                    theAdjusted.SetOrientationYPR(theOrientation.GetYaw(), 0.0f, 0.0f);
                                    theCreated->SetTransformation(theAdjusted, true);
                                }
                            }
                        }
                        if (theCreated != NULL) {
                            if (!theLoaded && inUnit->GetQueuedGoal(theQueue) != NULL) {
                                theCreated->ClearGoalQueue(0);
                                std::deque<EEUnitGoal*>& theGoals = inUnit->GetQueueGoals(theQueue);
                                for (std::deque<EEUnitGoal*>::iterator i = theGoals.begin(); i != theGoals.end(); ++i) {
                                    EEUnitGoal* theGoal;
                                    if ((*i)->Suits(theCreated)) {
                                        if ((*i)->mKind == kGoalBuildRepair) {
                                            EEUGBuildRepair* theBuild = dynamic_cast<EEUGBuildRepair*>(*i);
                                            if (theBuild != NULL && theBuild->mTarget != NULL)
                                                theCreated->AddBuildTarget(theBuild->mTarget);
                                            continue;
                                        } else if ((*i)->mKind == kGoalLoadGarrison) {
                                            EEUGLoadGarrison* theLoad = dynamic_cast<EEUGLoadGarrison*>(*i);
                                            if (theLoad == NULL || theLoad->mContainer == NULL)
                                                continue;
                                            if (theCreated->GetUnitClass()->mCanGarrison) {
                                                theGoal = theLoad->Clone();
                                                if (theGoal->IsLoadGoal())
                                                    theGoal->AddCreatedUnit(theCreated);
                                                if (theLoad->mContainer->mActiveGoal != NULL) {
                                                    EEUGLoadGarrison* theContainerGoal =
                                                        dynamic_cast<EEUGLoadGarrison*>(theLoad->mContainer->mActiveGoal);
                                                    if (theContainerGoal != NULL)
                                                        theContainerGoal->AddUnit(theCreated);
                                                }
                                            } else {
                                                theLoad->mContainer->GetPosition(theGoalPosition);
                                                theGoal = new EEUGLocation(&theGoalPosition, false, true, false, 0.0f, false, 0);
                                            }
                                        } else {
                                            theGoal = (*i)->Clone();
                                            if (theGoal->IsLoadGoal())
                                                theGoal->AddCreatedUnit(theCreated);
                                        }
                                    } else {
                                        (*i)->GetGoalLocation(theGoalPosition);
                                        theGoal = new EEUGLocation(&theGoalPosition, false, true, false, 0.0f, false, 0);
                                    }
                                    if (theGoal == NULL)
                                        continue;
                                    if (theGoal->mKind == kGoalLocation) {
                                        theGoal->GetGoalLocation(theGoalPosition);
                                        EEGetTileLine(theCreated->GetTileX(), theCreated->GetTileY(), UMFloor(theGoalPosition.GetX()),
                                                   UMFloor(theGoalPosition.GetY()), &theLineTiles, 1, 1);
                                        long theIndex;
                                        for (theIndex = (long)theLineTiles.size() - 1; theIndex >= 0; --theIndex)
                                            if (EECanStandOn(theLineTiles[theIndex], inUnit))
                                                break;
                                        if (theIndex >= 0) {
                                            long theRings = UMFloatToLong(theCreated->GetUnitClass()->mOuterCollisionSphere * k447AFC);
                                            GE3DPoint theOrigin = inUnit->mPhysicalModel.GetLocation().GetPosition();
                                            if (EEFindPlacement(&theOrigin, theCreated, NULL, theLineTiles[theIndex].mX,
                                                theLineTiles[theIndex].GetY(), 1, theRings, true, true, true, false, &theAdjusted, NULL))
                                                static_cast<EEUGLocation*>(theGoal)->mLocation = theAdjusted.GetPosition();
                                        }
                                    }
                                    if (theGoal->mKind == kGoalAttackUnit && (theCreated->GetUnitClass()->GetCategory() == kUnitCategoryLandCitizen || theCreated->GetUnitClass()->GetCategory() == kUnitCategoryNavalCitizen)) {
                                        EEUGAttackUnit* theAttackGoal = dynamic_cast<EEUGAttackUnit*>(theGoal);
                                        EEUnit* theTarget = theAttackGoal != NULL ? theAttackGoal->mTarget : NULL;
                                        if (theTarget != NULL && theCreated->CanGather(theTarget, theTarget->GetTileX(), theTarget->GetTileY(), false, true)) {
                                            EEUnitGoal* theGather = new EEUGGather(theTarget, 0, true);
                                            delete theGoal;
                                            theGoal = theGather;
                                            theCreated->SetBehavior(EEUnitBehavior::sTable[5]);
                                        }
                                    }
                                    theCreated->QueueGoal(theGoal, 0);
                                }
                                if (theCreated->mGoalState != NULL) {
                                    theCreated->StartAction(theCreated->mGoalState->GetStartAction());
                                    theCreated->GetUnitClass()->ActionChanged(theCreated);
                                }
                            }
                            if (thePlayer == gWorld.mPlayers[gWorld.mCurrentPlayer]) {
                                EESoundObject* theSound = theCreated->GetStats()->mCreationSound;
                                if (theSound != NULL)
                                    gSoundManager->Play(theSound->mSampleID, theSound->mVolume, 0.0f, 1.0f, false, NULL);
                            }
                            inUnit->PlayEffect(100000);
                        }
                    }
                }
            } else {
                thePlayer->mTechnologies->Research(inUnit->mCurrentResearch, NULL);   // DEVIATION (AoC as a mod): the researching unit, none
                inUnit->PlayEffect(100000);
            }
        }
        inUnit->SetProductionTime(theLeft);
    }
    inUnit->UpdateOrbitals();
    if (this->mUnitType == kUnitTypeS11EnterpriseAircraftCarrier || this->mUnitType == 0x7f)
        this->UpdateCamouflageTimer(inUnit);
    this->UpdateEffects(inUnit);
    if ((inUnit->mCommand != NULL ? inUnit->mCommand->mType : 0) == kActionUnitRotting) {
        long theTime = inUnit->mRottingAwayTime - gPhysics->mTickTimeMs;
        if (theTime < 0)
            theTime = 0;
        inUnit->SetRottingAwayTime(theTime);
        for (EEComplexUnit* theLinked = inUnit->mNextPart; theLinked != NULL; theLinked = theLinked->mNextPart)
            theLinked->SetRottingAwayTime(theTime);
    }
    inUnit->ContinueProduction();
    this->HealGarrison(inUnit);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x639644
// Ticks an animal: physics, effects, timers and animation; fires on attack frames and lets its carcass rot
void EEUnitClass::UpdateAnimal(EEComplexUnit* inUnit)
{
    unsigned long theFrame = inUnit->mPhysicalModel.GetFrame();
    inUnit->SetLastHitPoints(inUnit->mHitPoints);
    if (this->mPhysicsModel != NULL && inUnit->GetTileX() != -10000)
        this->mPhysicsModel->Step(inUnit);
    this->UpdateEffects(inUnit);
    inUnit->UpdateReloadTimer();
    inUnit->UpdateTargetSearchTimer();
    long theResult = this->Animate(inUnit);
    this->RefreshSound(inUnit);
    switch (inUnit->GetCommandType()) {
    case kActionAttackEnemyUnit:
    case kActionAttackLocation:
    case kActionWaitForReload:
        this->FireOnAttackFrame(inUnit, theResult, theFrame);
        break;
    case kActionResourcesRotting: {
        long theTime = inUnit->mRottingAwayTime + gPhysics->mTickTimeMs;
        if (theTime > 4000) {
            long theAmount = inUnit->mResourceAmount - theTime / 4000;
            if (theAmount < 0)
                theAmount = 0;
            inUnit->SetResourceAmount(theAmount);
            theTime %= 4000;
        }
        inUnit->SetRottingAwayTime(theTime);
        break;
    }
    case kActionUnitRotting: {
        long theTime = inUnit->mRottingAwayTime - gPhysics->mTickTimeMs;
        if (theTime < 0)
            theTime = 0;
        inUnit->SetRottingAwayTime(theTime);
        break;
    }
    }
    this->Fn157269(inUnit);
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Units/EEUnitClass.cpp
// FUNCTION: EE 0x625842
// Fades a cloakable unit's opacity toward its cloaked or visible level
// DEVIATION (AoC as a mod): opened for override: an expansion runs camouflage timers of its own (Art of Conquest: timed
// cloaks, dropped without vital buildings)
EE_OVERRIDABLE(simulation)
void EEUnitClass::UpdateCamouflageTimer(EEComplexUnit* inUnit)
{
    if (!inUnit->mIsCloakable)
        return;
    this->UpdateCloakDetection(inUnit);
    float theOpacity = inUnit->mOpacity;
    bool theCloaked = inUnit->mIsCloakable ? inUnit->mIsCloaked : false;
    if (!theCloaked) {
        if (theOpacity < kCloakFadeMaxOpacity)
            theOpacity = gPhysics->GetTickTime() * gF5636A4 * sCloakFadeRate + theOpacity;
        if (theOpacity > kCloakFadeMaxOpacity)
            theOpacity = kCloakFadeMaxOpacity;
    } else {
        if (theOpacity > kCloakFadeMinOpacity)
            theOpacity = theOpacity - gPhysics->GetTickTime() * gF5636A4 * sCloakFadeRate;
        if (theOpacity < kCloakFadeMinOpacity)
            theOpacity = kCloakFadeMinOpacity;
    }
    if (inUnit->mOpacity != theOpacity)
        inUnit->mOpacity = theOpacity;
}
#endif   // EE_AOC

extern GEViewport gViewport;
extern bool& gOrthographicView;

// FUNCTION: EXE 0x639b47
// Updates the volume, pan and pitch of a unit's animation sound every third tick (off-screen every 21st)
void EEUnitClass::RefreshSound(EEComplexUnit* inUnit)
{
    SESMInstanceNode* theInstance = inUnit->mSound;
    if (theInstance == NULL || UIsNone32(gSoundManager->GetInstanceID(theInstance)))
        return;
    unsigned long theTick = gPhysics->mNumTicksDone;
    if (inUnit->mUnitID % 3 != theTick % 3)
        return;
    if (inUnit->mUnitID % 0x15 != theTick % 0x15 &&
        !inUnit->mPhysicalModel.Intersects(gViewport, gOrthographicView))
        return;
    unsigned long theSample = gSoundManager->GetSampleID(theInstance);
    EESoundObject* theSound = inUnit->GetModel()->mSounds1[inUnit->GetAnimation()];
    if (theSound == NULL || theSample != theSound->mSampleID) {
        theSound = inUnit->GetModel()->mSounds2[inUnit->mAnimation];
        if (theSound == NULL || theSample != theSound->mSampleID)
            theSound = NULL;
    }
    if (theSound == NULL)
        return;
    float theVolume, thePan, thePitch;
    this->GetSoundParameters(inUnit, theSound, &theVolume, &thePan, &thePitch);
    gSoundManager->SetSoundParameters(theInstance, theVolume, thePan, thePitch);
}

// FUNCTION: EXE 0x639c74
// Heals the living units garrisoned in a living unit by its healing points each second
void EEUnitClass::HealGarrison(EEComplexUnit* inUnit)
{
    EEUnitClassUpgrade* theStats = inUnit->mStats;
    if (theStats->mHealingPoints == 0 || inUnit->GetNumCargoUnits() == 0 || ::gWorld.mInCinematic)
        return;
    long theTime = inUnit->mRegenerationTimer - gPhysics->mTickTimeMs;
    bool theHealed = false;
    if (theTime <= 0) {
        if (inUnit->GetHitPoints() > 0) {
            unsigned long theCount = inUnit->GetNumCargoUnits();
            for (unsigned long i = 0; i < theCount; i++) {
                EEComplexUnit* theUnit = inUnit->GetCargo(i);
                long theOldHitPoints = theUnit->GetHitPoints();
                long theHitPoints = theStats->mHealingPoints + theOldHitPoints;
                if (theHitPoints > theUnit->GetStats()->mMaxHitPoints)
                    theHitPoints = theUnit->GetStats()->mMaxHitPoints;
                if (theOldHitPoints > 0) {
                    theUnit->SetHitPoints(theHitPoints);
                    theHealed = true;
                }
            }
        }
        theTime = 1000;
        if (theHealed && inUnit->GetPlayer() == ::gWorld.GetCurrentPlayer() &&
            inUnit->GetPlayer()->mActiveGroup->Contains(inUnit))
            gUIManager->GetMainGameForm()->mGroups[0]->Reset();
    }
    inUnit->SetRegenerationTimer(theTime);
}

// FUNCTION: EXE 0x639ac7
// Restores a unit's power by its regeneration rate every 5 seconds, up to its maximum (not during cinematics)
// DEVIATION (AoC as a mod): Art of Conquest's function, now in both games (EEUCFortress::Update asks it)
void EEUnitClass::RegeneratePower(EEComplexUnit* inUnit)
{
    if (!(inUnit->mStats->mPowerRegeneration > 0) || ::gWorld.mInCinematic || (this->IsLandBuilding() && !inUnit->mIsBuilt))
        return;
    long theRemaining = inUnit->mPowerRegenTimer - gPhysics->mTickTimeMs;
    if (theRemaining <= 0) {
        long theValue = inUnit->mStats->mPowerRegeneration + inUnit->mPower;
        if (theValue > inUnit->mStats->mPower)
            theValue = inUnit->mStats->mPower;
        inUnit->SetPower(theValue);
        theRemaining = 5000;
    }
    inUnit->SetPowerRegenTimer(theRemaining);
}

// FUNCTION: EXE 0x639d8a
// Regenerates a living unit's hit points each second up to its maximum (not during cinematics)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x625b47): the player's copy's
// regeneration
void EEUnitClass::Regenerate(EEComplexUnit* inUnit)
{
    EEUnitClassUpgrade* theStats = inUnit->mStats;
    if (::gWorld.mInCinematic)
        return;
    long theTime = inUnit->mRegenerationTimer - gPhysics->mTickTimeMs;
    if (theTime <= 0) {
        long theHitPoints = theStats->mRegeneration + inUnit->mHitPoints;
        if (theHitPoints > theStats->mMaxHitPoints)
            theHitPoints = theStats->mMaxHitPoints;
        if (inUnit->mHitPoints > 0 && theHitPoints > 0) {
            inUnit->SetHitPoints(theHitPoints);
            if (inUnit->mPlayer == ::gWorld.GetCurrentPlayer() &&
                inUnit->mPlayer->mActiveGroup->Contains(inUnit))
                gUIManager->GetMainGameForm()->mGroups[0]->Reset();
        }
        theTime = 1000;
    }
    inUnit->SetRegenerationTimer(theTime);
}

// TEMPLATE: EXE 0x639e2d
// std::vector<GE3DPoint>::pop_back (FindPath)

// TEMPLATE: EXE 0x639e61
// std::vector<GE3DPoint>::erase(iterator) (pop_back)

// FUNCTION: EXE 0x639ec5
// Destroys a melee-range target screen and frees it when asked (scalar deleting destructor)
// (emitted with the vtable; folded by ICF with the other target screens' scalar deleting destructors)

// TEMPLATE: EXE 0x639ee2
// ?Remove@?$RTSRegion@PAVEEComplexUnit@@@@QAEXABQAVEEComplexUnit@@@Z

// TEMPLATE: EXE 0x639f15

// TEMPLATE: EXE 0x639fd2

// TEMPLATE: EXE 0x639ffb

// TEMPLATE: EXE 0x63a0ce

// TEMPLATE: EXE 0x63a0ff

// FUNCTION: EXE 0x63a19c
// Returns whether the first unit type's name sorts before the second's (EEUnitClassNameLess, for std::sort)

// TEMPLATE: EXE 0x63a21c

// TEMPLATE: EXE 0x63a256

// TEMPLATE: EXE 0x63a297

// TEMPLATE: EXE 0x63a3b7

// TEMPLATE: EXE 0x63a3ea

// TEMPLATE: EXE 0x63a42e

// TEMPLATE: EXE 0x63a457

// TEMPLATE: EXE 0x63a4c5

// TEMPLATE: EXE 0x63a518

// TEMPLATE: EXE 0x63a567

// FUNCTION: EXE 0x63a59b
// Returns the model of a turret part
// (EEGraphicObject::GetTurretPartModel: inline in ee/EEGraphicObject.h)

// FUNCTION: EXE 0x63a5ad
// Returns the transformation of a turret part
// (EEGraphicObject::GetTurretPartTransformation: inline in ee/EEGraphicObject.h)

// ICF-FOLDED: EXE 0x6907a3
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::AdjustPath(class EEComplexUnit *,class std::vector<class GE3DPoint,class std::allocator<class GE3DPoint> > &,bool)
{
}

// ICF-FOLDED: EXE 0x556dd8
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::BadlyHurt(class EEUnit *)
{
}

// FUNCTION: EXE 0x6369b9
// Rocks a moving, living space unit that takes damage by a random roll to either side, clamped to the maximum roll
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth has not the slot): no text of Empire
// Earth's build calls it (the search for its calls finds only Art of Conquest's texts), and no class overrides it
// port: theDelta is a double: the original keeps it on the x87 stack, unrounded
void EEUnitClass::UnitDamaged(EEComplexUnit* inUnit, EEComplexUnit* inAttacker, long inDamage)
{
    EEComplexUnit* theUnit = inUnit;
    if ((!(this->mDomains & kMovementSpace)) || theUnit == NULL || !(theUnit->GetMaxVelocity() > 0.0f) || !(theUnit->mHitPoints > 0))
        return;
    double theDelta;
    if (gPhysics->mRandom.Generate() < 0.5f)
        theDelta = gPhysics->GetRandom(kMinDamageRoll, kMaxDamageRoll);
    else
        theDelta = gPhysics->GetRandom(-kMaxDamageRoll, -kMinDamageRoll);
    float theValue = theUnit->mRoll; theValue += theDelta;
    if (theValue > kMaxDamageRoll)
        theValue = kMaxDamageRoll;
    else if (theValue < -kMaxDamageRoll)
        theValue = -kMaxDamageRoll;
    theUnit->mRoll = theValue;
}

// ICF-FOLDED: EXE 0x4ac9f3
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
bool EEUnitClass::CanAttackMove()
{
    return false;
}

// ICF-FOLDED: EE 0x605652
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
// DEVIATION (AoC as a mod): in both games, beside Art of Conquest's wider slot (below)
void EEUnitClass::CargoAdded(class EEComplexUnit *,class EEComplexUnit *)
{
}

// ICF-FOLDED: EXE 0x6907a3
// DEVIATION (AoC as a mod): Art of Conquest's wider slot, in both games' tables. Art of Conquest's own body
// (0x6907a3) is the shared empty `ret`; this one asks the narrower slot, whose body is empty too and which a class
// of Art of Conquest's build overrides only where it overrides this one too (the fortress), so both games do
// nothing here; EEComplexUnit::LoadCargo calls it in both games
void EEUnitClass::CargoAdded(EEComplexUnit* inUnit, EEComplexUnit* inCargo, bool inArg)
{
    this->CargoAdded(inUnit, inCargo);
}

// ICF-FOLDED: EXE 0x4ac9c8
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::CargoRemoved(class EEComplexUnit *,class EEComplexUnit *)
{
}

// ICF-FOLDED: EXE 0x4ac9c8
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::CargoUnloaded(class EEComplexUnit *,class EEComplexUnit *)
{
}

// ICF-FOLDED: EXE 0x4ac9f3
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
bool EEUnitClass::FliesOver()
{
    return false;
}

// ICF-FOLDED: EXE 0x557269
// (no address of its own: folded into the shared `ret` body of EECCAreaEffect::Reset)
void EEUnitClass::Fn157269(class EEComplexUnit *)
{
}

// ICF-FOLDED: EXE 0x4ac9c8
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::GateReplaced(class EEUnit *,class EEUnit *)
{
}

// ICF-FOLDED: EXE 0x556dd8
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::GroundLocation(class GE3DPoint &)
{
}

// ICF-FOLDED: EXE 0x62db0f
// Runs the default handling of the unit's new AI-script action (animation, goals, herd, flight, healing, death,
// rotting), then restarts the current goal's timer
// (no address of its own: the same body as EEUnitClass::ActionChanged, which ICF kept: a call of it)
void EEUnitClass::HandleActionChanged(EEComplexUnit* inUnit)
{
    this->EEUnitClass::ActionChanged(inUnit);
}

// ICF-FOLDED: EXE 0x4ac9f3
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
bool EEUnitClass::IsBuilding()
{
    return false;
}

// ICF-FOLDED: EXE 0x4ac9f3
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
bool EEUnitClass::IsLandBuilding()
{
    return false;
}

// ICF-FOLDED: EXE 0x69059d
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
bool EEUnitClass::IsPartLeftOut(class EEComplexUnit *)
{
    return false;
}

// ICF-FOLDED: EXE 0x418aa9
// (no address of its own: folded into the shared `mov al, 1; ret` body the vtable slot points at)
bool EEUnitClass::IsPickable()
{
    return true;
}

// ICF-FOLDED: EXE 0x620a18
// (no address of its own: folded into the shared `mov al, 1; ret` body the vtable slot points at)
bool EEUnitClass::IsSelectable(class EEUnit *)
{
    return true;
}

// ICF-FOLDED: EXE 0x4792bc
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
bool EEUnitClass::LaunchProjectile(class EEComplexUnit *,class GE3DPoint const &)
{
    return false;
}

// ICF-FOLDED: EXE 0x6907a3
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::LocationToTile(class GE3DPoint const &,long &,long &)
{
}

// ICF-FOLDED: EXE 0x557269
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::Update(class EEComplexUnit *)
{
}

// ICF-FOLDED: EXE 0x557269
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::UpdateEffects(class EEComplexUnit *)
{
}

// ICF-FOLDED: EXE 0x69059d
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
bool EEUnitClass::Virtual4C(unsigned long)
{
    return false;
}

// ICF-FOLDED: EXE 0x556dd8
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEUnitClass::Virtual50(unsigned long)
{
}

// ICF-FOLDED: EXE 0x5ad67e
// (no address of its own: folded into the shared `xor eax, eax; ret` body the vtable slot points at)
long EEUnitClass::Virtual70()
{
    return 0;
}

// ICF-FOLDED: EXE 0x616d8d
// Returns the class's population cost (mWeight)
// (no address of its own: the same body as EEUCLandPriest::GetPopulationCost, which ICF kept)
long EEUnitClass::GetPopulationCost()
{
    return this->mWeight;
}
