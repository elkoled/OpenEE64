// Art of Conquest's functions of Empire Earth/AI Thread/EEComputerPlayer.cpp (tools/game_switch.py):
// the computer player plays in space too
#include <windows.h>
#include <vector>
#include <deque>
#include <map>
#include <algorithm>
#include <math.h>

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
#include "lle/U2DPoint.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "lle/USingleton.h"

#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEAIRandom.h"
#include "ee/EEPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPResearchManager.h"
#include "ee/EECPWallManager.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPDiplomacyManager.h"
#include "ee/EECPPlayerInteractionManager.h"
#include "ee/EECPUMGatherUnitsScreenBase.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPExplorationManager.h"
#include "ee/EECPPersonnel.h"
#include "ee/EECPDefenseCommander.h"
#include "ee/EECPBuildManager.h"
#include "ee/EEAIFOUnitsToKillScoringBase.h"
#include <EEAIFunctionObjects.h>
#include "ee/EECalamityManager.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EECPUnitTileDistanceLess.h"
#include "ee/EETeam.h"
#include "ee/EEVictoryCondition.h"
#include "ee/EEVCWonder.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIPathArea.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEGameOptions.h"
#include "ee/EECPBehavior.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
// The existing civilization-loader helper declared in EEAResetAllPlayerInfo.h (0x2806e7).
long EEApplyCivilizationFile(UString& ioName, EEPlayer* inPlayer);

// Orders resource centers by the distance of their centres from mCenter (0x2ceb4; the sort COMDATs 0x408ae.. take it
// by value: EETileDistanceLess's copy ctor). Unit-local (provisional name)
struct EECPCenterDistanceLess {
    EECPCenterDistanceLess(const U2DPoint<long>& inCenter) : mCenter(inCenter) {}
    long DistanceSquared(const EETileCoordinate& inTile) const;   // 0x8a3f (ICF)
    bool operator()(EECPResourceCenter* inFirst, EECPResourceCenter* inSecond) const;

    EETileCoordinate mCenter;
};

// FUNCTION: EXE 0x42df8c
// Picks a random sea unit type of the current epoch as the favorite and records it in the history
void EEComputerPlayer::ChooseFavoriteSeaType()
{
    std::map<long, std::vector<long>*> theClasses;
    std::map<long, std::vector<long>*>::iterator it;     // default-constructed after the map (_Ptr = 0)
    long theEpoch = this->mTechnologies->mCurrentEpoch;  // loaded before the screener's pushes
    this->GetScreenedTypesByLine(theClasses, EEAIFOFavoriteUnitScreener(this, false, false, true, false, theEpoch, 0));
    if (theClasses.size() > 0) {
        long theIndex = gPhysics->GetRandom(0L, (long)theClasses.size() - 1);
        it = theClasses.begin();
        for (long i = 0; i < theIndex; i++)
            ++it;
        long theRandom = gPhysics->GetRandom(0L, (long)it->second->size() - 1);
        this->mFavoriteSeaType = (*it->second)[theRandom];
        for (it = theClasses.begin(); it != theClasses.end(); ++it)
            delete it->second;
    }
    this->mFavoriteTypeHistory.push_back(std::make_pair(this->mFavoriteSeaType, this->mTechnologies->mCurrentEpoch));
}

// FUNCTION: EXE 0x42e0b8
// Picks a random space unit type of the current epoch as the favorite and records it in the history
void EEComputerPlayer::ChooseFavoriteSpaceType()
{
    std::map<long, std::vector<long>*> theClasses;
    std::map<long, std::vector<long>*>::iterator it;     // default-constructed after the map (_Ptr = 0)
    long theEpoch = this->mTechnologies->mCurrentEpoch;  // loaded before the screener's pushes
    this->GetScreenedTypesByLine(theClasses, EEAIFOFavoriteUnitScreener(this, false, false, false, true, theEpoch, 0));
    if (theClasses.size() > 0) {
        long theIndex = gPhysics->GetRandom(0L, (long)theClasses.size() - 1);
        it = theClasses.begin();
        for (long i = 0; i < theIndex; i++)
            ++it;
        long theRandom = gPhysics->GetRandom(0L, (long)it->second->size() - 1);
        this->mFavoriteSpaceType = (*it->second)[theRandom];
        for (it = theClasses.begin(); it != theClasses.end(); ++it)
            delete it->second;
    }
    this->mFavoriteTypeHistory.push_back(std::make_pair(this->mFavoriteSpaceType, this->mTechnologies->mCurrentEpoch));
}

// FUNCTION: EXE 0x42e2a3
// Rebuilds the resource centers around nearby nature resources, sorts them by distance from the town center,
// puts the town center first, activates the ones in range (and connected on water maps) and sets fishing use
void EEComputerPlayer::Regroup()
{
    std::vector<EEUnit*> theUnits;
    U2DPoint<long> theTown;
    EETileCoordinate theCenter;
    theCenter.mX = 0;
    theCenter.mY = 0;
    std::vector<EEUnit*> theUnused;
    long theRange = this->mDropOffDistance;
    EEMap* theMap = gWorld.mMap;
    long theCount = 0;
    bool theWaterMap;
    if (theMap != NULL && ((theMap->mMapCharacteristics & kRMMapIslandMap) == kRMMapIslandMap || (theMap->mMapCharacteristics & kRMMapPlanetsMap) == kRMMapPlanetsMap))
        theWaterMap = true;
    else
        theWaterMap = false;
    theTown.mX = this->mCivilizationManager->mBuildManager->mTownCenterTile.mX;
    theTown.mY = this->mCivilizationManager->mBuildManager->mTownCenterTile.mY;
    if (gWorld.mPlayers[0] != NULL && theTown.mX != -10000 && theTown.mY != -10000) {
        this->GetObjectsToGroup(theUnits, theCount);
        unsigned long theNumUnits;
        unsigned long i;
        for (i = 0, theNumUnits = theUnits.size(); i < theNumUnits; i++) {
            EEUnit* theUnit = theUnits[i];
            bool theFound = false;
            unsigned long theNumCenters;
            unsigned long j;
            for (j = 0, theNumCenters = this->mResourceCenters.size(); j < theNumCenters && !theFound; j++) {
                if (this->mResourceCenters[j]->IsWithinRadius(theUnit)) {
                    this->mResourceCenters[j]->AddUnit(theUnit);
                    theFound = true;
                }
            }
            if (!theFound) {
                EECPResourceCenter* theNewCenter = new EECPResourceCenter(this, theUnit);
                this->mResourceCenters.push_back(theNewCenter);
            }
        }
        USort(this->mResourceCenters.begin(), this->mResourceCenters.end(), EECPCenterDistanceLess(theTown));
        std::deque<EEComplexUnit*>* theTownCenters = this->mCivilizationManager->mUnitManager->GetUnits(0x29);
        if (theTownCenters != NULL && theTownCenters->size() != 0) {
            EEComplexUnit* theTownCenter = *theTownCenters->begin();
            if (theTownCenter != NULL) {
                bool theNew = this->mResourceCenters.size() == 0;
                if (!theNew) {
                    this->mResourceCenters[0]->AdoptDropSite(theTownCenter);
                    theNew = this->mResourceCenters[0]->mUnit != theTownCenter;
                }
                if (theNew) {
                    EECPResourceCenter* theNewCenter = new EECPResourceCenter(this, NULL);
                    theNewCenter->SetUnit(theTownCenter);
                    this->mResourceCenters.insert(this->mResourceCenters.begin(), theNewCenter);
                }
                this->mCivilizationManager->mWallManager->AddGates(theTownCenter);
            }
        }
        unsigned long theNumCenters;
        unsigned long k;
        long theRangeSquared = theRange * theRange;
        for (k = 0, theNumCenters = this->mResourceCenters.size(); k < theNumCenters; k++) {
            this->mResourceCenters[k]->GetCenter(theCenter);
            if (EETileDistanceLess(theTown).DistanceSquared(theCenter) < theRangeSquared * 36
                && (!theWaterMap || gContinentManager.AreConnected(gContinentManager.GetContinentAt(theCenter.mX, theCenter.mY),
                    gContinentManager.GetContinentAt(theTown.mX, theTown.mY), this->GetCitizenPassability())))
                this->mResourceCenters[k]->SetActive(true, 0);
            else
                this->mResourceCenters[k]->SetActive(false, 0);
        }
        this->mUsesFishing = (unsigned long)theCount >= 10 && theMap != NULL && (theMap->mMapCharacteristics & kRMMapIslandMap) == kRMMapIslandMap;
    }
}

// FUNCTION: EXE 0x42edff
// Collects nature's stone, gold, iron and forage resources reachable from the town center (all on water maps)
// into outUnits and counts the fish
// NEAR: the original passes one tile local to GetPathAreaAt (U2DPoint) and GetContinentAt (EETileCoordinate)
void EEComputerPlayer::GetObjectsToGroup(std::vector<EEUnit*>& outUnits, long& outCount)
{
    EEPlayer* theNature = gWorld.mPlayers[0];
    EETileCoordinate theTile;
    theTile.mX = 0;
    theTile.mY = 0;
    bool theAnyContinent;
    if (gWorld.GetMap() != NULL && ((gWorld.GetMap()->mMapCharacteristics & kRMMapIslandMap) == kRMMapIslandMap || (gWorld.GetMap()->mMapCharacteristics & kRMMapPlanetsMap) == kRMMapPlanetsMap))
        theAnyContinent = true;
    else
        theAnyContinent = false;
    theTile.mX = this->mCivilizationManager->mBuildManager->mTownCenterTile.GetX();
    theTile.mY = this->mCivilizationManager->mBuildManager->mTownCenterTile.GetY();
    outUnits.clear();
    outCount = 0;
    for (EEUnit* theUnit = theNature->mFirstUnit; theUnit != NULL; theUnit = static_cast<EEUnit*>(theUnit->mNext)) {
        if (theUnit->mResourceAmount > 0) {
            if (theUnit->mResourceType == kResourceStone || theUnit->mResourceType == kResourceGold || theUnit->mResourceType == kResourceIron || theUnit->GetUnitClass()->mUnitType == kUnitTypeResForageBush) {
                if (theAnyContinent)
                    outUnits.push_back(theUnit);
                else {
                    unsigned short theID = 0;
                    EEAIPathArea* theArea = gContinentManager.GetPathAreaAt(EETileLocation(theTile.GetX(), theTile.GetY()));
                    if (theArea != NULL)
                        theID = theArea->mID;
                    if (theID == this->GetObjectRegion(static_cast<EEComplexUnit*>(theUnit))
                        || gContinentManager.AreConnected(gContinentManager.GetContinentAt(theTile),
                            gContinentManager.GetContinentAt(theUnit), this->GetCitizenPassability()))
                        outUnits.push_back(theUnit);
                }
            } else if (theUnit->GetUnitClass()->mUnitType == kUnitTypeResFish)
                outCount++;
        }
    }
}

// FUNCTION: EXE 0x42f1c8
// Initialises the computer player: difficulty, default favourite unit types, timers and flags, every tuning
// value from the AI behaviour records, then creates the exploration, civilization, combat and other managers
// The tuning members come from the computer player behaviour records (gCPBehaviors, db\dbcpbehavior.dat:
// 0x4e6118 + 0x38 * index). As in the original, both the attack-frequency and the attack-delay bounds read
// record 19 (Attack Frequency Boundaries); record 21 (Attack Frequency Boundary) is only set by scenario effects
void EEComputerPlayer::Init()
{
    this->mDifficulty = gWorld.mLobbyOptions.mDifficulty;
    this->mLBD4 = 0;
    this->mFavoriteLandType = 20;
    this->mFavoriteSeaType = 242;
    this->mFavoriteAirType = 72;
    this->mFavoriteSpaceType = 730;
    this->mSeed = this->mPlayerID % 10;
    this->mNextAttackTime = 0;
    this->mCanAttack = true;
    this->mIsStarted = false;
    this->mLF24 = 0;
    this->mLCC8 = 0;
    this->mLCCC = 0;
    this->mLCD0 = 0;
    this->mLCD4 = 0;
    this->mNextEnableTime = 0;
    this->mIsEnableTimeSet = false;
    this->mLastDamagedTime = 0;
    this->mBuildingDamaged = false;
    this->mCitizenDamaged = false;
    this->mActive = true;
    this->mIgnoreOthers = false;
    this->mNextPopulationTime = 0;
    this->mPopulationCap = 0;
    this->mNextExpansionTime = 0;
    this->mNextIslandExpansionTime = 0;
    this->mUsesFishing = false;
    this->mAssistAlliesDelayEasy = gCPBehaviors[kCPBehaviorTroopsToAssistAllies].mIntValue1 * 60000;
    this->mAssistAlliesDelayMedium = gCPBehaviors[kCPBehaviorTroopsToAssistAllies].mIntValue2 * 60000;
    this->mAssistAlliesDelayHard = (long)gCPBehaviors[kCPBehaviorTroopsToAssistAllies].mFloatValue * 60000;
    this->mNavalUnitWeight = gCPBehaviors[kCPBehaviorNavalUnitWeight].mFloatValue;
    this->mAirUnitWeight = gCPBehaviors[kCPBehaviorAirUnitWeight].mFloatValue;
    this->mMaxFlameThrowers = gCPBehaviors[kCPBehaviorDesiredNumberOfFlameThrowers].mIntValue1;
    this->mUnitCostMedium = gCPBehaviors[kCPBehaviorUnitCostReductionMedium].mFloatValue;
    this->mCarrierMaxPerGroup = gCPBehaviors[kCPBehaviorCarrierUsage].mIntValue1;
    this->mCarrierPopPercentage = gCPBehaviors[kCPBehaviorCarrierUsage].mFloatValue;
    this->mCarrierChance = gCPBehaviors[kCPBehaviorCarrierUsage].mIntValue2 * 0.01f;
    this->mNumAirExplorers = gCPBehaviors[kCPBehaviorNumberOfAirExplorers].mIntValue1;
    this->mComputerAggression = gCPBehaviors[kCPBehaviorComputerVsComputerAggression].mFloatValue;
    this->mAttackEnemyChance = gCPBehaviors[kCPBehaviorAttackEnemy].mIntValue1;
    this->mAttackToClaimResourceChance = gCPBehaviors[kCPBehaviorAttackToClaimResource].mIntValue1;
    this->mAttackForRevengeChance = gCPBehaviors[kCPBehaviorAttackForRevenge].mIntValue1;
    this->mAttackGroupSizeMax = gCPBehaviors[kCPBehaviorAttackGroupSize].mIntValue2;
    this->mAttackGroupSizeMin = gCPBehaviors[kCPBehaviorAttackGroupSize].mIntValue1;
    this->mAttackFrequencyPerEpoch = gCPBehaviors[kCPBehaviorAttackFrequencyPerEpoch].mFloatValue;
    this->mAttackFrequencyModifierEasy = gCPBehaviors[kCPBehaviorAttackFrequencyModifier].mIntValue1;
    this->mAttackFrequencyModifierHard = gCPBehaviors[kCPBehaviorAttackFrequencyModifier].mIntValue2;
    this->mAttackFrequencyCeiling = gCPBehaviors[kCPBehaviorAttackFrequencyBoundaries].mIntValue2;
    this->mAttackFrequencyFloor = gCPBehaviors[kCPBehaviorAttackFrequencyBoundaries].mIntValue1;
    this->mAttackFrequencyMax = gCPBehaviors[kCPBehaviorAttackFrequency].mIntValue2;
    this->mAttackFrequencyMin = gCPBehaviors[kCPBehaviorAttackFrequency].mIntValue1;
    this->mInitialAttackDelayPerEpoch = gCPBehaviors[kCPBehaviorInitialAttackDelayPerEpoch].mIntValue1;
    this->mAttackDelayModifierEasy = gCPBehaviors[kCPBehaviorAttackDelayModifier].mIntValue1;
    this->mAttackDelayModifierHard = gCPBehaviors[kCPBehaviorAttackDelayModifier].mIntValue2;
    this->mAttackDelayCeiling = gCPBehaviors[kCPBehaviorAttackFrequencyBoundaries].mIntValue2;
    this->mAttackDelayFloor = gCPBehaviors[kCPBehaviorAttackFrequencyBoundaries].mIntValue1;
    this->mInitialAttackDelayMax = gCPBehaviors[kCPBehaviorInitialAttackDelay].mIntValue2;
    this->mInitialAttackDelayMin = gCPBehaviors[kCPBehaviorInitialAttackDelay].mIntValue1;
    this->mSpecializedUnitPercentage = gCPBehaviors[kCPBehaviorSpecializedUnitPercentage].mFloatValue;
    this->mAttackGroupModifierEasy = gCPBehaviors[kCPBehaviorAttackGroupModifier].mIntValue1;
    this->mAttackGroupModifierMedium = gCPBehaviors[kCPBehaviorAttackGroupModifier].mIntValue2;
    this->mAttackGroupModifierHard = (long)gCPBehaviors[kCPBehaviorAttackGroupModifier].mFloatValue;
    this->mRPSSelectionNonIslands = gCPBehaviors[kCPBehaviorRPSSelectionNonIslands].mFloatValue;
    this->mRPSSelectionIslands = gCPBehaviors[kCPBehaviorRPSSelectionIslands].mFloatValue;
    this->mSpecializedUnitChance = gCPBehaviors[kCPBehaviorSpecializedUnitSelectionChance].mFloatValue;
    this->mBonzaiAttackLevel = gCPBehaviors[kCPBehaviorBonzaiAttackLevel].mIntValue1;
    this->mDMEarlyAttackTime = gCPBehaviors[kCPBehaviorDMEarlyAttack].mIntValue2 * 60000;
    this->mDMEarlyAttackScale = gCPBehaviors[kCPBehaviorDMEarlyAttack].mIntValue1 * 0.01f;
    this->mTownGuardPercentage = gCPBehaviors[kCPBehaviorTownGuardPercentage].mFloatValue;
    this->mLD78 = gCPBehaviors[17].mIntValue1;
    this->mLD7C = gCPBehaviors[16].mIntValue1;
    this->mCitizenPercentage = gCPBehaviors[kCPBehaviorCitizenPercentage].mFloatValue;
    this->mUnitCostReductionEasy = gCPBehaviors[kCPBehaviorUnitCostReductionEasyAndHard].mIntValue1;
    this->mUnitCostReductionHard = gCPBehaviors[kCPBehaviorUnitCostReductionEasyAndHard].mIntValue2;
    this->mDefenseGroupSizeMax = gCPBehaviors[kCPBehaviorDefenseGroupSizeModifierPercentage].mIntValue2;
    this->mDefenseGroupSizeMin = gCPBehaviors[kCPBehaviorDefenseGroupSizeModifierPercentage].mIntValue1;
    this->mEpochFrequencyMax = gCPBehaviors[kCPBehaviorEpochFrequency].mIntValue2;
    this->mEpochFrequencyMin = gCPBehaviors[kCPBehaviorEpochFrequency].mIntValue1;
    this->mEpochCatchUpMax = gCPBehaviors[kCPBehaviorEpochCatchUp].mIntValue2;
    this->mEpochCatchUpMin = gCPBehaviors[kCPBehaviorEpochCatchUp].mIntValue1;
    this->mEpochCatchUpEasy = gCPBehaviors[kCPBehaviorEpochCatchUpModifier].mIntValue1 * 0.01f;
    this->mEpochCatchUpHard = gCPBehaviors[kCPBehaviorEpochCatchUpModifier].mIntValue2 * 0.01f;
    this->mEpochCatchUpDeathmatch = gCPBehaviors[kCPBehaviorEpochCatchUpModifier].mFloatValue * 0.01f;
    this->mEpochFrequencyModifierEasy = gCPBehaviors[kCPBehaviorEpochFrequencyModifier].mIntValue1;
    this->mEpochFrequencyModifierHard = gCPBehaviors[kCPBehaviorEpochFrequencyModifier].mIntValue2;
    this->mExpansionTimerEasy = gCPBehaviors[kCPBehaviorExpansionTimer].mIntValue1;
    this->mExpansionTimerMedium = gCPBehaviors[kCPBehaviorExpansionTimer].mIntValue2;
    this->mExpansionTimerHard = (long)gCPBehaviors[kCPBehaviorExpansionTimer].mFloatValue;
    this->mGuardContinentPercentage = gCPBehaviors[kCPBehaviorGuardContinentPercentage].mFloatValue;
    this->mGuardChokepointAirPercentage = gCPBehaviors[kCPBehaviorGuardChokepointAirPercentage].mFloatValue;
    this->mGuardChokepointPercentage = gCPBehaviors[kCPBehaviorGuardChokepointPercentage].mFloatValue;
    this->mGuardHighGroundPercentage = gCPBehaviors[kCPBehaviorGuardHighGroundPercentage].mFloatValue;
    this->mFC38 = gCPBehaviors[79].mFloatValue;
    this->mFC3C = gCPBehaviors[83].mFloatValue;
    this->mFC40 = gCPBehaviors[80].mFloatValue;
    this->mFC44 = gCPBehaviors[74].mFloatValue;
    this->mFC48 = gCPBehaviors[84].mFloatValue;
    this->mFC4C = gCPBehaviors[81].mFloatValue;
    this->mFC50 = gCPBehaviors[75].mFloatValue;
    this->mFC54 = gCPBehaviors[85].mFloatValue;
    this->mFC58 = gCPBehaviors[76].mFloatValue;
    this->mGuardTownPercentage = gCPBehaviors[kCPBehaviorGuardTownPercentage].mFloatValue;
    this->mGuardTownLandPercentage = gCPBehaviors[kCPBehaviorGuardTownLandPercentage].mFloatValue;
    this->mGuardWaterwayPercentage = gCPBehaviors[kCPBehaviorGuardWaterwayPercentage].mFloatValue;
    this->mHeroMaxPerGroup = gCPBehaviors[kCPBehaviorHeroUsage].mIntValue1;
    this->mHeroPopPercentage = gCPBehaviors[kCPBehaviorHeroUsage].mFloatValue;
    this->mHeroChance = gCPBehaviors[kCPBehaviorHeroUsage].mIntValue2 * 0.01f;
    this->mNumImprovedUnitTypes = gCPBehaviors[kCPBehaviorUnitSelectedForImprovements].mIntValue1;
    this->mNumImprovedAttributes = gCPBehaviors[kCPBehaviorUnitAttributesSelectedForImprovements].mIntValue1;
    this->mReplenishDelayMax = gCPBehaviors[kCPBehaviorInitialDelayInReplenishmentDefenseUnits].mIntValue2;
    this->mReplenishDelayMin = gCPBehaviors[kCPBehaviorInitialDelayInReplenishmentDefenseUnits].mIntValue1;
    this->mNumLandExplorers = gCPBehaviors[kCPBehaviorNumberOfLandExplorers].mIntValue1;
    this->mNumChokePointsToGuard = gCPBehaviors[kCPBehaviorNumChokePointsToGuard].mIntValue1;
    this->mAntiAirMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfAntiAirBuildings].mFloatValue;
    this->mAirportMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfAirports].mFloatValue;
    this->mArcheryRangeMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfArcheryRanges].mFloatValue;
    this->mBarracksMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfBarracks].mFloatValue;
    this->mDockMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfDocks].mFloatValue;
    this->mGranaryMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfGranaries].mFloatValue;
    this->mHospitalMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfHospitals].mFloatValue;
    this->mCyberFactoryMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfCyberFactories].mFloatValue;
    this->mCyberLabMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfCyberLaboratories].mFloatValue;
    this->mNavalYardMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfNavalYards].mFloatValue;
    this->mUniversityMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfUniversities].mFloatValue;
    this->mSiegeFactoryMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfSiegeFactories].mFloatValue;
    this->mSpaceDockMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfSpaceDocks].mFloatValue;
    this->mStableMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfStables].mFloatValue;
    this->mTankFactoryMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfTankFactories].mFloatValue;
    this->mTempleMax = (long)gCPBehaviors[kCPBehaviorDesiredNumberOfTemples].mFloatValue;
    this->mTowerMax = gCPBehaviors[kCPBehaviorDesiredNumberOfTowers].mIntValue2;
    this->mDefensiveUnitCap = gCPBehaviors[kCPBehaviorDefensiveUnitCap].mFloatValue;
    this->mSiegeWeaponPercentage = gCPBehaviors[kCPBehaviorSiegeWeaponPercentage].mFloatValue * 0.01f;
    this->mMaxAttackResponseRange = gCPBehaviors[kCPBehaviorMaximumAttackResponseRange].mFloatValue;
    this->mMinMilitaryBuildingsEasy = gCPBehaviors[kCPBehaviorEasyMinNumberMilitaryBuildings].mIntValue1;
    this->mMinMilitaryBuildingsEasyDM = gCPBehaviors[kCPBehaviorEasyMinNumberMilitaryBuildings].mIntValue2;
    this->mMinMilitaryBuildingsMedium = gCPBehaviors[kCPBehaviorMediumMinNumberMilitaryBuildings].mIntValue1;
    this->mMinMilitaryBuildingsMediumDM = gCPBehaviors[kCPBehaviorMediumMinNumberMilitaryBuildings].mIntValue2;
    this->mMinMilitaryBuildingsHard = gCPBehaviors[kCPBehaviorHardMinNumberMilitaryBuildings].mIntValue1;
    this->mMinMilitaryBuildingsHardDM = gCPBehaviors[kCPBehaviorHardMinNumberMilitaryBuildings].mIntValue2;
    this->mMilitaryPopPercentage = gCPBehaviors[kCPBehaviorNumberOfMilitaryUnitsToTrain].mFloatValue;
    this->mAidThreatThreshold = gCPBehaviors[kCPBehaviorAidThreatThreshold].mFloatValue;
    this->mPopLimitAdjustmentEasy = gCPBehaviors[kCPBehaviorPopulationLimitAdjustment].mIntValue1;
    this->mPopLimitAdjustmentMedium = gCPBehaviors[kCPBehaviorPopulationLimitAdjustment].mIntValue2;
    this->mPopLimitAdjustmentHard = (long)gCPBehaviors[kCPBehaviorPopulationLimitAdjustment].mFloatValue;
    this->mPriestMaxPerGroup = gCPBehaviors[kCPBehaviorPriestUsage].mIntValue1;
    this->mPriestPopPercentage = gCPBehaviors[kCPBehaviorPriestUsage].mFloatValue;
    this->mPriestChance = gCPBehaviors[kCPBehaviorPriestUsage].mIntValue2 * 0.01f;
    this->mProphetMaxPerGroup = gCPBehaviors[kCPBehaviorProphetUsage].mIntValue1;
    this->mProphetPopPercentage = gCPBehaviors[kCPBehaviorProphetUsage].mFloatValue;
    this->mProphetChance = gCPBehaviors[kCPBehaviorProphetUsage].mIntValue2 * 0.01f;
    this->mResearchFrequency = gCPBehaviors[kCPBehaviorResearchFrequency].mIntValue1;
    this->mResearchFrequencyModifierEasy = gCPBehaviors[kCPBehaviorResearchFrequencyModifier].mIntValue1;
    this->mResearchFrequencyModifierHard = gCPBehaviors[kCPBehaviorResearchFrequencyModifier].mIntValue2;
    this->mDropOffDistance = gCPBehaviors[kCPBehaviorResourceDropOffDistance].mIntValue1;
    this->mExtraResources = gCPBehaviors[kCPBehaviorComputerPlayerExtraResources].mIntValue1;
    this->mNumSeaExplorers = gCPBehaviors[kCPBehaviorNumberOfSeaExplorers].mIntValue1;
    this->mTownCenterUpgradeTimer = gCPBehaviors[kCPBehaviorTownCenterUpgradeTimer].mIntValue1;
    this->mMaxEnabledManagers = gCPBehaviors[kCPBehaviorMaxEnabledManagers].mIntValue1;
    this->mManagerAttackWait = gCPBehaviors[kCPBehaviorManagerAttackWait].mIntValue1;
    this->mManagerEpochAdvanceWait = gCPBehaviors[kCPBehaviorManagerEpochAdvanceWait].mIntValue1;
    this->mEnableStockProduction = gCPBehaviors[kCPBehaviorEnableStockProduction].mIntValue1;
    this->mEnableStockResource = gCPBehaviors[kCPBehaviorEnableStockResource].mIntValue1;
    this->mEnableStockCivilization = gCPBehaviors[kCPBehaviorEnableStockCivilization].mIntValue1;
    this->mEnableStockExploration = gCPBehaviors[kCPBehaviorEnableStockExploration].mIntValue1;
    this->mEnableStockDefense = gCPBehaviors[kCPBehaviorEnableStockDefense].mIntValue1;
    this->mEnableStockBuild = gCPBehaviors[kCPBehaviorEnableStockBuild].mIntValue1;
    this->mLE80 = gCPBehaviors[60].mIntValue1;
    this->mEnableStockResearch = gCPBehaviors[kCPBehaviorEnableStockResearch].mIntValue1;
    this->mEnableStockCombat = gCPBehaviors[kCPBehaviorEnableStockCombat].mIntValue1;
    this->mEnableInterval = gCPBehaviors[kCPBehaviorEnableInterval].mFloatValue;
    this->mMilitaryCountWeight = gCPBehaviors[kCPBehaviorCountWeights].mIntValue1 * 0.01f;
    this->mWorkerCountWeight = gCPBehaviors[kCPBehaviorCountWeights].mIntValue2 * 0.01f;
    this->mUnitsPerAntiAirBuilding = gCPBehaviors[kCPBehaviorDesiredNumberOfAntiAirBuildings].mIntValue1;
    this->mUnitsPerAirport = gCPBehaviors[kCPBehaviorDesiredNumberOfAirports].mIntValue1;
    this->mUnitsPerArcheryRange = gCPBehaviors[kCPBehaviorDesiredNumberOfArcheryRanges].mIntValue1;
    this->mUnitsPerBarracks = gCPBehaviors[kCPBehaviorDesiredNumberOfBarracks].mIntValue1;
    this->mUnitsPerDock = gCPBehaviors[kCPBehaviorDesiredNumberOfDocks].mIntValue1;
    this->mUnitsPerGranary = gCPBehaviors[kCPBehaviorDesiredNumberOfGranaries].mIntValue1;
    this->mUnitsPerHospital = gCPBehaviors[kCPBehaviorDesiredNumberOfHospitals].mIntValue1;
    this->mUnitsPerCyberFactory = gCPBehaviors[kCPBehaviorDesiredNumberOfCyberFactories].mIntValue1;
    this->mUnitsPerCyberLab = gCPBehaviors[kCPBehaviorDesiredNumberOfCyberLaboratories].mIntValue1;
    this->mUnitsPerNavalYard = gCPBehaviors[kCPBehaviorDesiredNumberOfNavalYards].mIntValue1;
    this->mUnitsPerUniversity = gCPBehaviors[kCPBehaviorDesiredNumberOfUniversities].mIntValue1;
    this->mUnitsPerSiegeFactory = gCPBehaviors[kCPBehaviorDesiredNumberOfSiegeFactories].mIntValue1;
    this->mUnitsPerSpaceDock = gCPBehaviors[kCPBehaviorDesiredNumberOfSpaceDocks].mIntValue1;
    this->mUnitsPerStable = gCPBehaviors[kCPBehaviorDesiredNumberOfStables].mIntValue1;
    this->mUnitsPerTankFactory = gCPBehaviors[kCPBehaviorDesiredNumberOfTankFactories].mIntValue1;
    this->mUnitsPerTemple = gCPBehaviors[kCPBehaviorDesiredNumberOfTemples].mIntValue1;
    this->mUnitsPerTower = gCPBehaviors[kCPBehaviorDesiredNumberOfTowers].mIntValue1;
    this->mCapitolUpgradeTimer = gCPBehaviors[kCPBehaviorCapitolUpgradeTimer].mIntValue1;
    this->mTowerSpacing = gCPBehaviors[kCPBehaviorDesiredNumberOfTowers].mFloatValue;
    this->mShipsToMaintainDMEasy = gCPBehaviors[kCPBehaviorShipsToMaintainDeathmatch].mIntValue1;
    this->mShipsToMaintainDMMedium = gCPBehaviors[kCPBehaviorShipsToMaintainDeathmatch].mIntValue2;
    this->mShipsToMaintainDMHard = (long)gCPBehaviors[kCPBehaviorShipsToMaintainDeathmatch].mFloatValue;
    this->mShipsToMaintainEasy = gCPBehaviors[kCPBehaviorShipsToMaintain].mIntValue1;
    this->mShipsToMaintainMedium = gCPBehaviors[kCPBehaviorShipsToMaintain].mIntValue2;
    this->mShipsToMaintainHard = (long)gCPBehaviors[kCPBehaviorShipsToMaintain].mFloatValue;
    this->mShipMaintenanceTimer = gCPBehaviors[kCPBehaviorMinimumShipMaintenanceTimer].mIntValue1;
    this->mDefensiveUnitUpdateEasy = gCPBehaviors[kCPBehaviorDefensiveUnitUpdate].mIntValue1 * 60000;
    this->mDefensiveUnitUpdateMedium = gCPBehaviors[kCPBehaviorDefensiveUnitUpdate].mIntValue2 * 60000;
    this->mDefensiveUnitUpdateHard = (long)gCPBehaviors[kCPBehaviorDefensiveUnitUpdate].mFloatValue * 60000;
    this->mDMDefensiveUnitUpdateEasy = gCPBehaviors[kCPBehaviorDefensiveUnitUpdateDeathmatch].mIntValue1 * 60000;
    this->mDMDefensiveUnitUpdateMedium = gCPBehaviors[kCPBehaviorDefensiveUnitUpdateDeathmatch].mIntValue2 * 60000;
    this->mDMDefensiveUnitUpdateHard = (long)gCPBehaviors[kCPBehaviorDefensiveUnitUpdateDeathmatch].mFloatValue * 60000;
    this->mTownGuardUpdateEasy = gCPBehaviors[kCPBehaviorTownGuardUpdate].mIntValue1 * 60000;
    this->mTownGuardUpdateMedium = gCPBehaviors[kCPBehaviorTownGuardUpdate].mIntValue2 * 60000;
    this->mTownGuardUpdateHard = (long)gCPBehaviors[kCPBehaviorTownGuardUpdate].mFloatValue * 60000;
    this->mDMTownGuardUpdateEasy = gCPBehaviors[kCPBehaviorTownGuardUpdateDeathmatch].mIntValue1 * 60000;
    this->mDMTownGuardUpdateMedium = gCPBehaviors[kCPBehaviorTownGuardUpdateDeathmatch].mIntValue2 * 60000;
    this->mDMTownGuardUpdateHard = (long)gCPBehaviors[kCPBehaviorTownGuardUpdateDeathmatch].mFloatValue * 60000;
    this->mIslandExpansionTimerEasy = gCPBehaviors[kCPBehaviorIslandExpansionTimer].mIntValue1;
    this->mIslandExpansionTimerMedium = gCPBehaviors[kCPBehaviorIslandExpansionTimer].mIntValue2;
    this->mIslandExpansionTimerHard = (long)gCPBehaviors[kCPBehaviorIslandExpansionTimer].mFloatValue;
    this->mDMAttackFrequencyModifierEasy = gCPBehaviors[kCPBehaviorDMAttackFrequencyModifier].mIntValue1 * 0.01f;
    this->mDMAttackFrequencyModifierMedium = gCPBehaviors[kCPBehaviorDMAttackFrequencyModifier].mIntValue2 * 0.01f;
    this->mDMAttackFrequencyModifierHard = gCPBehaviors[kCPBehaviorDMAttackFrequencyModifier].mFloatValue * 0.01f;
    this->mDMInitialAttackModifierEasy = gCPBehaviors[kCPBehaviorDMInitialAttackModifier].mIntValue1 * 0.01f;
    this->mDMInitialAttackModifierMedium = gCPBehaviors[kCPBehaviorDMInitialAttackModifier].mIntValue2 * 0.01f;
    this->mDMInitialAttackModifierHard = gCPBehaviors[kCPBehaviorDMInitialAttackModifier].mFloatValue * 0.01f;
    this->mLD50 = 1;
    this->mLD54 = 1;
    this->mLD48 = 1;
    this->mLD4C = 1;
    this->mLF14 = -1;
    this->mLF18 = -1;
    this->mLF1C = -1;
    this->mLF20 = -1;
    this->mDropOffDistance = UMFloatToLong((float)sqrt(this->mDropOffDistance));
    this->mCanBuild = true;
    this->mIsCheating = true;
    this->mCanDefend = true;
    this->mBF4E = true;
    this->mCanExplore = true;
    this->mCanGather = true;
    this->mIsCitizenPercentageSet = true;
    this->mReplaceOnLoad = false;
    this->mRegroupPending = false;
    this->mAttackStarted = false;
    this->mExplorationManager = new EECPExplorationManager(this);
    this->mCivilizationManager = new EECPCivilizationManager(this);
    this->mCombatManager = new EECPCombatManager(this);
    this->mInteractionManager = new EECPPlayerInteractionManager(this);
    this->mDiplomacyManager = new EECPDiplomacyManager(this);
}

// FUNCTION: EXE 0x42fd50
// Loads the computer player from a saved game, one block per save format: the base player, the combat,
// civilization and exploration managers, the resource centers and the tuning values; returns the first read error
// Built without /Og while the rest of the unit is -O1 (CLAUDE.md rule 4 evidence: 4,968 [ebp-N] references, every
// local memory-resident, args re-pushed from [ebp+N] per call, `leave`); the pragma takes the row from 1.29 to 50.66
// with no other row moving, and with it the function is exact. One version block per save format (the
// last one current). The local names are chosen for the no-/Og frame hash (docs/LEARNINGS.md): the original names
// are unknown. make_pair(0L, 0L) is the original's: two literal temporaries and the out-of-line make_pair<long, long>
// (0x440046), converted to pair<unsigned long, long> inline until the inline budget runs out (the last 3 blocks).
#pragma optimize("g", off)
long EEComputerPlayer::Load(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& inFile)
{
    long theResult;
    long theObsoleteLong = 0;
    long theObsoleteLong2 = 0;
    float theOldFloat;
    EECPResourceCenter* theCenter;
    unsigned long theCount;
    unsigned long theIdx;
    theResult = EEPlayer::Load(inMajorVersion, inMinorVersion, inFile);
    if (inMajorVersion == 0 && inMinorVersion < 0xc6) {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        // the exploration manager's result no longer replaces an earlier error
        if (theResult == kErrorOK && inMinorVersion >= 0x20)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theOldFloat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong2);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong2);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK && inMinorVersion >= 0x8d)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK && inMinorVersion >= 0x8d)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK && inMinorVersion >= 0xb0)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK && inMinorVersion >= 0xc4)
            theResult = inFile.Read(this->mAttackStarted);
    } else if (inMajorVersion == 0 && inMinorVersion < 0xca) {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theOldFloat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateHard);
    } else if (inMajorVersion == 0 && inMinorVersion < 0xce) {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(theObsoleteLong);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayHard);
    } else if (inMajorVersion == 0 && inMinorVersion < 0xd1) {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipMaintenanceTimer);
    } else if (inMajorVersion == 0 && inMinorVersion < 0xd6) {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipMaintenanceTimer);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeWeaponPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBonzaiAttackLevel);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteSeaType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteAirType);
    } else if (inMajorVersion == 0 && inMinorVersion < 0xe5) {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipMaintenanceTimer);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeWeaponPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBonzaiAttackLevel);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteSeaType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteAirType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextIslandExpansionTime);
    } else if (inMajorVersion == 0 && inMinorVersion < 0xe8) {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipMaintenanceTimer);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeWeaponPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBonzaiAttackLevel);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteSeaType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteAirType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextIslandExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerHard);
    } else {
        if (theResult == kErrorOK)
            theResult = this->mCombatManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mCivilizationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = this->mExplorationManager->Load(inMajorVersion, inMinorVersion, inFile);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLBD4);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteLandType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextEnableTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsEnableTimeSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBuildingDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenDamaged);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mActive);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                // a resource center's read error is reported (it used to be discarded)
                for (theIdx = 0; theIdx < theCount && theResult == kErrorOK; theIdx++) {
                    theCenter = new EECPResourceCenter(this, NULL);
                    theResult = theCenter->Load(inMajorVersion, inMinorVersion, inFile);
                    this->mResourceCenters.push_back(theCenter);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUsesFishing);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCarrierChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumAirExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mComputerAggression);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackEnemyChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackToClaimResourceChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackForRevengeChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayPerEpoch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayCeiling);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayFloor);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mInitialAttackDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD78);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLD7C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCitizenPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefenseGroupSizeMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardContinentPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointAirPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardChokepointPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardHighGroundPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC38);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC3C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC40);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC44);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC48);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC4C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC50);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC54);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFC58);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardTownLandPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGuardWaterwayPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHeroChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedUnitTypes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumImprovedAttributes);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mReplenishDelayMin);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumLandExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumChokePointsToGuard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirportMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mArcheryRangeMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBarracksMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDockMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mGranaryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mHospitalMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCyberLabMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalYardMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUniversityMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mStableMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTempleMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitCap);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxAttackResponseRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAidThreatThreshold);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPriestChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetMaxPerGroup);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetPopPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mProphetChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequency);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDropOffDistance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNumSeaExplorers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxEnabledManagers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerAttackWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mManagerEpochAdvanceWait);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockProduction);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResource);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCivilization);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockExploration);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockDefense);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLE80);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockResearch);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableStockCombat);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEnableInterval);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMilitaryCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mWorkerCountWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerAirport);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerArcheryRange);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerBarracks);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerGranary);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerHospital);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerCyberLab);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerNavalYard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerUniversity);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSiegeFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerStable);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTemple);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanBuild);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCheating);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanDefend);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBF4E);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanExplore);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanGather);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIsCitizenPercentageSet);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mCanAttack);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mIgnoreOthers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDifficulty);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackDelayModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitCostReductionHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mEpochFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mResearchFrequencyModifierHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerTankFactory);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTankFactoryMax);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsEasyDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsMediumDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMinMilitaryBuildingsHardDM);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionNonIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mRPSSelectionIslands);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpecializedUnitChance);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMEarlyAttackScale);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNavalUnitWeight);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAirUnitWeight);
        if (theResult == kErrorOK) {
            theResult = inFile.Read(theCount);
            if (theResult == kErrorOK) {
                this->mFavoriteTypeHistory.resize(theCount, std::make_pair(0L, 0L));
                for (theIdx = 0; theIdx < theCount; theIdx++) {
                    theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].first);
                    if (theResult == kErrorOK)
                        theResult = inFile.Read(this->mFavoriteTypeHistory[theIdx].second);
                }
            }
        }
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mMaxFlameThrowers);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackStarted);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMDefensiveUnitUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mDMTownGuardUpdateHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mPopLimitAdjustmentMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAttackGroupModifierMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mAssistAlliesDelayHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainDMHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipsToMaintainHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mShipMaintenanceTimer);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSiegeWeaponPercentage);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mBonzaiAttackLevel);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteSeaType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteAirType);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mNextIslandExpansionTime);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerEasy);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerMedium);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mExpansionTimerHard);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLF14);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLF1C);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLF18);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mLF20);
    }
    if (inMajorVersion > 0 || inMinorVersion >= 0xec) {
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mUnitsPerSpaceDock);
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mSpaceDockMax);
    }
    if (inMajorVersion > 0 || inMinorVersion >= 0xed) {
        if (theResult == kErrorOK)
            theResult = inFile.Read(this->mFavoriteSpaceType);
    }
    return theResult;
}
#pragma optimize("g", on)

// FUNCTION: EXE 0x43c9c5
// Enters an epoch: researches its kind-7 technologies, re-picks the favourite land, sea, air and space types and,
// outside saved-game loading, retires obsolete units and tells the combat manager
void EEComputerPlayer::EnterEpoch(long inEpoch)
{
    if (this->mTechnologies != NULL) {
        EETechTreeEpoch* theEpoch = dynamic_cast<EETechTreeEpoch*>(this->mTechnologies->Get(inEpoch));
        if (theEpoch != NULL)
            theEpoch->ResearchKind(7, true);
    }
    this->ChooseFavoriteLandType();
    this->ChooseFavoriteSeaType();
    this->ChooseFavoriteAirType();
    this->ChooseFavoriteSpaceType();
    if (!gLoadingSavedGame) {
        this->mCombatManager->mPersonnel->RetireObsoleteUnits();
        this->mCombatManager->EpochReached(inEpoch);
    }
}

// FUNCTION: EXE 0x43ca49
// Picks a random premade civilization that fits the current epoch (some excluded on waterless maps, Japan and
// Korea only on space maps) and loads it for the player
void EEComputerPlayer::ChooseCivilization()
{
    std::vector<UString> theNames;
    long theEpoch = this->mTechnologies != NULL ? this->mTechnologies->mCurrentEpoch : 100000;
    bool theWater = gWorld.mMap != NULL && (gWorld.mMap->mMapCharacteristics & kRMMapWaterlessMap) == kRMMapWaterlessMap;
    bool theSpace = gWorld.mMap != NULL && gWorld.mMap->mTerrainMesh.GetIsSpaceMap();
    if (theEpoch != kTechNone) {
        if (theEpoch >= kTechEpochPrehistoric && theEpoch <= EEEpochFrom(kTechEpochBronze))
            theNames.push_back(UString("Babylon"));
        if (theEpoch >= kTechEpochPrehistoric && theEpoch <= EEEpochFrom(kTechEpochDark) && !theWater)
            theNames.push_back(UString("Classical Greece"));
        if (theEpoch >= kTechEpochPrehistoric && theEpoch <= EEEpochFrom(kTechEpochDark) && !theWater)
            theNames.push_back(UString("Carthage"));
        if (theEpoch >= kTechEpochPrehistoric && theEpoch <= EEEpochFrom(kTechEpochDark))
            theNames.push_back(UString("Kingdom of Israel"));
        if (theEpoch >= kTechEpochPrehistoric && theEpoch <= EEEpochFrom(kTechEpochDark))
            theNames.push_back(UString("Assyrian Empire"));
        if (theEpoch >= kTechEpochPrehistoric && theEpoch <= EEEpochFrom(kTechEpochMiddle))
            theNames.push_back(UString("Byzantine Rome"));
        if (theEpoch >= EEEpochFrom(kTechEpochDark) && theEpoch <= EEEpochFrom(kTechEpochIndustrial) && !theWater)
            theNames.push_back(UString("England"));
        if (theEpoch >= EEEpochFrom(kTechEpochDark) && theEpoch <= EEEpochFrom(kTechEpochIndustrial))
            theNames.push_back(UString("Franks"));
        if (theEpoch >= EEEpochFrom(kTechEpochDark) && theEpoch <= EEEpochFrom(kTechEpochIndustrial) && !theWater)
            theNames.push_back(UString("Spain"));
        if (theEpoch >= EEEpochFrom(kTechEpochDark) && theEpoch <= EEEpochFrom(kTechEpochIndustrial))
            theNames.push_back(UString("Kingdom of Italy"));
        if (theEpoch >= EEEpochFrom(kTechEpochDark) && theEpoch <= EEEpochFrom(kTechEpochIndustrial))
            theNames.push_back(UString("Austria"));
        if (theEpoch >= EEEpochFrom(kTechEpochDark) && theEpoch <= EEEpochFrom(kTechEpochIndustrial))
            theNames.push_back(UString("Ottoman Empire"));
        if (theEpoch >= EEEpochFrom(kTechEpochIndustrial) && theEpoch <= EEEpochFrom(kTechEpochSpace) && !theWater)
            theNames.push_back(UString("United States"));
        if (theEpoch >= EEEpochFrom(kTechEpochIndustrial) && theEpoch <= EEEpochFrom(kTechEpochSpace))
            theNames.push_back(UString("Germany"));
        if (theEpoch >= EEEpochFrom(kTechEpochIndustrial) && theEpoch <= EEEpochFrom(kTechEpochSpace))
            theNames.push_back(UString("Russia"));
        if (theEpoch >= EEEpochFrom(kTechEpochIndustrial) && theEpoch <= EEEpochFrom(kTechEpochSpace) && !theWater)
            theNames.push_back(UString("Great Britain"));
        if (theEpoch >= EEEpochFrom(kTechEpochIndustrial) && theEpoch <= EEEpochFrom(kTechEpochSpace))
            theNames.push_back(UString("Italy"));
        if (theEpoch >= EEEpochFrom(kTechEpochIndustrial) && theEpoch <= EEEpochFrom(kTechEpochSpace))
            theNames.push_back(UString("France"));
        if (theEpoch >= EEEpochFrom(kTechEpochAtomicModern) && theEpoch <= EEEpochFrom(kTechEpochSpace))
            theNames.push_back(UString("Rebel Forces"));
        if (theEpoch >= EEEpochFrom(kTechEpochAtomicModern) && theEpoch <= EEEpochFrom(kTechEpochSpace))
            theNames.push_back(UString("China"));
        if (theEpoch >= EEEpochFrom(kTechEpochDigital) && theEpoch <= EEEpochFrom(kTechEpochSpace))
            theNames.push_back(UString("Novaya Russia"));
        if (theEpoch >= EEEpochFrom(kTechEpochDigital) && theEpoch <= EEEpochFrom(kTechEpochSpace) && theSpace) {
            theNames.push_back(UString("Japan"));
            theNames.push_back(UString("Korea"));
        }
        if (theNames.size() > 0) {
            long theIndex = gPhysics->GetRandom(0L, (long)theNames.size() - 1);
            EEApplyCivilizationFile(theNames[theIndex], this);
            this->mCivilizationFile = theNames[theIndex];
        }
    }
}

// FUNCTION: EXE 0x43cff8
// After loading, restores the managers and resource centers, rebases saved times to the game clock, fixes the
// attack bounds and missing favourite types, and flags stranded units; returns the first error
// As in the original, the space-type fallback stores 730 into mFavoriteSeaType, not mFavoriteSpaceType
long EEComputerPlayer::RepairPointers(unsigned long inMajorVersion, unsigned long inMinorVersion)
{
    long theResult = EEPlayer::RepairPointers(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK)
        theResult = this->mCombatManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK)
        theResult = this->mExplorationManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK)
        theResult = this->mCivilizationManager->Restore(inMajorVersion, inMinorVersion);
    if (theResult == kErrorOK) {
        this->mNextAttackTime = static_cast<uint32_t>(this->mNextAttackTime + gPhysics->mGameTime);   // 32-bit wrap: an overdue time is saved as a negative one
        for (unsigned long i = 0, n = this->mResourceCenters.size(); i < n; i++) {
            if (theResult != kErrorOK)
                break;
            theResult = this->mResourceCenters[i]->Restore(inMajorVersion, inMinorVersion);
        }
        if (theResult == kErrorOK)
            this->mNextExpansionTime = static_cast<uint32_t>(this->mNextExpansionTime + gPhysics->mGameTime);
    }
    this->mAttackFrequencyMin = min(this->mAttackFrequencyMin, this->mAttackFrequencyMax);
    this->mAttackFrequencyMax = max(this->mAttackFrequencyMin, this->mAttackFrequencyMax);
    this->mAttackFrequencyFloor = min(this->mAttackFrequencyFloor, this->mAttackFrequencyCeiling);
    this->mAttackFrequencyCeiling = max(this->mAttackFrequencyFloor, this->mAttackFrequencyCeiling);
    if (theResult == kErrorOK) {
        long theValue = this->mDropOffDistance;
        if (theValue > 25)
            this->mDropOffDistance = UMFloatToLong((float)sqrt(theValue));
    }
    this->mRegroupPending = true;
    if (gUnitClassTable[this->mFavoriteAirType] == NULL) {
        this->ChooseFavoriteAirType();
        if (gUnitClassTable[this->mFavoriteAirType] == NULL)
            this->mFavoriteAirType = 72;
    }
    if (gUnitClassTable[this->mFavoriteLandType] == NULL) {
        this->ChooseFavoriteLandType();
        if (gUnitClassTable[this->mFavoriteLandType] == NULL)
            this->mFavoriteLandType = 20;
    }
    if (gUnitClassTable[this->mFavoriteSeaType] == NULL) {
        this->ChooseFavoriteSeaType();
        if (gUnitClassTable[this->mFavoriteSeaType] == NULL)
            this->mFavoriteSeaType = 242;
    }
    if (gUnitClassTable[this->mFavoriteSpaceType] == NULL) {
        this->ChooseFavoriteSpaceType();
        if (gUnitClassTable[this->mFavoriteSpaceType] == NULL)
            this->mFavoriteSeaType = 730;
    }
    this->mSeed = this->mPlayerID % 10;
    if (this->mInteractionManager != NULL)
        this->mInteractionManager->mIndexSeed = this->mSeed;
    for (EEUnit* theUnit = this->mFirstUnit; theUnit != NULL; theUnit = static_cast<EEUnit*>(theUnit->mNext)) {
        if (theUnit->GetTileX() != -10000 && theUnit->GetComplexUnit() != NULL && theUnit->mTile != NULL
            && theUnit->mTile->mTerrainType == kTerrainCliff && theUnit->GetUnitClass()->mUnitType != kUnitTypePathPoint
            && (theUnit->GetUnitClass()->mDomains & kMovementAirOrSea) == 0 && !theUnit->GetUnitClass()->mIsProjectile
            && !theUnit->GetUnitClass()->CanMoveOnTerrain(static_cast<EEComplexUnit*>(theUnit), 9))
            this->AddStrandedUnit(theUnit);
    }
    if (inMajorVersion == 0 && inMinorVersion < 0xe5) {
        this->mExpansionTimerMedium = this->mExpansionTimerEasy;
        this->mExpansionTimerHard = this->mExpansionTimerEasy;
    }
    return theResult;
}

// FUNCTION: EXE 0x43d677
// Writes the base player, the managers, the resource centers and every tuning value to the saved game; returns
// the first write error (resource center errors are ignored; clears mIsEnableTimeSet before writing it)

long EEComputerPlayer::Save(unsigned long inMajorVersion, unsigned long inMinorVersion, FSFile& outFile)
{
    unsigned long theCount;
    unsigned long i;
    long theResult = EEPlayer::Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult == kErrorOK)
        theResult = this->mCombatManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult == kErrorOK)
        theResult = this->mCivilizationManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult == kErrorOK && inMinorVersion >= 0x20)
        theResult = this->mExplorationManager->Save(inMajorVersion, inMinorVersion, outFile);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLBD4);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFavoriteLandType);
    this->mIsEnableTimeSet = false;
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNextEnableTime);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mIsEnableTimeSet);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mBuildingDamaged);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCitizenDamaged);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mIsStarted);
    if (theResult == kErrorOK) {
        unsigned long theTime = this->mNextAttackTime - gPhysics->mGameTime;
        theResult = outFile.Write(theTime);
    }
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mActive);
    if (theResult == kErrorOK) {
        theCount = this->mResourceCenters.size();
        theResult = outFile.Write(theCount);
        // a resource center's write error is reported (it used to be discarded)
        for (i = 0; i < theCount && theResult == kErrorOK; i++)
            theResult = this->mResourceCenters[i]->Save(inMajorVersion, inMinorVersion, outFile);
    }
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUsesFishing);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitCostMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCarrierMaxPerGroup);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCarrierPopPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCarrierChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNumAirExplorers);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mComputerAggression);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackEnemyChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackToClaimResourceChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackForRevengeChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackGroupSizeMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackGroupSizeMin);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackFrequencyPerEpoch);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackFrequencyCeiling);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackFrequencyFloor);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackFrequencyMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackFrequencyMin);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mInitialAttackDelayPerEpoch);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackDelayCeiling);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackDelayFloor);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mInitialAttackDelayMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mInitialAttackDelayMin);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mSpecializedUnitPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTownGuardPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLD78);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLD7C);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCitizenPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDefenseGroupSizeMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDefenseGroupSizeMin);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEpochFrequencyMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEpochFrequencyMin);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGuardContinentPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGuardChokepointAirPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGuardChokepointPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGuardHighGroundPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC38);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC3C);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC40);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC44);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC48);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC4C);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC50);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC54);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFC58);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGuardTownPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGuardTownLandPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGuardWaterwayPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mHeroMaxPerGroup);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mHeroPopPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mHeroChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNumImprovedUnitTypes);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNumImprovedAttributes);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mReplenishDelayMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mReplenishDelayMin);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNumLandExplorers);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNumChokePointsToGuard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAirportMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mArcheryRangeMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mBarracksMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDockMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mGranaryMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mHospitalMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCyberFactoryMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCyberLabMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNavalYardMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUniversityMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mSiegeFactoryMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mStableMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTempleMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDefensiveUnitCap);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMaxAttackResponseRange);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMilitaryPopPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAidThreatThreshold);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mPriestMaxPerGroup);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mPriestPopPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mPriestChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mProphetMaxPerGroup);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mProphetPopPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mProphetChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mResearchFrequency);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDropOffDistance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNumSeaExplorers);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMaxEnabledManagers);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mManagerAttackWait);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mManagerEpochAdvanceWait);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockProduction);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockResource);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockCivilization);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockExploration);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockDefense);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockBuild);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLE80);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockResearch);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableStockCombat);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEnableInterval);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMilitaryCountWeight);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mWorkerCountWeight);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerAirport);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerArcheryRange);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerBarracks);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerDock);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerGranary);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerHospital);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerCyberFactory);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerCyberLab);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerNavalYard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerUniversity);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerSiegeFactory);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerStable);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerTemple);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCanBuild);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mIsCheating);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCanDefend);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mBF4E);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCanExplore);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCanGather);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mIsCitizenPercentageSet);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mCanAttack);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mIgnoreOthers);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDifficulty);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackFrequencyModifierEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackFrequencyModifierHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackDelayModifierEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackDelayModifierHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackGroupModifierEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackGroupModifierHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitCostReductionEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitCostReductionHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEpochFrequencyModifierEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mEpochFrequencyModifierHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mPopLimitAdjustmentEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mPopLimitAdjustmentHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mResearchFrequencyModifierEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mResearchFrequencyModifierHard);
    if (theResult == kErrorOK) {
        unsigned long theTime2 = this->mNextExpansionTime - gPhysics->mGameTime;  // block-scoped: takes inMinorVersion's dead slot
        theResult = outFile.Write(theTime2);
    }
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerTankFactory);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTankFactoryMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMinMilitaryBuildingsEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMinMilitaryBuildingsEasyDM);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMinMilitaryBuildingsMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMinMilitaryBuildingsMediumDM);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMinMilitaryBuildingsHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMinMilitaryBuildingsHardDM);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mRPSSelectionNonIslands);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mRPSSelectionIslands);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mSpecializedUnitChance);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMEarlyAttackTime);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMEarlyAttackScale);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNavalUnitWeight);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAirUnitWeight);
    if (theResult == kErrorOK) {
        theCount = this->mFavoriteTypeHistory.size();
        theResult = outFile.Write(theCount);
        for (i = 0; i < theCount; i++) {
            if (theResult == kErrorOK)
                theResult = outFile.Write((this->mFavoriteTypeHistory.begin() + i)->first);
            if (theResult == kErrorOK)
                theResult = outFile.Write(this->mFavoriteTypeHistory[i].second);
        }
    }
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mMaxFlameThrowers);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackStarted);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDefensiveUnitUpdateEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDefensiveUnitUpdateMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDefensiveUnitUpdateHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMDefensiveUnitUpdateEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMDefensiveUnitUpdateMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMDefensiveUnitUpdateHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTownGuardUpdateEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTownGuardUpdateMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mTownGuardUpdateHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMTownGuardUpdateEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMTownGuardUpdateMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mDMTownGuardUpdateHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mPopLimitAdjustmentMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAttackGroupModifierMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAssistAlliesDelayEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAssistAlliesDelayMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mAssistAlliesDelayHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mShipsToMaintainDMEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mShipsToMaintainDMMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mShipsToMaintainDMHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mShipsToMaintainEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mShipsToMaintainMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mShipsToMaintainHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mShipMaintenanceTimer);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mSiegeWeaponPercentage);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mBonzaiAttackLevel);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFavoriteSeaType);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFavoriteAirType);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mNextIslandExpansionTime);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mExpansionTimerEasy);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mExpansionTimerMedium);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mExpansionTimerHard);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLF14);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLF1C);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLF18);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mLF20);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mUnitsPerSpaceDock);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mSpaceDockMax);
    if (theResult == kErrorOK)
        theResult = outFile.Write(this->mFavoriteSpaceType);
    return theResult;
}
