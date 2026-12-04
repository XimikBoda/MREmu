#pragma once
#include "AppManager.h"
#include "Network.h"
#include "Graphic.h"
#include "MREApi/SIM.h"
#include "MREApi/CharSet.h"

class MREngine {
public:
    AppManager appManager;
    Network network;
    Graphic graphic;

    MREngine(const MREngine&) = delete;
    MREngine& operator=(const MREngine&) = delete;

    MREngine(bool init_arm = true);
    ~MREngine();
};