#include "GuiModel.hpp"
#include <gtest/gtest.h>
#include <algorithm>

TEST(GuiModel, DemoSupportsAllQueriesAndOriginalPositions) {
    GuiModel model;
    model.Replace(DemoStudents());
    ASSERT_EQ(model.Count(), 48);
    for (bool sorted : {false, true}) {
        model.Find({QueryKind::Year, 2003, 0, {}}, sorted);
        ASSERT_EQ(model.Count(), 14);
        EXPECT_EQ(model.Position(1), 7);
        model.Find({QueryKind::YearRange, 2001, 2003, {}}, sorted);
        EXPECT_EQ(model.Count(), 28);
        model.Find({QueryKind::YearAndSurname, 2003, 0, "Соколова"}, sorted);
        ASSERT_EQ(model.Count(), 1);
        EXPECT_EQ(model.Position(0), 0);
    }
    model.ClearSearch();
    EXPECT_EQ(model.Count(), 48);
    EXPECT_FALSE(model.Filtered());
}

TEST(GuiModel, YearPathsFollowTreeAndLowerBound) {
    GuiModel model;
    model.Replace(DemoStudents());
    ASSERT_EQ(model.Years().size(), 7u);
    EXPECT_EQ(model.Root(), 3);
    EXPECT_EQ(model.Height(), 3);
    EXPECT_EQ(model.Years()[2].count, 8);
    EXPECT_EQ(model.Trace(2002, false), (std::vector<int>{3, 1, 2}));
    EXPECT_EQ(model.Trace(2003, false), (std::vector<int>{3}));
    EXPECT_EQ(model.Trace(2003, true), (std::vector<int>{3, 1, 2}));
    model.Replace(GenerateStudents(3000, 42, InputOrder::Ascending));
    ASSERT_EQ(model.Years().size(), 30u);
    for (int i = 0; i < 30; ++i) {
        auto path = model.Trace(1980 + i, false);
        ASSERT_FALSE(path.empty());
        EXPECT_EQ(path.back(), i);
        EXPECT_EQ(model.Years()[i].count, 100);
        for (size_t j = 1; j < path.size(); ++j) {
            EXPECT_EQ(model.Years()[path[j]].parent, path[j - 1]);
        }
    }
}

TEST(GuiModel, ChangesInvalidateAllCachedIndexes) {
    GuiModel model;
    model.Replace(DemoStudents());
    Query year{QueryKind::Year, 1999, 0, {}};
    Query pair{QueryKind::YearAndSurname, 1999, 0, "Чернов"};
    auto verify = [&](int row) {
        for (bool sorted : {true, false}) {
            for (const auto& query : {year, pair}) {
                model.Find(query, sorted);
                ASSERT_EQ(model.Count(), row == -1 ? 0 : 1);
                if (row != -1) {
                    EXPECT_EQ(model.Position(0), row);
                }
            }
        }
    };
    verify(-1);
    model.Change(-1, Student(2000, "Ян", "", "Чернов", 19990501, "ИУ-12"));
    EXPECT_FALSE(model.Filtered());
    verify(48);
    model.Remove(0);
    verify(47);
    model.Change(47, Student(2000, "Ян", "", "Чернов", 20000501, "ИУ-12"));
    verify(-1);
    model.Replace({});
    EXPECT_EQ(model.Count(), 0);
    EXPECT_EQ(model.Root(), -1);
    EXPECT_TRUE(model.Trace(2000, false).empty());
    verify(-1);
}

TEST(GuiModel, InvalidEditsAndQueriesKeepResults) {
    GuiModel model;
    model.Replace(DemoStudents());
    model.Find({QueryKind::Year, 2000, 0, {}}, false);
    EXPECT_THROW(model.Change(-1, model.Records()[0]), std::invalid_argument);
    EXPECT_THROW(model.Find({QueryKind::YearRange, 2005, 2001, {}}, true), std::invalid_argument);
    EXPECT_TRUE(model.Filtered());
    EXPECT_EQ(model.Count(), 2);
    EXPECT_EQ(model.Position(0), 3);
    EXPECT_EQ(model.Records().GetSize(), 48);
}

TEST(GuiModel, ChartUsesEighteenMeasurements) {
    Experiment result = Measure(240, 42, IndexField::YearAndSurname);
    EXPECT_EQ(std::count(result.csv.begin(), result.csv.end(), '\n'), 19);
    for (double mean : result.averages) {
        EXPECT_GE(mean, 0);
    }
}
