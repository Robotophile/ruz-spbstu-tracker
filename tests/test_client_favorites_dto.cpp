#include <common/favorites_dto.hpp>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using nlohmann::json;

TEST(FavoritesDto, SerializesAndDeserializesFavorite) {
  common::FavoriteItem item{ 5, "group", { 12, "5140904/40105" } };

  const auto restored = json::parse(json(item).dump()).get<common::FavoriteItem>();

  EXPECT_EQ(restored.id, 5);
  EXPECT_EQ(restored.type, "group");
  EXPECT_EQ(restored.object.id, 12);
  EXPECT_EQ(restored.object.name, "5140904/40105");
}

TEST(FavoritesDto, SerializesAndDeserializesFavoritesResponse) {
  common::FavoritesResponse response{ { { 1, "group", { 10, "Group A" } },
      { 2, "teacher", { 20, "Teacher B" } } } };

  const auto restored =
      json::parse(json(response).dump()).get<common::FavoritesResponse>();

  ASSERT_EQ(restored.favorites.size(), 2u);
  EXPECT_EQ(restored.favorites[0].type, "group");
  EXPECT_EQ(restored.favorites[1].type, "teacher");
  EXPECT_EQ(restored.favorites[1].object.name, "Teacher B");
}

TEST(FavoritesDto, SerializesAndDeserializesAddRequest) {
  common::AddFavoriteRequest request{ "teacher", 77 };

  const auto restored =
      json::parse(json(request).dump()).get<common::AddFavoriteRequest>();

  EXPECT_EQ(restored.type, "teacher");
  EXPECT_EQ(restored.object_id, 77);
}
