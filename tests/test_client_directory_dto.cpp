#include <common/directory_dto.hpp>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using nlohmann::json;

TEST(DirectoryDto, SerializesAndDeserializesGroups) {
  common::GroupItem group{ 42, "5140904/40105", 4, "Bachelor", 1, "IVT", 2026 };

  const auto restored = json::parse(json(group).dump()).get<common::GroupItem>();

  EXPECT_EQ(restored.id, 42);
  EXPECT_EQ(restored.name, "5140904/40105");
  EXPECT_EQ(restored.level, 4);
  EXPECT_EQ(restored.type, "Bachelor");
  EXPECT_EQ(restored.kind, 1);
  EXPECT_EQ(restored.spec, "IVT");
  EXPECT_EQ(restored.year, 2026);
}

TEST(DirectoryDto, UsesDefaultsForOptionalGroupFields) {
  const auto group =
      json::parse(R"({"id": 7, "name": "Group"})").get<common::GroupItem>();

  EXPECT_EQ(group.id, 7);
  EXPECT_EQ(group.name, "Group");
  EXPECT_EQ(group.level, 0);
  EXPECT_TRUE(group.type.empty());
  EXPECT_EQ(group.kind, 0);
  EXPECT_TRUE(group.spec.empty());
  EXPECT_EQ(group.year, 0);
}

TEST(DirectoryDto, SerializesAndDeserializesFacultyWithGroups) {
  const json source = json::parse(R"({
    "faculty": {"id": 3, "name": "Institute", "abbr": "I"},
    "groups": [{"id": 12, "name": "Group", "level": 2}]
  })");

  const auto entry = source.get<common::FacultyGroupEntry>();

  EXPECT_EQ(entry.faculty.id, 3);
  EXPECT_EQ(entry.faculty.name, "Institute");
  ASSERT_EQ(entry.groups.size(), 1u);
  EXPECT_EQ(entry.groups[0].id, 12);
  EXPECT_EQ(entry.groups[0].name, "Group");
}

TEST(DirectoryDto, SerializesAndDeserializesTeachers) {
  common::TeachersResponse response{
    { common::TeacherItem{ 10, 20, "Ivanov Ivan", "Department", "Associate Professor" } }
  };

  const auto restored =
      json::parse(json(response).dump()).get<common::TeachersResponse>();

  ASSERT_EQ(restored.teachers.size(), 1u);
  EXPECT_EQ(restored.teachers[0].id, 10);
  EXPECT_EQ(restored.teachers[0].oid, 20);
  EXPECT_EQ(restored.teachers[0].full_name, "Ivanov Ivan");
  EXPECT_EQ(restored.teachers[0].chair, "Department");
  EXPECT_EQ(restored.teachers[0].grade, "Associate Professor");
}

TEST(DirectoryDto, UsesDefaultsForOptionalTeacherFields) {
  const auto teacher =
      json::parse(R"({"id": 10, "full_name": "Ivanov"})").get<common::TeacherItem>();

  EXPECT_EQ(teacher.id, 10);
  EXPECT_EQ(teacher.oid, 0);
  EXPECT_TRUE(teacher.chair.empty());
  EXPECT_TRUE(teacher.grade.empty());
}
