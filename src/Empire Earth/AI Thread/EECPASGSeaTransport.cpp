// C:\EEX\Empire Earth\AI Thread\EECPASGSeaTransport.cpp (file name inferred: no __FILE__). 0x4e6e7..0x4fd61 (unit map
// edges, not verified yet).
#include <windows.h>
#include <vector>
#include <set>
#include <algorithm>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEViewport.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GETerrainMesh.h"
#include "lle/FSRestorable.h"
#include "lle/USingleton.h"

#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EECalamity.h"
#include "ee/EECalamityClass.h"
#include "ee/EECalamityManager.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EECPILocation.h"
#include "ee/EECPASTargetUnit.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EECPAttackGroup.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPASGSea.h"
#include "ee/EECPASGLand.h"
#include "ee/EECPASGTransport.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIContinent.h"
#include "ee/EECPASGSeaTransport.h"
#include "ee/EECPAttackFormation.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUGLocation.h"

#include "ee/EECPAAirTargetFilters.h"
#include "ee/EECPAreaTargetCollector.h"

#include "ee/EEPathManager.h"
#include "ee/EEAIPathGoalModifierBase.h"
#include "ee/EEAIBoundedPathGoalModifierBase.h"
#include "ee/EEAIPathGoalModifiers.h"
#include "ee/EECPCombatManager.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEMathInline.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEAIPathSubSector.h"
#include "ee/EECPASGAir.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPPersonnel.h"
#include "ee/EETown.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEModOverride.h"   // DEVIATION (Age of AI, 2026-12-05): the mark EE_OVERRIDABLE

// FUNCTION: EXE 0x44e6e7
// Creates a naval transport sub-group for the attack group, with no land group to carry yet
EECPASGSeaTransport::EECPASGSeaTransport(EECPAttackGroup* inGroup, long inKind)
    : EECPASGSea(inGroup, inKind), EECPASGTransport()
{
    this->mLand = NULL;
    this->mOwner = this;
}

// SYNTHETIC: EXE 0x44e725
// (the scalar deleting destructor)

// FUNCTION: EXE 0x44e741
// Destroys the naval transport sub-group (base members only)
EECPASGSeaTransport::~EECPASGSeaTransport()
{
}

// FUNCTION: EXE 0x44e76a
// Lets go of the land group it carries, then shuts the sub-group down
void EECPASGSeaTransport::Shutdown()
{
    EECPASGTransport::ReleaseLand();
    EECPAttackSubGroup::Shutdown();
}

// FUNCTION: EXE 0x44e781
// Rebuilds the formation with 2-tile spacing (forced moves allowed) and places it at the location, facing the
// heading from the sub-group's position
void EECPASGSeaTransport::PlaceFormation(const EECPILocation& inLocation)
{
    EETileLocation theTile;
    this->FindPosition(theTile, true, true);
    float theDistance = EEGetSeaHeading(theTile, inLocation.mTile);
    this->mFormation->Build();
    this->mFormation->mNoForcedMove = false;
    for (long i = this->mFormation->GetNumNodes() - 1; i >= 0; i--)
        this->mFormation->mNodes[i]->mSpacing = 2.0f;
    this->mFormation->Place(inLocation, theDistance);
}

// FUNCTION: EXE 0x44e801
// Sends the transports back to the rally point, lets go of any land group, then asks for removal
void EECPASGSeaTransport::RequestRemoval()
{
    this->ReturnToRallyPoint();
    if (this->mLand != NULL) {
        EECPASGTransport::ReleaseLand();
    }
    EECPAttackSubGroup::RequestRemoval();
}

// FUNCTION: EXE 0x44e829
// Switches state: idle gets a task, remove/move/load/scatter run their handlers, carrying puts the land group in
// transit, release drops the land group and makes a return task to a fresh rally point; others go to the sea class
void EECPASGSeaTransport::SetState(long inState, long inTime)
{
    unsigned long theOldState = this->mState;
    this->mState = inState;
    switch (this->mState) {
    case kASGStateIdle:
        if (this->mUnits.size() > 0 && !this->mTask.mIsActive)
            this->mGroup->AssignTask(this);
        break;
    case kASGStateRemove:
        this->RequestRemoval();
        break;
    case kASGStateMove:
        this->mNextWaypoint = this->mTask.mLocation;
        this->MoveToDestination();
        break;
    case kASGStateLoad:
        this->LoadCargo();
        break;
    case kASGStateCarryCargo:
        if (this->mLand != NULL && this->mLand->mState != kASGStateInTransit)
            this->mLand->SetState(kASGStateInTransit, inTime);
        break;
    case kASGStateReleaseCargo:
        if (this->mLand != NULL) {
            if (this->mLand->mTransport == this)
                this->mLand->ReleaseTransport();
            EECPASGTransport::ReleaseLand();
        }
        this->GetRallyPoint(false);
        this->ReturnToRallyPoint();
        this->mTask.mLocation = this->mRallyPoint;
        this->mTask.mType = kAGTaskReturn;
        this->mTask.mIsActive = true;
        break;
    case kASGStateRedirectCargo:
        break;
    case kASGStateScatter:
        this->ScatterDestination();
        break;
    default:
        this->mState = theOldState;
        EECPASGSea::SetState(inState, inTime);
        break;
    }
}

// FUNCTION: EXE 0x44e9bb
// Runs the transport state machine every 2 s (5 s after a scatter): wait, gather, move, load (scatter if
// blocked), carry until unloaded, release, then remove or idle; task-valid is tested twice when moving
// DEVIATION (Age of AI, 2026-12-05): opened for override: a mod's computer player leads a transport sub group
// itself in place of this state machine's step
// (Age of AI: leaves the step out while its landing or its outpost ferry leads the sub group, or always when it runs
// the player's transports)
EE_OVERRIDABLE(ai)
void EECPASGSeaTransport::Update(long inTime)
{
    long theDelay = 2000;
    if (this->mNextScanTime <= inTime && this->mUnits.size() > 0)
        this->ScanTargets(1);
    this->UpdateUnits(inTime);
    bool theFailed = false;
    switch (this->mState) {
    case kASGStateIdle:
        theFailed = !this->TestCondition(kASGConditionHasUnits, inTime);
        if (theFailed)
            this->SetState(kASGStateWaitForUnits, inTime);
        if (!theFailed) {
            if (this->TestCondition(kASGConditionShouldReturn, inTime))
                this->SetState(kASGStateRemove, inTime);
            else if (this->TestCondition(kASGConditionTaskValid, inTime))
                this->SetState(kASGStateMove, inTime);
            else
                this->SetState(kASGStateIdle, inTime);
        }
        break;
    case kASGStateWaitForUnits:
        if (this->TestCondition(kASGConditionRequestEmpty, inTime))
            this->SetState(kASGStateRemove, inTime);
        else if (this->TestCondition(kASGConditionRequestFilled, inTime))
            this->SetState(kASGStateGather, inTime);
        break;
    case kASGStateGather:
        if (!this->TestCondition(kASGConditionHasUnits, inTime))
            this->SetState(kASGStateReturnToRallyPoint, inTime);
        else
            this->SetState(kASGStateIdle, inTime);
        break;
    case kASGStateRemove:
    case kASGStateReturnToRallyPoint:
        break;
    case kASGStateMove:
        theFailed = !this->TestCondition(kASGConditionTaskValid, inTime);
        if (theFailed)
            this->SetState(kASGStateRemove, inTime);
        if (!theFailed && this->TestCondition(kASGConditionTaskValid, inTime))
            this->SetState(kASGStateLoad, inTime);
        break;
    case kASGStateLoad:
        theFailed = !this->TestCondition(kASGConditionHasCargo, inTime);
        if (theFailed)
            this->SetState(kASGStateIdle, inTime);
        if (!theFailed) {
            if (this->TestCondition(kASGConditionAllAboard, inTime))
                this->SetState(kASGStateCarryCargo, inTime);
            else if (this->TestCondition(kASGConditionLoadingBlocked, inTime)) {
                this->SetState(kASGStateScatter, inTime);
                theDelay = 5000;
            }
        }
        break;
    case kASGStateCarryCargo:
    case kASGStateRedirectCargo:
        theFailed = !this->TestCondition(kASGConditionHasCargo, inTime);
        if (theFailed)
            this->SetState(kASGStateIdle, inTime);
        if (!theFailed && this->TestCondition(kASGConditionAllUnloaded, inTime))
            this->SetState(kASGStateReleaseCargo, inTime);
        break;
    case kASGStateReleaseCargo:
        if (this->TestCondition(kASGConditionShouldReturn, inTime))
            this->SetState(kASGStateRemove, inTime);
        else
            this->SetState(kASGStateIdle, inTime);
        break;
    case kASGStateScatter:
        if (!this->TestCondition(kASGConditionHasCargo, inTime))
            this->SetState(kASGStateIdle, inTime);
        else
            this->SetState(kASGStateLoad, inTime);
        break;
    default:
        this->SetState(kASGStateIdle, inTime);
        break;
    }
    this->mNextUpdateTime = inTime + theDelay;
}

// FUNCTION: EXE 0x44ec4b
// Gives one unit a move goal to the location's tile (its area if off the map); inFlag forces it; frees the goal
// if the unit refuses it
void EECPASGSeaTransport::SendUnitTo(EECPAttackSubGroupUnit* inUnit, const EECPILocation& inLocation, bool inFlag)
{
    GE2DPoint thePoint(0.0f, 0.0f);
    EECPILocation theLocation(inLocation);
    if (gWorld.mMap->GetTileAtLocation(theLocation.mTile) == NULL)
        theLocation.ResetToArea();
    if (inUnit == NULL || gWorld.mMap->GetTileAtLocation(theLocation.mTile) == NULL)
        return;
    thePoint.SetX(theLocation.mTile.mX);
    thePoint.SetY(theLocation.mTile.mY);
    EEUnitGoal* theGoal = new EEUGLocation(thePoint, true, inFlag, false, 0.0f, false, false);
    if (!this->GiveGoal(inUnit->GetUnit(), theGoal, inFlag, kActionPrepareToMove) && theGoal != NULL)
        delete theGoal;
}

// FUNCTION: EXE 0x44ed08
// Returns true if a ready ship waiting to load has an adjacent passenger that can stand on neither tile one turn
// left or right of the direction towards it
bool EECPASGSeaTransport::IsLoadingBlocked()
{
    EETileCoordinate theTile;
    theTile.mX = 0;
    theTile.mY = 0;
    bool theResult = false;
    for (long i = this->mUnits.size() - 1; i >= 0 && !theResult; i--) {
        EEComplexUnit* theUnit = this->mUnits[i]->GetUnit();
        if (this->mUnits[i]->IsDone() || theUnit->GetIsDisabled() || theUnit->GetHitPoints() <= 0 || theUnit->mWaypoints.size() != 0)
            continue;
        EEUnitGoal* theGoal = theUnit->GetLoadGoal();
        if (theGoal == NULL || theGoal->mKind != kGoalLoadTransport)
            continue;
        EEUGLoadContainer* theLoad = static_cast<EEUGLoadContainer*>(theGoal);
        for (long j = theLoad->mUnits.mItems.size() - 1; j >= 0 && !theResult; j--) {
            EEComplexUnit* theOther = theLoad->mUnits.mItems[j];
            if (theOther == NULL || theOther->GetTileX() == -10000 || theOther->GetIsDisabled() || theOther->GetHitPoints() <= 0)
                continue;
            if (UMAbs(theUnit->GetTileX() - theOther->GetTileX()) > 1 || UMAbs(theUnit->GetTileY() - theOther->GetTileY()) > 1)
                continue;
            long theDirection = EEGetDirectionTo(theUnit, theOther);
            EEGetNextTile(theUnit->GetTile(), theTile, EETurnDirection(theDirection, 1, true), 1);
            if (EECanStandOn(theTile, theOther))
                continue;
            EEGetNextTile(theUnit->GetTile(), theTile, EETurnDirection(theDirection, 1, false), 1);
            theResult = !EECanStandOn(theTile, theOther);
        }
    }
    return theResult;
}

// TestCondition (ICF-folded into EECPASGSpaceTransport's copy 0x450fd9): request filled; task valid or has cargo
// = the land group has units; all aboard, all unloaded, loading blocked; the rest go to the sea class
bool EECPASGSeaTransport::TestCondition(long inState, long inTime)
{
    bool theResult = false;
    switch (inState) {
    case kASGConditionRequestFilled:
        theResult = this->IsRequestFilled();
        break;
    case kASGConditionTaskValid:
    case kASGConditionHasCargo:
        theResult = this->mLand != NULL && this->mLand->GetNumUnits() > 0;
        break;
    case kASGConditionTaskInvalid:
        theResult = this->mLand == NULL;
        break;
    case kASGConditionShouldReturn:
        theResult = this->mLand == NULL || this->mUnits.size() == 0 || (this->mTask.mIsActive && this->mTask.mType == kAGTaskReturn);
        break;
    case kASGConditionAllAboard:
        theResult = this->mLand != NULL && this->mLand->CountUnitsAboard() == this->mLand->GetNumUnits();
        break;
    case 4001:
    case kASGConditionAnyAboard:
        break;
    case kASGConditionAllUnloaded:
        theResult = this->mLand == NULL || (this->mLand->CountUnitsAboard() == 0 && this->mCargoStage == 2);
        break;
    case kASGConditionLoadingBlocked:
        theResult = this->IsLoadingBlocked();
        break;
    default:
        theResult = EECPASGSea::TestCondition(inState, inTime);
        break;
    }
    return theResult;
}

// GetRallyPoint: moves the rally point to where a ship would dock at one of the player's docks (picked after a
// shuffle); returns it. ICF-folded into EECPASGSpaceTransport's 0x450af9 (the same body; both vtables' +0x88
// slot); this unit's copy of the PermuteValues<vector<EEUnit*> > COMDAT it instantiates is the one kept
EETileLocation EECPASGSeaTransport::GetRallyPoint(bool inIncludeAllies)
{
    std::vector<EEUnit*> theUnits;
    if (this->mUnits.empty())
        return this->mRallyPoint.mTile;
    EEGetPlayerUnitsOfType(kUnitTypeDock, this->mPlayer2->GetPlayerID(), theUnits);
    if (theUnits.size() > 0) {
        GETransformation theTransformation;
        GE3DPoint theLocation(0.0f, 0.0f, 0.0f);
        PermuteValues(theUnits, UMFloatToLong(gPhysics->mRandom.GenerateUnit()));
        if (EEGetDockShipFacing(&theLocation, this->mUnits.front()->GetUnit()->GetUnitClass(),
                      theUnits.front(), false, &theTransformation)) {
            this->mRallyPoint.mTile = EETileLocation(UMFloor(theTransformation.GetX()), UMFloor(theTransformation.GetY()));
        }
    }
    return this->mRallyPoint.mTile;
}

// PermuteValues<vector<EEUnit*> > (ee/EEUnitUtilities.h; ICF-shared by AirTransport's EEPlayer*/EETown* calls 0x4432a/0x44392)
// TEMPLATE: EXE 0x44eef9

// SYNTHETIC: EXE 0x44f0bb
// (the scalar deleting destructor)

// SYNTHETIC: EXE 0x44f0c6
// (the this-adjusting thunk into Load (sub ecx, 0x1e8; jmp), compiler-generated for the EECPASGTransport base)

// FUNCTION: EXE 0x44f114
// Finds the sub-group's position the base way
bool EECPASGSeaTransport::FindPosition(EETileLocation& outTile, bool inArg2, bool inForce)
{
    return EECPAttackSubGroup::FindPosition(outTile, inArg2, inForce);
}

// FUNCTION: EXE 0x44f128
// Returns the number of normal plus siege targets
long EECPASGSeaTransport::GetNumTargets()
{
    return this->mTargets.size() + this->mSiegeTargets.size();
}

// ICF-FOLDED: EXE 0x67c0b4
// (no address of its own: folded into the shared `xor al, al; ret` body the vtable slot points at)
bool EECPASGSeaTransport::DecideSplit()
{
    return false;
}

// ICF-FOLDED: EXE 0x4ac98e
// Does nothing: transports never attack
// (no address of its own: folded into the shared `ret 0xc` body the vtable slot points at)
void EECPASGSeaTransport::AttackWith(EECPAttackSubGroupUnit*,EEComplexUnit*,EETileCoordinate*)
{
}

// ICF-FOLDED: EXE 0x450fa8
// Writes the sub-group and then its transport data to the saved game; returns the first error
// (no address of its own: the same body as EECPASGSpaceTransport::Save, which ICF kept; [sib 10])
long EECPASGSeaTransport::Save(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& outFile)
{
    long theResult = EECPAttackSubGroup::Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult == 0)
        theResult = EECPASGTransport::Save(inMajorVersion, inMinorVersion, outFile);
    return theResult;
}

// ICF-FOLDED: EXE 0x444b05
// Sets the land group the transports carry
// (no address of its own: the same body as EECPASGAirTransport::SetLand, which ICF kept; [sib 11])
void EECPASGSeaTransport::SetLand(EECPASGLand* inLand)
{
    EECPASGTransport::SetLand(inLand);
}

// ICF-FOLDED: EXE 0x444188
// Counts the units aboard all the sub-group's ships
// (no address of its own: the same body as EECPASGAirTransport::Virtual04, which ICF kept; [sib 13])
long EECPASGSeaTransport::CountCargo()
{
    long theResult = 0;
    for (long i = this->mUnits.size() - 1; i >= 0; i--) {
        theResult += this->mUnits[i]->mUnit->GetNumCargoUnits();
    }
    return theResult;
}

// ICF-FOLDED: EXE 0x450ab8
// Returns the total transport capacity of the sub-group's ships
// (no address of its own: the same body as EECPASGSpaceTransport::Virtual08, which ICF kept; [sib 17])
long EECPASGSeaTransport::GetCargoCapacity()
{
    long theSum = 0;
    for (long i = this->mUnits.size() - 1; i >= 0; i--)
        theSum += this->mUnits[i]->GetUnit()->GetUnitClass()->mTransportCapacity;
    return theSum;
}

// ICF-FOLDED: EXE 0x45110d
// Removes the unit the base way; while loading, restarts loading once for every ship still in service (not while
// the world clears or a game loads); returns whether it was removed
// (no address of its own: the same body as EECPASGSpaceTransport::RemoveUnit, which ICF kept; [sib 26])
bool EECPASGSeaTransport::RemoveUnit(EEComplexUnit* inUnit)
{
    bool theResult = EECPAttackSubGroup::RemoveUnit(inUnit);
    if (theResult && this->mCargoStage == 1 && gPhysics != NULL) {
        for (unsigned long i = 0; i < this->mUnits.size(); i++) {
            if (!this->mUnits[i]->IsDone() && !gWorldClearing && !gLoadingSavedGame)
                this->StartLoading();
        }
    }
    return theResult;
}

// ICF-FOLDED: EXE 0x441a2e
// Sets the sub-group's task and flags every unit as needing new orders
// (no address of its own: the same body as EECPASGAir::Virtual14, which ICF kept; [sib 27])
void EECPASGSeaTransport::SetTask(const EECPAGTask& inTask)
{
    EECPAttackSubGroup::SetTask(inTask);
    for (long i = this->mUnits.size() - 1; i >= 0; i--) {
        this->mUnits[i]->mNeedsOrders = true;
    }
}

// ICF-FOLDED: EXE 0x444a58
// Switches to the load state if there are ships and the land group still has units not aboard
// (no address of its own: the same body as EECPASGAirTransport::Virtual14, which ICF kept; [sib 28])
void EECPASGSeaTransport::StartLoading()
{
    std::vector<EEComplexUnit*> theUnits;
    if (this->mLand == NULL || this->mUnits.size() <= 0)
        return;
    this->mLand->GetUnitsNotAboard(theUnits);
    if (theUnits.size() > 0)
        this->SetState(kASGStateLoad, gPhysics->mGameTime);
}

// ICF-FOLDED: EXE 0x450e95
// Places the formation at the next waypoint (the task location if unset, the rally point if off the map),
// snapped to the closest map tile
// (no address of its own: the same body as EECPASGSpaceTransport::MoveToDestination, which ICF kept; [sib 38])
void EECPASGSeaTransport::MoveToDestination()
{
    EECPILocation theLocation;
    GE3DPoint thePoint(0.0f, 0.0f, 0.0f);
    if (this->mNextWaypoint.mTile.mX == 0 && this->mNextWaypoint.mTile.mY == 0)
        this->mNextWaypoint = this->mTask.mLocation;
    if (gWorld.mMap->GetTileAtLocation(this->mNextWaypoint.mTile) == NULL)
        this->mNextWaypoint.mTile = this->mRallyPoint.mTile;
    thePoint.mX = this->mNextWaypoint.mTile.mX;
    thePoint.mY = this->mNextWaypoint.mTile.mY;
    if (gWorld.mMap->GetTile(this->mNextWaypoint.mTile.mX, this->mNextWaypoint.mTile.mY) == NULL) {
        long theX;
        long theY;
        gWorld.mMap->GetClosestTile(&thePoint, &theX, &theY);
        if (gWorld.mMap->GetTile(theX, theY) != NULL) {
            thePoint.mX = theX;
            thePoint.mY = theY;
        }
    }
    theLocation.mTile.mX = (long)thePoint.mX;
    theLocation.mTile.mY = (long)thePoint.mY;
    this->PlaceFormation(theLocation);
}

// ICF-FOLDED: EXE 0x4509f2
// Returns the share of ships in danger, at least 0.75 if an endangered ship carries cargo; 0 while redirecting
// (no address of its own: the same body as EECPASGSpaceTransport::GetDangerRatio, which ICF kept; [sib 52])
// port: theResult is a double: the original returns the ratio from the x87 stack, unrounded
double EECPASGSeaTransport::GetDangerRatio(long inArg1)
{
    double theResult = 0.0f;
    long theCount = 0;
    long theCargo = 0;
    long theTotalCargo = 0;
    if (this->mState != kASGStateRedirectCargo) {
        for (long i = this->mUnits.size() - 1; i >= 0; i--) {
            // The original (0x450a3f, 0x450a44) also sums the total cargo, never used, before testing each unit
            theTotalCargo += this->mUnits[i]->GetUnit()->GetNumCargoUnits();
            if (this->mUnits[i]->IsInDanger()) {
                theCount++;
                theCargo += this->mUnits[i]->GetUnit()->GetNumCargoUnits();
            }
        }
        if (theCount > 0) {
            theResult = (float)theCount / this->mUnits.size();
            if (theCargo > 0 && 0.75f > theResult)
                theResult = 0.75f;
        }
    }
    return theResult;
}

// ICF-FOLDED: EXE 0x450ddc
// Loads the sub-group and then its transport data from a saved game; returns the first error
// (no address of its own: the same body as EECPASGSpaceTransport::Load, which ICF kept)
long EECPASGSeaTransport::Load(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& inFile)
{
    long theResult = EECPASGSea::Load(inMajorVersion, inMinorVersion, inFile);   // EECPASGSpaceship::Load in the twin (one ICF body)
    if (theResult == 0)
        theResult = EECPASGTransport::Load(inMajorVersion, inMinorVersion, inFile);
    return theResult;
}

// ICF-FOLDED: EXE 0x444740
// Asks the land group to board the active transports and marks the cargo stage as loading
// (no address of its own: the same body as EECPASGAirTransport::LoadCargo, which ICF kept)
void EECPASGSeaTransport::LoadCargo()
{
    std::vector<EEComplexUnit*> theUnits;
    for (long i = this->mUnits.size() - 1; i >= 0; i--) {
        if (!this->mUnits[i]->IsDone()) {
            EEComplexUnit* theUnit = this->mUnits[i]->mUnit;
            theUnits.push_back(theUnit);
        }
    }
    if (theUnits.size() > 0 && this->mLand != NULL)
        this->mLand->BoardTransports(&theUnits);
    this->mCargoStage = 1;
}

// ICF-FOLDED: EXE 0x444ada
// Restores the air sub-group and then the transport links after a load; returns the first error
// (no address of its own: the same body as EECPASGAirTransport::Restore, which ICF kept)
long EECPASGSeaTransport::Restore(unsigned long inMajorVersion, unsigned long inMinorVersion)
{
    long theResult = EECPAttackSubGroup::Restore(inMajorVersion, inMinorVersion);   // the twin's EECPASGAir::Restore is this one
    if (theResult == 0) {
        theResult = EECPASGTransport::Restore(inMajorVersion, inMinorVersion);
    }
    return theResult;
}

// ICF-FOLDED: EXE 0x444c2f
// Orders each transport to unload at the location; empty ones and those unable to unload there (the tile is marked
// to avoid) move to a random tile within 7 of it instead; marks the cargo stage as unloading
// (no address of its own: the same body as EECPASGAirTransport::UnloadAt, which ICF kept)
void EECPASGSeaTransport::UnloadAt(const EECPILocation& inLocation)
{
    EEAIAStarBounds theBounds;
    theBounds.Set(inLocation.mTile);
    std::vector<EEComplexUnit*> theFailed;
    long i;
    for (i = this->mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit* theUnit = this->mUnits[i]->mUnit;
        EEUGUnloadTransport* theGoal = new EEUGUnloadTransport(theUnit, inLocation.mTile.mX,
                                                              inLocation.mTile.GetY(), true);
        bool theSkip = theUnit->GetNumCargoUnits() == 0;
        if (!theSkip) {
            theSkip = !theGoal->CanUnloadAtDestination();
            if (theSkip && this->mLand != NULL)
                this->mLand->AvoidTile(inLocation.mTile);
        }
        if (theSkip) {
            if (theGoal != NULL)
                delete theGoal;
            theFailed.push_back(theUnit);
        } else if (!this->GiveGoal(theUnit, theGoal, 0, kActionPrepareToMove) && theGoal != NULL) {
            delete theGoal;
        }
    }
    if (theFailed.size() != 0) {
        theBounds.Grow(7, true);
        for (i = theFailed.size() - 1; i >= 0; i--) {
            EEComplexUnit* theUnit = theFailed[i];
            // MSVC x86 pushes EEUGLocation's arguments right-to-left, so Y draws from gPhysics->mRandom before X
            float theY = (float)gPhysics->GetRandom(theBounds.mTop, theBounds.mBottom);
            float theX = (float)gPhysics->GetRandom(theBounds.mLeft, theBounds.mRight);
            EEUnitGoal* theGoal = new EEUGLocation(theX, theY, 0.0f, true, true, false, 0.0f,
                false, false);
            if (!this->GiveGoal(theUnit, theGoal, 0, kActionPrepareToMove) && theGoal != NULL)
                delete theGoal;
        }
    }
    this->mCargoStage = 2;
}
