#include <common/favorites_dto.hpp>
#include <common/schedule_dto.hpp>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

// Only the parts of the DTOs that contain decisions are tested here (defaults, nulls,
// fallbacks, optional fields). Plain field-by-field serialization is not repeated.

using nlohmann::json;

TEST(Dto, LessonWithOnlyRequiredFieldsGetsDefaults) {
  auto lesson = json::parse(R"({"subject": "Physics", "time_start": "10:30",
                                "time_end": "12:00"})")
                    .get<common::LessonItem>();

  EXPECT_FALSE(lesson.typeObj.has_value());
  EXPECT_EQ(lesson.type, 0);
  EXPECT_EQ(lesson.parity, 0);
  EXPECT_TRUE(lesson.additional_info.empty());
  EXPECT_TRUE(lesson.groups.empty());
  EXPECT_TRUE(lesson.teachers.empty());
  EXPECT_TRUE(lesson.auditories.empty());
}

TEST(Dto, NullTypeObjAndNullListsAreTreatedAsMissing) {
  auto lesson = json::parse(R"({"subject": "Physics", "time_start": "10:30",
                                "time_end": "12:00", "typeObj": null, "groups": null,
                                "teachers": null, "auditories": null})")
                    .get<common::LessonItem>();

  EXPECT_FALSE(lesson.typeObj.has_value());
  EXPECT_TRUE(lesson.groups.empty());
  EXPECT_TRUE(lesson.teachers.empty());
  EXPECT_TRUE(lesson.auditories.empty());
}

TEST(Dto, AuditoryBuildingIsOptional) {
  auto without = json::parse(R"({"id": 1, "name": "123"})").get<common::AuditoryInfo>();
  auto with_null =
      json::parse(R"({"id": 1, "name": "123", "building": null})").get<common::AuditoryInfo>();
  auto with_building =
      json::parse(R"({"id": 1, "name": "123", "building": {"id": 4, "name": "Main"}})")
          .get<common::AuditoryInfo>();

  EXPECT_FALSE(without.building.has_value());
  EXPECT_FALSE(with_null.building.has_value());
  ASSERT_TRUE(with_building.building.has_value());
  EXPECT_EQ(with_building.building->name, "Main");
}

TEST(Dto, TargetNameFallsBackToFullName) {
  auto group = json::parse(R"({"id": 33, "name": "5130904/40105"})").get<common::TargetRef>();
  auto teacher = json::parse(R"({"id": 7, "full_name": "Ivanov I.I."})").get<common::TargetRef>();
  auto unnamed = json::parse(R"({"id": 9})").get<common::TargetRef>();

  EXPECT_EQ(group.name, "5130904/40105");
  EXPECT_EQ(teacher.name, "Ivanov I.I.");
  EXPECT_TRUE(unnamed.name.empty());
}

TEST(Dto, ScheduleHasGroupOrTeacherButNotBoth) {
  auto for_group = json::parse(R"({"week": {"date_start": "2026.12.07", "date_end": "2026.12.13",
                                            "is_odd": true}, "days": [],
                                   "group": {"id": 33, "name": "A"}})")
                       .get<common::ScheduleResponse>();
  auto for_teacher = json::parse(R"({"week": {"date_start": "2026.12.07", "date_end": "2026.12.13",
                                              "is_odd": false}, "days": [],
                                     "teacher": {"id": 7, "full_name": "B"}})")
                         .get<common::ScheduleResponse>();

  EXPECT_TRUE(for_group.group.has_value());
  EXPECT_FALSE(for_group.teacher.has_value());
  EXPECT_FALSE(for_teacher.group.has_value());
  EXPECT_TRUE(for_teacher.teacher.has_value());
}

TEST(Dto, WritingOmitsAbsentOptionalFields) {
  common::LessonItem lesson;
  common::ScheduleResponse schedule;

  EXPECT_FALSE(json(lesson).contains("typeObj"));
  EXPECT_FALSE(json(schedule).contains("group"));
  EXPECT_FALSE(json(schedule).contains("teacher"));
}

TEST(Dto, AddFavoriteRequestUsesServerFieldNames) {
  common::AddFavoriteRequest request;
  request.type = "teacher";
  request.object_id = 7;

  EXPECT_EQ(json(request), json::parse(R"({"type": "teacher", "object_id": 7})"));
}
