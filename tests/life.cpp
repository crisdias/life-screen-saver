#include "../src/life.hpp"

#include <cassert>
#include <initializer_list>

namespace life {

struct WorldTest {
    static void clear(World& world) {
        std::fill(world.cells_.begin(), world.cells_.end(), Cell{});
        world.population_ = 0;
        world.clearHistory();
    }

    static void put(World& world, int x, int y, int team = 0) {
        world.add(x, y, team);
    }

    static void setTrail(World& world, int x, int y, int trail) {
        world.cells_[world.index(x, y)].trail = trail;
    }
};

} // namespace life

namespace {

using life::Rule;
using life::World;
using life::WorldTest;

constexpr int Width = 31;
constexpr int Height = 23;

World emptyWorld(Rule rule) {
    World world(Width, Height, rule, 199);
    WorldTest::clear(world);
    return world;
}

void addBlock(World& world) {
    WorldTest::put(world, 21, 15);
    WorldTest::put(world, 22, 15);
    WorldTest::put(world, 21, 16);
    WorldTest::put(world, 22, 16);
}

void conwayWrapsAndTracksAgeAndTrail() {
    auto world = emptyWorld(Rule::Conway);
    addBlock(world);
    WorldTest::put(world, Width - 1, 0);
    WorldTest::put(world, 0, 0);
    WorldTest::put(world, 1, 0);
    WorldTest::put(world, 8, 8);
    world.step();

    assert(world.population() == 7);
    assert(world.at(0, Height - 1).age == 1);
    assert(world.at(0, 1).age == 1);
    assert(world.at(Width, Height).age == 2);
    assert(world.at(-1, 0).trail == 6);
    assert(world.at(8, 8).trail == 6);

    for (int trail = 5; trail >= 0; --trail) {
        world.step();
        assert(world.at(8, 8).age == 0);
        assert(world.at(8, 8).trail == trail);
    }
}

void conwayGliderCrossesTheEdges() {
    auto world = emptyWorld(Rule::Conway);
    const int positions[][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    for (const auto& position : positions) {
        WorldTest::put(world, Width - 2 + position[0], Height - 2 + position[1]);
    }
    for (int i = 0; i < 4; ++i) {
        world.step();
    }

    assert(world.population() == 5);
    for (const auto& position : positions) {
        assert(world.at(Width - 1 + position[0], Height - 1 + position[1]).age > 0);
    }
}

void immigrationInheritsTheMajorityTeam() {
    auto world = emptyWorld(Rule::Immigration);
    WorldTest::put(world, 2, 3, 1);
    WorldTest::put(world, 3, 3, 0);
    WorldTest::put(world, 4, 3, 1);
    WorldTest::put(world, 12, 3, 0);
    WorldTest::put(world, 13, 3, 1);
    WorldTest::put(world, 14, 3, 0);
    world.step();

    assert(world.population() == 6);
    assert(world.at(3, 2).age == 1 && world.at(3, 2).team == 1);
    assert(world.at(13, 2).age == 1 && world.at(13, 2).team == 0);
    assert(world.at(3, 3).age == 2 && world.at(3, 3).team == 0);
    assert(world.at(13, 3).age == 2 && world.at(13, 3).team == 1);
    assert(world.at(2, 3).trail == 6 && world.at(2, 3).team == 1);
}

void highLifeBirthsWithSixNeighbors() {
    for (Rule rule : {Rule::Conway, Rule::HighLife}) {
        auto world = emptyWorld(rule);
        addBlock(world);
        for (int x = 5; x <= 7; ++x) {
            WorldTest::put(world, x, 5);
            WorldTest::put(world, x, 7);
        }
        world.step();
        assert((world.at(6, 6).age == 1) == (rule == Rule::HighLife));
    }
}

void highLifeReplicatorMakesTwoCopies() {
    auto world = emptyWorld(Rule::HighLife);
    const char* rows[] = {"..OOO", ".O..O", "O...O", "O..O.", "OOO.."};
    for (int y = 0; y < 5; ++y) {
        for (int x = 0; x < 5; ++x) {
            if (rows[y][x] == 'O') {
                WorldTest::put(world, x + 8, y + 8);
            }
        }
    }

    for (int i = 0; i < 12; ++i) {
        world.step();
    }

    assert(world.population() == 24);
    for (int y = 0; y < 5; ++y) {
        for (int x = 0; x < 5; ++x) {
            if (rows[y][x] == 'O') {
                assert(world.at(x + 6, y + 6).age > 0);
                assert(world.at(x + 10, y + 10).age > 0);
            }
        }
    }
}

void brainHasOneRefractoryGeneration() {
    auto world = emptyWorld(Rule::Brain);
    WorldTest::put(world, 5, 5);
    WorldTest::put(world, 6, 5);
    WorldTest::setTrail(world, 5, 4, 6);
    WorldTest::setTrail(world, 5, 6, 5);
    world.step();

    assert(world.at(5, 5).age == 0 && world.at(5, 5).trail == 6);
    assert(world.at(5, 4).age == 0 && world.at(5, 4).trail == 5);
    assert(world.at(5, 6).age == 1 && world.at(5, 6).trail == 0);
    assert(world.at(6, 4).age == 1 && world.at(6, 6).age == 1);
}

void extinctionReseedsEachRule() {
    for (Rule rule : {Rule::Conway, Rule::Immigration, Rule::HighLife, Rule::Brain}) {
        auto world = emptyWorld(rule);
        WorldTest::put(world, 3, 3);
        world.step();

        assert(world.population() > 1);
        for (int y = 0; y < Height; ++y) {
            for (int x = 0; x < Width; ++x) {
                assert(world.at(x, y).age <= 1 && world.at(x, y).trail == 0);
            }
        }
    }

    World tiny(1, 1, Rule::Conway, 199);
    tiny.step();
    assert(tiny.population() == 1);
}

void repeatedStatesReceiveNewPatterns() {
    for (bool oscillator : {false, true}) {
        auto world = emptyWorld(Rule::Conway);
        if (oscillator) {
            WorldTest::put(world, 2, 3);
            WorldTest::put(world, 3, 3);
            WorldTest::put(world, 4, 3);
        } else {
            addBlock(world);
        }

        const int initialPopulation = world.population();
        int step = 0;
        while (step < 30 && world.population() == initialPopulation) {
            world.step();
            ++step;
        }
        assert(world.population() > initialPopulation);
        if (!oscillator) {
            assert(world.at(21, 15).age == step + 1);
        }
    }
}

void seededWorldsAreReproducible() {
    for (Rule rule : {Rule::Conway, Rule::Immigration, Rule::HighLife, Rule::Brain}) {
        World first(Width, Height, rule, 199);
        World second(Width, Height, rule, 199);
        first.reset();
        second.reset();
        for (int i = 0; i < 50; ++i) {
            first.step();
            second.step();
        }

        assert(first.population() == second.population());
        for (int y = 0; y < Height; ++y) {
            for (int x = 0; x < Width; ++x) {
                const auto a = first.at(x, y);
                const auto b = second.at(x, y);
                assert(a.age == b.age && a.trail == b.trail && a.team == b.team);
            }
        }
    }
}

void allOpenings() {
    for (int i=0;i<int(life::Scene::Count);++i) {
        for (auto r:{Rule::Conway,Rule::Immigration,Rule::HighLife,Rule::Brain}) {
            for (auto size:{8,35,96}) {
                World a(size,size==8?8:size*9/16,r,57,life::Scene(i));
                World b(size,size==8?8:size*9/16,r,57,life::Scene(i));
                assert(a.population()>0);
                for(int j=0;j<20;j++) {
                    a.step(); b.step();
                    assert(a.population()>0 && a.population()==b.population());
                }
                WorldTest::clear(a);
                a.launch(0,0,1);
                assert(a.population()>=3);
            }
        }
    }
}

} // namespace

int main() {
    allOpenings();
    conwayWrapsAndTracksAgeAndTrail();
    conwayGliderCrossesTheEdges();
    immigrationInheritsTheMajorityTeam();
    highLifeBirthsWithSixNeighbors();
    highLifeReplicatorMakesTwoCopies();
    brainHasOneRefractoryGeneration();
    extinctionReseedsEachRule();
    repeatedStatesReceiveNewPatterns();
    seededWorldsAreReproducible();
}
