#include <gtest/gtest.h>

import std;
import celllab.simulation;

using namespace celllab;

namespace {

class Configuration : public testing::Test {
protected:
    void SetUp() override {
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto directory = std::filesystem::current_path() /
            (std::string{"celllab-test-"} + testing::UnitTest::GetInstance()->current_test_info()->name() +
             "-" + std::to_string(timestamp));
        ASSERT_TRUE(std::filesystem::create_directory(directory));
        path = directory;
    }

    void TearDown() override {
        if (path.empty()) {
            return;
        }
        std::error_code error;
        std::filesystem::remove(automatonFile(), error);
        std::filesystem::remove(path, error);
    }

    std::filesystem::path automatonFile() const {
        return path / "automaton.json";
    }

    bool write(const char* contents) const {
        std::ofstream file(automatonFile(), std::ios::binary);
        file << contents;
        file.close();
        return file.good();
    }

private:
    std::filesystem::path path;
};

TEST_F(Configuration, RoundTripPreservesStatesRulePriorityAndBoard) {
    auto original = gameOfLife();
    original.states[1].name = "Living \"cell\" \\ example";
    original.board.step(original.rules);
    ASSERT_TRUE(saveConfiguration(automatonFile(), original).has_value());
    {
        std::ifstream file(automatonFile());
        std::string contents;
        ASSERT_TRUE(static_cast<bool>(std::getline(file, contents)));
        EXPECT_TRUE(contents.starts_with("{"));
        EXPECT_EQ(contents.find("\"format\""), std::string::npos);
        EXPECT_EQ(contents.find("\"version\""), std::string::npos);
    }

    const auto loaded = loadConfiguration(automatonFile());
    ASSERT_TRUE(loaded.has_value());
    ASSERT_EQ(loaded->states.size(), original.states.size());
    for (StateId i = 0; i < original.states.size(); ++i) {
        EXPECT_EQ(loaded->states[i].name, original.states[i].name);
        EXPECT_EQ(loaded->states[i].color, original.states[i].color);
    }
    ASSERT_EQ(loaded->rules.size(), 3u);
    ASSERT_TRUE(std::holds_alternative<NeighborCount>(loaded->rules[0].condition));
    ASSERT_TRUE(std::holds_alternative<NeighborCount>(loaded->rules[1].condition));
    EXPECT_TRUE(std::holds_alternative<Unconditional>(loaded->rules[2].condition));
    EXPECT_EQ(loaded->rules[0].from, 0);
    EXPECT_EQ(loaded->rules[0].to, 1);
    const auto& survival = std::get<NeighborCount>(loaded->rules[1].condition);
    EXPECT_EQ(survival.state, 1);
    EXPECT_EQ(survival.minimum, 2);
    EXPECT_EQ(survival.maximum, 3);
    EXPECT_EQ(loaded->board.generation(), 0);
    for (int y = 0; y < Board::rows; ++y) {
        for (int x = 0; x < Board::columns; ++x) {
            EXPECT_EQ(loaded->board.at(x, y), original.board.at(x, y));
        }
    }
}

TEST_F(Configuration, SavingAgainReplacesPreviousConfiguration) {
    ASSERT_TRUE(saveConfiguration(automatonFile(), gameOfLife()).has_value());
    ASSERT_TRUE(saveConfiguration(automatonFile(), wildfire()).has_value());

    const auto loaded = loadConfiguration(automatonFile());
    ASSERT_TRUE(loaded.has_value());
    ASSERT_EQ(loaded->states.size(), 4u);
    EXPECT_EQ(loaded->states[2].name, "Burning");
}

TEST_F(Configuration, ReportsMissingFile) {
    const auto result = loadConfiguration(automatonFile());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), "Could not open the configuration file.");
}

TEST_F(Configuration, PlacesSmallerBoardInUpperLeft) {
    ASSERT_TRUE(write(R"({"states":[{"name":"Empty","color":[0,0,0]},)"
               R"({"name":"Alive","color":[1,1,1]}],"rules":[],"board":[[0,1],[1,0]]})"));

    const auto loaded = loadConfiguration(automatonFile());
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->board.at(1, 0), 1);
    EXPECT_EQ(loaded->board.at(0, 1), 1);
    EXPECT_EQ(loaded->board.at(2, 0), 0);
    EXPECT_EQ(loaded->board.at(Board::columns - 1, Board::rows - 1), 0);
}

TEST_F(Configuration, RejectsMalformedJson) {
    ASSERT_TRUE(write(R"({"states":[],})"));
    const auto result = loadConfiguration(automatonFile());
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error().starts_with("Invalid JSON:"));
}

TEST_F(Configuration, RejectsNonObjectRoot) {
    ASSERT_TRUE(write("[]"));
    const auto result = loadConfiguration(automatonFile());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), "Expected a JSON configuration object.");
}

TEST_F(Configuration, RejectsInvalidColor) {
    ASSERT_TRUE(write(R"({"states":[{"name":"A","color":[1.01,0,0]}]})"));
    const auto result = loadConfiguration(automatonFile());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), "Invalid state 0.");
}

TEST_F(Configuration, RejectsRuleReferencingMissingState) {
    ASSERT_TRUE(write(R"({"states":[{"name":"A","color":[0,0,0]}],)"
               R"("rules":[{"from":0,"to":1,"condition":{"type":"always"}}]})"));
    const auto result = loadConfiguration(automatonFile());
    ASSERT_FALSE(result.has_value());
    EXPECT_NE(result.error().find("Invalid source or destination state"), std::string::npos);
}

TEST_F(Configuration, RejectsReversedNeighborRange) {
    ASSERT_TRUE(write(R"({"states":[{"name":"A","color":[0,0,0]}],)"
               R"("rules":[{"from":0,"to":0,"condition":{"type":"neighbors","state":0,"minimum":5,"maximum":2}}]})"));
    const auto result = loadConfiguration(automatonFile());
    ASSERT_FALSE(result.has_value());
    EXPECT_NE(result.error().find("Invalid neighbor condition"), std::string::npos);
}

TEST_F(Configuration, RejectsRowsWithDifferentWidths) {
    ASSERT_TRUE(write(R"({"states":[{"name":"A","color":[0,0,0]}],)"
               R"("rules":[],"board":[[0],[0,0]]})"));
    const auto result = loadConfiguration(automatonFile());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), "Invalid board width at row 2.");
}

}
