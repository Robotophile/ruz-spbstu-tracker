#include <common/schedule_dto.hpp>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using nlohmann::json;

TEST(ScheduleDto, RoundTripsCompleteSchedule) {
  common::ScheduleResponse schedule;
  schedule.week = common::WeekInfo{ "2026-12-14", "2026-12-20", true };
  schedule.days = { common::DaySchedule{ 1, "2026-12-14",
      { common::LessonItem{ "Mathematics", "Math.", 1,
          common::LessonTypeObj{ 2, "Lecture", "Lec" }, "Room 101",
          "09:00", "10:30", 1, { common::LessonGroup{ 7, "Group" } },
          { common::LessonTeacher{ 8, "Ivanov" } },
          { common::AuditoryInfo{ 9, "101",
              common::BuildingInfo{ 10, "Main Building" } } } } } } };
  schedule.group = common::TargetRef{ 7, "Group" };

  const common::ScheduleResponse restored =
      json::parse(json(schedule).dump()).get<common::ScheduleResponse>();

  EXPECT_EQ(restored.week.date_start, "2026-12-14");
  EXPECT_EQ(restored.week.date_end, "2026-12-20");
  EXPECT_TRUE(restored.week.is_odd);
  ASSERT_EQ(restored.days.size(), 1u);
  ASSERT_EQ(restored.days[0].lessons.size(), 1u);
  const auto& lesson = restored.days[0].lessons[0];
  EXPECT_EQ(lesson.subject, "Mathematics");
  ASSERT_TRUE(lesson.typeObj.has_value());
  EXPECT_EQ(lesson.typeObj->abbr, "Lec");
  ASSERT_EQ(lesson.groups.size(), 1u);
  EXPECT_EQ(lesson.groups[0].name, "Group");
  ASSERT_EQ(lesson.teachers.size(), 1u);
  EXPECT_EQ(lesson.teachers[0].full_name, "Ivanov");
  ASSERT_EQ(lesson.auditories.size(), 1u);
  ASSERT_TRUE(lesson.auditories[0].building.has_value());
  EXPECT_EQ(lesson.auditories[0].building->name, "Main Building");
  ASSERT_TRUE(restored.group.has_value());
  EXPECT_EQ(restored.group->id, 7);
  EXPECT_FALSE(restored.teacher.has_value());
}

TEST(ScheduleDto, LessonItemUsesDefaultsForOptionalFields) {
  const common::LessonItem lesson = json::parse(R"({
    "subject": "Physics",
    "time_start": "10:00",
    "time_end": "11:30"
  })")
                                       .get<common::LessonItem>();

  EXPECT_EQ(lesson.subject, "Physics");
  EXPECT_TRUE(lesson.subject_short.empty());
  EXPECT_EQ(lesson.type, 0);
  EXPECT_EQ(lesson.parity, 0);
  EXPECT_FALSE(lesson.typeObj.has_value());
  EXPECT_TRUE(lesson.groups.empty());
  EXPECT_TRUE(lesson.teachers.empty());
  EXPECT_TRUE(lesson.auditories.empty());
}

TEST(ScheduleDto, AcceptsNullOptionalBuilding) {
  const common::AuditoryInfo auditory =
      json::parse(R"({"id": 1, "name": "101", "building": null})")
          .get<common::AuditoryInfo>();

  EXPECT_EQ(auditory.id, 1);
  EXPECT_FALSE(auditory.building.has_value());
}

TEST(ScheduleDto, ReadsTargetNameFromFullNameWhenNameMissing) {
  const common::TargetRef target =
      json::parse(R"({"id": 5, "full_name": "Ivanov Ivan"})").get<common::TargetRef>();

  EXPECT_EQ(target.id, 5);
  EXPECT_EQ(target.name, "Ivanov Ivan");
}

TEST(ScheduleDto, ReadsTargetNameFromNameField) {
  const common::TargetRef target =
      json::parse(R"({"id": 5, "name": "Group A"})").get<common::TargetRef>();

  EXPECT_EQ(target.id, 5);
  EXPECT_EQ(target.name, "Group A");
}
