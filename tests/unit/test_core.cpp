#include <emerald/core/arena.hpp>
#include <emerald/core/collection.hpp>
#include <emerald/core/di.hpp>
#include <emerald/core/inplace_function.hpp>

#include <gtest/gtest.h>

#include <array>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

TEST(Core, InplaceFunctionMovesWithoutHeap) {
  int captured = 7;
  emerald::core::inplace_function<int(int)> fn([captured](int x) { return x + captured; });
  auto moved = std::move(fn);
  EXPECT_FALSE(static_cast<bool>(fn));
  EXPECT_EQ(moved(3), 10);
}

TEST(Core, ArenaAllocatesFromOneBuffer) {
  emerald::core::arena arena;
  auto *first = arena.resource()->allocate(64, 8);
  auto *second = arena.resource()->allocate(64, 8);
  EXPECT_NE(first, nullptr);
  EXPECT_NE(second, nullptr);
  EXPECT_EQ(static_cast<char *>(second) - static_cast<char *>(first), 64);
}

TEST(Core, ContainerResolvesByType) {
  struct service {
    explicit service(int v) : value(v) {}
    int value;
  };
  emerald::core::container di;
  di.register_service<service, service>(42);
  auto *found = di.get<service>();
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->value, 42);
  EXPECT_EQ(di.get<std::string>(), nullptr);
}

TEST(Core, CollectionComposesLazily) {
  std::array<int, 5> data{1, 2, 3, 4, 5};
  emerald::core::collection<int> values(data);
  int sum = 0;
  auto evens = values.where([](int x) { return x % 2 == 0; });
  for (auto v : evens | std::views::transform([](int x) { return x * 10; }) | std::views::take(2)) {
    sum += v;
  }
  EXPECT_EQ(sum, 60);
}
