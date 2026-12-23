// Art of Conquest's functions of Empire Earth/Units/EEUCBasicCitizen.cpp (tools/game_switch.py): blood
// stains of rotting loads, the sight bonus, disabled storages, robotic farms, and the research a citizen finishes
#include <windows.h>
#include <stdio.h>
#include <vector>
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
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"

#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMapDimensions.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEAIRandom.h"
#include "ee/EEAIArea.h"
#include "ee/EECivPowersManager.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEE2DBattlefieldAmbient.h"
#include "ee/EESoundObject.h"
#include "ee/EEEffectManager.h"
#include "ee/EEGameSound.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEUCBasicCitizen.h"

// FUNCTION: EXE 0x60bcf7
// Steps the citizen's goal for gather, build and repair actions (smart tasks for humans only); with no goal, finds a
// storage for a carried load; empties the load when dying or rotting; then uses the common handling
void EEUCBasicCitizen::ActionChanged(EEComplexUnit* inUnit)
{
    EEUnitGoal* theGoal = inUnit->mGoalState;
    switch (inUnit->mCommand ? inUnit->mCommand->mType : 0) {
    case kActionRepairBuilding:
    case kActionGatherResource:
    case kActionAddResourceToStorage:
    case kActionFindNewResource:
    case kActionWaitForBuildSiteToClear:
    case kActionConvertToLocationGoal:
    case kActionMoveToWaitingArea:
    case kActionNotifyWaitingCitizen:
    case kActionCheckForOpenPosition:
    case kActionWaitForOpenPosition:
    case kActionFindFarm:
    case kActionMoveToResource:
    case kActionMoveToStorage:
    case kActionMoveToRepairSite:
        if (theGoal != NULL)
            theGoal->Step(inUnit);
        return;
    case kActionFindNewStorage:
    case kActionFindStorage:
        if (theGoal != NULL)
            theGoal->Step(inUnit);
        else if (inUnit->mResourceAmount > 0) {
            EEUnit* theStorage = this->FindStorage(inUnit, (inUnit->mCommand ? inUnit->mCommand->mType : 0) == kActionFindNewStorage);
            if (theStorage != NULL)
                inUnit->SetGoal(new EEUGGather(NULL, theStorage, false), 0, 0);
        }
        return;
    case kActionTaskSmartCitizen:
        if (theGoal != NULL && inUnit->mPlayer->IsHuman())
            theGoal->Step(inUnit);
        return;
    case kActionResourcesRotting:
        if (inUnit->mUnitClass->mBloodStainEffect != NULL)
            EEPlaceTrackDecal(inUnit);
        inUnit->SetResourceAmount(0);
        break;
    case kActionDying:
        inUnit->SetResourceAmount(0);
        break;
    case kActionIdle:
        inUnit->SetProductionTime(0);
        break;
    }
    EEUnitClass::ActionChanged(inUnit);
}

// the range from a farm to its storage within which a citizen counts it as the storage's farm (0x446fdc)
// (provisional name)
static const float kCitizenFarmRange = 20.0f;

// FUNCTION: EXE 0x60c6b3
// Returns where the citizen drops its load: its goal's storage, else a farm's first drop site within 20, else the
// owner's nearest built drop site that takes the load (docks and navy yards for boats)
EEUnit* EEUCBasicCitizen::FindStorage(EEComplexUnit* inUnit, bool inAnyStorage)
{
    std::vector<EEUnit*> theUnits;
    EEUnit* theUnit = inUnit->GetPlayer()->mFirstUnit;
    bool theFarm = false;
    EEUnitGoal* theGoal = inUnit->mGoalState;
    EEComplexUnit* theResult = NULL;
    EEComplexUnit* theOwn = NULL;
    if (theGoal != NULL && theGoal->mKind == kGoalGather) {
        EEUGGather* theGather = dynamic_cast<EEUGGather*>(theGoal);
        if (!inAnyStorage) {
            theOwn = static_cast<EEComplexUnit*>(theGather->mStorage);
            if (theOwn != NULL && theOwn->GetHitPoints() > 0 && !theOwn->mIsDisabled)
                theResult = theOwn;
        }
        EEUnit* theResource = theGather->mResource;
        if (theResource != NULL && theResource->GetUnitClass()->GetUnitType() == kUnitTypeFarm) {
            EEGetFarmDropSites(theResource->GetComplexUnit(), theUnits);
            for (std::vector<EEUnit*>::iterator it = theUnits.begin(); it != theUnits.end(); ++it) {
                unsigned long theValue = inUnit->mResourceType;
                if (!(*it)->GetComplexUnit()->CanTake(inUnit, theValue)) {
                    inUnit->SetResourceAmount(0);
                    inUnit->SetResourceType((*it)->mResourceType);
                }
                EEUnit* theStorage = *it;
                if (!(theStorage->GetHitPoints() > 0) || !theStorage->GetComplexUnit()->mIsBuilt
                    || theStorage->GetComplexUnit()->mIsDisabled)
                    continue;
                // port: the first distance is spilled as a float across the second call, here and below. This one compares
                // the drop site with itself: the original takes it when the rounding went down, and the game's course hangs on it
                if (theResult != NULL && (float)inUnit->DistanceSquaredToUnit(theStorage) >= inUnit->DistanceSquaredToUnit(*it))
                    continue;
                if ((*it)->GetComplexUnit()->DistanceSquaredToUnit(theResource) <= kCitizenFarmRange) {
                    theFarm = true;
                    theResult = (*it)->GetComplexUnit();
                }
            }
        }
    }
    if (inUnit->GetUnitClass()->GetCategory() == kUnitCategoryLandCitizen) {
        if (!theFarm && theUnit != NULL) {
            do {
                EEComplexUnit* theStorage = theUnit->GetComplexUnit();
                if (theStorage != NULL && theStorage->GetHitPoints() > 0 && !theStorage->mIsDisabled
                    && theStorage->GetUnitClass()->IsDropSite() && theStorage != theOwn
                    && theStorage->CanTake(inUnit, inUnit->mResourceType) && theStorage->mIsBuilt) {
                    if (theResult == NULL || (float)inUnit->DistanceSquaredToUnit(theUnit) < inUnit->DistanceSquaredTo(theResult))
                        theResult = theStorage;
                }
                theUnit = static_cast<EEUnit*>(theUnit->mNext);
            } while (theUnit != NULL);
        }
    } else {
        for (; theUnit != NULL; theUnit = static_cast<EEUnit*>(theUnit->mNext)) {
            EEComplexUnit* theStorage = theUnit->GetComplexUnit();
            if (theStorage != NULL && theStorage->GetHitPoints() > 0 && !theStorage->mIsDisabled
                && (theStorage->GetUnitClass()->GetUnitType() == kUnitTypeDock || theStorage->GetUnitClass()->GetUnitType() == kUnitTypeNavyYard)
                && theStorage != theOwn && theStorage->CanTake(inUnit, inUnit->mResourceType) && theStorage->mIsBuilt) {
                if (theResult == NULL || (float)inUnit->DistanceSquaredToUnit(theUnit) < inUnit->DistanceSquaredTo(theResult))
                    theResult = theStorage;
            }
        }
    }
    return theResult;
}

// FUNCTION: EXE 0x60ccb8
// Researches a tech on a unit (idling it unless only goal kinds 1, 2, 7, 10 are queued); if that kills the unit,
// plays the epoch's lightning or disintegration effects and thunder at its position
// (EETechTree::Research for inUnit)
static const float kUnitEffectSoundFalloff = 4.0f;  // 0x446fd8 (EEComputeSoundParameters's last argument)

void EEPlayUnitEffect(EEComplexUnit* inUnit, long inEffect)
{
    GE3DPoint thePosition;
    EEEffectHandle theHandle = {0};
    bool theStop = false;
    float thePan = 1.0f;
    float theVolume = 1.0f;
    float thePitch = 1.0f;
    EESoundObject* theSound;
    if (inUnit->mHitPoints <= 0)
        return;
    for (long i = inUnit->mGoalQueues[0].mGoals.size() - 1; i >= 0 && !theStop; i--) {
        unsigned char theKind = (*(inUnit->mGoalQueues.begin() + 0)).mGoals[i]->mKind;
        if (theKind == 0 || (theKind > kGoalAttackUnit && theKind != kGoalLoadTransport && theKind != kGoalExplore))
            theStop = true;
    }
    inUnit->SetResourceAmount(0);
    if (theStop == true) {
        inUnit->StartAction(kActionIdle);
        inUnit->mUnitClass->ActionChanged(inUnit);
    }
    inUnit->PlayEffect(100000);
    inUnit->SetProductionTime(0);
    inUnit->mPlayer->mTechnologies->Research(inEffect, inUnit);
    if (inUnit->mHitPoints > 0)
        return;
    inUnit->GetPosition(thePosition);
    long theEpoch = inUnit->mPlayer->mTechnologies->mCurrentEpoch;
    switch (EEEpochAsOriginal(theEpoch)) {   // DEVIATION: by the original's epoch (a mod's: the one it was made from)
    case kTechEpochPrehistoric:
    case kTechEpochStone:
    case kTechEpochCopper:
    case kTechEpochBronze:
        theSound = EESoundObject::Get(kSoundLightning);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectLightningUnit), &theHandle);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDustEffect), &theHandle);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDustEffect), &theHandle);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDustEffect), &theHandle);
        if (theSound == NULL)
            return;
        EEComputeSoundParameters(1.0f, thePosition, theVolume, thePan, thePitch, kUnitEffectSoundFalloff);
        theSound->Play(theVolume, thePan, thePitch);
        if (inUnit->mUnitID & 1)
            return;
        break;
    case kTechEpochDark:
    case kTechEpochMiddle:
    case kTechEpochRenaissance:
    case kTechEpochImperial:
    case kTechEpochIndustrial:
        theSound = EESoundObject::Get(kSoundLightning);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDisintegrationAreaEffectIntermediate), &theHandle);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDustEffect), &theHandle);
        if (theSound == NULL)
            return;
        EEComputeSoundParameters(1.0f, thePosition, theVolume, thePan, thePitch, kUnitEffectSoundFalloff);
        theSound->Play(theVolume, thePan, thePitch);
        if (inUnit->mUnitID % 3 != 0)
            return;
        break;
    case kTechEpochAtomicWW1:
    case kTechEpochAtomicWW2:
    case kTechEpochAtomicModern:
        theSound = EESoundObject::Get(kSoundLightning);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDisintegrationAreaEffectIntermediate), &theHandle);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDustEffect), &theHandle);
        if (theSound == NULL)
            return;
        EEComputeSoundParameters(1.0f, thePosition, theVolume, thePan, thePitch, kUnitEffectSoundFalloff);
        thePitch = max(-1.0f, thePitch - 0.2f);
        theSound->Play(theVolume, thePan, thePitch);
        return;
    default:
        theSound = EESoundObject::Get(kSoundLightning);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDisintegrationAreaEffectIntermediate), &theHandle);
        gWorld.GetEffectManager()->CreatePlacedEffect(thePosition, EEGraphicEffect::Get(kGraphicEffectDustEffect), &theHandle);
        if (theSound == NULL)
            return;
        EEComputeSoundParameters(1.0f, thePosition, theVolume, thePan, thePitch, kUnitEffectSoundFalloff);
        theSound->Play(theVolume, thePan, thePitch);
        return;
    }
    theSound = EESoundObject::Get(kSoundThunder2);
    if (theSound == NULL)
        return;
    EEComputeSoundParameters(1.0f, thePosition, theVolume, thePan, thePitch, kUnitEffectSoundFalloff);
    theSound->Play(theVolume, thePan, thePitch);
}

// FUNCTION: EXE 0x60d361
// Runs the work timer (working the gather or repair goal when it expires), then finishes a due unit research
// (instant build: at once); a kind-3 tech tied to the Bundeswehr power goes through EEPlayUnitEffect
void EEUCBasicCitizen::UpdateCitizen(EEComplexUnit* inUnit)
{
    long theTimer = inUnit->mWorkTimer;
    long theStep = 0;
    if (theTimer > 0) {
        theStep = gPhysics->mTickTimeMs;
        if (theStep == 0)
            theStep = 1;
        theStep = theTimer - theStep;
        if (theStep > 0)
            inUnit->SetWorkTimer(theStep);
        else
            inUnit->SetWorkTimer(0);
    }
    if (inUnit->mWorkTimer == 0) {
        long theAction = inUnit->mCommand ? inUnit->mCommand->mType : 0;
        switch (theAction) {
        case kActionRepairBuilding:
        case kActionGatherResource:
            if (inUnit->mGoalState != NULL)
                inUnit->mGoalState->Work(inUnit);
            theTimer = inUnit->mWorkTimer;
            if (theTimer > 0) {
                inUnit->SetWorkTimer(inUnit->mWorkTimer > -theStep ? inUnit->mWorkTimer + theStep : 1);
            }
            break;
        }
    }
    inUnit->Fn1FA98C();
    if (inUnit->mCurrentResearch == kTechNone)
        return;
    long theFrame = gPhysics->mTickTimeMs;
    if (theFrame == 0)
        theFrame = 1;
    long theLeft = inUnit->mProductionTime - theFrame;
    if (inUnit->mPlayer->mInstantBuild) {
        if (theLeft < 0)
            goto done;
        theLeft = -1;
    }
    if (theLeft > 0)
        return;
done:
    inUnit->SetProductionTime(0);
    EETechTreeNode* theNode = inUnit->mPlayer->mTechnologies->Get(inUnit->mCurrentResearch);
    if (theNode != NULL && !theNode->mData->mMakesUnit) {
        long theTechnology = inUnit->mCurrentResearch;
        bool theResearch = true;
        EECivPower thePower;
        if (theNode->mData->mKind == 3 && gCivPowersManager.GetPower(kCivPowerBundeswehr, thePower)
            && thePower.mTechnology == theNode->mData->GetFirstPrerequisite()) {
            EEPlayUnitEffect(inUnit, theTechnology);
            theResearch = false;
        }
        inUnit->PlayEffect(100000);
        inUnit->SetProductionTime(0);
        if (theResearch)
            inUnit->mPlayer->mTechnologies->Research(theTechnology, inUnit);
    }
}
