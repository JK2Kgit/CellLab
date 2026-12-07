#include <gtest/gtest.h>

import std;
import celllab.simulation;

using namespace celllab;

TEST(Simulation, GameOfLifeUsesPreviousGeneration) {
    auto life = gameOfLife();
    life.board.step(life.rules);

    EXPECT_EQ(life.board.generation(), 1);
    EXPECT_EQ(life.board.at(28, 16), 1);
    EXPECT_EQ(life.board.at(28, 17), 1);
    EXPECT_EQ(life.board.at(28, 18), 1);
    EXPECT_EQ(life.board.at(27, 17), 0);
    EXPECT_EQ(life.board.at(29, 17), 0);

    life.board.step(life.rules);
    EXPECT_EQ(life.board.generation(), 2);
    EXPECT_EQ(life.board.at(27, 17), 1);
    EXPECT_EQ(life.board.at(28, 17), 1);
    EXPECT_EQ(life.board.at(29, 17), 1);
    EXPECT_EQ(life.board.at(28, 16), 0);
    EXPECT_EQ(life.board.at(28, 18), 0);
}

TEST(Simulation, FirstMatchingRuleWins) {
    Board board;
    board.paint(10, 10, 1);
    board.paint(11, 11, 2);
    board.paint(20, 20, 4);
    const std::vector<Rule> rules{
        {1, 5, NeighborCount{2, 2, 3}},
        {1, 3, NeighborCount{2, 1, 1}},
        {1, 4, Unconditional{}}
    };
    auto reordered = rules;
    std::swap(reordered[1], reordered[2]);
    auto otherBoard = board;

    board.step(rules);
    otherBoard.step(reordered);
    EXPECT_EQ(board.at(10, 10), 3);
    EXPECT_EQ(otherBoard.at(10, 10), 4);
    EXPECT_EQ(board.at(20, 20), 4);
}

TEST(Simulation, IgnoresNeighborsOutsideBoard) {
    Board board;
    EXPECT_FALSE(board.at(-1, 0).has_value());
    EXPECT_EQ(board.at(0, 0), 0);
    board.paint(0, 0, 1);
    board.paint(Board::columns - 1, 0, 2);
    board.step({{1, 3, NeighborCount{0, 3, 3}}, {1, 4, Unconditional{}}});

    EXPECT_EQ(board.at(0, 0), 3);
    EXPECT_EQ(board.at(Board::columns - 1, 0), 2);
}

TEST(Simulation, ClearResetsCellsAndGeneration) {
    auto wire = wireworld();
    wire.board.step(wire.rules);
    ASSERT_EQ(wire.board.at(23, 12), 2);

    wire.board.clear();
    EXPECT_EQ(wire.board.generation(), 0);
    EXPECT_EQ(wire.board.at(23, 12), 0);
}

TEST(Presets, EachGroupContainsFivePlayableBoards) {
    const auto groups = presetGroups();
    ASSERT_EQ(groups.size(), 4u);
    for (const auto& group : groups) {
        SCOPED_TRACE(group.name);
        ASSERT_EQ(group.examples.size(), 5u);
        for (const auto& example : group.examples) {
            SCOPED_TRACE(example.name);
            auto automaton = example.create();
            ASSERT_FALSE(automaton.states.empty());
            EXPECT_FALSE(automaton.rules.empty());
            bool hasNonemptyCell = false;
            for (int y = 0; y < Board::rows; ++y) {
                for (int x = 0; x < Board::columns; ++x) {
                    const auto state = automaton.board.at(x, y).value();
                    ASSERT_LT(state, automaton.states.size());
                    hasNonemptyCell |= state != 0;
                }
            }
            EXPECT_TRUE(hasNonemptyCell);
            automaton.board.step(automaton.rules);
            EXPECT_EQ(automaton.board.generation(), 1);
        }
    }
}

TEST(Presets, GosperGunEmitsGliderEveryThirtyGenerations) {
    const auto groups = presetGroups();
    ASSERT_EQ(groups.size(), 4u);

    auto gun = groups[0].examples.back().create();
    for (int generation = 1; generation <= 60; ++generation) {
        gun.board.step(gun.rules);
        if (generation % 30 == 0) {
            int population = 0;
            for (int y = 0; y < Board::rows; ++y) {
                for (int x = 0; x < Board::columns; ++x) {
                    population += gun.board.at(x, y) == 1;
                }
            }
            EXPECT_EQ(population, 36 + 5 * (generation / 30));
        }
    }
}

TEST(Presets, BothClockOutputsPulseTwentyEightGenerationsApart) {
    const auto groups = presetGroups();
    ASSERT_EQ(groups.size(), 4u);

    auto clock = groups[1].examples.back().create();
    std::vector<int> upperPulses;
    std::vector<int> lowerPulses;
    for (int generation = 1; generation <= 70; ++generation) {
        clock.board.step(clock.rules);
        if (clock.board.at(55, 13) == 2) {
            upperPulses.push_back(generation);
        }
        if (clock.board.at(55, 27) == 2) {
            lowerPulses.push_back(generation);
        }
    }
    ASSERT_EQ(upperPulses.size(), 2u);
    EXPECT_EQ(upperPulses, lowerPulses);
    EXPECT_EQ(upperPulses.back() - upperPulses.front(), 28);
}

TEST(Presets, ConnectedForestPatchesBurnAndIsolatedPatchStaysGreen) {
    const auto groups = presetGroups();
    ASSERT_EQ(groups.size(), 4u);

    auto forest = groups[2].examples.back().create();
    for (int generation = 0; generation < 80; ++generation) {
        forest.board.step(forest.rules);
    }
    EXPECT_EQ(forest.board.at(53, 19), 3);
    EXPECT_EQ(forest.board.at(34, 26), 3);
    EXPECT_EQ(forest.board.at(52, 36), 1);
}

TEST(Presets, DensitySweepCrossesBoardBetweenFortyAndFortyOnePercent) {
    const auto examples = presetGroups().back().examples;
    struct Outcome {
        int planted;
        int burned;
        int arrival;
    };
    constexpr std::array expected{
        Outcome{1747, 121, 0},
        Outcome{1792, 335, 0},
        Outcome{1837, 1486, 101},
        Outcome{1882, 1574, 97},
        Outcome{1926, 1774, 95}
    };
    ASSERT_EQ(examples.size(), expected.size());
    for (std::size_t i = 0; i < examples.size(); ++i) {
        SCOPED_TRACE(examples[i].name);
        auto fire = examples[i].create();
        int firstArrival = 0;
        for (int generation = 1; generation <= 160; ++generation) {
            fire.board.step(fire.rules);
            for (int y = 0; firstArrival == 0 && y < Board::rows; ++y) {
                if (fire.board.at(Board::columns - 1, y) == 2) {
                    firstArrival = generation;
                }
            }
        }

        int planted = 0;
        int burned = 0;
        for (int y = 0; y < Board::rows; ++y) {
            for (int x = 0; x < Board::columns; ++x) {
                const auto state = fire.board.at(x, y).value();
                ASSERT_NE(state, 2);
                planted += state != 0;
                burned += state == 3;
            }
        }
        EXPECT_EQ(planted, expected[i].planted);
        EXPECT_EQ(burned, expected[i].burned);
        EXPECT_EQ(firstArrival, expected[i].arrival);
    }
}

TEST(Wireworld, AndPulsesOnlyOnLane11) {
    const auto examples = presetGroups()[1].examples;

    auto gate = examples[1].create();
    std::array<int, 4> pulses{};
    for (int generation = 0; generation < 100; ++generation) {
        gate.board.step(gate.rules);
        for (int lane = 0; lane < 4; ++lane) {
            pulses[lane] += gate.board.at(73, 9 + 13 * lane) == 2;
        }
    }
    const std::array expected{0, 0, 0, 3};
    EXPECT_EQ(pulses, expected);
}

TEST(Wireworld, XorPulsesOnLanes01And10) {
    const auto examples = presetGroups()[1].examples;

    auto gate = examples[2].create();
    std::array<int, 4> pulses{};
    for (int generation = 0; generation < 100; ++generation) {
        gate.board.step(gate.rules);
        for (int lane = 0; lane < 4; ++lane) {
            pulses[lane] += gate.board.at(73, 6 + 13 * lane) == 2;
        }
    }
    const std::array expected{0, 1, 1, 0};
    EXPECT_EQ(pulses, expected);
}

TEST(Wireworld, OrPulsesWithEitherClockRunning) {
    const auto& example = presetGroups()[1].examples[3];
    for (int inputs = 0; inputs < 4; ++inputs) {
        SCOPED_TRACE(inputs);
        auto gate = example.create();
        if ((inputs & 2) == 0) {
            gate.board.paint(14, 12, 1);
            gate.board.paint(13, 11, 1);
        }
        if ((inputs & 1) == 0) {
            gate.board.paint(14, 38, 1);
            gate.board.paint(13, 37, 1);
        }

        std::vector<int> pulses;
        for (int generation = 1; generation <= 120; ++generation) {
            gate.board.step(gate.rules);
            if (gate.board.at(70, 28) == 2) {
                pulses.push_back(generation);
            }
        }
        const std::vector<int> expected = inputs == 0
            ? std::vector<int>{}
            : std::vector<int>{56, 76, 96, 116};
        EXPECT_EQ(pulses, expected);
    }
}
