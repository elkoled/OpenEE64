// Art of Conquest's functions of Empire Earth/Units/EEUnitClass.cpp (tools/game_switch.py): the unit class's functions
// that differ in Art of Conquest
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
#include "ee/EECivPowersManager.h"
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
#include "ee/EEUCBuildingPriest.h"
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
#include "ee/EEUCLandable.h"
#include "ee/EEUCMiningBuilding.h"
#include "ee/EEUCMissile.h"
#include "ee/EEUCNaval.h"
#include "ee/EEUCNavalBuilding.h"
#include "ee/EEUCNavalCitizen.h"
#include "ee/EEUCNavalPriest.h"
#include "ee/EEUCNavalTransport.h"
#include "ee/EEUCPlanetSpaceship.h"
#include "ee/EEUCProjectile.h"
#include "ee/EEUCResource.h"
#include "ee/EEUCSeaAnimal.h"
#include "ee/EEUCSpaceBuilding.h"
#include "ee/EEUCSpaceTransport.h"
#include "ee/EEUCSpaceship.h"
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
#include "ee/EEUGHealUnit.h"
#include "ee/EEPathManager.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEAIPathGoalModifierBase.h"
#include "ee/EEAIBoundedPathGoalModifierBase.h"
#include "ee/EEAIPathGoalModifiers.h"


extern EE_DATA EEToHitTable gToHitTable;           // 0x5318e8 (Empire Earth.cpp; as EECPAttackSubGroupUnit.cpp declares it)

static const float k447ADC = 0.40824828f;        // 0x447adc (1 / sqrt(6))
static const float k447AFC = 10.0f;              // 0x447afc
extern EE_DATA bool& gInCinematic;                   // 0x5318e0 (EECameraControl.cpp's free-camera flag; provisional name)
static const float kCallForHelpRadius = 5.0f;    // 0x447aec
static const float kFleeDistanceScale = 1.5f;    // 0x447ae8
static const float kLargeUnitScale = 1.5f;       // 0x447af4
static const float kMinConstructionScale = 0.1f;  // 0x447af8
static const float kWallRotations[4] = {0.0f, 3.1415927f, -1.5707964f, 1.5707964f};
static const float kFacingTolerance = 0.043633234f;  // 0x447ae0
static const float kHeadingUnset = -10000.0f;    // 0x447ac0
static const float kMaxLineOfSight = 32.0f;      // 0x447ac8 (the ctor: the largest line of sight)
static const float k447AE4 = 0.1f;               // 0x447ae4
static const float kBuildingZOffset = 0.01f;     // 0x447acc
static const float kCloakFadeMaxOpacity = 1.0f;  // 0x447ad4
static const float kCloakFadeMinOpacity = 0.6f;  // 0x447ad8
static const float kMinWaypointDistanceSquared = 36.0f;  // 0x447b00
extern EE_DATA float sCloakFadeRate;                    // 0x5636a8 (the base unit defines it)
extern EE_DATA float gF5636A4;                          // 0x5636a4 (the base unit defines it)

// The EEUC* ctors the class factory builds (inline, declared in the EEUC*.h headers; defined here, where their only
// user is: an inline body in the headers would renumber every includer's `$E`, e.g. EEUGGather.cpp's chains).
// Where the original's budget refused them, their out-of-line copies follow the factory (0x6361e3..0x6363ce).
// DEVIATION (AoC as a mod): the ctors of Art of Conquest's airplane family (the landable, its airplane, the flying
// animal, the planet spaceship) in a header its mod's module includes too (ee/EEAoCAirplaneCtors.h: the same texts)
#include "ee/EEAoCAirplaneCtors.h"
inline EEUCAmbient::EEUCAmbient(EEUnitClassRecord* inRecord) : EEUnitClass(0, inRecord, 0) {}
inline EEUCBasicCitizen::EEUCBasicCitizen(EEUnitClassRecord* inRecord, int inIndex) : EEUnitClass(1, inRecord, gPhysicsModels[inIndex]) {}
inline EEUCBomb::EEUCBomb(EEUnitClassRecord* inRecord) : EEUCProjectile(inRecord) {}
// DEVIATION (AoC as a mod): the ctors of Art of Conquest's own classes, and of EEUCBuilding and EEUCTransport
// they derive from, in a header its mod's module includes too (ee/EEAoCUnitClassCtors.h: the same texts)
#include "ee/EEAoCUnitClassCtors.h"
#include "ee/EEModData.h"   // DEVIATION (AoC as a mod): EE_DATA, for the variables a native mod reads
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

// FUNCTION: EXE 0x62f317
// Creates a unit class from its dbunits record: stats, sounds and effects (referenced), terrain table, movement
// domains and kind flags (terrain slot 5 copies slot 0's record byte; the animal id is looked up twice)
EEUnitClass::EEUnitClass(long inIsComplex, EEUnitClassRecord* inRecord, EEPhysicsModel* inPhysicsModel)
{
    this->mPhysicsModel = inPhysicsModel;
    // port: guard: a mod's row may count below 0 or past the record's 200 ids; the count is held to 0 to 200
    long theNumTechs = inRecord->mNumAttributes < 0 ? 0 : inRecord->mNumAttributes > 200 ? 200 : inRecord->mNumAttributes;
    this->mResearchTechnologies.resize(theNumTechs);   // (the original's fill value was never set; all overwritten)
    for (unsigned long i = 0; i < (unsigned long)theNumTechs; i++)
        this->mResearchTechnologies[i] = inRecord->mAttributes[i];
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
    memset(this->mTerrainTypes, 0, sizeof(this->mTerrainTypes));
    this->mCanCrossForest = inRecord->mCanCrossForest;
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
    // DEVIATION (AoC as a mod): the record's fields Empire Earth's record has not, by their accessors (ee/EEUnitClassRecord.h)
    this->mTerrainTypes[kTerrainSpace] = inRecord->CanMoveInSpace();
    this->mTerrainTypes[14] = inRecord->mCanCrossForest;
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
    this->mSlopeSpeedPenalty = inRecord->mSlopeSpeedPenalty;
    this->mBobHeight = inRecord->mBobHeight;
    this->mBobPitch = inRecord->mBobPitch * 0.017453292f;
    this->mIsCloakable = inRecord->mIsCloakable;
    this->mCloakRadius = inRecord->mCloakRadius;
    this->mIsExpansionUnit = inRecord->mIsExpansionUnit;
    this->mCanEnterCarriers = inRecord->mCanEnterCarriers;
    this->mCanEnterAirports = inRecord->mCanEnterAirports;
    if (this->mUnitType == kUnitTypeCatalina)
        this->mCanEnterNavyYards = true;
    else
        this->mCanEnterNavyYards = false;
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
    this->mHasSpecialAttack = inRecord->HasSpecialAttack();   // DEVIATION (AoC as a mod): by its accessor
    if (this->mUnitType == kUnitTypeGuardTowerPaleo || (this->mUnitType > kUnitTypeAmbStarfish3 && (this->mUnitType <= kUnitTypeGuardTowerDigital || this->mUnitType == kUnitTypeGuardTowerSpace || this->mUnitType == kUnitTypeSpaceTurret
        || this->mUnitType == kUnitTypeGuardTowerPalisades || this->mUnitType == kUnitTypeGuardTowerBamboo)))
        this->mIsTower = true;
    else
        this->mIsTower = false;
    this->mDomains = 0;
    if (this->mCategory == kUnitCategoryLand || this->mCategory == kUnitCategoryLandCitizen || this->mCategory == kUnitCategoryLandPriest || this->mCategory == kUnitCategoryLandTransport || this->mCategory == kUnitCategoryLandMilitaryHero
        || (this->mCategory == kUnitCategoryBuilding && (this->mIsTower || this->mUnitType == kUnitTypeMissileBase || this->mUnitType == kUnitTypeCpMissileBase)))
        this->mDomains = kMovementLand;
    if (this->mCategory == kUnitCategoryAirplane || this->mCategory == kUnitCategoryHelicopter || this->mCategory == kUnitCategoryHelicopterTransport || this->mCategory == kUnitCategoryHelicopterPriest || this->mCategory == kUnitCategoryAirAnimal)
        this->mDomains |= kMovementAir;
    if (this->mCategory == kUnitCategoryNaval || this->mCategory == kUnitCategoryNavalCitizen || this->mCategory == kUnitCategoryLand8 || this->mCategory == kUnitCategorySubmergedNaval || this->mCategory == kUnitCategoryNavalPriest
        || this->mCategory == kUnitCategoryNavalTransport || this->mCategory == kUnitCategoryNavalBuilding || this->mCategory == kUnitCategorySeaAnimal)
        this->mDomains |= kMovementSea;
    if (this->mCategory == kUnitCategorySpaceship || this->mCategory == kUnitCategorySpaceTransport || this->mCategory == kUnitCategorySpaceBuilding || this->mCategory == kUnitCategoryPlanetSpaceship)
        this->mDomains |= kMovementSpace;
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
    case kUnitCategorySpaceBuilding:
        if (this->mIsTower || this->mUnitType == kUnitTypeMissileBase || this->mUnitType == kUnitTypeCpMissileBase
            || ((this->mCategory == kUnitCategoryNavalBuilding || this->mCategory == kUnitCategorySpaceBuilding) && this->mAirTrafficType != 0) || this->mUnitType == kUnitTypeAirport || this->mUnitType == kUnitTypePillbox)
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
    case kUnitCategorySpaceship:
    case kUnitCategoryPlanetSpaceship:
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
    case kUnitCategoryBuildingPriest:
        this->mKindFlags = kUnitKindBuildingPriest;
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
    case kUnitCategorySpaceTransport:
        this->mKindFlags = kUnitKindSpaceTransport;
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
    if (this->mCanEnterSpaceTransports)
        this->mKindFlags |= kUnitKindCanEnterSpaceTransports;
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
    this->mShellHoleEffect = EEGraphicEffect::Get(inRecord->mShellHoleEffect);
    if (this->mShellHoleEffect != NULL)
        this->mShellHoleEffect->Reference();
    this->mEffect0D0 = EEGraphicEffect::Get(inRecord->mUnusedEffect8);
    if (this->mEffect0D0 != NULL)
        this->mEffect0D0->Reference();
    this->mBloodStainEffect = EEGraphicEffect::Get(inRecord->mBloodStainEffect);
    if (this->mBloodStainEffect != NULL)
        this->mBloodStainEffect->Reference();
    this->mFriendlyDamageFactor = inRecord->mFriendlyDamageFactor;
    this->mB2D1 = true;
    this->mProjectileClass = NULL;
    this->mScaffoldingClass = NULL;
    this->mDeathClass = NULL;
    this->mDeathSpawnClass = NULL;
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

// FUNCTION: EXE 0x630c55
// Deals splash damage to every unit within inRadius of the attacker that it may target, counting kills and
// cutting the food of a hunted animal it kills
// inTarget's unit is counted first, so it is not hit twice. Each unit takes the to-hit factor times inDamage less its
// armour, scaled by the height factor (at least one point more or less) and, for the own player's units, by the
// class's friendly damage factor at
// +0x198; the 0x16f class only plays its effect on them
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
                if (!EEUUGetIsUnitClassTargetable(inUnit, theUnit->GetUnitClass()))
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

// FUNCTION: EXE 0x630fd2
// Applies inUnit's hit on inTarget: splash damage, then the direct damage, the target's reaction and the kill count
// (the volcano projectile only plays its effect)
// Damage comes from the player's upgrade of the weapon class (or the class's own values): the to-hit factor times the
// damage (scaled when inUnit or its owner is cloaked) less the armour, the height factor's at least one point more or
// less; against an own or allied unit nothing, or a tenth (rounded up) for herd animals
// port: theRadius, theScaled, theHit are doubles: the original keeps them on the x87 stack, unrounded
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
    EEUnitClass* theClass;
    if (inUnit->mUnitClass->mCategory == kUnitCategorySpaceship && inUnit->mIsSpecialAttack)
        theClass = gUnitClassTable[kUnitTypeCapitalShipSpecialWeapon];
    else
        theClass = inUnit->mLauncherClass == NULL ? this : inUnit->mLauncherClass;
    EEUnitClassUpgrade* theUpgrade = inUnit->mPlayer->GetUpgrade(theClass->mUnitType);
    float theDamage = theUpgrade != NULL ? theUpgrade->GetAttack() : theClass->mAttack;
    double theRadius = theUpgrade != NULL ? theUpgrade->mAreaEffect : theClass->mAreaEffect;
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
    theDamage = theHit * theDamage;
    EEComplexUnit* theCloaked = inUnit->mOwner != NULL ? inUnit->mOwner : inUnit;
    double theScaled = theCloaked->IsCloaked() ? gWorldTable.GetFloatValue2(0x58) * theDamage : theDamage;
    theDamage = theScaled - inTarget->mStats->mArmor[theClass->mWeapon];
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
    inTarget->TakeHit(inUnit, theAmount, inUnit->mPlayer->GetPlayerID(), 1);
    if (inTarget->GetComplexUnit() != NULL && this->mShotEffect == NULL)
        inTarget->mUnitClass->UnitDamaged(inTarget->GetComplexUnit(), inUnit, theAmount);
    if (inTarget->mHitPoints <= 0)
        inUnit->mExperience++;
    if (theAmount <= 0 || theClass->mCategory == kUnitCategoryLandCitizen || theTarget == NULL || theHitPoints == 0 || theTarget->mHitPoints != 0
        || theTarget->mUnitClass->mCategory != kUnitCategoryLand || theTarget->mResourceType != kResourceFood)
        return;
    long theRemaining = UMFloatToLong(theTarget->mResourceAmount * 0.25f);
    if (theTarget->mResourceAmount != theRemaining)
        theTarget->mResourceAmount = theRemaining;
}

// FUNCTION: EXE 0x631312
// Fires one shot of inUnit's attack (a direct hit, a projectile or a special attack), then plays the muzzle effects,
// uses up ammunition and moves to the next weapon tag point
// The shot's target and drop point come from EEFindDropLocation; a direct shot checks the line for a blocker
// (EEIsLineToUnitBlocked: a friendly blocker only flashes, an enemy one takes the hit, open ground gets a puff); a
// projectile class launches by its turret parts; the capital ships' special attack (0x2da/0x33c) fires from the last
// tag point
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
    bool theDone = false;
    if (inUnit->mUnitClass->GetUnitType() == kUnitTypeCpMissileBase) {
        this->LaunchStoredMissile(inUnit);
        return;
    }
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
        unsigned long theType = inUnit->mUnitClass->GetUnitType();
        if (theType != kUnitTypeX04RomanLegionnaire && theType != kUnitTypeSp15CapitalShip && theType != kUnitTypeCapitalShipYamato) {
            if (theModel->mTurretParts.size() == 0)
                this->LaunchShot(inUnit, theTarget, thePoint, NULL);
            else
                this->LaunchFromTurret(inUnit, theTarget, thePoint);
        } else if (inUnit->mIsSpecialAttack) {
            if (theType == kUnitTypeSp15CapitalShip || theType == kUnitTypeCapitalShipYamato) {
                unsigned long thePart = inUnit->GetAnimation();
                unsigned long theLast = inUnit->GetModel()->mTagPoints[thePart]->mPoints.size() - 1;
                if (inUnit->mWeaponTagPoint != theLast)
                    inUnit->mWeaponTagPoint = theLast;
                gWorld.GetEffectManager()->CreateEffectBetweenUnits(inUnit, theTarget, this->mSpecialAttackEffect, NULL);
                this->ApplyHit(inUnit, theTarget);
                if (!inUnit->CanAttackClass(theTarget->GetUnitClass()))
                    inUnit->StartAction(kActionIdle);
            } else {
                this->LaunchShot(inUnit, theTarget, thePoint, NULL);
            }
            theDone = true;
        } else {
            this->ApplyHit(inUnit, theTarget);
        }
    }
    if (theCount != 0) {
        if (this->mMuzzleFlashEffect != NULL)
            gWorld.GetEffectManager()->CreateUnitEffect(inUnit, this->mMuzzleFlashEffect, NULL, 0, 0, 0);
        if (inUnit->mUnitClass->mCategory == kUnitCategoryLandCitizen && inUnit->mPlayer->mTechnologies->mCurrentEpoch < EEEpochFrom(kTechEpochNano))
            theDone = true;
        if (this->mShotEffect != NULL && !theDone) {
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
    if (inUnit->mIsSpecialAttack && (inUnit->mUnitClass->GetUnitType() == kUnitTypeSp15CapitalShip || inUnit->mUnitClass->GetUnitType() == kUnitTypeCapitalShipYamato))
        inUnit->mIsSpecialAttack = false;
    if (theCount != 0) {
        theNext = (inUnit->mWeaponTagPoint + 1) % theCount;
        if ((inUnit->mUnitClass->GetUnitType() == kUnitTypeSp15CapitalShip || inUnit->mUnitClass->GetUnitType() == kUnitTypeCapitalShipYamato) &&
            theNext == theCount - 1)
            theNext = 0;
    }
    if (inUnit->mWeaponTagPoint != theNext)
        inUnit->mWeaponTagPoint = theNext;
}

// FUNCTION: EXE 0x631b55
// Produces a unit of inClass at the building inUnit: loads aircraft and missiles into it, else places the unit toward
// the rally point and hands it the queued goals; returns false at the population cap or with no room
bool EEUnitClass::ProduceUnit(EEComplexUnit* inUnit, EEUnitClass* inClass, bool inArg)
{
    GETransformation thePlacement;
    GETransformation theAdjusted;
    GEOrientation theOrientation;
    GE3DPoint theGoalPosition;
    GE3DPoint theGoalPoint;
//
    std::vector<EETileCoordinate> theLineTiles;
    EEPlayer* thePlayer = inUnit->GetPlayer();
    EEComplexUnit* theCreated = NULL;
    unsigned long theQueue = 1;
    bool theLoaded = false;
    bool theSuccess = true;
    bool theHaveGoalPoint = false;
    long theLimit = thePlayer->GetExtraPopulation(inClass->GetUnitType());
    theLimit += thePlayer->GetPopulationLimit(0);
    long theNeeded = thePlayer->GetTotalPopulation(true, false);
    theNeeded += inClass->GetPopulationCost();
    if (!(theNeeded > theLimit)) {
        if ((inUnit->GetUnitClass()->GetUnitType() == kUnitTypeCpMissileBase && inClass->GetCategory() == kUnitCategoryMissile) ||
            inClass->IsAircraft() || inClass->GetCategory() == kUnitCategoryProjectile) {
            EEAirTrafficControl* theTraffic = inClass->mAirTrafficType != 0 ? thePlayer->mAirTraffic[inClass->mAirTrafficType - 1] : 0;
            bool theCanLoad;
            if (theTraffic != NULL) {
                theNeeded = inClass->mWeight;
                theCanLoad = theTraffic->mUsedCargo + theNeeded <= theTraffic->mMaxCargo;
                if (theCanLoad)
                    theCanLoad = theTraffic->GetFreeCargoWeight(inUnit) >= theNeeded;
            } else {
                long theCapacity = inUnit->GetUnitClass()->mTransportCapacity;
                theCanLoad = inClass->mWeight - inUnit->mCargoRoom + theCapacity <= theCapacity;
            }
            if (theCanLoad) {
                thePlacement.SetX(-10000.0f);
                thePlacement.SetY(-10000.0f);
                theCreated = inClass->CreateUnitAt(thePlacement, thePlayer->GetPlayerID(), false, inUnit)->mComplexUnit;
                inUnit->LoadCargo(theCreated, true, 0);
                theLoaded = true;
                if (theCreated->GetUnitClass()->mIsParatrooperBomber)
                    EECreateCarrierAircraft(theCreated, -1);
            } else {
                theSuccess = false;
            }
        } else {
            theQueue = inClass->mFamily == kUnitFamilyHelicopter && inUnit->GetUnitClass()->GetUnitType() != kUnitTypeNavyYard ? 2 : 1;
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
                            if (theTarget->GetComplexUnit() != NULL && theTarget->GetComplexUnit()->mContainer != NULL)
                                theTarget->GetComplexUnit()->mContainer->GetPosition(theGoalPoint);
                            else
                                theTarget->GetPosition(theGoalPoint);
                            theHaveGoalPoint = true;
                        }
                    }
                }
            }
            bool thePlaced;
            if ((inClass->mDomains & kMovementSea) != 0)
                thePlaced = EEGetDockShipFacing(&theGoalPoint, inClass, inUnit, theHaveGoalPoint, &thePlacement);
            else if ((inClass->mDomains & kMovementSpace) != 0)
                thePlaced = EEFindDockShipPlacement(&theGoalPoint, inClass, inUnit, theHaveGoalPoint, &thePlacement);
            else
                thePlaced = EEFindPlacement(&theGoalPoint, inClass, inUnit->GetTileX(), inUnit->GetTileY(),
                    this->GetTileSize(), theRings, !thePlayer->IsHuman(), theHaveGoalPoint, false, &thePlacement, inUnit);
            if (!thePlaced) {
                theSuccess = false;
            } else {
                theCreated = inClass->CreateUnitAt(thePlacement, thePlayer->GetPlayerID(), false, inUnit)->mComplexUnit;
                if ((inClass->mDomains & kMovementSea) != 0) {
                    theAdjusted = theCreated->mPhysicalModel.GetLocation();
                    thePlacement.ConvertToOrientation(theOrientation);
                    theAdjusted.SetOrientationYPR(theOrientation.GetYaw(), 0.0f, 0.0f);
                    theCreated->SetTransformation(theAdjusted, true);
                }
                if (inClass->FliesOver()) {
                    theAdjusted = theCreated->mPhysicalModel.GetLocation();
                    thePlacement.ConvertToOrientation(theOrientation);
                    theAdjusted.SetOrientationYPR(theOrientation.GetYaw(), 0.0f, 0.0f);
                    theCreated->SetTransformation(theAdjusted, true);
                }
                EEAreaEffect* theEffect = gAEManager.FindEffectAtTile(8, theCreated->GetTileX(), theCreated->GetTileY(),
                    theCreated->GetPlayer()->GetPlayerID());
                if (theEffect != NULL && theEffect->mUnit != NULL) {
                    EEComplexUnit* theOwner = theEffect->mUnit;
                    GE2DPoint thePoint;
                    thePoint = GE2DPoint(theOwner->mPhysicalModel.GetLocation().GetX(), theOwner->mPhysicalModel.GetLocation().GetY());
                    if (theEffect->Covers(theOwner->GetPlayer()->GetPlayerID(), theCreated, thePoint))
                        theCreated->SetCloakableChain(true);
                }
            }
        }
        if (theCreated == NULL) {
            theSuccess = false;
        } else {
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
                            if (EECanStandOn(theLineTiles[theIndex], theCreated))
                                break;
                        if (theIndex >= 0) {
                            long theRings = UMFloatToLong(theCreated->GetUnitClass()->mOuterCollisionSphere * k447AFC);
                            GE3DPoint theOrigin = inUnit->mPhysicalModel.GetLocation().GetPosition();
    //
    //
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
            if (inArg)
                inUnit->PlayEffect(100000);
        }
    } else {
        theSuccess = false;
    }
    return theSuccess;
}

// FUNCTION: EXE 0x632c9f
// Plants the player's farms on the free plots of the 3x3 grid around the unit, each with one hit point
void EEUnitClass::ReplantFarm(EEComplexUnit* inUnit, EEPlayer* inPlayer)
{
    long theType = EEGetFarmType(inPlayer);
    EEUnitClass* theClass = gUnitClassTable[theType];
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
                EEPlayerBlockTakes(inPlayer, theType, theX, theY, theSize, theSize, 0)) {
                EEUnit* theWall = theClass->CreateUnit(theX, theY, thePlayerID, false, NULL);
                theWall->SetHitPoints(1);
                theWall->MoveTo(theX, theY, true);
                if (theType == 0x33a) {
                    bool theFlag = false;
                    long thePiece = EEGetWallPiecePart(theRow + theColumn, &theFlag);
                    if (theFlag)
                        theWall->GetComplexUnit()->SetAnimation(0xb, -1, 0);
                    GETransformation theTransformation(theWall->GetComplexUnit()->mPhysicalModel.GetLocation());
                    theTransformation.SetOrientationYPR(kWallRotations[thePiece], 0.0f, 0.0f);
                    theWall->GetComplexUnit()->mPhysicalModel.SetLocation(theTransformation);
                }
            }
            theX += theSize;
        }
        theY -= theSize;
        theX = theLeft;
    }
}

// FUNCTION: EXE 0x6340a7
// Launches a projectile (or carried cargo) from the unit's weapon tag point toward the target or ground point; the
// idle-after-launch test compares the category with 0x16e and never passes
// port: theDifference is a double: the original keeps it on the x87 stack, unrounded
void EEUnitClass::LaunchShot(EEComplexUnit* inUnit, EEUnit* inTarget, GE3DPoint& inLocation, EEComplexUnit* inCargo)
{
    GE3DPoint theOffset;
    GE3DPoint thePosition;
    GEVector theForward(0.0f, 1.0f, 0.0f);
    GEVector theFacing;
    GEVector theDirection;
    GETransformation theTransform(inUnit->mPhysicalModel.GetLocation());
    EEUnitClassUpgrade* theStats = inUnit->mStats;
    EETagPointList* thePoints = inUnit->GetModel()->mTagPoints[inUnit->mAnimation];
    EEUnitClass* theClass = this->mProjectileClass;
    EEUnit* theCreated = NULL;
    if (thePoints != NULL && thePoints->GetNumTagPoints() != 0) {
        unsigned long theIndex = inUnit->mWeaponTagPoint;
        if ((inUnit->mUnitClass->GetUnitType() == kUnitTypeSp15CapitalShip || inUnit->mUnitClass->GetUnitType() == kUnitTypeCapitalShipYamato) && inUnit->mIsSpecialAttack)
            theIndex = inUnit->GetModel()->mTagPoints[inUnit->GetAnimation()]->GetNumTagPoints() - 1;
        thePoints->GetTagPoint(theIndex)->GetOffset(inUnit->mPhysicalModel.GetFrame(), theOffset);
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
    if (inUnit->mIsSpecialAttack) {
        if (this->mHasSpecialAttack && inUnit->GetUnitClass()->GetUnitType() != kUnitTypeX04RomanLegionnaire && inUnit->GetUnitClass()->GetUnitType() != kUnitTypeSp15CapitalShip &&
            inUnit->GetUnitClass()->GetUnitType() != kUnitTypeCapitalShipYamato) {
            theClass = gUnitClassTable[gCivPowersManager.GetPowerRecord(kCivPowerFlamingArrows)->mUnitType];
            theCreated = theClass->CreateUnit(theX, theY, inUnit->GetPlayer()->GetPlayerID(), false, inUnit);
        }
        if (!inUnit->CanAttackClass(inTarget->GetUnitClass()))
            inUnit->StartAction(kActionIdle);
        inUnit->mIsSpecialAttack = false;
    }
    if (inCargo != NULL) {
        theCreated = inCargo;
        theClass = inCargo->GetUnitClass();
        inCargo->MoveTo(theX, theY, true);
    }
    if (theCreated == NULL) {
        theCreated = this->mProjectileClass->CreateUnit(theX, theY, inUnit->GetPlayer()->GetPlayerID(), false, inUnit);
        theClass = this->mProjectileClass;
    }
    if (inUnit->GetUnitClass()->mIsParatrooperBomber)
        EEMovePassengers(theCreated->GetComplexUnit(), inUnit, false);
    theCreated->GetComplexUnit()->mPhysicalModel.SetLocation(theTransform);
    if (this->mCreationEffect != NULL)
        ::gWorld.GetEffectManager()->CreateUnitEffect(theCreated, this->mCreationEffect, NULL, false, 0, 0);
    theCreated->GetComplexUnit()->SetLauncherClass(this);
    theCreated->GetComplexUnit()->SetOwner(inUnit);
    EEUnitGoal* theGoal;
    if (inTarget != NULL) theGoal = new EEUGAttackUnit(theCreated->GetComplexUnit(), inTarget, false, false);
    else theGoal = new EEUGAttackGround(inLocation, false);
    theCreated->GetComplexUnit()->SetGoal(theGoal, false, false);
    theCreated->GetComplexUnit()->SetVelocity(inUnit->GetVelocity());
    theCreated->GetComplexUnit()->SetHeight(inUnit->mPhysicalModel.GetLocation().GetZ());
    theClass->LaunchProjectile(theCreated->GetComplexUnit(), inLocation);
    if (inUnit->GetUnitClass()->GetCategory() == 0x16e)
        inUnit->StartAction(kActionIdle);
}

// FUNCTION: EXE 0x6349b1
// Returns the unit's passable terrain as bits: cliff 1, water 2, land 4, space 8
long EEUnitClass::GetPassableFlags(EEUnit* inUnit)
{
    long theResult = 0;
    if (this->CanMoveOnTerrain(inUnit, 0))
        theResult = 4;
    if (this->CanMoveOnTerrain(inUnit, 9))
        theResult |= 1;
    if (this->CanMoveOnTerrain(inUnit, 1))
        theResult |= 2;
    if (this->CanMoveOnTerrain(inUnit, 0xc))
        theResult |= 8;
    return theResult;
}

// FUNCTION: EXE 0x634fbd
// Returns whether another unit type shares this one's research (town centre and capitol, male and female citizens)
bool EEUnitClass::SharesResearch(long inUnitType)
{
    bool theResult = false;
    switch (this->mUnitType) {
    case kUnitTypeTownCenter:
    case kUnitTypeCapitol:
        if (inUnitType == kUnitTypeTownCenter || inUnitType == kUnitTypeCapitol)
            theResult = true;
        break;
    case kUnitTypeCitizen:
    case kUnitTypeFemaleCitizen:
        if (inUnitType == kUnitTypeCitizen || inUnitType == kUnitTypeFemaleCitizen)
            theResult = true;
        break;
    }
    return theResult;
}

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

// FUNCTION: EXE 0x6355e3
// Loads the class's graphic effects and marks its related classes (projectile, death, farms, runways ...) for loading
void EEUnitClass::LoadMedia(EEPlayer* inPlayer)
{
    if (this->mUnitType == kUnitTypeAirport) {
        inPlayer->SetUnitClassMedia(0xf0, 0x7f);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagFighter)->Load(false);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagBomber)->Load(false);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagAtomicBomber)->Load(false);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagParatrooper)->Load(false);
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
    if (this->mRemainsClass != NULL)
        inPlayer->SetUnitClassMedia(this->mRemainsClass->mUnitType, 0x7f);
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
    if (this->mShellHoleEffect != NULL)
        this->mShellHoleEffect->Load(false);
    if (this->mEffect0D0 != NULL)
        this->mEffect0D0->Load(false);
    if (this->mBloodStainEffect != NULL)
        this->mBloodStainEffect->Load(false);
    this->mIsMediaLoaded = true;
}

// FUNCTION: EXE 0x6358b1
// Builds every unit class from dbobjects by category, links the related classes and set flags, sorts sUnitTypes by
// name (the linking pass pairs class table slot i with database record i)
// The cases are in the order the original lays their bodies out
void EEUnitClass::CreateUnitClasses()
{
    FSFileSpec* theDbFile = NULL;
    long theResult = EEDbFindFile(gDataPath, kDbObjectsFile, theDbFile);
    ESVERIFY_AT(theResult == keseOK, 5710);
    ESVERIFY_AT(theDbFile != NULL, 5711);
    theResult = gDatabaseObjects.Load(theDbFile);
    ESVERIFY_AT(theResult == keseOK, 5713);
    if (theDbFile != NULL)
        delete theDbFile;
    // DEVIATION (AoC as a mod): the class table holds an entry per row (the linking pass below pairs entry i with row
    // i) and is cleared by its size (the original: 0x367)
    EEGrowUnitClassTable(gDatabaseObjects.GetCount());
    for (unsigned long theIndex = 0; theIndex < gUnitClassTableSize; theIndex++)
        gUnitClassTable[theIndex] = NULL;
    unsigned long theCounts[0x23];
    for (unsigned long theCategory = 0; theCategory < 0x23; theCategory++)
        theCounts[theCategory] = 0;
    unsigned long theCount = gDatabaseObjects.GetCount();
    unsigned long i;
    for (i = 0; i < theCount; i++) {
        EEUnitClassRecord* theRecord = (EEUnitClassRecord*)gDatabaseObjects.GetEntry(i)->mRecord;
        if (!theRecord->mIsEnabled || theRecord->mUnitType == -1)
            continue;
        EEUnitClass* theClass;
        switch (theRecord->mCategory) {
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
        case kUnitCategoryBuildingPriest:
            theClass = new EEUCBuildingPriest(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategorySpaceship:
            theClass = new EEUCSpaceship(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategorySpaceTransport:
            theClass = new EEUCSpaceTransport(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategorySpaceBuilding:
            theClass = new EEUCSpaceBuilding(theRecord);
            theCounts[theRecord->mCategory]++;
            break;
        case kUnitCategoryPlanetSpaceship:
            theClass = new EEUCPlanetSpaceship(theRecord);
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
        theClass->mIsBoobyTrap = gUnitSetManager.Contains(theClass->mUnitType, 0x97);
        theClass->mIsParatrooperBomber = gUnitSetManager.Contains(theClass->mUnitType, 0x96);
        theClass->mSkipsLineOfFireCheck = gUnitSetManager.Contains(theClass->mUnitType, 0x86);
    }
    unsigned long theTotal = 0;
    for (unsigned long theKind = 0; theKind < 0x23; theKind++)
        theTotal += theCounts[theKind];
    gDatabaseObjects.Clear();
    USort(EEUnitClass::sUnitTypes.begin(), EEUnitClass::sUnitTypes.end(), EEUnitClassNameLess());
}

// FUNCTION: EXE 0x636436
// Loads a building priest's media for a player as a priest's (EEUCBasicPriest::LoadMedia)
// (EEUCBuildingPriest::LoadMedia: inline in ee/EEUCBuildingPriest.h, emitted with the vtable)

// FUNCTION: EXE 0x636442
// Unloads a building priest's media for a player as a priest's (EEUCBasicPriest::UnloadMedia)
// (EEUCBuildingPriest::UnloadMedia: inline in ee/EEUCBuildingPriest.h, emitted with the vtable)

// FUNCTION: EXE 0x63644e
// Updates a building priest's effects as a building's (EEUCBuilding::UpdateEffects)
// (EEUCBuildingPriest::UpdateEffects: inline in ee/EEUCBuildingPriest.h, emitted with the vtable)

// SYNTHETIC: EXE 0x63645a
// (the scalar deleting destructor, emitted with the vtable; slot EEUCSpaceship+0x0, stores EEUCSpaceship vtable)

// FUNCTION: EXE 0x63674b
// Requests a path from the unit's tile to its goal (cancelling its paths when it already stands there), setting
// its start heading when unset and an enemy-avoidance modifier for players that avoid enemies; idles when pathless
// A location goal's group path state and auto-waypoint flag pick the revisions and the graph; a unit without
// waypoints afterwards goes to physics action 4
void EEUnitClass::PathToGoal(EEComplexUnit* inUnit)
{
    EEAIGPModifierEnemyAvoidance* theModifier = NULL;
    bool theArg8 = false;
    GE3DPoint theGoalPoint;
    EEUnitGoal* theGoal = inUnit->mGoalState;
    bool theUseGraph;
    inUnit->DropPath();
    theGoal->GetDestination(inUnit, theGoalPoint);
    if (this->mDomains & kMovementSeaOrSpace)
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
                } else {
                    theArg8 = !theUseGraph;
                }
            } else {
                theUseGraph = !theGoal->mB1D;
            }
            if (inUnit->mPlayer->AvoidsEnemies(inUnit))
                theModifier = new EEAIGPModifierEnemyAvoidance(inUnit->mPlayer->GetPlayerID());
            theGoal->mPathAttempts++;
            EETileCoordinate theTo(UMFloor(theGoalPoint.mX), UMFloor(theGoalPoint.GetY()));
            gPathManager.RequestUnitPath(inUnit, inUnit->GetTile(), theTo, false, theRevs, theUseGraph, theModifier,
                                         theArg8);
            if (theModifier != NULL)
                theModifier->Dereference();
        }
    }
    if (inUnit->mWaypoints.size() == 0)
        inUnit->SetCurrentPhysicsAction(4);
}

// FUNCTION: EXE 0x637e79
// Creates the class's remains unit for the dead unit's player at a free spot near where it died
void EEUnitClass::CreateRemainsUnit(EEComplexUnit* inUnit)
{
    GETransformation theTransformation(false);
    theTransformation = inUnit->mPhysicalModel.GetLocation();
    EEUnitClass* theClass = this->mRemainsClass;
    if (theClass == NULL)
        return;
    GE3DPoint thePoint(theTransformation.GetX(), theTransformation.GetY(), theTransformation.GetZ());
    if (!EEFindPlacement(&thePoint, theClass, inUnit->GetTileX(), inUnit->GetTileY(), this->GetTileSize(), 1,
        !inUnit->mPlayer->IsHuman(), false, false, &theTransformation, inUnit))
        return;
    if (!(theTransformation.GetZ() > 0.0f))
        theTransformation.SetZ(0.3f);
    theClass->CreateUnitAt(theTransformation, inUnit->mPlayer->GetPlayerID(), false, NULL);
}

// FUNCTION: EXE 0x638432
// Unloads a player's media for the classes this class spawns and for all its effects, and marks it unloaded
void EEUnitClass::UnloadMedia(EEPlayer* inPlayer)
{
    if (this->mUnitType == kUnitTypeAirport) {
        inPlayer->UnloadUnitClassMedia(0xf0);
        EEGraphicEffect::Get(kGraphicEffectRallyFlagFighter)->Unload();
        EEGraphicEffect::Get(kGraphicEffectRallyFlagBomber)->Unload();
        EEGraphicEffect::Get(kGraphicEffectRallyFlagAtomicBomber)->Unload();
        EEGraphicEffect::Get(kGraphicEffectRallyFlagParatrooper)->Unload();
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
    if (this->mRemainsClass != NULL)
        inPlayer->UnloadUnitClassMedia(this->mRemainsClass->mUnitType);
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
    if (this->mShellHoleEffect != NULL)
        this->mShellHoleEffect->Unload();
    if (this->mEffect0D0 != NULL)
        this->mEffect0D0->Unload();
    if (this->mBloodStainEffect != NULL)
        this->mBloodStainEffect->Unload();
    this->mIsMediaLoaded = false;
}

// FUNCTION: EXE 0x6386cf
// Fires a shot when an attacking unit's animation steps across one of its attack set's sound frames
void EEUnitClass::FireOnAttackFrame(EEComplexUnit* inUnit, long inArg, long inFrame)
{
    long theIndex = EEGetAttackFrameSet(inUnit);
    unsigned long theFirst = inUnit->GetModel()->mSound1Frames[theIndex];
    unsigned long theLast = inUnit->GetModel()->mSound2Frames[theIndex];
    unsigned long theOld = inUnit->mPhysicalModel.GetFrame();
    unsigned long theFrame = inFrame;
    if (inUnit->GetAnimation() == theIndex && inArg != 0 && !inUnit->mIsAnimationPaused &&
        ((theFirst > theFrame && (theOld >= theFirst || theOld <= theFrame)) ||
         (theFrame > theFirst && (theOld <= theFrame && theOld >= theFirst)) ||
         (theLast > theFrame && (theOld >= theLast || theOld <= theFrame)) ||
         (theFrame > theLast && (theOld <= theFrame && theOld >= theLast))))
        this->FireShot(inUnit);
}

// FUNCTION: EXE 0x638761
// Uncloaks a unit while an enemy is within its cloak radius and moves it on the minimap when that changes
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
    inUnit->SetCloakedChain(true);
    if (inUnit->HasEffect(8)) {
        long theInput = theRadius;
        inUnit->mAffectingAreaEffects.ApplyModifiers(3, theInput, theRadius, inUnit);
        theRadius = max(theRadius, this->mCloakRadius);
    } else if (inUnit->mU32C != 0)
        theRadius = UMFloatToLong(gWorldTable.GetFloatValue(0x55) * inUnit->mStats->mRange);
    else
        theRadius = this->mCloakRadius;
    if ((float)theRadius > 0.0f && EEGetUnitsNear(thePosition, (float)theRadius + 0.5f, theUnits) > 0) {
        for (std::vector<EEUnit*>::iterator it = theUnits.begin(); it != theUnits.end(); ++it) {
            EEUnit* theOther = *it;
            if (theOther == inUnit || !(theOther->mHitPoints > 0) || theOther->mPlayer->GetPlayerID() == 0 ||
                theOther->mUnitClass->mIsProjectile || theOther->mPlayer == thePlayer ||
                thePlayer->mEnemies[theOther->mPlayer->GetPlayerID()] == 0)
                continue;
            inUnit->SetCloakedChain(false);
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

// FUNCTION: EXE 0x6394cd
// Ticks a building: finishes its production countdown (a unit, retried in 5 seconds when it cannot be placed,
// or a technology), then its orbitals, camouflage, effects, rotting, production queue and garrison healing
// EEUCBuilding::Update; production is instant under the player's mInstantBuild
void EEUnitClass::UpdateBuilding(EEComplexUnit* inUnit)
{
    if (inUnit->mIsDisabled && inUnit->mHitPoints > 0)
        return;
    if (inUnit->mProductionTime > 0 && inUnit->mHitPoints > 0 && !gInCinematic) {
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
                if (!theClass->IsLandBuilding() && !this->ProduceUnit(inUnit, theClass, true))
                    theLeft = 5000;
            } else {
                thePlayer->mTechnologies->Research(inUnit->mCurrentResearch, inUnit);
                inUnit->PlayEffect(100000);
            }
        }
        inUnit->SetProductionTime(theLeft);
    }
    inUnit->UpdateOrbitals();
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

// FUNCTION: EXE 0x63978b
// Counts down a unit's camouflage timers (dropping them without vital buildings) and fades its cloak opacity
void EEUnitClass::UpdateCamouflageTimer(EEComplexUnit* inUnit)
{
    unsigned long theRemaining = inUnit->mCamouflageTimer & 0x7fffffff;
    if (theRemaining > 0) {
        if (inUnit->mPlayer->mNumVitalBuildings < 1) {
            bool theCloaked = inUnit->mIsCloakable ? inUnit->mIsCloaked : false;
            if (theCloaked && EEIsCloakedEnemyOf(inUnit, ::gWorld.GetCurrentPlayer()))
                gMiniMap->MoveUnit(inUnit, -10000, -10000, inUnit->GetTileX(), inUnit->GetTileY());
            inUnit->SetCloakableChain(false);
            inUnit->SetCloakedChain(false);
            inUnit->mCamouflageTimer = 0;
            inUnit->mU32C = 0;
        } else {
            long theTime = theRemaining - gPhysics->mTickTimeMs;
            if (theTime > 0) {
                inUnit->mCamouflageTimer = theTime;
                inUnit->SetCamouflaged(false);
            } else {
                inUnit->mCamouflageTimer = 0;
                inUnit->SetCamouflaged(true);
                inUnit->SetCloakableChain(true);
                inUnit->SetCloakedChain(true);
                inUnit->mU32C = 0;
                if (EEIsCloakedEnemyOf(inUnit, ::gWorld.GetCurrentPlayer()))
                    gMiniMap->MoveUnit(inUnit, inUnit->GetTileX(), inUnit->GetTileY(), -10000, -10000);
            }
        }
    }
    if (inUnit->mU32C > 0) {
        if (inUnit->mPlayer->mNumVitalBuildings < 1) {
            bool theCloaked = inUnit->mIsCloakable ? inUnit->mIsCloaked : false;
            if (theCloaked && EEIsCloakedEnemyOf(inUnit, ::gWorld.GetCurrentPlayer()))
                gMiniMap->MoveUnit(inUnit, -10000, -10000, inUnit->GetTileX(), inUnit->GetTileY());
            inUnit->SetCloakableChain(false);
            inUnit->SetCloakedChain(false);
            inUnit->mCamouflageTimer = 0;
            inUnit->mU32C = 0;
        } else {
            long theTime = inUnit->mU32C - gPhysics->mTickTimeMs;
            if (theTime > 0)
                inUnit->mU32C = theTime;
            else {
                bool theCloaked = inUnit->mIsCloakable ? inUnit->mIsCloaked : false;
                if (theCloaked && EEIsCloakedEnemyOf(inUnit, ::gWorld.GetCurrentPlayer()))
                    gMiniMap->MoveUnit(inUnit, -10000, -10000, inUnit->GetTileX(), inUnit->GetTileY());
                inUnit->mU32C = 0;
                inUnit->SetCloakableChain(false);
                inUnit->SetCloakedChain(false);
            }
        }
    }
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
    if (inUnit->mUnitClass->GetUnitType() == kUnitTypeCapitol && inUnit->mStats->mPower > 0 &&
        !EEIsCloakedEnemyOf(inUnit, ::gWorld.GetCurrentPlayer()) && inUnit->mCloaked != 0) {
        long theTime = gPhysics->mGameTime % 2000;
        if (theTime >= 1000)
            theTime = 1999 - theTime;
        theOpacity = theTime * 0.00033333333f + 0.2f;
    }
    inUnit->SetOpacityChain(theOpacity);
}

// FUNCTION: EXE 0x639aad
// Sets or clears the unit's camouflaged flag (the top bit of its camouflage timer)
void EEComplexUnit::SetCamouflaged(bool inValue)
{
    if (inValue == true)
        this->mCamouflageTimer |= 0x80000000;
    else
        this->mCamouflageTimer &= 0x7fffffff;
}
