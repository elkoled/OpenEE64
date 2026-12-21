// Art of Conquest's functions of Empire Earth/Units/EEComplexUnit.cpp (tools/game_switch.py): Art of Conquest's
// versions of the complex unit's functions that differ from Empire Earth's, and the functions only Art of Conquest has
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <math.h>
#include <typeinfo>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/UMemoryPool.h"
#include "lle/UList.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/GEModel.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"

#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEMiniMap.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEUserInterface.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUCLandable.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEAEManager.h"
#include "ee/EEAIContinentManager.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EETown.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EECivPowersManager.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEAIRandom.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEWheel.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEPathManager.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEGameSound.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEUGGather.h"
#include "ee/EEAIPathSector.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include "ee/EEStringIDs.h"
#include "ee/EEEffectManager.h"
#include "ee/EESoundObject.h"
#include "lle/UResourceFile.h"
#include "ee/EEModData.h"   // DEVIATION (AoC as a mod): EE_DATA, for the variables a native mod reads

// Existing cdecl helper defined in EEWheel.cpp; original 0x23cd32 fills a real GE2DPoint.
bool EEGetRandomPointAhead(EEComplexUnit* inUnit, GE2DPoint* outPoint);

// The genuine existing free predicate at 0x2414d2 (defined in EEFOFindNewTargetNearOldTarget.cpp).
bool EEIsSameResearch(long inFirst, long inSecond);

// Original cdecl sight-map family, retained as link calls (no helper implementations).
void EEAddSightCircle(float inX, float inY, float inRadius, EEPlayer* inPlayer);
void EERemoveSightCircle(float inX, float inY, float inRadius, EEPlayer* inPlayer);
void EEMoveSightCircle(float inOldX, float inOldY, float inNewX, float inNewY, float inRadius, EEPlayer* inPlayer);
extern EE_DATA bool gSightUpdatesEnabled;
static const float kNoHeading = -10000.0f;      // 0x446db4 (ResetEEComplexUnit's mInitialContactHeading; provisional name)

// chain at 0x5f57d3 (wrapper)
//   object 0x963228  ctor None  dtor None
//   inline ctor, fields (offset=value, declaration order unknown): +0=0.2, +4=0.2, +8=1
//   dtor stub is a bare `ret`: the class has a user-declared empty inline destructor
//   object bound as _kTimeWarpColor
// the colour of a time-warped unit (SetDisabled 0x1fe5b3: SetColor when +0x358 is 0x1a/0x1c) (provisional name)
const GEColor kTimeWarpColor(0.2f, 0.2f, 1.0f);
// SYNTHETIC: EXE 0x5f57d3   (wrapper)
// SYNTHETIC: EXE 0x5f57dd   (ctor)
// SYNTHETIC: EXE 0x5f57f8   (registrar)
// SYNTHETIC: EXE 0x5f5804   (dtor)

// FUNCTION: EXE 0x5f5999
// Creates a complex unit with every unit, mobile-unit and reference state reset to defaults
EEComplexUnit::EEComplexUnit()
{
    // none of the resets below sets the disable reason, which saved games store: start a new unit at 0
    // (a unit reused from the pool keeps its last reason, as before)
    this->mDisabledReason = 0;
    this->Reset();
    this->ResetEEUnit();
    this->ResetEEComplexUnit(true, false);
    this->mReferenceCount = 0;
}

// FUNCTION: EXE 0x5f65bd
// Refunds part of the unit's cost as insurance and tells the local player when a refund threshold is passed
// Original 0x4c76f0: the notification thresholds, used in ascending order.
static const long kResourceRefundThresholds[11] = {100, 200, 300, 400, 500, 1000, 2000, 3000, 4000, 5000, 10000};
extern EE_DATA char gEmptyString[];

void EEComplexUnit::PayInsurance(float inFraction)
{
    EEPlayer* thePlayer = this->mPlayer;
    EETechTreeNode* theNode = thePlayer->mTechnologies->Get(this->GetUnitClass()->mTechnology);
    if (theNode == NULL)
        return;
    long theOldTotals[5];
    long theOldResources[5];
    memcpy(theOldTotals, thePlayer->mInsuranceRefunds, sizeof(theOldTotals));
    memcpy(theOldResources, &thePlayer->mResourceCaps[kResourceFood], sizeof(theOldResources));
    this->mPlayer->RefundTechnology(theNode, this->GetUnitClass()->GetUnitType(), inFraction);
    for (long i = 0; i < 5; i++)
        thePlayer->mInsuranceRefunds[i] += thePlayer->mResourceCaps[i + 2] - theOldResources[i];
    thePlayer = this->mPlayer;
    if (thePlayer != ::gWorld.GetCurrentPlayer())
        return;
    gEffectManager->CreateUnitEffect(this, EEGraphicEffect::Get(kGraphicEffectDisbandUnitEmitter), NULL, true, 0, 0);
    for (unsigned long theResource = 2; theResource < 7; theResource++) {
        long theValue = thePlayer->mInsuranceRefunds[theResource - 2];
        if (theValue == theOldTotals[theResource - 2])
            continue;
        bool theNotify = false;
        long theShownValue = theValue;
        if (theValue >= 20) {
            for (long i = 0; i < 11; i++) {
                long theThreshold = kResourceRefundThresholds[i];
                if (theOldTotals[theResource - 2] < theThreshold && theThreshold <= theValue) {
                    theNotify = true;
                    theShownValue = theThreshold;
                }
            }
            if (!theNotify)
                continue;
        }
        char theResourceNumber[64];
        char theAmount[64];
        sprintf(theResourceNumber, "%ld", theResource);
        sprintf(theAmount, "%ld", theShownValue);
        UWideString theText;
        UWideString thePart;
        gResource->GetString(IDS_YOU_HAVE_RECEIVED, theText);
        theText += theAmount;
        theText += " ";
        gResource->GetString(theResource + IDS_RESOURCE_NAME_BASE, thePart);
        theText += thePart;
        gResource->GetString(IDS_IN_INSURANCE, thePart);
        theText += thePart;
        gUserInterface->AddChatLogEntry(thePlayer->mColor, UWideString(gEmptyString), theText, 5000, 2);
        EESoundObject* theSound = EESoundObject::Get(kSoundInsuranceCollected);
        if (theSound != NULL)
            theSound->Play(theSound->GetVolume(), 0.0f, 1.0f);
    }
}

static const float kMinimumFootprint = 1.0f;   // 0x446db8 (FindContacts; provisional name)

// FUNCTION: EXE 0x5f70bf
// Destroys the fire effect of a citizen, gate or wall, or removes a cloak effect from a CP market
void EEComplexUnit::ReleaseFireEffect()
{
    EEUnitClass* theClass = this->GetUnitClass();
    long theCategory = theClass->mCategory;
    if (theCategory == kUnitCategoryLandCitizen || theCategory == kUnitCategoryGate || theClass->mIsWall) {
        EEEffectHandle theHandle = this->mFireEffect;
        if (theHandle.mValue > 0) {
            gEffectManager->DestroyEffect(theHandle);
            this->mFireEffect.mValue = 0;
        }
    } else if (theClass->mUnitType == kUnitTypeMarketCP)
        EERemoveCloakEffect(this);
}

// FUNCTION: EXE 0x5f713d
// Copies a replaced unit's state into this one: position, timers, scaled hit points, goals, cargo, links
// port: theMaximum is a double: the original keeps it on the x87 stack, unrounded
void EEComplexUnit::CopyFrom(RTSUnit* inUnit)
{
    EEComplexUnit* theOther = dynamic_cast<EEComplexUnit*>(inUnit);
    this->mProjectileStart = theOther->mProjectileStart;
    this->SetAnimationFrame(theOther->mPhysicalModel.GetFrame());
    this->SetAnimation(theOther->mAnimation, -1, 0);
    if (theOther->GetUnitClass()->mTileSize == this->GetUnitClass()->mTileSize) {
        this->mPhysicalModel.SetLocation(theOther->mPhysicalModel.GetLocation());
        this->mAngularVelocity = theOther->mAngularVelocity;
        this->mOrientation = theOther->mOrientation;
    }
    this->mInitialContactLocation = theOther->mInitialContactLocation;
    this->mInitialContactHeading = theOther->mInitialContactHeading;
    this->mUnitVariables = theOther->mUnitVariables;
    this->mBehavior = theOther->mBehavior;
    if (this->GetPlayer()->IsHuman()) {
        if (this->mBehavior == EEUnitBehavior::sTable[3] || this->mBehavior == EEUnitBehavior::sTable[4])
            this->mBehavior = NULL;
    }
    if (this->mBehavior == NULL) {
        if (this->GetUnitClass() != NULL)
            this->mBehavior = this->GetUnitClass()->mBehavior;
        if (this->mBehavior == NULL)
            this->mBehavior = EEUnitBehavior::sTable[5];
    }
    this->mHeight = theOther->mHeight;
    if (theOther->mOwner != NULL)
        this->SetOwner(theOther->mOwner);
    if (this->GetUnitClass()->GetUnitType() == theOther->GetUnitClass()->GetUnitType()) {
        unsigned long i;
        for (i = 0; i < theOther->GetModel()->GetNumParts() && i < this->GetModel()->GetNumParts(); ++i)
            this->mTurretAngles[i] = theOther->mTurretAngles[i];
        for (i = 0; i < theOther->mNumOrbitals && i < this->mNumOrbitals; ++i)
            this->mOrbitals[i]->mAngle = theOther->mOrbitals[i]->mAngle;
        for (i = 0; i < theOther->mNumWheels && i < this->mNumWheels; ++i)
            this->mWheels[i]->mAngle = theOther->mWheels[i]->mAngle;
    }
    this->mVelocity = theOther->mVelocity;
    this->mF220 = theOther->mF220;
    this->mF21C = theOther->mF21C;
    this->mOpacity = theOther->mOpacity;
    this->mFacing = theOther->mFacing;
    this->mCrewHitPoints = theOther->mCrewHitPoints;
    this->mRottingAwayTime = theOther->mRottingAwayTime;
    this->mTargetSearchTimer = theOther->mTargetSearchTimer;
    this->mWorkTimer = theOther->mWorkTimer;
    this->mRegenerationTimer = theOther->mRegenerationTimer;
    this->mHealSearchTimer = theOther->mHealSearchTimer;
    this->mWakeTimer = theOther->mWakeTimer;
    this->mTrailEffectTimer = theOther->mTrailEffectTimer;
    this->mGateDirection = theOther->mGateDirection;
    this->mOpenFraction = theOther->mOpenFraction;
    this->mExperience = theOther->mExperience;
    this->mNumAttackers = theOther->mNumAttackers;
    if (this->mSound != NULL)
        gSoundManager->Stop(this->mSound, false);
    this->SetSound(theOther->mSound);
    float theFraction = (float)theOther->mLastHitPoints /
        theOther->GetPlayer()->GetUpgrade(theOther->GetUnitClass()->GetUnitType())->mMaxHitPoints;
    this->mLastHitPoints = UMFloatToLong(this->GetPlayer()->GetUpgrade(this->GetUnitClass()->GetUnitType())->mMaxHitPoints * theFraction);
    double theMaximum = (float)theOther->GetPlayer()->GetUpgrade(theOther->GetUnitClass()->GetUnitType())->mPower;
    if (theMaximum > 0.0f)
        theFraction = (float)theOther->mPower / theMaximum;
    else
        theFraction = 0.0f;
    this->mPower = UMFloatToLong(this->GetPlayer()->GetUpgrade(this->GetUnitClass()->GetUnitType())->mPower * theFraction);
    this->mPowerRegenTimer = theOther->mPowerRegenTimer;
    theFraction = (float)theOther->mFlightTime /
        theOther->GetPlayer()->GetUpgrade(theOther->GetUnitClass()->GetUnitType())->mFlightTime;
    this->mFlightTime = UMFloatToLong(this->GetPlayer()->GetUpgrade(this->GetUnitClass()->GetUnitType())->mFlightTime * theFraction);
    theFraction = (float)theOther->mReloadTimer /
        theOther->GetPlayer()->GetUpgrade(theOther->GetUnitClass()->GetUnitType())->mReloadTime;
    this->mReloadTimer = UMFloatToLong(this->GetPlayer()->GetUpgrade(this->GetUnitClass()->GetUnitType())->mReloadTime * theFraction);
    this->mAmmunition = theOther->mAmmunition;
    this->mWeaponTagPoint = 0;
    this->mIsCommandable = theOther->mIsCommandable;
    this->mIsClearanceGranted = theOther->mIsClearanceGranted;
    this->mIsBuilt = theOther->mIsBuilt;
    this->mIsCloaked = theOther->mIsCloaked;
    this->mConversionStartTime = theOther->mConversionStartTime;
    this->mCloaked = theOther->mCloaked;
    this->mLaunchYaw = theOther->mLaunchYaw;
    this->mColor = theOther->mColor;
    this->mIsTinted = theOther->mIsTinted;
    this->mIsLocked = theOther->mIsLocked;
    this->mIsPacked = theOther->mIsPacked;
    this->mIsSpecialAttack = theOther->mIsSpecialAttack;
    if (gCivPowersManager.HasPower(this->GetPlayer(), kCivPowerCamouflage) &&
        gUnitSetManager.GetSet(gCivPowersManager.GetPowerRecord(kCivPowerCamouflage)->mUnitSet) != NULL &&
        gUnitSetManager.GetSet(gCivPowersManager.GetPowerRecord(kCivPowerCamouflage)->mUnitSet)->Contains(theOther->GetUnitClass()->GetUnitType()) &&
        gUnitSetManager.GetSet(gCivPowersManager.GetPowerRecord(kCivPowerCamouflage)->mUnitSet)->Contains(this->GetUnitClass()->GetUnitType()))
        this->mIsCloakable = theOther->mIsCloakable;
    this->mCamouflageTimer = theOther->mCamouflageTimer;
    this->mU32C = theOther->mU32C;
    this->UpdateCamouflage(this->mCommand != NULL ? this->mCommand->mType : 0);
    this->mIsFiringHigh = false;
    this->mNumPathRequests = theOther->mNumPathRequests;
    this->mLastMapPosition = theOther->mLastMapPosition;
    this->mU0DC = theOther->mU0DC;
    this->mIsDisabled = theOther->mIsDisabled;
    this->mIsDeletable = theOther->mIsDeletable;
    this->mIsPaidFor = theOther->mIsPaidFor;
    this->mCommand = theOther->mCommand;
    this->mCurrentPhysicsAction = theOther->mCurrentPhysicsAction;
    this->mCurrentPhysicsOrder = theOther->mCurrentPhysicsOrder;
    this->mGrowth = theOther->GetGrowth();
    // the original stores the member function's address test (mov eax, offset GetB34F; test; setne): the call's
    // parentheses are missing in the original source, so the flag is always true
    this->mB34F = true;   // (sic: `theOther->GetB34F` without the call; VC6 took the member function's address)
    this->mIsRegrowing = theOther->mIsRegrowing;
    this->mCalamityFlags = theOther->mCalamityFlags;
    this->mNumAreaEffects = 0;
    this->mU2FC = 0;
    EEMovePassengers(this, theOther, theOther->GetPlayer() != this->GetPlayer());
    EETakeOverLoad(this, theOther);
    for (unsigned long i = 0; i < theOther->mGoalQueues.size() && i < this->mGoalQueues.size(); ++i) {
        this->mGoalQueues[i].Clear();
        for (unsigned long j = 0; j < theOther->mGoalQueues[i].mGoals.size(); ++j) {
            EEUnitGoal* theGoal = theOther->mGoalQueues[i].mGoals[j];
            if (theGoal->mKind == kGoalUnloadTransport && theOther->GetPlayer() == this->GetPlayer())
                dynamic_cast<EEUGUnloadTransport*>(theGoal)->SetTransport(this);
            theGoal = theGoal->Clone();
            this->mGoalQueues[i].mGoals.push_back(theGoal);
            theGoal->SetOwner(this->mGoalQueues[i].mUnit);
        }
    }
    this->mWaypoints = theOther->mWaypoints;
    this->mPlanetID = theOther->mPlanetID;
    this->mBuildQueue = theOther->mBuildQueue;
    this->PlayEffect(theOther->mCurrentResearch);
    this->mProductionTime = theOther->mProductionTime;
    // the original assigns each of inUnit's containers to itself (0x1f7a9b/0x1f7aad: ecx and the argument are both
    // theOther + 0xe4 / + 0xf8), which clears them
    theOther->mAreaEffects = theOther->mAreaEffects;
    theOther->mAffectingAreaEffects = theOther->mAffectingAreaEffects;
    this->mAIState = theOther->mAIState;
    this->mL334 = theOther->mL334;
    this->mL338 = theOther->mL338;
    this->mNumBuilders = theOther->mNumBuilders;
    this->mIsDetachedFromAI = theOther->mIsDetachedFromAI;
    this->mHomeBase = theOther->mHomeBase;
    if (this->mHomeBase != NULL)
        this->mHomeBase->Reference();
    this->mContainer = theOther->mContainer;
    if (this->mContainer != NULL) {
        this->mContainer->Reference();
        this->mContainer->ReplaceCargo(theOther, this);
    }
    this->RefreshGoals();
    this->RefreshActiveGoal();
    EEUnit::CopyFrom(inUnit);
}

// FUNCTION: EXE 0x5f8af6
// Kills every cargo unit and records each as a dead unit in its player's statistics
void EEComplexUnit::KillCargo()
{
    // NEAR: the original keeps this in a frame slot and &mCargo in ebx (a frame: push ebp/leave)
    while (this->mCargo.size() != 0) {
        size_t theBefore = this->mCargo.size();
        EEComplexUnit* theCargo = this->mCargo.back();
        // Hold a temporary reference across Kill/unlink so statistics below never touch a freed unit.
        theCargo->Reference();
        theCargo->Kill(0, 0, 0);
        // Guard against an already-dead or detached cargo unit not unlinking itself inside Kill(), which would loop forever.
        if (this->mCargo.size() >= theBefore) {
            if (theCargo->mContainer == this)
                this->ReleaseCargo(theCargo);
            if (this->mCargo.size() >= theBefore) {
                this->mCargo.pop_back();
                theCargo->Dereference();
            }
        }
        if (theCargo->mPreviousPart != NULL || UShutdownInProgress()) {
            theCargo->Dereference();
            continue;
        }
        long theKind = gPhysics->GetUnitSwapKind(this);
        if (theKind == 1) {
            theCargo->Dereference();
            continue;
        }
        if (theCargo->mUnitClass->GetUnitType() != kUnitTypePathPoint && theKind != 5 && theKind != 6 && theKind != 7
            && theKind != 8) {
            long theCategory = theCargo->mUnitClass->mCategory;
            if (theCategory == kUnitCategoryBuilding || theCategory == kUnitCategoryBuilding19 || theCategory == kUnitCategoryGate || theCategory == kUnitCategoryMiningBuilding
                || theCategory == kUnitCategoryFortress)
                theCargo->mPlayer->mSavedGroups.Reset(1, 1);
            else
                theCargo->mPlayer->mSavedGroups.Reset(4, 1);
        }
        long theSeries = EEAddDeadUnitStatistic(theCargo);
        if (theSeries != 0)
            theCargo->mPlayer->mSavedGroups.Lower(theSeries, 1);
        theCargo->Dereference();
    }
}

// FUNCTION: EXE 0x5f908d
// Writes the unit's goals, physics, class stats, waypoints and area effects to the out-of-sync dump
void EEComplexUnit::OutOfSynchDump(FILE* inFile, unsigned long inFlags)
{
    GE3DPoint theLocation;
    std::deque<EEUnitGoal*> theGoals;
    fprintf(inFile, "\n");
    fprintf(inFile, "OUT OF SYNCH DUMP:  **************  Unit ID: %08lx  *************\n", this->GetComplexUnit()->mUnitID);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Times Updated:      %ld\n", this->GetComplexUnit()->mTimesUpdated);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Owner:              %2ld\n", this->mPlayer->mPlayerID);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Object Type:        %4ld\n", this->GetUnitClass()->GetUnitType());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Tile (x):           %4ld\n", this->GetTileX());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Tile (y):           %4ld\n", this->GetTileY());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Hit Points:         %6ld\n", this->mHitPoints);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Action:             %s(%ld)\n", (const char*)EEUnitAction::GetActionName(this->GetComplexUnit()->GetCommandType()),
        this->GetComplexUnit()->GetCommandType());
    if (this->GetComplexUnit()->mActiveGroup == NULL)
        fprintf(inFile, "OUT OF SYNCH DUMP:  This unit has no active group\n");
    else
        fprintf(inFile, "OUT OF SYNCH DUMP:  This unit has an active group with an action of %ld\n", this->GetComplexUnit()->mActiveGroup->mAction);
    fprintf(inFile, "OUT OF SYNCH DUMP:  **************    GOALS        *************\n");
    for (unsigned long i = 0; i < this->GetComplexUnit()->mGoalQueues.size(); ++i) {
        theGoals = this->GetComplexUnit()->mGoalQueues[i].mGoals;
        fprintf(inFile, "OUT OF SYNCH DUMP:  ************** GOAL Queue(%6ld) Number Of Goals(%6zu) *************\n", i, theGoals.size());
        for (unsigned long j = 0; j < theGoals.size(); ++j) {
            fprintf(inFile, "OUT OF SYNCH DUMP:  Goal Number(%6ld) Has a type of:\t%6d\n", j, (theGoals[j])->mKind);
            (theGoals[j])->DumpOutOfSynch(inFile);
            (theGoals[j])->GetGoalLocation(theLocation);
            fprintf(inFile, "OUT OF SYNCH DUMP:  Goal Location (x): %6.6f\n", (double)theLocation.GetX());
            fprintf(inFile, "OUT OF SYNCH DUMP:  Goal Location (y): %6.6f\n", (double)theLocation.GetY());
            fprintf(inFile, "OUT OF SYNCH DUMP:  Goal Location (z): %6.6f\n", (double)theLocation.GetZ());
            if ((theGoals[j])->mKind == kGoalLocation) {
                if (static_cast<EEUGLocation*>(theGoals[j])->mIsAutoWaypoint == true)
                    fprintf(inFile, "OUT OF SYNCH DUMP:  Location Goal Is An AutoWaypoint\n");
                else
                    fprintf(inFile, "OUT OF SYNCH DUMP:  Location Goal Is Not An AutoWaypoint\n");
            }
            (theGoals[j])->DumpOutOfSynch(inFile);
        }
    }
    if (this->GetComplexUnit()->mGoalState != NULL) {
        fprintf(inFile, "OUT OF SYNCH DUMP:  Current Goal:\t%6d\n", this->GetComplexUnit()->mGoalState->mKind);
        this->GetComplexUnit()->mGoalState->GetGoalLocation(theLocation);
        fprintf(inFile, "OUT OF SYNCH DUMP:  Goal Location (x): %6.6f\n", (double)theLocation.GetX());
        fprintf(inFile, "OUT OF SYNCH DUMP:  Goal Location (y): %6.6f\n", (double)theLocation.GetY());
        fprintf(inFile, "OUT OF SYNCH DUMP:  Goal Location (z): %6.6f\n", (double)theLocation.GetZ());
    }
    fprintf(inFile, "OUT OF SYNCH DUMP:  CurrentPhysicsAction: %2ld\n", this->GetComplexUnit()->mCurrentPhysicsAction);
    fprintf(inFile, "OUT OF SYNCH DUMP:  CurrentPhysicsOrder:  %2ld\n", this->GetComplexUnit()->mCurrentPhysicsOrder);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Queued for delete:  %2ld\n", (unsigned long)(this->mIsQueuedForDelete == true));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Ammunition:         %6ld\n", this->GetComplexUnit()->mAmmunition);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Animation:          %6ld\n", this->GetComplexUnit()->mAnimation);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Yaw Velocity:       %6.6f\n", (double)this->GetComplexUnit()->mAngularVelocity.GetYaw());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Pitch Velocity:     %6.6f\n", (double)this->GetComplexUnit()->mAngularVelocity.GetPitch());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Roll Velocity:      %6.6f\n", (double)this->GetComplexUnit()->mAngularVelocity.GetRoll());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Blg Queue Count:    %6zu\n", this->GetComplexUnit()->mBuildQueue.size());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Cit Build Que Size: %6zu\n", this->GetComplexUnit()->mCitizenBuildQueue.size());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Clearance granted:  %2ld\n", (unsigned long)(this->GetComplexUnit()->mIsClearanceGranted == true));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Coll Resolut Cnt:   %6.6f\n", (double)this->GetComplexUnit()->mCollisionResolutionCount);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Collision State:    %6ld\n", (unsigned long)this->GetComplexUnit()->mCollisionState);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Collision Tile (x): %6ld\n", this->GetComplexUnit()->mCollisionTile.mX);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Collision Tile (y): %6ld\n", this->GetComplexUnit()->mCollisionTile.GetY());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Crew Hit Points:    %6ld\n", this->GetComplexUnit()->mCrewHitPoints);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Current Frame:      %6ld\n", this->GetComplexUnit()->mPhysicalModel.GetFrame());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Flight Time:        %6ld\n", this->GetComplexUnit()->mFlightTime);
    fprintf(inFile, "OUT OF SYNCH DUMP:  ProjectileStart X:  %6.6f\n", (double)this->GetComplexUnit()->mProjectileStart.GetX());
    fprintf(inFile, "OUT OF SYNCH DUMP:  ProjectileStart Y:  %6.6f\n", (double)this->GetComplexUnit()->mProjectileStart.GetY());
    fprintf(inFile, "OUT OF SYNCH DUMP:  ProjectileStart Z:  %6.6f\n", (double)this->GetComplexUnit()->mProjectileStart.GetZ());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Rotting Away Time:  %6ld\n", this->GetComplexUnit()->mRottingAwayTime);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Velocity:           %6.6f\n", (double)this->GetComplexUnit()->mVelocity);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Affected by Grav:   %2ld\n", (unsigned long)this->GetUnitClass()->mIsAffectedByGravity);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Ammunition:         %6ld\n", this->GetUnitClass()->mAmmunition);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Ammo Type:          %6ld\n", this->GetUnitClass()->mAmmoType);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Accel:         %6.6f\n", (double)this->GetUnitClass()->mAcceleration);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Ang Accel:\t\t\t%6.6f\n", (double)this->GetStats()->mAngularAcceleration);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Area Effect:   %6.6f\n", (double)this->GetUnitClass()->mAreaEffect);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Attack         %6ld\n", this->GetUnitClass()->mAttack);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Build On Elev: %2ld\n", (unsigned long)this->GetUnitClass()->mBuildsOnElevation);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Convert Blg:   %2ld\n", (unsigned long)this->GetUnitClass()->mConvertsBuildings);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Conver Priest: %2ld\n", (unsigned long)this->GetUnitClass()->mConvertsPriests);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Carry Ammt:    %6ld\n", this->GetUnitClass()->mCarryAmount);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Flight Time:   %6ld\n", this->GetUnitClass()->mFlightTime);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Healing Pts:   %6ld\n", this->GetUnitClass()->mHealingPoints);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Hit Points:    %6ld\n", this->GetUnitClass()->mHitPoints);
    fprintf(inFile, "OUT OF SYNCH DUMP:  LOS:\t\t\t\t%6.6f\n", (double)this->GetStats()->mLineOfSight);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Max Ang Vel:\t\t%6.6f\n", (double)this->GetStats()->mMaxAngularVelocity);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Max Obj Carry: %6ld\n", this->GetUnitClass()->mMaxObjectCarry);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Max Vel:\t\t\t%6.6f\n", (double)this->GetStats()->mMaxVelocity);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Range:         %6.6f\n", (double)this->GetUnitClass()->mRange);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Reload Time:   %6ld\n", this->GetUnitClass()->mReloadTime);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Repair Rate:   %6ld\n", this->GetUnitClass()->mRepairRate);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Turret MaxAV:  %6.6f\n", (double)this->GetUnitClass()->mTurretMaxAngularVelocity);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Base Work Rate:     %6ld\n", this->GetUnitClass()->mWorkRate);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Fire While Moving:  %2ld\n", (unsigned long)this->GetUnitClass()->mFiresWhileMoving);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Combat Reaction:    %6ld\n", this->GetUnitClass()->mCombatReaction);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Cnvert %% per sec:   %6.6f\n", (double)this->GetStats()->mConversionRate);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Cruise Altitude:    %6.6f\n", (double)this->GetComplexUnit()->mHeight);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Inner Coll Sphere:  %6.6f\n", (double)this->GetUnitClass()->GetInnerCollisionSphere());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Min Range:          %6.6f\n", (double)this->GetUnitClass()->mMinRange);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Missle Delay Time:  %6ld\n", this->GetUnitClass()->mMissileDelayTime);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Outer Coll Sphere:  %6.6f\n", (double)this->GetUnitClass()->mOuterCollisionSphere);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Shoots High:        %2ld\n", (unsigned long)this->GetUnitClass()->mShootsHigh);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Model Location (x): %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetX());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Model Location (y): %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetY());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Model Location (z): %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetZ());
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (0,0):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(0, 0));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (0,1):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(0, 1));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (0,2):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(0, 2));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (0,3):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(0, 3));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (1,0):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(1, 0));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (1,1):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(1, 1));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (1,2):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(1, 2));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (1,3):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(1, 3));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (2,0):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(2, 0));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (2,1):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(2, 1));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (2,2):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(2, 2));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (2,3):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(2, 3));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (3,0):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(3, 0));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (3,1):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(3, 1));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (3,2):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(3, 2));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Trans (3,3):        %6.6f\n", (double)this->GetComplexUnit()->mPhysicalModel.GetLocation().GetElement(3, 3));
    fprintf(inFile, "OUT OF SYNCH DUMP:  Is Cloaked?:\t\t%2ld\n", (unsigned long)this->mIsCloaked);
    fprintf(inFile, "OUT OF SYNCH DUMP:\tPlanet ID:          %6ld\n", (unsigned long)this->mPlanetID);
    fprintf(inFile, "OUT OF SYNCH DUMP:  Waypoint Size:%zu\n", this->GetComplexUnit()->mWaypoints.size());
    for (unsigned long theWaypoint = 0; theWaypoint < this->GetComplexUnit()->mWaypoints.size(); ++theWaypoint)
        fprintf(inFile, "OUT OF SYNCH DUMP:  Waypoint[%ld]: X:%f, Y:%f, Z:%f\n", theWaypoint,
            (double)this->GetComplexUnit()->mWaypoints[theWaypoint].mLocation.GetX(),
            (double)this->GetComplexUnit()->mWaypoints[theWaypoint].mLocation.GetY(),
            (double)this->GetComplexUnit()->mWaypoints[theWaypoint].mLocation.GetZ());
    fprintf(inFile, "OUT OF SYNCH DUMP:  **************************** Unit Area Effects ********************\n\n");
    if (this->mAffectingAreaEffects.GetSize() != 0) {
        fprintf(inFile, "OUT OF SYNCH DUMP:  **************************** Unit Area Effects Affected By ********************\n");
        for (std::vector<EEAreaEffect*>::iterator theEffect = this->mAffectingAreaEffects.mItems.begin();
             theEffect != this->mAffectingAreaEffects.mItems.end(); ++theEffect)
            (*theEffect)->Dump(inFile);
    }
    if (this->mAreaEffects.GetSize() == 0)
        return;
    fprintf(inFile, "\nOUT OF SYNCH DUMP:  **************************** Unit Area Effects Generated ********************\n");
    for (std::vector<EEAreaEffect*>::iterator theEffect = this->mAreaEffects.mItems.begin();
         theEffect != this->mAreaEffects.mItems.end(); ++theEffect)
        (*theEffect)->Dump(inFile);
}

// FUNCTION: EXE 0x5fa696
// Returns whether another unit is on another continent (space docks and turrets by their planet)
bool EEComplexUnit::IsOnOtherContinentThan(EEComplexUnit* inUnit)
{
    if (this->IsOnOtherContinent(inUnit->GetTileX(), inUnit->GetTileY())) {
        unsigned long theType = inUnit->mUnitClass->GetUnitType();
        if (theType == kUnitTypeSpaceDock || theType == kUnitTypeSpaceTurret || theType == kUnitTypeOrbitalSpaceStation) {
            unsigned short theContinent = inUnit->GetComplexUnit()->mPlanetID;
            if (::gContinentManager.GetContinent(this, kAIPathNonSpace) != theContinent)
                return true;
            return false;
        }
        return true;
    }
    return false;
}

// FUNCTION: EXE 0x5fa6f9
// Returns whether a tile is out of reach: unreachable for air, else on another planet in a space map
bool EEComplexUnit::IsOnOtherContinent(long inTileX, long inTileY)
{
    if (this->GetUnitClass()->mDomains & kMovementAir)
        return !::gContinentManager.CanGetTo(this, inTileX, inTileY);
    return ::gWorld.mMap->mTerrainMesh.GetIsSpaceMap() && !(this->GetUnitClass()->mDomains & kMovementSpace)
           && this->GetUnitClass()->GetUnitType() != kUnitTypeSpaceTurret
           && ::gContinentManager.GetContinent(this, kAIPathNonSpace)
                  != ::gContinentManager.GetContinent(EETileCoordinate(inTileX, inTileY), kAIPathNonSpace);
}

// FUNCTION: EXE 0x5fa785
// Returns whether the unit can get to a target, directly or through connected continents
bool EEComplexUnit::CanReachUnit(EEUnit* inTarget)
{
    bool theResult = gContinentManager.CanGetToUnit(this, inTarget);
    if (theResult)
        return theResult;
    EEAIContinent* theFrom = gContinentManager.GetContinentAt(this);
    EEAIContinent* theTo = gContinentManager.GetContinentAt(inTarget);
    if (theFrom != NULL && theTo != NULL) {
        theResult = gContinentManager.mTileFlags[theFrom->mID * gContinentManager.mFlagsWidth + theTo->mID];
        if (!theResult)
            theResult = gContinentManager.AreConnectedForUnit(inTarget, theFrom, theTo);
    }
    return theResult;
}

// FUNCTION: EXE 0x5fa906
// Makes the unit fanatic for a while: costs a share of its hit points (at least 1 left) and tints it
void EEComplexUnit::GoFanatic()
{
    if (this->IsCloaked())
        return;
    this->mCloaked = gPhysics->mGameTime + gWorldTable.GetLongValue(88);
    long theHitPoints = (1.0f - gWorldTable.GetFloatValue(88)) * this->mHitPoints;
    if (theHitPoints < 1)
        theHitPoints = 1;
    this->SetHitPoints(theHitPoints);
    this->SetIsTinted(true);
}

// FUNCTION: EXE 0x5fa96c
// Returns whether the unit's fanaticism timer is running
bool EEComplexUnit::IsCloaked()
{
    return this->mCloaked > 0;
}

// FUNCTION: EXE 0x5fa979
// Removes the unit's colour tint
void EEComplexUnit::ClearTint()
{
    this->SetIsTinted(false);
}

// 0x963238: the time of the last fanaticism colour update (Fn1FA98C; only this unit) (provisional name)
static unsigned long sU563238;

// FUNCTION: EXE 0x5fa98c
// Pulses a fanatic unit's colour between the fanaticism effect's two colours; ends it when time runs out
// port: theFraction, theRest are doubles: the original keeps them on the x87 stack, unrounded
void EEComplexUnit::Fn1FA98C()
{
    static GEColor sCloakedColor(0.9f, 0.0f, 0.0f);
    static GEColor sBaseColor(0.6f, 0.5f, 0.5f);
    static GEColor sColor(0.5f, 0.5f, 0.5f);
    if (!this->IsCloaked())
        return;
    unsigned long theNow = gPhysics->mGameTime;
    if (theNow > this->mCloaked) {
        this->ClearTint();
        this->mCloaked = 0;
    } else {
        if (theNow != sU563238) {
            EEGraphicEffect* theEffect = EEGraphicEffect::Get(kGraphicEffectFanaticismEffect);
            long thePeriod = theEffect->mIntParam1;
            sCloakedColor.SetRed(theEffect->mParam1);
            sCloakedColor.SetGreen(theEffect->mParam2);
            sCloakedColor.SetBlue(theEffect->mParam3);
            sBaseColor.SetRed(theEffect->mParam4);
            sBaseColor.SetGreen(theEffect->mParam5);
            sBaseColor.SetBlue(theEffect->mParam6);
            // port: in 32 bits: the difference wraps at 2^32 as the original's unsigned long does
            long thePhase = (uint32_t)(this->mCloaked - gPhysics->mGameTime) % (unsigned long)(thePeriod * 2);
            if (thePhase > thePeriod)
                thePhase = thePeriod * 2 - thePhase;
            sU563238 = theNow;
            double theFraction = (float)thePhase / thePeriod;
            double theRest = 1.0f - theFraction;
            sColor.mRed = sBaseColor.mRed * theRest + sCloakedColor.mRed * theFraction;
            sColor.mGreen = sBaseColor.mGreen * theRest + sCloakedColor.mGreen * theFraction;
            sColor.mBlue = sBaseColor.mBlue * theRest + sCloakedColor.mBlue * theFraction;
        }
        this->SetColor(sColor);
    }
}

// FUNCTION: EXE 0x5fab53
// Destroys Fn1FA98C's third static colour at exit (an empty destructor)

// FUNCTION: EXE 0x5fab54
// Destroys Fn1FA98C's second static colour at exit (an empty destructor)

// FUNCTION: EXE 0x5fab55
// Destroys Fn1FA98C's first static colour at exit (an empty destructor)

// FUNCTION: EXE 0x5fac37
// Resets every mobile-unit field to defaults with the given goal queue count, optionally a random heading
void EEComplexUnit::ResetEEComplexUnit(unsigned long inGoalQueueCount, bool inRandomHeading)
{
    this->mBuildQueue.clear();
    this->mCitizenBuildQueue.clear();
    this->mBoundedPathTiles.clear();
    this->mCargo.clear();
    this->mWaypoints.clear();
    this->mGoalQueues.clear();
    EEUnitAreaEffectList& theEffects = this->mAreaEffects;
    theEffects.Clear();
    theEffects.mItems.clear();
    EEUnitAreaEffectList& theOthers = this->mAffectingAreaEffects;
    theOthers.Clear();
    theOthers.mItems.clear();
    this->mUnitVariables.clear();
    this->mUnitVariables.resize(3, 0);
    this->mLastMapPosition = GE3DPoint(0.0f, 0.0f, 0.0f);
    this->mU0DC.SetX(0.0f);
    this->mU0DC.SetY(0.0f);
    this->mCollisionRadius = 0.0f;
    this->mInitialContactHeading = kNoHeading;
    this->mBehavior = this->GetUnitClass() != NULL ? this->GetUnitClass()->mBehavior : EEUnitBehavior::Get(5);
    this->mLauncherClass = NULL;
    this->mOwner = NULL;
    this->mActiveGroup = NULL;
    this->mPreviousPart = NULL;
    this->mNextPart = NULL;
    this->mHomeBase = NULL;
    this->mContainer = NULL;
    this->mVelocity = 0.0f;
    this->mF21C = 0.0f;
    this->mOpacity = 0.0f;
    this->mIsCollidable = 1;
    if (inRandomHeading)
        this->mF220 = gPhysics->mRandom.Generate() * 6.2831855f;
    else
        this->mF220 = 6.2831855f;
    this->mNextTriggerTime = (unsigned long)-1;
    this->mSound = NULL;
    this->mExitingUnitID = -1;
    this->mLastHitPoints = 0;
    this->mWeaponTagPoint = 0;
    this->mFlightTime = 0;
    this->mWaterState = 0;
    this->mReloadTimer = this->GetUnitClass() != NULL && this->mPlayer != NULL ? this->GetStats()->mReloadTime : 0;
    this->mPowerRegenTimer = this->GetUnitClass() != NULL && this->mPlayer != NULL ? this->GetStats()->mPowerRegeneration : 0;
    this->mPower = 0;
    this->mProductionTime = 0;
    this->mAnimationTime = 0;
    this->mTargetSearchTimer = 0;
    this->mRegenerationTimer = 0;
    this->mHealSearchTimer = 0.0f;
    this->mWorkTimer = 0;
    this->mAmmunition = 0;
    this->mCanBeHidden = false;
    this->mNextFrame = 0;
    this->mCollisionState = 0;
    this->mCollisionTile.mX = -10000;
    this->mCollisionTile.mY = -10000;
    this->mCollisionResolutionCount = 0.0f;
    this->mF24C = 0.0f;
    this->mSight = 0.0f;
    this->mIsDisabled = false;
    this->mIsCommandable = true;
    this->mIsAnimationPaused = false;
    this->mHasArrived = false;
    this->mIsPathDone = true;
    this->mIsClearanceGranted = false;
    this->mIsBuilt = true;
    this->mAnimation = 7;
    this->mHeight = 0.0f;
    this->mIsDetachedFromAI = false;
    this->mIsCitizen = false;
    this->mIsTinted = false;
    this->mIsLocked = false;
    this->mIsPacked = false;
    this->mIsSpecialAttack = false;
    this->mIsFoundation = false;
    this->mProjectileStart.SetX(0.0f);
    this->mProjectileStart.SetY(0.0f);
    this->mProjectileStart.SetZ(0.0f);
    this->mActiveGoal = NULL;
    this->mGoalState = NULL;
    this->mPushImmuneUntil = 0;
    this->mIsCloakable = this->GetUnitClass() != NULL && this->GetUnitClass()->mIsCloakable;
    this->mNumPathRequests = 0;
    this->mU0DC.SetX(-10000.0f);
    this->mCargoRoom = 0;
    this->mU0DC.SetY(-10000.0f);
    this->mConversionEffect.mValue = -1;
    this->mHealEffect.mValue = -1;
    this->mBlockingUnit = NULL;
    this->mGateDirection = 0;
    this->mFormationSlot = 1;
    this->mIsFiringHigh = false;
    if (this->GetUnitClass() != NULL)
        this->mGarrisonCount = this->GetUnitClass()->mInitialGarrisonCount;
    else
        this->mGarrisonCount = 0;
    this->mGarrisonPopulation = 0;
    this->mIsCloaked = false;
    this->mIsDeletable = true;
    if (this->GetUnitClass() != NULL)
        this->mIsPaidFor = !this->GetUnitClass()->IsLandBuilding();
    else
        this->mIsPaidFor = false;
    this->mCurrentResearch = kTechNone;
    this->mCurrentPhysicsAction = 6;
    this->mCurrentPhysicsOrder = 5;
    this->mFacing = 0;
    this->mCrewHitPoints = 0;
    this->mRottingAwayTime = 0;
    this->mTrailEffectTimer = 0;
    this->mWakeTimer = 0;
    this->mTimesUpdated = 0;
    this->mPatrolGroup = NULL;
    this->mTurretAngles = NULL;
    this->mNumOrbitals = 0;
    this->mOrbitals = NULL;
    this->mNumWheels = 0;
    this->mWheels = NULL;
    this->mGatheredResource = NULL;
    this->mLastResource = NULL;
    this->mConversionStartTime = 0;
    this->mCloaked = 0;
    this->mNumAreaEffects = 0;
    this->mU2FC = 0;
    this->mCommand = NULL;
    this->mLastAttacker = NULL;
    this->mLaunchYaw = 0.0f;
    this->mAnimationFraction = 0.0f;
    this->mOpenFraction = 0.0f;
    this->mNumTurretAngles = 0;
    this->mExperience = 0;
    this->mFormationRank = 0;
    this->mPositiveMorale = 0;
    this->mNegativeMorale = 0;
    this->mPhysicalModel.SetModel(NULL);
    this->mPhysicalModel.SetScale(1.0f);
    this->mPhysicalModel.SetLocation(GETransformation());
    this->mPhysicalModel.SetFrame(0);
    this->mAngularVelocity.SetPitch(0.0f);
    this->mAngularVelocity.SetYaw(0.0f);
    this->mAngularVelocity.SetRoll(0.0f);
    this->mOrientation = this->mAngularVelocity;
    this->mPushVelocityX = 0.0f;
    this->mPushVelocityY = 0.0f;
    this->mColor.SetBlue(1.0f);
    this->mColor.SetGreen(1.0f);
    this->mColor.SetRed(1.0f);
    this->mAIState = 300000;
    this->mL334 = 0;
    this->mL338 = 0;
    this->mNumBuilders = 0;
    this->mMine = NULL;
    this->mGoalQueues.resize(inGoalQueueCount, EEUnitVectorItem(this));
    this->ReleaseHeldUnits();
    this->mB34F = false;
    this->mIsRegrowing = false;
    this->mCalamityFlags = 0;
    this->mHerd = NULL;
    this->mHolder = NULL;
    this->mGrowth = 1.0f;
    this->mGrazeTime = 0;
    this->mFireEffect.mValue = 0;
    this->mNumAttackers = 0;
    this->mGrowTime = 0;
    this->mCamouflageTimer = 0;
    this->mU32C = 0;
    this->mPlanetID = 0;
    this->mRoll = 0.0f;
}

// FUNCTION: EXE 0x5fb383
// Kills or removes the unit: records death statistics and insurance, releases cargo, garrison, holder, goals
// and effects, then kills its later parts and spawns its death and remains units
void EEComplexUnit::Kill(bool inKilled, bool inKeepResearch, bool inOther)
{
    std::vector<EETileCoordinate> theTiles;
    bool theSuppress = inKeepResearch || inOther;
    if (this->mHitPoints == 0)
        return;
    this->mPlayer->UnitTaken(this, theSuppress);
    if (inKilled && !gWorldClearing) {
        EEUnitSet* theSet = gUnitSetManager.GetSet(0x92);
        if (theSet != NULL && theSet->Contains(this->GetUnitClass()->GetUnitType())) {
            for (unsigned long i = 0; (unsigned short)i < ::gWorld.mNumPlayers; i++) {
                EEPlayer* thePlayer = ::gWorld.mPlayers[(unsigned short)i];
                if (thePlayer != NULL && thePlayer->mEnemies[this->mPlayer->mPlayerID] == 1)
                    thePlayer->UpdateFreeUnitPower();
            }
            ESDebugOut("EEComplexUnit::Kill - Increment dead citizen count - type - %ld\n", this->GetUnitClass()->GetUnitType());
        }
    }
    if (this->GetUnitClass()->mIsInactive)
        ::gWorld.ActivateUnit(this);
    bool theRefund = true;
    if (this->mPreviousPart == NULL && !UShutdownInProgress()) {
        long theState = gPhysics->GetUnitSwapKind(this);
        bool theSpecial = theState == 5 || theState == 6 || theState == 7 || theState == 8;
        if (theState != 1) {
            if (inKilled || theSpecial) {
                if (this->GetUnitClass()->GetUnitType() != kUnitTypePathPoint && !theSpecial) {
                    long theCategory = this->GetUnitClass()->mCategory;
                    long theSeries = theCategory == kUnitCategoryBuilding || theCategory == kUnitCategoryBuilding19 || theCategory == kUnitCategoryGate ||
                        theCategory == kUnitCategoryMiningBuilding || theCategory == kUnitCategoryFortress ? 1 : 4;
                    this->mPlayer->mSavedGroups.Reset(theSeries, 1);
                }
                long theSeries = EEAddDeadUnitStatistic(this);
                if (theSeries != 0)
                    this->mPlayer->mSavedGroups.Lower(theSeries, 1);
            } else
                theRefund = false;
        }
    }
    if (theRefund && inKilled && !theSuppress && gCivPowersManager.HasPower(this->GetPlayer(), kCivPowerInsurance)) {
        EECivPower thePower;
        if (gCivPowersManager.GetPower(kCivPowerInsurance, thePower) &&
            gUnitSetManager.Contains(this->GetUnitClass()->GetUnitType(), thePower.mUnitSet) &&
            (this->GetUnitClass()->GetUnitType() != kUnitTypeFarm || this->mIsBuilt))
            this->PayInsurance(thePower.mAmount);
    }
    if (this->mLastAttacker != NULL)
        this->mLastAttacker->Dereference();
    this->mLastAttacker = NULL;
    if (this->mOwner != NULL)
        this->mOwner->Dereference();
    this->mOwner = NULL;
    this->UpdateJITManufacturing();
    this->ClearContacts();
    this->KillCargo();
    this->ClearGarrison();
    if (this->mHolder != NULL) {
        this->mHolder->ReleaseHeld(this);
        if (this->mHolder != NULL)
            this->mHolder->Dereference();
        this->mHolder = NULL;
    } else
        this->ReleaseHeldUnits();
    gPathManager.CancelPaths(this, true);
    this->DropPath();
    if (this->GetUnitClass()->mAirTrafficType != 0) {
        if (this->GetUnitClass()->IsAirBase())
            this->mPlayer->mAirTraffic[this->GetUnitClass()->mAirTrafficType - 1]->RemoveAirport(this);
        else
            this->mPlayer->mAirTraffic[this->GetUnitClass()->mAirTrafficType - 1]->RemoveCargoWeight(this);
    }
    this->ClearCollisionState();
    this->StartAction(inKilled ? 6000 : 6003);
    this->GetUnitClass()->ActionChanged(this);
    if (this->mNextPart != NULL)
        this->mNextPart->Kill(inKilled, false, false);
    if (!theSuppress) {
        if (this->GetUnitClass()->mDeathSpawnClass != NULL && !gWorldClearing && !gFreeCamera)
            this->GetUnitClass()->CreateDeathUnit(this);
        if (this->GetUnitClass()->mRemainsClass != NULL && !this->GetUnitClass()->mIsProjectile && !gWorldClearing && !gFreeCamera)
            this->GetUnitClass()->CreateRemainsUnit(this);
    }
    if (this->mContainer != NULL)
        this->mContainer->ReleaseCargo(this);
    this->SetGatheredResource(NULL);
    this->SetBlockingUnit(NULL);
    this->SetLastResource(NULL);
    if (!inKeepResearch)
        this->CancelQueuedProduction();
    for (unsigned long i = 0; i < this->mGoalQueues.size(); i++)
        this->ClearGoalQueue(i);
    this->mAffectingAreaEffects.KeepStrongest();
    this->mAffectingAreaEffects.Clear();
    this->mAffectingAreaEffects.mItems.clear();
    this->mAreaEffects.Clear();
    this->mAreaEffects.mItems.clear();
    this->ReleaseConversionEffect();
    this->ReleaseHealEffect();
    this->ClearTint();
    this->ReleaseFireEffect();
    this->mGoalState = NULL;
    this->mActiveGoal = NULL;
    EEUnit::Kill(inKilled, inKeepResearch, inOther);
}

// FUNCTION: EXE 0x5fbfdd
// Moves the unit away after a calamity: a computer player's prophet steps away from the cast, other AI units go idle,
// a human's unit walks to a random point ahead (unless inArg is set)
void EEComplexUnit::FleeAfterCalamity(long inArg)
{
    if (this->mPlayer->mComputerPlayer != NULL) {
        EECPAttackSubGroup* theGroup = this->mPlayer->mComputerPlayer->mCombatManager->mAttackCommander->FindHolder(this);
        if (theGroup != NULL) {
            EECPASGUProphet* theProphet = dynamic_cast<EECPASGUProphet*>(theGroup->FindUnit(this));
            if (theProphet != NULL) {
                theProphet->MoveAwayFromCast();
                return;
            }
        }
        this->StartAction(kActionIdle);
    } else {
        if ((unsigned char)inArg != 0)
            return;
        GE2DPoint thePoint(0.0f, 0.0f);
        if (!EEGetRandomPointAhead(this, &thePoint))
            return;
        this->SetGoal(new EEUGLocation(thePoint, true, true, false, 0.0f, false, false), 0, 0);
        this->StartAction(kActionPrepareToMove);
    }
    this->GetUnitClass()->ActionChanged(this);
}

// FUNCTION: EXE 0x5fca21
// Queues a goal on squadron queues 1..3 (1..4 with the paratroopers power), as the goal or clones of it
void EEComplexUnit::QueueSquadronGoals(EEUnitGoal* inGoal, bool inCloneGoal)
{
    long theLast = ::gCivPowersManager.HasPower(this->GetPlayer(), kCivPowerParatroopers) ? 4 : 3;
    for (long i = 1; i <= theLast; i++) {
        EEUnitGoal* theGoal;
        if (!inCloneGoal && (unsigned long)i <= 1)
            theGoal = inGoal;
        else
            theGoal = inGoal->Clone();
        if (this->GetQueuedGoal(i) != NULL)
            this->QueueGoal(theGoal, i);
        else
            this->SetGoal(theGoal, 0, i);
    }
}

// FUNCTION: EXE 0x5fcf16
// Unloads a cargo unit at the location (aircraft at cruise altitude) and sets it idle; returns it if something else
// still references it, else NULL
EEComplexUnit* EEComplexUnit::UnloadCargoAt(unsigned long inIndex, const GETransformation& inLocation)
{
    EEComplexUnit* theCargo = this->GetCargo(inIndex);
    if (theCargo->mHitPoints > 0) {
        this->GetUnitClass()->CargoUnloaded(this, theCargo);
        theCargo->SetTransformation(inLocation, true);
        if (theCargo->mUnitClass->mDomains & kMovementAir) {
            theCargo->mPlanetID = EEGetLandContinentOf(theCargo);
            if (!this->GetUnitClass()->IsAirBase()) {
                GETransformation theLocation(inLocation);
                theLocation.SetZ(theLocation.GetZ() + theCargo->mUnitClass->GetCruiseAltitude());
                theCargo->SetTransformation(theLocation, true);
            }
        }
        if (theCargo->mPreviousPart == NULL) {
            if (theCargo->GetTileX() != -10000)
                ::gWorld.ActivateUnit(theCargo);
            else
                ::gWorld.DeactivateUnit(theCargo);
        }
    }
    long theCategory = theCargo->mUnitClass->mCategory;
    if (!theCargo->mPlayer->IsHuman() && (theCategory == kUnitCategoryLandCitizen || theCategory == kUnitCategoryNavalCitizen)) {
        if (theCargo->mContainer != NULL)
            theCargo->mContainer->Dereference();
        theCargo->mContainer = NULL;
    }
    if (theCargo->mHitPoints > 0 && (theCargo->mPlayer->IsHuman()
        || (!(theCargo->mUnitClass->mDomains & kMovementAir) && theCargo->mUnitClass->GetUnitType() != kUnitTypeSp15SpaceFighter))) {
        theCargo->StartAction(kActionIdle);
        theCargo->mUnitClass->ActionChanged(theCargo);
    }
    theCategory = theCargo->mUnitClass->mCategory;
    if (theCargo->mPlayer->IsHuman() || (theCategory != kUnitCategoryLandCitizen && theCategory != kUnitCategoryNavalCitizen)) {
        if (theCargo->mContainer != NULL)
            theCargo->mContainer->Dereference();
        theCargo->mContainer = NULL;
    }
    this->mCargo.erase(this->mCargo.begin() + inIndex);
    this->mCargoRoom += theCargo->mUnitClass->mWeight;
    unsigned long theReferences = theCargo->mReferenceCount;
    if (this->mPlayer == ::gWorld.GetCurrentPlayer() && this->mPlayer->mActiveGroup->Contains(this))
        gUserInterface->PostMessage424Once();
    theCargo->Dereference();
    return theReferences > 1 ? theCargo : 0;
}

// FUNCTION: EXE 0x5fdaf3
// Takes the unit and its parts off the map (deselected, moved to -10000, deactivated) and sets it idle
void EEComplexUnit::TakeOffMap()
{
    this->GetPosition(this->mLastMapPosition);
    this->DropPath();
    this->ClearCollisionState();
    for (EEComplexUnit* theUnit = this; theUnit != NULL; theUnit = theUnit->mNextPart) {
        this->mPlayer->DeselectUnit(theUnit);
        for (unsigned long i = 1; i < ::gWorld.mNumPlayers; i++) {
            EEPlayer* thePlayer = ::gWorld.mPlayers[i];
            if (thePlayer->mViewedUnit == theUnit)
                thePlayer->UpdateSelection(NULL, true);
            if (thePlayer->mSelectedViewedUnit == theUnit)
                thePlayer->SetSelectedViewedUnit(NULL);
        }
        theUnit->GetPosition(theUnit->mLastMapPosition);
        GE3DPoint theAway(-10000.0f, -10000.0f, theUnit->mPhysicalModel.GetLocation().GetZ());
        theUnit->SetLocation(theAway, true);
        ::gWorld.DeactivateUnit(theUnit);
    }
    if (this->mGoalState != NULL
        && (this->mGoalState->mKind != kGoalCastCalamity || dynamic_cast<EEUGCastCalamity*>(this->GetGoal())->mCalamityType != 0x77c)) {
        this->StartAction(kActionIdle);
        this->GetUnitClass()->ActionChanged(this);
    }
    this->SetVelocity(0.0f);
    this->ReleaseConversionEffect();
    this->ReleaseHealEffect();
    this->ClearTint();
    this->ReleaseFireEffect();
}

// FUNCTION: EXE 0x5fdc58
// Starts the next build-queue entry the built building can produce (a citizen may come out female), dropping and
// refunding unavailable entries; the last one dropped when the queue empties is not refunded
void EEComplexUnit::StartProduction()
{
    float theTimeScale = 1.0f;
    do {
        EEPlayer* thePlayer = this->GetPlayer();
        if (this->mIsBuilt != true)
            return;
        long theTechnology = this->mBuildQueue.front().mTechnology;
        unsigned long theFlags = this->mBuildQueue.front().mFlag;
        EETechTreeNode* theNode = this->GetPlayer()->GetTechTree()->Get(theTechnology);
        if (theNode->GetIsAvailable() == true) {
            bool theAllowed = thePlayer->CanProduce(theTechnology, this->GetUnitClass()->GetUnitType(), 1, false, 2, NULL);
            if (!theAllowed)
                return;
            if (theNode->mData->mMakesUnit) {
                long theType = theNode->mData->mUnitClass;
                EEUnitClass* theClass = gUnitClassTable[theType];
                theTimeScale = this->GetPlayer()->GetUpgrade(theType)->mBuildTimeScale;
                if (theClass->IsAircraft()) {
                    EEAirTrafficControl* theTraffic = this->GetPlayer()->mAirTraffic[theClass->mAirTrafficType - 1];
                    theAllowed = theClass->mWeight <= theTraffic->mMaxCargo - theTraffic->mUsedCargo;
                }
            }
            if (!theAllowed)
                return;
            if (theNode->mData->mMakesUnit == true && gUnitClassTable[theNode->mData->mUnitClass]->mUnitType == kUnitTypeCitizen
                && gPhysics->mRandom.Generate() >= 0.5f) {
                // gUnitClassTable[kUnitTypeFemaleCitizen] is a slot of the class-pointer table, not a separate global
                EEUnitClass* theOther = gUnitClassTable[kUnitTypeFemaleCitizen];
                if (theOther != NULL && this->GetPlayer()->GetTechTree()->Get(theOther->GetTechnology()) != NULL
                    && this->GetPlayer()->GetTechTree()->Get(theOther->GetTechnology())->GetIsAvailable())
                    theTechnology = theOther->GetTechnology();
            }
            this->PlayEffect(theTechnology);
            if (!this->GetPlayer()->mInstantBuild) {
                if (!(theFlags & 1) || !theNode->mData->mMakesUnit)
                    this->mProductionTime = UMFloatToLong((float)theNode->GetBuildTime() * theTimeScale);
                else
                    this->mProductionTime = 2;
            } else
                this->mProductionTime = 1;
            if (theNode->mData->mUnitClass <= 0)
                gUserInterface->UpdateJITManufacturing();
            this->mBuildQueue.erase(this->mBuildQueue.begin());
            return;
        }
        while (!theNode->GetIsAvailable()) {
            this->mBuildQueue.erase(this->mBuildQueue.begin());
            if (this->mBuildQueue.empty())
                break;
            if (theNode->mData->mUnitClass <= 0)
                gUserInterface->UpdateJITManufacturing();
            this->GetPlayer()->RefundTechnology(theNode, this->GetUnitClass()->GetUnitType(), 1.0f);
            theNode = this->GetPlayer()->GetTechTree()->Get(this->mBuildQueue.front().mTechnology);
        }
        if (this->mBuildQueue.empty())
            return;
    } while (true);
}

// FUNCTION: EXE 0x5fdf06
// Returns true if the class uses air traffic control and is not a building
bool EEUnitClass::IsAircraft()
{
    return this->mAirTrafficType != 0 && !this->IsLandBuilding() && this->mCategory != kUnitCategoryNavalBuilding && this->mCategory != kUnitCategorySpaceBuilding;
}

// FUNCTION: EXE 0x5fdfa5
// Switches the unit to an action and updates its camouflage; a dying unit refuses any non-dying action
void EEComplexUnit::StartAction(long inAction)
{
    if (this->mCommand != NULL && !this->GetUnitClass()->IsLandBuilding()) {
        unsigned long theAction = this->GetCommandType();
        if (theAction >= kActionDying && theAction <= kActionKill &&
            ((unsigned long)inAction < kActionDying || (unsigned long)inAction > kActionKill)) {
            return;
        }
    }
    this->UpdateCamouflage(inAction);
    this->mCommand = this->GetUnitClass()->FindAction(inAction);
}

// FUNCTION: EXE 0x5fe42b
// Replaces the goals on squadron queues 1..3 (1..4 with the paratroopers power) with the goal or clones of it
void EEComplexUnit::SetSquadronGoals(EEUnitGoal* inGoal, bool inCloneGoal)
{
    long theLast = ::gCivPowersManager.HasPower(this->GetPlayer(), kCivPowerParatroopers) ? 4 : 3;
    for (long i = 1; i <= theLast; i++) {
        this->ClearGoals(i);
        this->ClearGoalQueue(i);
        if (!inCloneGoal && (unsigned long)i <= 1)
            this->SetGoal(inGoal, 0, i);
        else
            this->SetGoal(inGoal->Clone(), 0, i);
    }
}

// FUNCTION: EXE 0x5fe536
// Disables or re-enables the unit for a reason, updating its airport and the time-warp tint
void EEComplexUnit::SetDisabled(bool inAway, long inReason)
{
    if (this->mIsDisabled == inAway)
        return;
    long theAirport = this->GetUnitClass()->mAirTrafficType;
    this->mIsDisabled = inAway;
    this->mDisabledReason = inReason;
    if (theAirport != 0 && this->GetUnitClass()->IsAirBase()) {
        if (this->mIsDisabled)
            this->mPlayer->mAirTraffic[theAirport - 1]->RemoveAirport(this);
        else
            this->mPlayer->mAirTraffic[theAirport - 1]->AddAirport(this);
    }
    if (inAway) {
        if (inReason == 0x1a || inReason == 0x1c) {
            this->SetIsTinted(true);
            this->SetColor(kTimeWarpColor);
        }
    } else if (!this->IsCloaked())
        this->SetIsTinted(false);
}

// FUNCTION: EXE 0x5fe611
// Moves the unit to the tile under a point, refreshing its contacts, flight height and swim animation
void EEComplexUnit::MoveToLocation(float inX, float inY, bool inUpdateTiles)
{
    RTSTile* theOldTile = this->mTile;
    long theX = UMFloor(inX);
    long theY = UMFloor(inY);
    bool theMoved = this->mIsCollidable != 0 && (theX != this->GetTileX() || theY != this->GetTileY());
    this->MoveTo(theX, theY, inUpdateTiles);
    if (theMoved) {
        this->ClearContacts();
        this->FindContacts();
    }
    if (theOldTile != this->mTile && this->mWaypoints.size() != 0 && ((this->GetUnitClass()->mDomains & kMovementAir) || this->GetUnitClass()->GetUnitType() == kUnitTypeSp15SpaceFighter)) {
        GE3DPoint theLocation(0.0f, 0.0f, 0.0f);
        this->GetNextWaypointPoint(theLocation);
        this->SetHeight(this->GetUnitClass()->GetHeightAt(this, theLocation));
    }
    if (!this->HasSwimAnimation())
        return;
    if (!this->IsSwimming() && this->mAnimation == 2)
        this->SetAnimation(0xd, -1, 0);
    else if (this->IsSwimming() && this->mAnimation == 0xd)
        this->SetAnimation(2, -1, 0);
}

// FUNCTION: EXE 0x5fe73b
// Moves the unit and its model to an x/y point
void EEComplexUnit::SetLocationXY(float inX, float inY, bool inUpdateTiles)
{
    this->MoveToLocation(inX, inY, inUpdateTiles);
    this->mPhysicalModel.SetLocationXY(inX, inY);
}

// FUNCTION: EXE 0x5fe76e
// Moves the unit and its model to a 3D point
void EEComplexUnit::SetLocation(const GE3DPoint& inLocation, bool inUpdateTiles)
{
    this->MoveToLocation(inLocation.GetX(), inLocation.GetY(), inUpdateTiles);
    this->mPhysicalModel.SetLocationXYZ(inLocation);
}

// FUNCTION: EXE 0x5fe7a8
// Moves the unit and sets its model's transformation
void EEComplexUnit::SetTransformation(const GETransformation& inTransformation, bool inUpdateTiles)
{
    this->MoveToLocation(inTransformation.GetX(), inTransformation.GetY(), inUpdateTiles);
    this->mPhysicalModel.SetLocation(inTransformation);
}

// FUNCTION: EXE 0x5fea22
// Sets the reload timer to a reload time scaled by a random factor from world table entry 87
void EEComplexUnit::StartReloadTimer(long inReloadTime)
{
    static bool sInitialized;
    static float sMinimum;
    static float sMaximum;
    if (!sInitialized) {
        sMinimum = gWorldTable.GetFloatValue(87);
        sMaximum = gWorldTable.GetFloatValue2(87);
        sInitialized = true;
    }
    this->SetReloadTimer(UMFloatToLong(gPhysics->GetRandom(sMinimum, sMaximum) * inReloadTime));
}

// FUNCTION: EXE 0x5ff18a
// Returns true if the unit can attack a tile from where it stands (melee: adjacent; ballistic: a clear arc;
// else in range and on the same continent)
// port: theRange, theDistance are doubles: the original keeps them on the x87 stack, unrounded
bool EEComplexUnit::CanReachTile(long inX, long inY)
{
    float theArgument;
    EEUnit* theArgument2;
    long theArgument3;
    long theArgument4;
    GE3DPoint theUnused(0.0f, 0.0f, 0.0f);
    GE3DPoint thePosition(0.0f, 0.0f, 0.0f);
    if (this->GetUnitClass()->mIsMelee)
        return this->IsNextToTile(inX, inY);
    EEUnitClass* theClass = this->GetUnitClass()->mProjectileClass;
    if (theClass != NULL && (theClass->mCategory == kUnitCategoryProjectile || theClass->mCategory == kUnitCategoryBomb)) {
        GE3DPoint theDestination((float)inX, (float)inY, ::gWorld.mMap->GetTile(inX, inY)->mHeight);
        if (this->IsOnOtherContinent(inX, inY))
            return false;
        EEApproachAttachPoint(this, theUnused);
        this->GetPosition(thePosition);
        if (!EEGetBallisticPitch(this, this->GetStats(), &thePosition, &theDestination, &theArgument))
            return false;
        if (this->GetStats()->mCanFireOverWalls)
            return true;
        return !EEIsLineBlocked(this->GetTileX(), this->GetTileY(), inX, inY, &theArgument2, &theArgument3, &theArgument4);
    }
    double theRange = this->GetStats()->mRange;
    double theDistance = this->DistanceSquaredToTileXY(inX, inY);
    if (theDistance > theRange * theRange)
        return false;
    return !this->IsOnOtherContinent(inX, inY);
}

// FUNCTION: EXE 0x5ff2e8
// Evaluates the unit's current action and switches to the next one (dropping finished goals); an idle unit stops
// evaluating 350 ticks after it went idle until its trigger time is reset
void EEComplexUnit::AIStep()
{
    unsigned long theAction;
    EEUnitAction* theCommand;
    if (this->mIsCitizen && this->mGoalState != NULL && this->mGoalState->mKind == kGoalGather && !this->mGoalState->IsActive(&theAction)) {
        this->StartAction(theAction);
        this->GetUnitClass()->ActionChanged(this);
        return;
    }
    if (this->mCommand == NULL)
        return;
    if (this->mCommand->mType == kActionIdle && this->mNextTriggerTime < gPhysics->mGameTime)
        return;
    long theResult = this->mCommand->Evaluate(this, theCommand);
    if (theResult != 0) {
        if (theResult == 2) {
            this->DropFinishedGoals(false);
            if (this->mGoalState != NULL) {
                theCommand = NULL;
                theResult = this->mCommand->Evaluate(this, theCommand);
            } else {
                this->StartAction(kActionIdle);
                this->GetUnitClass()->ActionChanged(this);
                theResult = 0;
            }
        }
        if (theResult == 1) {
            this->UpdateCamouflage(theCommand->mType);
            this->mCommand = theCommand;
            this->GetUnitClass()->ActionChanged(this);
        }
    }
    if ((this->mCommand ? this->mCommand->mType : 0) == kActionIdle)
        this->mNextTriggerTime = gPhysics->mGameTime + 350;
}

// FUNCTION: EXE 0x5ff6b4
// Updates the camouflage power's timers when the unit changes action (idling starts it); without vital buildings
// the unit loses its cloak
void EEComplexUnit::UpdateCamouflage(long inAction)
{
    if (gCivPowersManager.HasPower(this->GetPlayer(), kCivPowerCamouflage) &&
        gUnitSetManager.GetSet(gCivPowersManager.GetPowerRecord(kCivPowerCamouflage)->mUnitSet) != NULL &&
        gUnitSetManager.GetSet(gCivPowersManager.GetPowerRecord(kCivPowerCamouflage)->mUnitSet)->Contains(this->GetUnitClass()->GetUnitType())) {
        if (this->mPlayer->mNumVitalBuildings < 1) {
            bool theCloaked = this->mIsCloakable ? this->mIsCloaked : false;
            if (theCloaked && EEIsCloakedEnemyOf(this, ::gWorld.GetCurrentPlayer()))
                gMiniMap->MoveUnit(this, -10000, -10000, this->GetTileX(), this->GetTileY());
            this->mIsCloakable = false;
            this->mIsCloaked = false;
            this->mCamouflageTimer = 0;
            this->mU32C = 0;
        } else if (this->GetCommandType() == kActionIdle && inAction != 5000) {
            this->mCamouflageTimer = 0;
            this->mU32C = gWorldTable.GetLongValue2(85);
        } else if (this->GetCommandType() != kActionIdle && inAction == 5000) {
            this->mCamouflageTimer = gWorldTable.GetLongValue(85);
            this->mU32C = 0;
        }
    } else {
        this->mCamouflageTimer = 0;
        this->mU32C = 0;
    }
}

// FUNCTION: EXE 0x5ffbc2
// Replaces a technology in the current research and the build queue with another (100000 removes it)
void EEComplexUnit::ReplaceResearch(long inTechnology, long inNewTechnology)
{
    if (this->mCurrentResearch == inTechnology) {
        this->PlayEffect(inNewTechnology);
        if (inNewTechnology == 100000)
            this->SetProductionTime(0);
        else {
            EETechTreeNode* theNode = this->mPlayer->GetTechTree()->Get(inNewTechnology);
            if (theNode != NULL && theNode->mData->mUnitClass > 0 &&
                gUnitClassTable[theNode->mData->mUnitClass] != NULL &&
                gUnitClassTable[theNode->mData->mUnitClass]->mAIKind == kAIKindHero)
                this->mPlayer->mNumHeroesInProduction++;
        }
    }
    if (this->mBuildQueue.size() <= 0)
        return;
    for (long i = this->mBuildQueue.size() - 1; i >= 0; i--) {
        if (this->mBuildQueue[i].mTechnology != inTechnology)
            continue;
        if (inNewTechnology != 100000)
            this->mBuildQueue[i].mTechnology = inNewTechnology;
        else
            this->mBuildQueue.erase(this->mBuildQueue.begin() + i);
    }
}
