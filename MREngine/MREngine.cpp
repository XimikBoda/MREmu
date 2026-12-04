#include "MREngine.h"

sf::Clock global_clock;

MREngine::MREngine(bool init_arm) {
    Memory::init(32 * 1024 * 1024);
    if(init_arm)
        Cpu::init();
    Bridge::init(init_arm);

    graphic.init();

    MREApi::SIM::init();
    MREApi::System::init();
    MREApi::CharSet::init();
    MREApi::AppAudio::init();
}

MREngine::~MREngine() {
    Memory::deinit();
    Cpu::deinit();
}
