#pragma once
#include <cstdint>
#include "engine/math/float_point.hpp"
//#include "engine/custom_stl/inplace_vector.hpp"
#include "engine/custom_stl/string.hpp" //inplace_string allign and size 32 byte (30 sym, '\0', count)

enum WeaponType : uint8_t {
    laser   = 0b00,
    reingun = 0b01,
};


struct alignas(2) Weapon {
    uint8_t typeAndLevel;
    uint8_t calibr;
};

struct ShipEngine {
    uint8_t levelAndSize;
    uint8_t level() const { return (levelAndSize >> 5) & 0b11'10'00'00; }
    uint8_t size()  const { return levelAndSize & 0b00'01'11'11; }
};

struct alignas(2) ItemStack {
    uint8_t item;
    uint8_t count;
};

struct AircraftGroup {
    uint16_t pad; // type, level, speed, damage, other
};

// must be POD
struct alignas(256) Ship {
    Weapon weapons[32]; //64 
    ItemStack cargo[32]; //64 //128total
    uint8_t pad[16]; //16
    ShipEngine engines[16]; //16
    AircraftGroup hangar[16]; // 32
    uint64_t id; // 8
    uint8_t pad2[8]; //8 //metadata or sth other
    uint32_t health; //4
    uint32_t shield; //4
    uint8_t armor; // 1
    uint8_t sheildRegen; // 1

    // some other data (limit 256)

    // 

    void addEngine(ShipEngine m);
    void removeEngine(uint8_t i);
    void addWeapon(Weapon w);
    void removeWeapon(uint8_t i);
    void addCargo(ItemStack stack);
    void removeCargo(uint8_t i);
};

static_assert(sizeof(Ship) <= 256);

struct HSpaceData {
    bool inHSpace = false;
    uint16_t destStar = 0;
    uint8_t hdPower = 1;
    FloatPoint dest;
    FloatPoint pos;
    FloatPoint basicVelocity;
};

struct RSpaceData {
    bool inRSpace = false;         // корабль сейчас в обычном пространстве?
    uint16_t currentStar = 0;      // индекс звезды, в чьей системе находится корабль
    uint16_t targetStar = 0;       // следующий ход маршрута (== currentStar ⇒ финал)
    FloatPoint localPos;           // позиция в локальной СК (звезда в (0,0))
    FloatPoint localVel;           // скорость в локальной СК
    float maneuverability = 0.01f; // пер-корабль: max ускорение, ед/тик²
};

#include <vector>

struct ShipSoA {
    size_t count = 0;
    uint64_t nextID = 0;
    std::vector<uint64_t> id;
    std::vector<String> name;
    //std::vector<String> project; //shipProject
    //std::vector<Ship> ship; //combat and cargo (cargo is olso ammo, that is why it is united with combat)
    std::vector<HSpaceData> hsd;
    std::vector<RSpaceData> rsd;

    //void add(const String& name, const String& project, const Ship& ship, const HSpaceData& hsd);

    void add(String& name, HSpaceData& hsd) {
        using SoA = ShipSoA;
        SoA::id.push_back(nextID);
        SoA::name.push_back(name);
        SoA::hsd.push_back(hsd);
        SoA::rsd.push_back(RSpaceData{});
        ++count;
        ++nextID;
    }

    void remove(size_t i) {
        const size_t last = --count;
        if (i != last) {
            id[i] = std::move(id[last]);
            name[i] = std::move(name[last]);
            hsd[i] = std::move(hsd[last]);
            rsd[i] = std::move(rsd[last]);
        }
        id.pop_back();
        name.pop_back();
        hsd.pop_back();
        rsd.pop_back();
    }
};
