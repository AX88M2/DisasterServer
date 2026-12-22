#include "MapController.hpp"

#include "Maps/Act9.hpp"
#include "Maps/DarkTower.hpp"
#include "Maps/HideAndSeekAct2.hpp"
#include "Maps/DotDotDot.hpp"
#include "Maps/DesertTown.hpp"
#include "Maps/EchidnaRuins.hpp"
#include "Maps/FartZone.hpp"
#include "Maps/HauntingDream.hpp"
#include "Maps/YouCantRun.hpp"
#include "Maps/LimpCity.hpp"
#include "Maps/KindAndFair.hpp"
#include "Maps/MajinForest.hpp"
#include "Maps/HideAndSeek.hpp"
#include "Maps/Hill.hpp"
#include "Maps/MysticWood.hpp"
#include "Maps/NotPerfect.hpp"
#include "Maps/RavineMist.hpp"
#include "Maps/PricelessFreedom.hpp"
#include "Maps/NastyParadise.hpp"
#include "Maps/TortureCave.hpp"
#include "Maps/VolcanoValley.hpp"

using namespace DisasterServer;

MapController::MapController(Server &server) : server(server) {
    //meow (7) UwU ( Кто-то превратился в кота ;] )
    //MRREOW~~ (cat mode)
}

void MapController::initialize() {
    this->registerMap<Maps::HideAndSeekAct2>();         // 0
    this->registerMap<Maps::RavineMist>();              // 1
    this->registerMap<Maps::DotDotDot>();               // 2
    this->registerMap<Maps::DesertTown>();              // 3
    this->registerMap<Maps::YouCantRun>();              // 4
    this->registerMap<Maps::LimpCity>();                // 5
    this->registerMap<Maps::NotPerfect>();              // 6
    this->registerMap<Maps::KindAndFair>();             // 7
    this->registerMap<Maps::Act9>();                    // 8
    this->registerMap<Maps::NastyParadise>();           // 9
    this->registerMap<Maps::PricelessFreedom>();        // 10
    this->registerMap<Maps::VolcanoValley>();           // 12
    this->registerMap<Maps::Hill>();                    // 13
    this->registerMap<Maps::MajinForest>();             // 14
    this->registerMap<Maps::HideAndSeek>();             // 15
    this->registerMap<Maps::TortureCave>();             // 16
    this->registerMap<Maps::DarkTower>();               // 17
    this->registerMap<Maps::HauntingDream>();           // 18
    this->registerMap<Maps::MysticWood>();              // 19
    this->registerMap<Maps::EchidnaRuins>();            // 20
    this->registerMap<Maps::FartZone>();                // 21
}

std::optional<Map*> MapController::getMap(const int id) const {
    try {
        const auto &map = this->maps.at(id);
        return map.get();
    } catch ([[maybe_unused]] const std::out_of_range& ex) {
        return std::nullopt;
    }
}
