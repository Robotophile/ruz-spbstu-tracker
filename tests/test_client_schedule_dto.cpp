#include <common/schedule_dto.hpp>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using nlohmann::json;

TEST(ScheduleDto, SerializesAndDeserializesCompleteSchedule) {
  common::ScheduleResponse schedule{ { "2026-12-14", "2026-12-20", true },
    { { 1, "2026-12-14",
        { { "Математика", "Мат.", 1, common::LessonTypeObj{ 2, "Лекция", "Лек" },
            "Аудитория 101", "09:00", "10:30", 1, { { 7, "Группа" } },
            { { 8, "Иванов" } },
            { { 9, "101", common::BuildingInfo{ 10, "Главный корпус" } } } } } } },
    common::TargetRef{ 7, "Группа" }, std::nullopt };

  const auto restored =
      json::parse(json(schedule).dump()).get<common::ScheduleResponse>();

  EXPECT_EQ(restored.week.date_start, "2026-12-14");
  EXPECT_EQ(restored.week.date_end, "2026-12-20");
  EXPECT_TRUE(restored.week.is_odd);
  ASSERT_EQ(restored.days.size(), 1u);
  ASSERT_EQ(restored.days[0].lessons.size(), 1u);
  const auto& lesson = restored.days[0].lessons[0];
  EXPECT_EQ(lesson.subject, "Математика");
  ASSERT_TRUE(lesson.typeObj.has_value());
  EXPECT_EQ(lesson.typeObj->abbr, "Лек");
  ASSERT_EQ(lesson.groups.size(), 1u);
  EXPECT_EQ(lesson.groups[0].name, "Группа");
  ASSERT_EQ(lesson.teachers.size(), 1u);
  EXPECT_EQ(lesson.teachers[0].full_name, "Иванов");
  ASSERT_EQ(lesson.auditories.size(), 1u);
  ASSERT_TRUE(lesson.auditories[0].building.has_value());
  EXPECT_EQ(lesson.auditories[0].building->name, "Главный корпус");
  ASSERT_TRUE(restored.group.has_value());
  EXPECT_EQ(restored.group->id, 7);
  EXPECT_FALSE(restored.teacher.has_value());
}

TEST(ScheduleDto, AcceptsMissingOptionalLessonFields) {
  const auto lesson = json::parse(R"({
    "subject": "Физика",
    "time_start": "10:00",
    "time_end": "11:30"
  })")
                          .get<common::LessonItem>();

  EXPECT_EQ(lesson.subject, "Физика");
  EXPECT_TRUE(lesson.subject_short.empty());
  EXPECT_EQ(lesson.type, 0);
  EXPECT_EQ(lesson.parity, 0);
  EXPECT_FALSE(lesson.typeObj.has_value());
  EXPECT_TRUE(lesson.groups.empty());
  EXPECT_TRUE(lesson.teachers.empty());
  EXPECT_TRUE(lesson.auditories.empty());
}

TEST(ScheduleDto, SupportsNullOptionalBuilding) {
  const auto auditory = json::parse(R"({"id": 1, "name": "101", "building": null})")
                            .get<common::AuditoryInfo>();

  EXPECT_EQ(auditory.id, 1);
  EXPECT_FALSE(auditory.building.has_value());
}

TEST(ScheduleDto, ReadsTargetNameFromFullNameWhenNeeded) {
  const auto target =
      json::parse(R"({"id": 5, "full_name": "Иванов Иван"})").get<common::TargetRef>();

  EXPECT_EQ(target.id, 5);
  EXPECT_EQ(target.name, "Иванов Иван");
}
