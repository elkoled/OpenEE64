// Art of Conquest's functions of Empire Earth/Units/EEUGUnloadTransport.cpp (tools/game_switch.py): the teleporter,
// the airplane that drops its cargo like a shot, the space unload sound
#include <windows.h>
#include <stdint.h>
#include <stdio.h>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DPoint.h"

#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGUnloadTransport.h"

long gSpaceUnloadSoundID = 498;             // 0x4c8fa8 (.data = 0x1f2; ee/EEUGUnloadTransport.h)

// FUNCTION: EXE 0x6286cf
// Returns whether the transport can unload at the unload tile (its transport class decides, else the tile must be
// free)
bool EEUGUnloadTransport::CanUnloadAtDestination()
{
    EEUCTransport* theTransportClass = dynamic_cast<EEUCTransport*>(this->mTransport->GetUnitClass());
    EEUCAirplane* theAirplaneClass = dynamic_cast<EEUCAirplane*>(this->mTransport->GetUnitClass());
    if (theTransportClass != NULL)
        return theTransportClass->CanUnloadAt(this->mTransport, this->mDestination.GetX(), this->mDestination.GetY());
    return EEIsTileFree(this->mTransport, this->mDestination.GetX(), this->mDestination.GetY());
}

// FUNCTION: EXE 0x628739
// When the transport can unload there, has its class find the stopping tile, first cargo tile and final unload
// tile
void EEUGUnloadTransport::FindUnloadTiles()
{
    U2DPoint<long> theTile;
    if (!this->CanUnloadAtDestination())
        return;
    EEUCTransport* theTransportClass = dynamic_cast<EEUCTransport*>(this->mTransport->GetUnitClass());
    EEUCAirplane* theAirplaneClass = dynamic_cast<EEUCAirplane*>(this->mTransport->GetUnitClass());
    if (theTransportClass != NULL)
        theTransportClass->FindUnloadTiles(this->mTransport, &this->mDestination, &this->mUnloadTile, &this->mFirstCargoTile, &theTile);
    else if (theAirplaneClass != NULL)
        theAirplaneClass->FindUnloadTiles(this->mTransport, &this->mDestination, &this->mUnloadTile, &this->mFirstCargoTile, &theTile);
    else
        return;
    this->mDestination = theTile;
}

// FUNCTION: EXE 0x628b68
// Drops the cargo (an aircraft fires it like a shot, others unload at the tile); plays the unload sound (the
// space sound for a teleporter) when any cargo left
void EEUGUnloadTransport::Unload()
{
    unsigned long theCount = this->mTransport->GetNumCargoUnits();
    EEUCTransport* theTransportClass = dynamic_cast<EEUCTransport*>(this->mTransport->GetUnitClass());
    float theVolume;
    float thePan;
    float thePitch;
    if (dynamic_cast<EEUCAirplane*>(this->mTransport->GetUnitClass()) != 0)
        this->mTransport->mUnitClass->FireShot(this->mTransport);
    else if (theTransportClass != NULL)
        theTransportClass->UnloadAt(this->mTransport, this->mDestination.mX, this->mDestination.mY);
    else
        return;
    if (theCount == this->mTransport->GetNumCargoUnits())
        return;
    EESoundObject* theSound = EESoundObject::Get(theTransportClass != NULL && theTransportClass->mUnitType == kUnitTypeTeleporter
                                                 ? gSpaceUnloadSoundID : 0x184);
    if (theSound != NULL) {
        this->mTransport->mUnitClass->GetSoundParameters(this->mTransport, theSound, &theVolume, &thePan, &thePitch);
        theSound->Play(theVolume, thePan, thePitch);
    }
}
