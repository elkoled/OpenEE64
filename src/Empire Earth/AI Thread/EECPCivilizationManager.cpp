// C:\EEX\Empire Earth\AI Thread\EECPCivilizationManager.cpp (file name inferred: no __FILE__; RTTI class
// EECPCivilizationManager, vtable 0x43c068; its key "EECPCivilizationManager-Data" and ESDebugOut strings name the
// class). A computer player's civilization manager: 0x6e8d4..0x71c7f (the class-static key's guarded chain first;
// EECPBuildManager.cpp's code ends at 0x6e8d4; the map/sort COMDATs close the unit, and 0x71c7f, the first function of
// the next range, is a member of a small flag class called only from 0x76b9f).
#include <windows.h>
#include <vector>
#include <deque>
#include <map>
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
#include "lle/FSFile.h"
#include "lle/USingleton.h"


#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEWheel.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPWallManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPResearchManager.h"
#include "ee/EECPBehavior.h"
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE
#include "ee/EEModOwnNumbers.h"   // DEVIATION (AoC as a mod): a mod's data names the first goal

const UString EECPCivilizationManager::sData("EECPCivilizationManager-Data");
// SYNTHETIC: EXE 0x46e8d4   (wrapper)
// SYNTHETIC: EXE 0x46e8de   (ctor)
// SYNTHETIC: EXE 0x46e8ef   (registrar)
// SYNTHETIC: EXE 0x46e8fb   (dtor)

// RepairBuildings's worker test (the tile, passed by value to find_if, which expands its operator()) (provisional
// name; Art of Conquest's 16-byte test with an operator() of its own, 0x71796, is EECPCMConnectedContinent in its tree)
struct EECPCMSameContinent {
    EECPCMSameContinent(const EETileCoordinate& inTile)
        : mTile(inTile) {}
    bool operator()(EEComplexUnit* inUnit)
    {
        return gContinentManager.GetContinentAt(inUnit) == gContinentManager.GetContinentAt(this->mTile);
    }

    EETileCoordinate mTile;                 // +0x00
};

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46bffc
// Creates the civilization manager with its resource, build, unit, research and wall managers; building counts
// start at zero, units-per-building and maximum counts come from the player's AI settings
// DEVIATION (AoC as a mod): mNextSpaceDockSiteTime is AoC's member, unused by the base game (0, as Art of
// Conquest's ctor)
// DEVIATION (AoC as a mod): opened for override: an expansion's computer player counts its own buildings (Art of
// Conquest: three more building keys, past Empire Earth's class table)
EE_OVERRIDABLE(ai)
EECPCivilizationManager::EECPCivilizationManager(EEComputerPlayer* inPlayer)
    : mNextSpaceDockSiteTime(0)
{
    this->mPlayer = inPlayer;
    this->mResourceManager = new EECPResourceManager(this);
    this->mBuildManager = new EECPBuildManager(this);
    this->mUnitManager = new EECPUnitManager(this);
    this->mResearchManager = new EECPResearchManager(this);
    this->mWallManager = new EECPWallManager(this);
    this->mUnitCounts[kUnitTypeBarracks] = 0;
    this->mUnitCounts[kUnitTypeArcheryRange] = 0;
    this->mUnitCounts[kUnitTypeStable] = 0;
    this->mUnitCounts[kUnitTypeDock] = 0;
    this->mUnitCounts[kUnitTypeSiegeFactory] = 0;
    this->mUnitCounts[kUnitTypeNavyYard] = 0;
    this->mUnitCounts[kUnitTypeAirport] = 0;
    this->mUnitCounts[kUnitTypeCyberFactory] = 0;
    this->mUnitCounts[kUnitTypeUniversity] = 0;
    this->mUnitCounts[kUnitTypeTemple] = 0;
    this->mUnitCounts[kUnitTypeHospital] = 0;
    this->mUnitCounts[kUnitTypeFarm] = 0;
    this->mUnitCounts[kUnitTypeCyberLaboratory] = 0;
    this->mUnitCounts[kUnitTypeGuardTowerPaleo] = 0;
    this->mUnitCounts[kUnitTypeTankFactory] = 0;
    this->mUnitCounts[kUnitTypeAA10Gun88mm] = 0;
    this->mUnitsPer[kUnitTypeBarracks] = this->GetPlayer()->GetUnitsPerBarracks();
    this->mUnitsPer[kUnitTypeArcheryRange] = this->GetPlayer()->GetUnitsPerArcheryRange();
    this->mUnitsPer[kUnitTypeStable] = this->GetPlayer()->GetUnitsPerStable();
    this->mUnitsPer[kUnitTypeDock] = this->GetPlayer()->GetUnitsPerDock();
    this->mUnitsPer[kUnitTypeSiegeFactory] = this->GetPlayer()->GetUnitsPerSiegeFactory();
    this->mUnitsPer[kUnitTypeNavyYard] = this->GetPlayer()->GetUnitsPerNavalYard();
    this->mUnitsPer[kUnitTypeAirport] = this->GetPlayer()->GetUnitsPerAirport();
    this->mUnitsPer[kUnitTypeCyberFactory] = this->GetPlayer()->GetUnitsPerCyberFactory();
    this->mUnitsPer[kUnitTypeUniversity] = this->GetPlayer()->GetUnitsPerUniversity();
    this->mUnitsPer[kUnitTypeTemple] = this->GetPlayer()->GetUnitsPerTemple();
    this->mUnitsPer[kUnitTypeHospital] = this->GetPlayer()->GetUnitsPerHospital();
    this->mUnitsPer[kUnitTypeFarm] = this->GetPlayer()->GetUnitsPerGranary();
    this->mUnitsPer[kUnitTypeCyberLaboratory] = this->GetPlayer()->GetUnitsPerCyberLab();
    this->mUnitsPer[kUnitTypeGuardTowerPaleo] = this->GetPlayer()->GetUnitsPerTower();
    this->mUnitsPer[kUnitTypeTankFactory] = this->GetPlayer()->GetUnitsPerTankFactory();
    this->mUnitsPer[kUnitTypeAA10Gun88mm] = this->GetPlayer()->GetUnitsPerAntiAirBuilding();
    this->mMaxCounts[kUnitTypeBarracks] = this->GetPlayer()->GetBarracksMax();
    this->mMaxCounts[kUnitTypeArcheryRange] = this->GetPlayer()->GetArcheryRangeMax();
    this->mMaxCounts[kUnitTypeStable] = this->GetPlayer()->GetStableMax();
    this->mMaxCounts[kUnitTypeDock] = this->GetPlayer()->GetDockMax();
    this->mMaxCounts[kUnitTypeSiegeFactory] = this->GetPlayer()->GetSiegeFactoryMax();
    this->mMaxCounts[kUnitTypeNavyYard] = this->GetPlayer()->GetNavalYardMax();
    this->mMaxCounts[kUnitTypeAirport] = this->GetPlayer()->GetAirportMax();
    this->mMaxCounts[kUnitTypeCyberFactory] = this->GetPlayer()->GetCyberFactoryMax();
    this->mMaxCounts[kUnitTypeUniversity] = this->GetPlayer()->GetUniversityMax();
    this->mMaxCounts[kUnitTypeTemple] = this->GetPlayer()->GetTempleMax();
    this->mMaxCounts[kUnitTypeHospital] = this->GetPlayer()->GetHospitalMax();
    this->mMaxCounts[kUnitTypeFarm] = this->GetPlayer()->GetGranaryMax();
    this->mMaxCounts[kUnitTypeCyberLaboratory] = this->GetPlayer()->GetCyberLabMax();
    this->mMaxCounts[kUnitTypeGuardTowerPaleo] = this->GetPlayer()->GetTowerMax();
    this->mMaxCounts[kUnitTypeTankFactory] = this->GetPlayer()->GetTankFactoryMax();
    this->mMaxCounts[kUnitTypeAA10Gun88mm] = this->GetPlayer()->GetAntiAirMax();
    this->mFirstUpdateDone = false;
    this->mEpochResearchRequested = false;
    this->mB7B = false;
    this->mAdvancingEpoch = false;
    this->mNextEpochAdvanceTime = 0;
    this->mBuildingCountsChecked = false;
    this->mLastCountCheck = 0;
    this->mNextRepairTime = 0;
    this->mBuildingCountsEnabled = false;
    this->mEpochAdvanceEnabled = false;
    this->mGarrison = NULL;
    this->mFortress = NULL;
    this->mNextGarrisonTime = 0;
    this->mNextFortressTime = 0;
    this->mNextMoraleBuildingTime = 0;
    this->mNextAirportSiteTime = 0;
    this->mScheduleEpochAdvance = true;
}
#endif   // EE_AOC

// SYNTHETIC: EXE 0x46f0e3
// (the scalar deleting destructor)

// FUNCTION: EXE 0x46f0ff
// Destroys the manager and its five sub-managers, releasing the garrison and fortress town centres
EECPCivilizationManager::~EECPCivilizationManager()
{
    if (this->mResourceManager != NULL)
        delete this->mResourceManager;
    if (this->mBuildManager != NULL)
        delete this->mBuildManager;
    if (this->mResearchManager != NULL)
        delete this->mResearchManager;
    if (this->mUnitManager != NULL)
        delete this->mUnitManager;
    if (this->mWallManager != NULL)
        delete this->mWallManager;
    if (this->mGarrison != NULL)
        this->mGarrison->Dereference();
    if (this->mFortress != NULL)
        this->mFortress->Dereference();
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46c777
// Adds inDelta to the building counts a unit feeds: a non-building raises the population-based buildings and the
// building that trains it, a building (not a farm or anti-air) the anti-air count; returns true if any changed
// DEVIATION (AoC as a mod): opened for override: an expansion's computer player counts its own buildings (Art of
// Conquest: the space turret and priest tower, two more types not counted)
EE_OVERRIDABLE(ai)
bool EECPCivilizationManager::AdjustUnitCount(long inUnitType, long inDelta)
{
    bool theResult = false;
    EETechTree* theTree = this->mPlayer->mTechnologies;
    EETechTreeNode* theNode = theTree->Get(gUnitClassTable[inUnitType] ? gUnitClassTable[inUnitType]->mTechnology : 100000);
    if (theNode != NULL) {
        EEUnitClass* theClass = gUnitClassTable[inUnitType];
        if (!theClass->IsLandBuilding()) {
            this->mUnitCounts[kUnitTypeFarm] += inDelta;
            this->mUnitCounts[kUnitTypeUniversity] += inDelta;
            this->mUnitCounts[kUnitTypeTemple] += inDelta;
            this->mUnitCounts[kUnitTypeHospital] += inDelta;
            this->mUnitCounts[kUnitTypeGuardTowerPaleo] += inDelta;
            theResult = true;
        }
        if (inUnitType != 0x20 && inUnitType != 0x1e0) {
            if (!theClass->IsLandBuilding()) {
                for (unsigned long i = 0, n = theNode->mData->mUnitClasses.size(); i < n; i++) {
                    long theType = theNode->GetUnitClass(i);
                    EEUnitClass* theOther = gUnitClassTable[theType];
                    EETechTreeNode* theOtherNode = theTree->Get(theOther ? theOther->mTechnology : 100000);
                    if (theOtherNode == NULL || !theOtherNode->mData->mMakesUnit || theOther == NULL || !theOther->IsLandBuilding())
                        continue;
                    std::map<long, long>::iterator theEntry = this->mUnitCounts.find(theType);
                    if (theEntry != this->mUnitCounts.end()) {
                        theEntry->second += inDelta;
                        theResult = true;
                    }
                }
            } else {
                if (inUnitType != 0x2a && inUnitType != 0x91 && inUnitType != 0x93) {
                    this->mUnitCounts[kUnitTypeAA10Gun88mm] += inDelta;
                    theResult = true;
                }
            }
        }
    }
    return theResult;
}
#endif   // EE_AOC

// FUNCTION: EXE 0x46f3bc
// Tries to advance an epoch once the advance time is reached: researches the cheapest technologies for missing SOL,
// else drops obsolete requests and starts the epoch research (or waits 60 s when ahead of every human)
void EECPCivilizationManager::AttemptEpochAdvance(unsigned long inTime)
{
    EETechTree* theTree = this->mPlayer->mTechnologies;
    long theEpoch = theTree->mCurrentEpoch;
    if (!(theEpoch < gWorld.mGameOptions.mEpochEnd))
        return;
    long theNext = theEpoch + 1;
    EETechTreeEpoch* theNode = (theNext >= 0 && theNext < gEpochCount) ? &theTree->mEpochs[theNext] : NULL;
    if (!(inTime >= this->mNextEpochAdvanceTime))
        return;
    long theMissing = theNode->GetRequiredSOL() - theNode->GetCurrentSOL();
    if (theMissing > 0) {
        if (!this->mEpochResearchRequested && this->mEpochAdvanceEnabled) {
            ESDebugOut("EECPCivilizationManager::AttemptEpochAdvance meeting SOL requirements(1)\n");
            this->mResearchManager->ResearchCheapest(theMissing);
            this->mEpochResearchRequested = true;
        }
    } else {
        this->mEpochResearchRequested = false;
        this->mUnitManager->DropObsoleteRequests(theNext);
        this->mBuildManager->DropObsoleteRequests(theNext);
        theMissing = theNode->GetRequiredSOL() - theNode->GetCurrentSOL();
        if (theMissing > 0 && this->mEpochAdvanceEnabled) {
            ESDebugOut("EECPCivilizationManager::AttemptEpochAdvance meeting SOL requirements(2)\n");
            this->mResearchManager->ResearchCheapest(theMissing);
            this->mEpochResearchRequested = true;
        } else if (!this->mPlayer->mIgnoreOthers && theEpoch > this->GetMaxEpoch()) {
            this->SetNextEpochAdvanceTime(inTime + 60000, true);
        } else {
            this->mResearchManager->Research(theNode->mData->mID);
            ESDebugOut("EECPCivilizationManager::AttemptEpochAdvance advancing epoch at time %ld\n", inTime);
            this->mAdvancingEpoch = true;
        }
    }
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46ca7e
// Fills a centre's garrison: on island maps a town centre hires citizens for the free slots, otherwise idle
// citizens of its continent are sent in and any slots still free are added to the garrison count outright
// DEVIATION (AoC as a mod): opened for override: an expansion fills a computer player's town centre garrison by its own
// rule (Art of Conquest: planets maps as island maps, citizens of connected continents)
EE_OVERRIDABLE(ai)
void EECPCivilizationManager::FillGarrison(EEComplexUnit* inUnit)
{
    std::vector<EEComplexUnit*> theGarrison;
    std::vector<EEComplexUnit*> theUnits;
    EETechTree* theTree = this->mPlayer->mTechnologies;
    EEMap* theMap = gWorld.mMap;
    unsigned short theContinent = gContinentManager.GetContinentID(inUnit);
    bool theFlag;
    if (theMap != NULL && (theMap->mMapCharacteristics & kRMMapIslandMap) == kRMMapIslandMap)
        theFlag = true;
    else
        theFlag = false;
    long theRoom = inUnit->GetUnitClass()->mGarrisonCapacity - inUnit->mGarrisonCount;
    if (inUnit->GetUnitClass()->mUnitType == kUnitTypeTownCenter && theFlag) {
        if (theRoom > 0) {
            EETechTreeNode* theNode;
            if (theTree != NULL)
                theNode = theTree->Get(gUnitClassTable[kUnitTypeCitizen] ? gUnitClassTable[kUnitTypeCitizen]->mTechnology : 100000);
            else
                theNode = NULL;
            long theType = 0x20;
            if (theNode != NULL && this->mPlayer->CanAfford(theNode, 0x23, theRoom)) {
                long theMade;
                EECPUMRequest theRequest;
                theRequest.mTownID = 0;
                theRequest.mContinent = theContinent;
                theRequest.mUnitClass = theType;
                theRequest.mCount = theRoom;
                this->mUnitManager->StartProduction(theRequest, theMade);
                theRoom -= theMade;
            }
            if (theRoom > 0)
                this->mUnitManager->RequestUnits(theType, theRoom, 0, theContinent);
        }
    } else {
        this->mUnitManager->GetCitizens(theUnits);
        for (std::vector<EEComplexUnit*>::iterator it = theUnits.begin(); it != theUnits.end(); it++) {
            if (theRoom <= 0)
                break;
            EEComplexUnit* theUnit = *it;
            if ((theUnit->mCommand ? theUnit->mCommand->mType : 0) != kActionIdle
                && (theUnit->mCommand ? theUnit->mCommand->mType : 0) != kActionWaitForOpenPosition
                && (!theFlag || !this->mUnitManager->IsCitizenAvailable(theUnit)))
                continue;
            if (gContinentManager.GetContinentID(theUnit) != theContinent || theUnit->mContainer != NULL)
                continue;
            EEUGLoadGarrison* theGoal = dynamic_cast<EEUGLoadGarrison*>(inUnit->GetLoadGoal());
            if (theGoal == NULL) {
                theGarrison.clear();
                theGarrison.push_back(theUnit);
                theGoal = new EEUGLoadGarrison(inUnit, theGarrison, true);
                inUnit->SetGoal(theGoal, 0, 0);
                inUnit->StartAction(kActionWaitForGarrisonCost);
                inUnit->GetUnitClass()->ActionChanged(inUnit);
            } else
                theGoal->AddUnit(theUnit);
            theUnit->ClearGoalQueue(0);
            theUnit->SetGoal(theGoal->Clone(), 0, 0);
            theUnit->StartAction(kActionPrepareToMove);
            theUnit->GetUnitClass()->ActionChanged(theUnit);
            theRoom--;
        }
        if (theRoom > 0)
            inUnit->AddGarrison(inUnit->mGarrisonCount + theRoom, inUnit->mGarrisonPopulation);
    }
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46cd18
// Queues the buildings the unit counts call for (one per units-per share up to the maximum; military buildings
// by the difficulty's minimum), skipping docks on waterless maps and early airports
// NEAR (99.3): the deque end() in the unit loop adds _Myoff + _Mysize in the other order (Dinkum deque::end)
// DEVIATION (AoC as a mod): opened for override: an expansion's computer player counts and skips its buildings by its
// own rules (Art of Conquest: no unavailable tech, the type's own units)
EE_OVERRIDABLE(ai)
void EECPCivilizationManager::CheckBuildingCounts()
{
    std::deque<EEComplexUnit*>::iterator theUnit;
    std::map<long, long>::iterator theEntry;
    EETechTree* theTree = this->mPlayer->mTechnologies;
    EEMap* theMap = gWorld.GetMap();
    long theHave = 0;
    long theOther = 0;
    bool theFlag2;
    if (theMap != NULL && (theMap->mMapCharacteristics & kRMMapWaterlessMap) == kRMMapWaterlessMap)
        theFlag2 = true;
    else
        theFlag2 = false;
    if (!this->mPlayer->mCanBuild || !this->mBuildingCountsEnabled)
        return;
    for (theEntry = this->mUnitCounts.begin(); theEntry != this->mUnitCounts.end(); theEntry++) {
        long theKey = theEntry->first;
        long theCount = theEntry->second;
        unsigned long theType;
        if (theKey == 0x2f)
            theType = this->GetTowerClass();
        else if (theKey == 0x91)
            theType = this->GetAntiAirClass();
        else
            theType = theKey;
        EETechTreeNode* theNode = theTree->Get(gUnitClassTable[theType] ? gUnitClassTable[theType]->mTechnology : 100000);
        if (theNode == NULL || theNode->GetIsObsolete() || !(theTree->mCurrentEpoch >= theNode->mEpoch))
            continue;
        long thePer = this->mUnitsPer[theKey];
        long theMax = this->mMaxCounts[theKey];
        long theWanted = theCount / thePer;
        if (theCount % thePer != 0)
            theWanted++;
        if (theMax > 0 && theWanted > theMax)
            theWanted = theMax;
        if (theKey == 0x2a) {
            if (this->mPlayer->mUsesFishing)
                theHave = theWanted;
            else {
                std::deque<EEComplexUnit*>* theUnits = this->mUnitManager->GetUnits(0x2a);
                if (theUnits != NULL) {
                    theHave = 0;
                    theOther = 0;
                    for (theUnit = theUnits->begin(); theUnit != theUnits->end(); theUnit++) {
                        if ((*theUnit)->mComplexUnit->mIsBuilt)
                            theHave++;
                        else
                            theOther++;
                    }
                }
            }
        } else
            theHave = this->mUnitManager->GetCount(theType);
        unsigned long theBuild = 0;
        switch (theType) {
        case kUnitTypeBarracks:
        case kUnitTypeDock:
        case kUnitTypeArcheryRange:
        case kUnitTypeSiegeFactory:
        case kUnitTypeStable:
        case kUnitTypeNavyYard:
        case kUnitTypeAirport:
        case kUnitTypeTankFactory:
        case kUnitTypeCyberFactory:
        case kUnitTypeCyberLaboratory: {
            unsigned long theFirst;
            if (this->mPlayer->IsDeathmatch()) {
                if (this->mPlayer->mDifficulty == kDifficultyEasy)
                    theFirst = this->mPlayer->mMinMilitaryBuildingsEasyDM;
                else if (this->mPlayer->mDifficulty == kDifficultyHard)
                    theFirst = this->mPlayer->mMinMilitaryBuildingsHardDM;
                else
                    theFirst = this->mPlayer->mMinMilitaryBuildingsMediumDM;
            } else {
                if (this->mPlayer->mDifficulty == kDifficultyEasy)
                    theFirst = this->mPlayer->mMinMilitaryBuildingsEasy;
                else if (this->mPlayer->mDifficulty == kDifficultyHard)
                    theFirst = this->mPlayer->mMinMilitaryBuildingsHard;
                else
                    theFirst = this->mPlayer->mMinMilitaryBuildingsMedium;
            }
            if (theHave == 0)
                theBuild = theFirst;
            else if (theHave < theWanted) {
                if (this->mPlayer->IsDeathmatch())
                    theBuild = theWanted - theHave;
                else
                    theBuild = 1;
            }
            if (theFlag2 && (theType == kUnitTypeDock || theType == kUnitTypeNavyYard))
                theBuild = 0;
            if (theType == kUnitTypeAirport && !this->mPlayer->mAttackStarted)
                theBuild = 0;
            break;
        }
        default:
            if (theWanted > 0 && theHave < theWanted)
                theBuild = 1;
            break;
        }
        if (theBuild <= 0)
            continue;
        if (this->mBuildManager->IsQueued(theType))
            continue;
        if (theKey == 0x2a && theOther == 0) {
            if (!this->mBuildManager->IsQueued(0x34))
                this->mBuildManager->QueueBuilding(0x34, 1, 0);
        } else {
            for (unsigned long i = 0; i < theBuild; i++)
                this->mBuildManager->QueueBuilding(theType, 1, 0);
        }
    }
    this->mBuildingCountsChecked = true;
}
#endif   // EE_AOC

// FUNCTION: EXE 0x46fb5e
// Queues a house at the first resource centre whose morale is not full and that has a house site, unless one is
// already queued
void EECPCivilizationManager::QueueMoraleBuilding()
{
    EETileCoordinate theTile;
    theTile.mX = 0;
    theTile.mY = 0;
    if (this->mBuildManager->IsQueued(0x25))
        return;
    for (unsigned long i = 0; i < this->mPlayer->GetNumResourceCenters(); i++) {
        EECPResourceCenter* theCenter = this->mPlayer->GetResourceCenter(i);
        if (theCenter->mUnit != NULL && theCenter->GetMoraleFill() < 1.0f && theCenter->FindBuildSite(kUnitTypeHouse, theTile)) {
            this->mBuildManager->QueueBuildingAt(0x25, theTile.mX, theTile.mY);
            return;
        }
    }
}

// FUNCTION: EXE 0x46fbe2
// Returns the transport class for the docks, airports and space docks owned; with none, looks for an airport or
// space dock site (at most every 2 minutes) and otherwise falls back to a sea transport
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x46d0ef)
long EECPCivilizationManager::ChooseTransportClass()
{
    EETileCoordinate theTile;
    theTile.mX = 0;
    theTile.mY = 0;
    EETechTree* theTree = this->mPlayer->mTechnologies;
    unsigned long theTime = gPhysics->mGameTime;
    bool theHave24 = this->mUnitManager->GetCount(0x24) != 0;
    bool theHave42;
    if (this->mUnitManager->GetCount(0x42) != 0 && !gWorld.mMap->mTerrainMesh.GetIsSpaceMap())
        theHave42 = true;
    else
        theHave42 = false;
    bool theHave2D8 = this->mUnitManager->GetCount(0x2d8) != 0;
    if (!theHave42 && !theHave24 && !theHave2D8 && theTree != NULL) {
        if (gWorld.mMap->mTerrainMesh.GetIsSpaceMap()) {
            EETechTreeNode* theNode = theTree->Get(gUnitClassTable[kUnitTypeSpaceDock] ? gUnitClassTable[kUnitTypeSpaceDock]->mTechnology : 100000);
            if (theNode != NULL && theTree->mCurrentEpoch >= theNode->mEpoch && (this->mNextSpaceDockSiteTime == 0 || theTime > this->mNextSpaceDockSiteTime)) {
                theHave2D8 = this->mBuildManager->FindSite(kUnitTypeSpaceDock, theTile);
                if (this->mNextSpaceDockSiteTime == 0)
                    this->mNextSpaceDockSiteTime = theTime + this->mPlayer->mPlayerID * 17000 + 120000;
                else
                    this->mNextSpaceDockSiteTime = theTime + 120000;
            }
            theHave24 = false;
        } else {
            EETechTreeNode* theNode = theTree->Get(gUnitClassTable[kUnitTypeAirport] ? gUnitClassTable[kUnitTypeAirport]->mTechnology : 100000);
            if (theNode != NULL && theTree->mCurrentEpoch >= theNode->mEpoch && (this->mNextAirportSiteTime == 0 || theTime > this->mNextAirportSiteTime)) {
                theHave42 = this->mBuildManager->FindSite(kUnitTypeAirport, theTile);
                if (this->mNextAirportSiteTime == 0)
                    this->mNextAirportSiteTime = theTime + this->mPlayer->mPlayerID * 17000 + 120000;
                else
                    this->mNextAirportSiteTime = theTime + 120000;
            }
            theHave24 = !theHave42;
        }
    }
    return this->GetTransportClass(theHave24, theHave42, theHave2D8);
}

// (new) a space epoch class the unit class table does not hold (Empire Earth's table, a mod's epoch at the space
// epoch's place) is no class (0, as for an epoch with none)
static long EEHeldSpaceClass(long inClass)
{
    if (inClass >= (long)gUnitClassTableSize || gUnitClassTable[inClass] == NULL)
        return 0;
    return inClass;
}

// FUNCTION: EXE 0x46fd9c
// Returns the anti-air building class for the current epoch (0 before the WW1 epoch)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x46d1dd)
long EECPCivilizationManager::GetAntiAirClass()
{
    long theResult = 0;
    long theEpoch = this->mPlayer->mTechnologies->mCurrentEpoch;
    if (theEpoch >= EEEpochFrom(kTechEpochAtomicWW1)) {
        if (theEpoch > EEEpochFrom(kTechEpochAtomicModern)) {
            // DEVIATION (AoC as a mod): Art of Conquest's space epoch, by the original's epoch (a mod's: the one it
            // was made from), when the unit class table holds its class (Empire Earth's tech tree has no epoch after
            // the Nano epoch)
            if (theEpoch > EEEpochFrom(kTechEpochNano)) {
                if (EEEpochAsOriginal(theEpoch) == kTechEpochSpace)
                    theResult = EEHeldSpaceClass(0x300);
            } else
                theResult = 0x93;
        } else
            theResult = 0x91;
    }
    return theResult;
}

// FUNCTION: EXE 0x46fdd3
// Returns the fishing boat class for the current epoch (stone, bronze or modern boat)
// DEVIATION (Age of AI, 2026-12-05): opened for override: a mod's computer player chooses its fishing boat class its
// own way (Age of AI: the newest fishing boat the player's tech tree has available, else the game's choice)
EE_OVERRIDABLE(ai)
long EECPCivilizationManager::GetFishingBoatClass()
{
    long theResult = 0;
    long theEpoch = this->mPlayer->mTechnologies->mCurrentEpoch;
    if (theEpoch >= kTechEpochPrehistoric) {
        if (theEpoch > EEEpochFrom(kTechEpochCopper)) {
            if (theEpoch > EEEpochFrom(kTechEpochIndustrial)) {
                if (theEpoch <= (gEpochCount - 1))
                    theResult = 0xd3;
            } else
                theResult = 0x6d;
        } else
            theResult = 0x6c;
    }
    return theResult;
}

// FUNCTION: EXE 0x46fe05
// Returns the gate class for the current epoch
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x46d23b)
long EECPCivilizationManager::GetGateClass()
{
    long theResult = 0;
    switch (EEEpochAsOriginal(this->mPlayer->mTechnologies->mCurrentEpoch)) {   // DEVIATION: by the original's epoch (a mod's: the one it was made from)
    case kTechEpochPrehistoric:
    case kTechEpochStone:
        theResult = 0x2e;
        break;
    case kTechEpochCopper:
        theResult = 0x1d9;
        break;
    case kTechEpochBronze:
    case kTechEpochDark:
        theResult = 0x1c6;
        break;
    case kTechEpochMiddle:
    case kTechEpochRenaissance:
        theResult = 0x1bc;
        break;
    case kTechEpochImperial:
    case kTechEpochIndustrial:
        theResult = 0x1bb;
        break;
    case kTechEpochAtomicWW1:
    case kTechEpochAtomicWW2:
    case kTechEpochAtomicModern:
        theResult = 0x1ba;
        break;
    case kTechEpochDigital:
    case kTechEpochNano:
        theResult = 0x126;
        break;
    // DEVIATION (AoC as a mod): Art of Conquest's space epoch (none in Empire Earth's tech tree), when the unit class
    // table holds its class
    case kTechEpochSpace:
        theResult = EEHeldSpaceClass(0x2ff);
        break;
    }
    return theResult;
}

// FUNCTION: EXE 0x46fe86
// Returns the guard tower class for the current epoch
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x46d2b1)
long EECPCivilizationManager::GetTowerClass()
{
    long theResult = 0;
    switch (EEEpochAsOriginal(this->mPlayer->mTechnologies->mCurrentEpoch)) {   // DEVIATION: by the original's epoch (a mod's: the one it was made from)
    case kTechEpochPrehistoric:
    case kTechEpochStone:
        theResult = 0x2f;
        break;
    case kTechEpochCopper:
        theResult = 0x1cd;
        break;
    case kTechEpochBronze:
    case kTechEpochDark:
        theResult = 0x1ce;
        break;
    case kTechEpochMiddle:
    case kTechEpochRenaissance:
        theResult = 0x1cf;
        break;
    case kTechEpochImperial:
    case kTechEpochIndustrial:
        theResult = 0x1d0;
        break;
    case kTechEpochAtomicWW1:
    case kTechEpochAtomicWW2:
    case kTechEpochAtomicModern:
        theResult = 0x1d1;
        break;
    case kTechEpochDigital:
    case kTechEpochNano:
        theResult = 0x1d2;
        break;
    // DEVIATION (AoC as a mod): Art of Conquest's space epoch (none in Empire Earth's tech tree), when the unit class
    // table holds its class
    case kTechEpochSpace:
        theResult = EEHeldSpaceClass(0x2fd);
        break;
    }
    return theResult;
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46d327
// Returns the transport class for the current epoch: sea, and from the Atomic Modern epoch air before sea, as
// available; 0 if none
// DEVIATION (AoC as a mod): opened for override: an expansion's computer player picks its transport class by its own
// epoch table (Art of Conquest: sea first in the Atomic Modern epoch)
// DEVIATION (AoC as a mod): Art of Conquest's argument list (inSpace, a space transport), not read here
EE_OVERRIDABLE(ai)
long EECPCivilizationManager::GetTransportClass(bool inSea, bool inAir, bool inSpace)
{
    long theResult = 0;
    long theLate;
    switch (EEEpochAsOriginal(this->mPlayer->mTechnologies->mCurrentEpoch)) {   // DEVIATION: by the original's epoch (a mod's: the one it was made from)
    case kTechEpochPrehistoric:
    case kTechEpochStone:
        if (inSea)
            theResult = 0x139;
        return theResult;
    case kTechEpochCopper:
        if (inSea)
            theResult = 0x6e;
        return theResult;
    case kTechEpochBronze:
    case kTechEpochDark:
    case kTechEpochMiddle:
    case kTechEpochRenaissance:
        if (inSea)
            theResult = 0x6f;
        return theResult;
    case kTechEpochImperial:
    case kTechEpochIndustrial:
        if (inSea)
            theResult = 0x70;
        return theResult;
    case kTechEpochAtomicWW1:
    case kTechEpochAtomicWW2:
        if (inSea)
            theResult = 0x71;
        return theResult;
    case kTechEpochAtomicModern:
    case kTechEpochDigital:
        theLate = 0x71;
        break;
    case kTechEpochNano:
        theLate = 0x72;
        break;
    default:
        return theResult;
    }
    if (inAir)
        theResult = 0x178;
    else if (inSea)
        theResult = theLate;
    return theResult;
}
#endif   // EE_AOC

// FUNCTION: EXE 0x46ffdc
// Returns the wall class for the current epoch (0 before the Copper epoch)
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x46d3c7)
long EECPCivilizationManager::GetWallClass()
{
    long theResult = 0;
    switch (EEEpochAsOriginal(this->mPlayer->mTechnologies->mCurrentEpoch)) {   // DEVIATION: by the original's epoch (a mod's: the one it was made from)
    case kTechEpochCopper:
        theResult = 0x1d3;
        break;
    case kTechEpochBronze:
    case kTechEpochDark:
        theResult = 0x1d4;
        break;
    case kTechEpochMiddle:
    case kTechEpochRenaissance:
        theResult = 0x1d5;
        break;
    case kTechEpochImperial:
    case kTechEpochIndustrial:
        theResult = 0x1d6;
        break;
    case kTechEpochAtomicWW1:
    case kTechEpochAtomicWW2:
    case kTechEpochAtomicModern:
        theResult = 0x1d7;
        break;
    case kTechEpochDigital:
    case kTechEpochNano:
        theResult = 0x1d8;
        break;
    // DEVIATION (AoC as a mod): Art of Conquest's space epoch (none in Empire Earth's tech tree), when the unit class
    // table holds its class
    case kTechEpochSpace:
        theResult = EEHeldSpaceClass(0x2fe);
        break;
    }
    return theResult;
}

// FUNCTION: EXE 0x47005a
// Returns the latest current epoch among the human players (0 with none)
long EECPCivilizationManager::GetMaxEpoch()
{
    long theMax = 0;
    for (unsigned long i = 1; i < gWorld.mNumPlayers; i++) {
        EEPlayer* thePlayer = gWorld.mPlayers[i];
        if (!thePlayer->IsHuman())
            continue;
        EETechTree* theTree = thePlayer->mTechnologies;
        if (theTree == NULL)
            continue;
        long theEpoch = theTree->mCurrentEpoch;
        if (theMax > theEpoch)
            theEpoch = theMax;
        theMax = theEpoch;
    }
    return theMax;
}

// FUNCTION: EXE 0x4700a9
// Returns true when some human player is in a later epoch than this player
bool EECPCivilizationManager::IsBehindInEpoch()
{
    EETechTree* theTree = this->mPlayer->mTechnologies;
    bool theResult = false;
    if (theTree != NULL) {
        long theEpoch = theTree->mCurrentEpoch;
        theResult = this->GetMaxEpoch() > theEpoch;
    }
    return theResult;
}

// FUNCTION: EXE 0x4700cb
// Reads the sub-managers and the epoch, building-count and garrison state from a saved game (garrison and fortress
// as unit ids until Restore); returns the first read error
long EECPCivilizationManager::Load(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& inFile)
{
    std::vector<EETileCoordinate> theUnused;
    unsigned long theID;
    long theResult = this->mResourceManager->Load(inMajorVersion, inMinorVersion, inFile);
    if (theResult == kErrorOK)
        theResult = this->mBuildManager->Load(inMajorVersion, inMinorVersion, inFile);
    if (theResult == kErrorOK)
        theResult = this->mResearchManager->Load(inMajorVersion, inMinorVersion, inFile);
    if (theResult == kErrorOK)
        theResult = this->mUnitManager->Load(inMajorVersion, inMinorVersion, inFile);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mFirstUpdateDone);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mEpochResearchRequested);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mB7B);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mAdvancingEpoch);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mNextEpochAdvanceTime);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mScheduleEpochAdvance);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mLastCountCheck);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mBuildingCountsChecked);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mEpochAdvanceEnabled);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mBuildingCountsEnabled);
    if (theResult == kErrorOK) {
        theResult = inFile.Read(theID);
        this->mGarrison = reinterpret_cast<EEComplexUnit*>(theID);
    }
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mNextGarrisonTime);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mNextMoraleBuildingTime);
    if (theResult == kErrorOK)
        theResult = this->mWallManager->Load(inMajorVersion, inMinorVersion, inFile);
    if (theResult == kErrorOK) {
        theResult = inFile.Read(theID);
        this->mFortress = reinterpret_cast<EEComplexUnit*>(theID);
    }
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mNextFortressTime);
    if (theResult == kErrorOK)
        theResult = inFile.Read(this->mMoraleBuildingsEnabled);
    return theResult;
}

// FUNCTION: EXE 0x4702b6
// Returns true when inAmount is below the player's cap for the resource
bool EECPCivilizationManager::IsBelowResourceCap(long inResource, long inAmount)
{
    return inAmount < this->mPlayer->mResourceCaps[inResource];
}

// FUNCTION: EXE 0x4702d4
// Releases a swapped garrison or fortress (re-requesting the garrison's citizens on island maps), then passes the
// swaps to the resource and wall managers
// DEVIATION (AoC as a mod): Art of Conquest's text, in both games (Empire Earth.exe 0x46d6ad)
void EECPCivilizationManager::UnitsSwapped(std::vector<EEPUnitSwap>& inSwaps)
{
    if (this->mGarrison != NULL || this->mFortress != NULL) {
        EEMap* theMap = gWorld.mMap;
        // DEVIATION (AoC as a mod): a planets map (the map characteristic PlanetsMap) as an island map
        bool theFlag;
        if (theMap != NULL && ((theMap->mMapCharacteristics & kRMMapIslandMap) == kRMMapIslandMap || (theMap->mMapCharacteristics & kRMMapPlanetsMap) == kRMMapPlanetsMap))
            theFlag = true;
        else
            theFlag = false;
        for (std::vector<EEPUnitSwap>::iterator it = inSwaps.begin(); it != inSwaps.end(); it++) {
            if (this->mGarrison == it->mOld) {
                this->ReleaseGarrison();
                // DEVIATION (AoC as a mod): a planets map (the map characteristic PlanetsMap) as an island map
                if (theFlag) {
                    long theCount = it->mOld->mUnitClass->mGarrisonCapacity;
                    this->mUnitManager->RequestUnits(0x20, theCount, 0, gContinentManager.GetContinentID(it->mOld));
                }
                break;
            }
            if (this->mFortress == it->mOld) {
                this->ReleaseFortress();
                break;
            }
        }
    }
    this->mResourceManager->UnitsSwapped(inSwaps);
    this->mWallManager->UnitsSwapped(inSwaps);
}

// FUNCTION: EXE 0x47037c
// Resets the build, resource, unit and wall managers, replaces unaffordable research and clears the epoch flags
void EECPCivilizationManager::Reset()
{
    this->mBuildManager->Reset();
    this->mResearchManager->ReplaceUnaffordable();
    this->mResourceManager->Reset();
    this->mUnitManager->Reset();
    this->mWallManager->Reset();
    this->mEpochResearchRequested = this->mB7B = this->mAdvancingEpoch = false;
}

static const float kCMRepairHealthRatio = 0.8f;   // 0x43c060 (a unit-local const: not the pooled 0.8f)

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46d77d
// Sends idle citizens to repair buildings below 80% hit points (not farms or volcanoes), nearest worker of the
// building's continent first; a gate chain is repaired from its nearer end
// DEVIATION (AoC as a mod): opened for override: an expansion's computer player chooses its repairers by its own reach
// test (Art of Conquest: connected continents, with its own worker test)
EE_OVERRIDABLE(ai)
void EECPCivilizationManager::RepairBuildings()
{
    std::vector<EEComplexUnit*> theWorkers;
    std::vector<EEComplexUnit*> theDamaged;
    EEUnit* theUnit = this->mPlayer->mFirstUnit;
    theDamaged = this->mRepairing;
    for (; theUnit != NULL; theUnit = static_cast<EEUnit*>(theUnit->mNext)) {
        EEUnitClass* theClass = theUnit->GetUnitClass();
        if (!theClass->IsLandBuilding() || theUnit->mTileNode == NULL)
            continue;
        EEComplexUnit* theComplex = theUnit->mComplexUnit;
        if ((theComplex->mIsBuilt || theComplex->mNumBuilders == 0)
            && (float)theUnit->mHitPoints / theUnit->mStats->mMaxHitPoints < kCMRepairHealthRatio && theComplex->mPreviousPart == NULL
            && theClass->mUnitType != kUnitTypeVolcano && !theClass->HasRole(kUnitRoleFarm)   // DEVIATION (AoC as a mod): the role farm (the original named the unit types)
            && (!theClass->mIsWall || theUnit->mHitPoints > 1)
            && std::find(theDamaged.begin(), theDamaged.end(), theComplex) == theDamaged.end())
            theDamaged.push_back(theComplex);
    }
    unsigned long theCount = theDamaged.size();
    if (theCount == 0)
        return;
    this->mUnitManager->GetIdleCitizens(theWorkers);
    if (theWorkers.size() <= 0)
        return;
    for (unsigned long i = 0; i < theCount; i++) {
        if (theWorkers.size() <= 0)
            break;
        EEComplexUnit* theTarget = theDamaged[i];
        USort(theWorkers.begin(), theWorkers.end(), EECPUnitDistanceLess(theTarget->mTileX, theTarget->GetTileY()));
        std::vector<EEComplexUnit*>::iterator theWorker = theWorkers.begin();
        if (theTarget->GetUnitClass()->mUnitType != kUnitTypeDock && theTarget->GetUnitClass()->mUnitType != kUnitTypeNavyYard)
            theWorker = std::find_if(theWorkers.begin(), theWorkers.end(), EECPCMSameContinent(theTarget->GetTile()));
        if (theWorker == theWorkers.end())
            continue;
        EEComplexUnit* theRepairer = *theWorker;
        theWorkers.erase(theWorker);
        EEUCGate* theGate = dynamic_cast<EEUCGate*>(theTarget->GetUnitClass());
        if (theGate != NULL && theTarget->mPreviousPart == NULL && theTarget->mNextPart != NULL) {
            float theDistance = theRepairer->DistanceSquaredTo(theGate->GetLastLinkedCarrier(theTarget));
            if (theRepairer->DistanceSquaredTo(theGate->GetLastLinked(theTarget)) > theDistance)
                theTarget = theGate->GetLastLinkedCarrier(theTarget);
            else
                theTarget = theGate->GetLastLinked(theTarget);
        }
        theRepairer->SetGoal(new EEUGBuildRepair(this->mPlayer, theTarget, true), 1, 0);
        theRepairer->GetUnitClass()->ActionChanged(theRepairer);
        std::vector<EEComplexUnit*>::iterator theFound = std::find(this->mRepairing.begin(), this->mRepairing.end(), theTarget);
        if (theFound != this->mRepairing.end())
            this->mRepairing.erase(theFound);
    }
}
#endif   // EE_AOC

// FUNCTION: EXE 0x470765
// Restores the sub-managers after loading, recounts the player's units, turns saved delays back into game times and
// the garrison/fortress ids into referenced units; returns the first error
long EECPCivilizationManager::Restore(unsigned long inMajorVersion, unsigned long inMinorVersion)
{
    long theResult = this->mBuildManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK)
        theResult = this->mUnitManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK)
        theResult = this->mResourceManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK)
        theResult = this->mResearchManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK)
        theResult = this->mWallManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK) {
        for (EEUnit* theUnit = this->mPlayer->mFirstUnit; theUnit != NULL; theUnit = static_cast<EEUnit*>(theUnit->mNext)) {
            if (!theUnit->IsPathMarker())
                this->AdjustUnitCount(theUnit->mUnitClass->mUnitType, 1);
        }
        if (this->mNextEpochAdvanceTime > 4000000000) {
            this->mAdvancingEpoch = false;
            this->mScheduleEpochAdvance = true;
        } else
            this->mNextEpochAdvanceTime += gPhysics->mGameTime;
        unsigned long theID = USavedID(this->mGarrison);
        this->mGarrison = NULL;
        if (!UIsNone32(theID)) {
            EEComplexUnit* theGarrison = dynamic_cast<EEComplexUnit*>(gWorld.GetUnit(theID));
            if (theGarrison != NULL) {
                this->mGarrison = theGarrison;
                theGarrison->Reference();
            }
        }
        theID = USavedID(this->mFortress);
        this->mFortress = NULL;
        if (!UIsNone32(theID)) {
            EEComplexUnit* theFortress = dynamic_cast<EEComplexUnit*>(gWorld.GetUnit(theID));
            if (theFortress != NULL) {
                this->mFortress = theFortress;
                theFortress->Reference();
            }
        }
        this->mNextGarrisonTime = static_cast<uint32_t>(this->mNextGarrisonTime + gPhysics->mGameTime);
        this->mNextMoraleBuildingTime = static_cast<uint32_t>(this->mNextMoraleBuildingTime + gPhysics->mGameTime);
        this->mNextFortressTime = static_cast<uint32_t>(this->mNextFortressTime + gPhysics->mGameTime);
    }
    return theResult;
}

// FUNCTION: EXE 0x4708c9
// Returns true for waypoint and path point units
bool EEUnit::IsPathMarker()
{
    return this->mUnitClass->mUnitType == kUnitTypeWaypoint || this->mUnitClass->mUnitType == kUnitTypePathPoint;
}

// FUNCTION: EXE 0x4708e7
// Writes the sub-managers and the manager's state (times relative to now, garrison/fortress as unit ids or -1) to
// the saved game, marking the building counts checked; returns the first write error
long EECPCivilizationManager::Save(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& outFile)
{
    long theResult = this->mResourceManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult != kErrorOK)
        return theResult;
    theResult = this->mBuildManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult != kErrorOK)
        return theResult;
    theResult = this->mResearchManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult != kErrorOK)
        return theResult;
    theResult = this->mUnitManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mFirstUpdateDone);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mEpochResearchRequested);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mB7B);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mAdvancingEpoch);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mNextEpochAdvanceTime - gPhysics->mGameTime);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mScheduleEpochAdvance);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mLastCountCheck);
    if (theResult != kErrorOK)
        return theResult;
    this->mBuildingCountsChecked = true;
    theResult = outFile.Write(this->mBuildingCountsChecked);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mEpochAdvanceEnabled);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mBuildingCountsEnabled);
    if (theResult != kErrorOK)
        return theResult;
    unsigned long theID = this->mGarrison != NULL ? this->mGarrison->GetUnitID() : (unsigned long)-1;
    theResult = outFile.Write(theID);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mNextGarrisonTime - gPhysics->mGameTime);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mNextMoraleBuildingTime - gPhysics->mGameTime);
    if (theResult != kErrorOK)
        return theResult;
    theResult = this->mWallManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult != kErrorOK)
        return theResult;
    theID = this->mFortress != NULL ? this->mFortress->GetUnitID() : (unsigned long)-1;
    theResult = outFile.Write(theID);
    if (theResult != kErrorOK)
        return theResult;
    theResult = outFile.Write(this->mNextFortressTime - gPhysics->mGameTime);
    if (theResult != kErrorOK)
        return theResult;
    return outFile.Write(this->mMoraleBuildingsEnabled);
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46de8c
// Sets the next epoch advance time: inTime itself when inActual, else a random delay from the player's epoch
// frequency, lengthened when ahead of the humans and shortened when behind
// port: theMinimum, theMaximum are doubles: the original keeps them on the x87 stack, unrounded
// DEVIATION (AoC as a mod): opened for override: an expansion's computer player paces its epochs its own way (Art of
// Conquest: a quarter of the delay from 3 epochs behind)
EE_OVERRIDABLE(ai)
void EECPCivilizationManager::SetNextEpochAdvanceTime(unsigned long inTime, bool inActual)
{
    // behaviour record 94 (0x4e6118 + 94 * 0x38 + 0x30 = 0x4e75d8: dbcpbehavior.dat's epoch advance scale; the
    // same absolute-address read as WorkOutPopulation's records 92/93 at 0x4e7568/0x4e75a0)
    float theScale = gCPBehaviors[kCPBehaviorEpochAdvanceTimeScale].mFloatValue;
    long theEpoch = this->mPlayer->mTechnologies->mCurrentEpoch;
    if (inActual) {
        this->mNextEpochAdvanceTime = inTime;
        ESDebugOut("EECPCivilizationManager::SetNextEpochAdvanceTime  setting actual next epoch advance time to %ld\n",
            inTime);
    } else {
        double theMinimum = this->mPlayer->GetEpochFrequencyMin();
        double theMaximum = this->mPlayer->GetEpochFrequencyMax();
        float theMinutes = gPhysics->GetRandom(theMinimum, theMaximum);
        theMinutes = this->mPlayer->GetEpochFrequencyModifier() * theMinutes;
        if (!this->mPlayer->mIgnoreOthers) {
            long theMax = this->GetMaxEpoch();
            if (theEpoch > theMax)
                theMinutes = theMinutes * theScale;
            else if (theEpoch < theMax)
                theMinutes = theMinutes / theScale;
        }
        long theDelay = UMFloatToLong(theMinutes * 60000.0f);
        this->mNextEpochAdvanceTime = inTime + theDelay;
        ESDebugOut("EECPCivilizationManager::SetNextEpochAdvanceTime  setting next epoch advance time to %ld (%f)\n",
            this->mNextEpochAdvanceTime, (double)theMinutes);
    }
}
#endif   // EE_AOC

// FUNCTION: EXE 0x470bf6
// Sends every citizen bound for the garrison centre back to idle and drops the garrison
void EECPCivilizationManager::ReleaseGarrison()
{
    unsigned long i = 0;
    std::vector<EEComplexUnit*> theUnits;
    this->mUnitManager->GetCitizens(theUnits);
    unsigned long theCount = theUnits.size();
    for (; i < theCount; i++) {
        EEComplexUnit* theUnit = theUnits[i];
        EEUGLoadGarrison* theGoal = dynamic_cast<EEUGLoadGarrison*>(theUnit->GetLoadGoal());
        if (theGoal == NULL || theGoal->mContainer != this->mGarrison)
            continue;
        theUnit->ClearGoalQueue(0);
        theUnit->StartAction(kActionIdle);
        theUnit->mUnitClass->ActionChanged(theUnit);
    }
    this->mGarrison->Dereference();
    this->mGarrison = NULL;
}

// FUNCTION: EXE 0x470c9d
// Sends every citizen bound for the fortress town centre back to idle and drops the fortress
void EECPCivilizationManager::ReleaseFortress()
{
    unsigned long i = 0;
    std::vector<EEComplexUnit*> theUnits;
    this->mUnitManager->GetCitizens(theUnits);
    unsigned long theCount = theUnits.size();
    for (; i < theCount; i++) {
        EEComplexUnit* theUnit = theUnits[i];
        EEUGLoadGarrison* theGoal = dynamic_cast<EEUGLoadGarrison*>(theUnit->GetLoadGoal());
        if (theGoal == NULL || theGoal->mContainer != this->mFortress)
            continue;
        theUnit->ClearGoalQueue(0);
        theUnit->StartAction(kActionIdle);
        theUnit->mUnitClass->ActionChanged(theUnit);
    }
    this->mFortress->Dereference();
    this->mFortress = NULL;
}

// FUNCTION: EXE 0x470d44
// Registers a new unit with the unit manager and building counts; a new citizen heads for the garrison or fortress
// (a random one when both exist), and buildings and walls go to the wall manager
void EECPCivilizationManager::UnitAdded(EEComplexUnit* inUnit)
{
    std::vector<EEComplexUnit*> theGarrison;
    EEComplexUnit* theUnit = inUnit->mComplexUnit;
    if (inUnit->mHitPoints > 0)
        this->mUnitManager->UnitAdded(inUnit, 0);
    if (!inUnit->IsPathMarker())
        this->AdjustUnitCount(inUnit->mUnitClass->mUnitType, 1);
    if (inUnit->mUnitClass->mCategory == kUnitCategoryLandCitizen && (this->mGarrison != NULL || this->mFortress != NULL)) {
        EEComplexUnit* theContainer;
        if (this->mGarrison != NULL && this->mFortress != NULL)
            theContainer = gPhysics->mRandom.Generate() > 0.5f ? this->mFortress : this->mGarrison;
        else
            theContainer = this->mGarrison != NULL ? this->mGarrison : this->mFortress;
        EEUGLoadGarrison* theGoal = dynamic_cast<EEUGLoadGarrison*>(theContainer->GetLoadGoal());
        if (theGoal == NULL) {
            theGarrison.push_back(theUnit);
            theGoal = new EEUGLoadGarrison(theContainer, theGarrison, true);
            theContainer->SetGoal(theGoal, 0, 0);
            theContainer->StartAction(kActionWaitForGarrisonCost);
            theContainer->mUnitClass->ActionChanged(theContainer);
        } else
            theGoal->AddUnit(theUnit);
        theUnit->ClearGoalQueue(0);
        theUnit->SetGoal(theGoal->Clone(), 0, 0);
        theUnit->StartAction(kActionPrepareToMove);
        theUnit->mUnitClass->ActionChanged(theUnit);
    }
    if (inUnit->mUnitClass->IsLandBuilding() || (inUnit->mUnitClass->mIsWall && !inUnit->mUnitClass->mIsTower))
        this->mWallManager->UnitAdded(inUnit);
}

// FUNCTION: EXE 0x470ed1
// Removes a lost unit from the unit manager, the resource manager (citizens), the building counts and the wall
// manager (buildings and walls)
void EECPCivilizationManager::UnitLost(EEComplexUnit* inUnit, bool inSwapped)
{
    this->mUnitManager->UnitLost(inUnit);
    if (inUnit->mUnitClass->mUnitType == kUnitTypeCitizen || inUnit->mUnitClass->mUnitType == kUnitTypeFemaleCitizen)
        this->mResourceManager->CitizenLost(inUnit->mComplexUnit);
    if (!inUnit->IsPathMarker())
        this->AdjustUnitCount(inUnit->mUnitClass->mUnitType, -1);
    if (inUnit->mUnitClass->IsLandBuilding() || (inUnit->mUnitClass->mIsWall && !inUnit->mUnitClass->mIsTower))
        this->mWallManager->UnitLost(inUnit, inSwapped);
}

// FUNCTION: EXE 0x470f52
// Runs the civilization each tick: first-update requests, the sub-managers, epoch advance, building counts every
// 30 s, repairs every 31 s, garrison and fortress choice, and a morale house every 59 s
void EECPCivilizationManager::Update(unsigned long inTime)
{
    UWideString theString1;
    UWideString theString2;
    EEGameOptions theOptions;
    EETechTree* theTree = this->mPlayer->mTechnologies;
    if (!this->mFirstUpdateDone) {
        // DEVIATION (AoC as a mod): the technology the computer player goes for first is the one a running mod's data
        // says (a technology's own number computer_first_goal, ee/EEModOwnNumbers.h), else each game's retail one:
        // the one exe compiled Empire Earth's Time Machine under the mod, where Art of Conquest's is its Future
        // Research Sentinel, which its mod's data now names
        long theFirstGoal = EE_AOC_VALUE(kTechTimeMachine, kTechFutureResearchSentinel);
        EEModFirstOwnNumberKey(kModTechComputerFirstGoal, theFirstGoal);
        EETechTreeNode* theNode = theTree->Get(theFirstGoal);
        if (theNode != NULL) {
            if (theNode->mData->mMakesUnit) {
                EEUnitClass* theClass = gUnitClassTable[theNode->mData->mUnitClass];
                if (theClass != NULL) {
                    if (theClass->IsLandBuilding())
                        this->mBuildManager->QueueBuilding(theNode->mData->mUnitClass, 0, 0);
                    else
                        this->mUnitManager->RequestUnits(theNode->mData->mUnitClass, 1, 0, 0);
                }
            } else
                this->mResearchManager->ResearchUnitClass(theFirstGoal);
        }
        if (theTree != NULL) {
            EETechTreeNode* theCenter = theTree->Get(gUnitClassTable[kUnitTypeCitizen] ? gUnitClassTable[kUnitTypeCitizen]->mTechnology : 100000);
            this->mResourceManager->AddCosts(theCenter, this->mUnitManager->GetWantedCitizens());
        }
        this->mFirstUpdateDone = true;
    }
    if (this->mScheduleEpochAdvance) {
        this->SetNextEpochAdvanceTime(inTime, false);
        this->mScheduleEpochAdvance = false;
    }
    this->mUnitManager->Update(inTime);
    this->mResourceManager->Update(inTime);
    this->mBuildManager->Update(inTime);
    this->mResearchManager->Update(inTime);
    this->mWallManager->Update(inTime);
    if (!this->mAdvancingEpoch && (this->mBuildManager->HasLaterEpochRequests() || this->mResearchManager->HasLaterEpochIDs() || this->mUnitManager->HasLaterEpochRequests()
            || this->IsBehindInEpoch()))
        this->AttemptEpochAdvance(inTime);
    if (this->mBuildingCountsChecked) {
        this->mBuildingCountsChecked = false;
        this->mLastCountCheck = inTime;
    } else if (this->mLastCountCheck == 0 || inTime - this->mLastCountCheck > 30000) {
        ESDebugOut("EECPCivilizationManager::Update:  checking building counts at time %ld\n", inTime);
        this->CheckBuildingCounts();
    }
    if (this->mPlayer->mCanBuild && inTime >= this->mNextRepairTime) {
        this->RepairBuildings();
        this->mNextRepairTime = inTime + 31000;
    }
    if (this->mPlayer->mCanBuild) {
        if (inTime >= this->mNextGarrisonTime) {
            if (this->mNextGarrisonTime > 0)
                this->ChooseGarrison();
            this->mNextGarrisonTime = inTime + this->mPlayer->mTownCenterUpgradeTimer * 60000;
        }
        if (this->mPlayer->mCanBuild && inTime >= this->mNextFortressTime) {
            if (this->mNextFortressTime > 0)
                this->ChooseFortress();
            this->mNextFortressTime = inTime + this->mPlayer->mCapitolUpgradeTimer * 60000;
        }
    }
    if (!this->mMoraleBuildingsEnabled || !(inTime >= this->mNextMoraleBuildingTime))
        return;
    if (this->mNextMoraleBuildingTime > 0)
        this->QueueMoraleBuilding();
    this->mNextMoraleBuildingTime = inTime + 59000;
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/AI Thread/EECPCivilizationManager.cpp
// FUNCTION: EE 0x46e51e
// Picks a random settlement of the town centre's continent to garrison (on island maps one with enough available
// citizens on its own continent) when none is held and no citizen is requested, then fills it if there are enough
// workers or it can afford the citizens
// DEVIATION (AoC as a mod): opened for override: an expansion's computer player picks the settlement to garrison by its
// own reach rule (Art of Conquest: continents its citizens connect, a planets map as an island map)
EE_OVERRIDABLE(ai)
void EECPCivilizationManager::ChooseGarrison()
{
    std::vector<EEComplexUnit*> theUnits;
    std::vector<EEComplexUnit*> theCandidates;
    EETechTree* theTree = this->mPlayer->mTechnologies;
    U2DPoint<long> theTile = this->mBuildManager->mTownCenterTile;
    EEMap* theMap = gWorld.mMap;
    if (theTile.mX == -10000 || theTile.mY == -10000)
        return;
    EEAIContinent* theContinent = gContinentManager.GetContinentAt(theTile.mX, theTile.mY);
    EETechTreeNode* theNode = theTree->Get(gUnitClassTable[kUnitTypeCitizen] ? gUnitClassTable[kUnitTypeCitizen]->mTechnology : 100000);
    if (this->mGarrison != NULL && this->mGarrison->mHitPoints <= 0)
        this->ReleaseGarrison();
    if (this->mGarrison != NULL || this->mUnitManager->IsRequested(0x20) || this->mUnitManager->IsRequested(0x1e0))
        return;
    if (theMap != NULL && (theMap->mMapCharacteristics & kRMMapIslandMap) == kRMMapIslandMap) {
        for (unsigned long i = 0; i < this->mPlayer->GetNumResourceCenters() && this->mGarrison == NULL; i++) {
            EEComplexUnit* theCenter = this->mPlayer->GetResourceCenter(i)->mUnit;
            if (theCenter == NULL || theCenter->mUnitClass->mUnitType != kUnitTypeSettlement || theCenter->HasEffect(7))
                continue;
            this->mUnitManager->GetCitizens(theUnits);
            std::vector<EEComplexUnit*>::iterator it = theUnits.begin();
            while (it != theUnits.end()) {
                if (this->mUnitManager->IsCitizenAvailable(*it)
                    && gContinentManager.GetContinentAt(*it) == gContinentManager.GetContinentAt(theCenter))
                    it++;
                else
                    it = theUnits.erase(it);
            }
            if (theUnits.size() >= (unsigned long)(theCenter->mUnitClass->mGarrisonCapacity - theCenter->mGarrisonCount))
                theCandidates.push_back(theCenter);
        }
    } else {
        for (unsigned long j = 0; j < this->mPlayer->GetNumResourceCenters() && this->mGarrison == NULL; j++) {
            EEComplexUnit* theCenter = this->mPlayer->GetResourceCenter(j)->mUnit;
            if (theCenter != NULL && theCenter->mUnitClass->mUnitType == kUnitTypeSettlement && !theCenter->HasEffect(7)
                && gContinentManager.GetContinentAt(theCenter) == theContinent)
                theCandidates.push_back(theCenter);
        }
    }
    if (theCandidates.size() <= 0)
        return;
    EEComplexUnit* theCenter = theCandidates[gPhysics->Fn82D66(theCandidates)];
    if (theCenter == NULL)
        return;
    unsigned long theRoom = theCenter->mUnitClass->mGarrisonCapacity - theCenter->mGarrisonCount;
    unsigned long theNeeded = UMFloatToLong(theRoom * 2.5f);
    if (!(this->mUnitManager->GetNumWorkers() >= theNeeded) && !this->mPlayer->CanAfford(theNode, 0x29, theRoom))
        return;
    this->mGarrison = theCenter;
    theCenter->Reference();
    this->FillGarrison(this->mGarrison);
}
#endif   // EE_AOC

// FUNCTION: EXE 0x4714c2
// Picks a random town centre as the fortress when none is held and no citizen is requested, then fills it if there
// are enough workers or it can afford the citizens
void EECPCivilizationManager::ChooseFortress()
{
    std::vector<EEComplexUnit*> theCandidates;
    EETechTree* theTree = this->mPlayer->mTechnologies;
    U2DPoint<long> theTile = this->mBuildManager->mTownCenterTile;
    if (theTile.mX == -10000 || theTile.mY == -10000)
        return;
    EETechTreeNode* theNode = theTree->Get(gUnitClassTable[kUnitTypeCitizen] ? gUnitClassTable[kUnitTypeCitizen]->mTechnology : 100000);
    if (this->mFortress != NULL && this->mFortress->mHitPoints <= 0)
        this->ReleaseFortress();
    if (this->mFortress != NULL || this->mUnitManager->IsRequested(0x20) || this->mUnitManager->IsRequested(0x1e0))
        return;
    for (unsigned long i = 0; i < this->mPlayer->GetNumResourceCenters() && this->mFortress == NULL; i++) {
        EEComplexUnit* theCenter = this->mPlayer->GetResourceCenter(i)->mUnit;
        if (theCenter != NULL && theCenter->mUnitClass->mUnitType == kUnitTypeTownCenter)
            theCandidates.push_back(theCenter);
    }
    if (theCandidates.size() <= 0)
        return;
    EEComplexUnit* theCenter = theCandidates[gPhysics->Fn82D66(theCandidates)];
    if (theCenter == NULL)
        return;
    unsigned long theRoom = theCenter->mUnitClass->mGarrisonCapacity - theCenter->mGarrisonCount;
    unsigned long theNeeded = UMFloatToLong(theRoom * 2.5f);
    if (!(this->mUnitManager->GetNumWorkers() >= theNeeded) && !this->mPlayer->CanAfford(theNode, 0x23, theRoom))
        return;
    this->mFortress = theCenter;
    theCenter->Reference();
    this->FillGarrison(this->mFortress);
}

// TEMPLATE: EXE 0x471663
// TEMPLATE: EXE 0x47168b
// TEMPLATE: EXE 0x47176f
// TEMPLATE: EXE 0x4717f5
// TEMPLATE: EXE 0x471828
// TEMPLATE: EXE 0x471930
// TEMPLATE: EXE 0x4719e1
// TEMPLATE: EXE 0x471a25
// TEMPLATE: EXE 0x471a72
// TEMPLATE: EXE 0x471acf
// TEMPLATE: EXE 0x471b02
// TEMPLATE: EXE 0x471b7c
// TEMPLATE: EXE 0x471bec
// TEMPLATE: EXE 0x471c3b
