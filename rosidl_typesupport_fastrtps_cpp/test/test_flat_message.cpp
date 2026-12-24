// Copyright 2026 Open Source Robotics Foundation, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <tuple>
#include <vector>

#include "fastcdr/Cdr.h"
#include "fastcdr/FastBuffer.h"

#include "rosidl_typesupport_fastrtps_cpp/flat_message.hpp"

using eprosima::fastcdr::Cdr;
using eprosima::fastcdr::CdrVersion;
using eprosima::fastcdr::FastBuffer;

struct Point
{
  double x;
  double y;
  double z;
};

// the same size, but different types
struct Time
{
  int32_t sec;
  uint32_t nanosec;
};

struct Nested
{
  Point point;
  std::array<double, 2> array;
  std::array<Point, 2> points;
};

struct Mixed
{
  double x;
  float y;
  float z;
};

struct Padded
{
  int32_t x;
  double y;
};

struct Unknown
{
  std::string name;
};

struct ContainsUnknown
{
  Unknown unknown;
};

// same as the generated code
namespace rosidl_typesupport_fastrtps_cpp
{
template<>
struct FlatMessage<Point>
{
  static constexpr size_t element_size = get_flat_element_size<Point>(
    {
      {sizeof(Point::x), sizeof(Point::x)},
      {sizeof(Point::y), sizeof(Point::y)},
      {sizeof(Point::z), sizeof(Point::z)},
    });
};

template<>
struct FlatMessage<Time>
{
  static constexpr size_t element_size = get_flat_element_size<Time>(
    {
      {sizeof(Time::sec), sizeof(Time::sec)},
      {sizeof(Time::nanosec), sizeof(Time::nanosec)},
    });
};

template<>
struct FlatMessage<Nested>
{
  static constexpr size_t element_size = get_flat_element_size<Nested>(
    {
      {FlatMessage<Point>::element_size, sizeof(Nested::point)},
      {sizeof(Nested::array) / 2, sizeof(Nested::array)},
      {FlatMessage<Point>::element_size, sizeof(Nested::points)},
    });
};

template<>
struct FlatMessage<Mixed>
{
  static constexpr size_t element_size = get_flat_element_size<Mixed>(
    {
      {sizeof(Mixed::x), sizeof(Mixed::x)},
      {sizeof(Mixed::y), sizeof(Mixed::y)},
      {sizeof(Mixed::z), sizeof(Mixed::z)},
    });
};

template<>
struct FlatMessage<Padded>
{
  static constexpr size_t element_size = get_flat_element_size<Padded>(
    {
      {sizeof(Padded::x), sizeof(Padded::x)},
      {sizeof(Padded::y), sizeof(Padded::y)},
    });
};

template<>
struct FlatMessage<ContainsUnknown>
{
  static constexpr size_t element_size = get_flat_element_size<ContainsUnknown>(
    {
      {FlatMessage<Unknown>::element_size, sizeof(ContainsUnknown::unknown)},
    });
};
}  // namespace rosidl_typesupport_fastrtps_cpp

using rosidl_typesupport_fastrtps_cpp::FlatMessage;
using rosidl_typesupport_fastrtps_cpp::cdr_deserialize_flat_messages;
using rosidl_typesupport_fastrtps_cpp::cdr_serialize_flat_messages;
using rosidl_typesupport_fastrtps_cpp::get_flat_element_size;
using rosidl_typesupport_fastrtps_cpp::get_serialized_size_flat_messages;

static_assert(FlatMessage<Point>::element_size == 8);
static_assert(FlatMessage<Time>::element_size == 4);
static_assert(FlatMessage<Nested>::element_size == 8);
static_assert(FlatMessage<Mixed>::element_size == 0);
static_assert(FlatMessage<Padded>::element_size == 0);
static_assert(FlatMessage<Unknown>::element_size == 0);
static_assert(FlatMessage<ContainsUnknown>::element_size == 0);
// a gap in the layout, although all members have the same size
static_assert(get_flat_element_size<Padded>({{4, 4}, {4, 8}}) == 0);

class TestFlatMessage
  : public ::testing::TestWithParam<std::tuple<Cdr::Endianness, CdrVersion, size_t>>
{
};

// Compare to serializing the members one by one, for each position in the stream
TEST_P(TestFlatMessage, equivalent_to_members)
{
  const auto [endianness, version, offset] = GetParam();
  std::vector<Point> points;
  for (int i = 0; i < 5; i++) {
    points.push_back({i + 0.25, -i * 1e100, 1.0 / (i + 1)});
  }

  const size_t max_size = 256;
  std::vector<char> expected(max_size), actual(max_size);
  FastBuffer expected_buffer(expected.data(), max_size), actual_buffer(actual.data(), max_size);
  Cdr expected_cdr(expected_buffer, endianness, version);
  Cdr actual_cdr(actual_buffer, endianness, version);
  for (size_t i = 0; i < offset; i++) {
    expected_cdr << static_cast<uint8_t>(i);
    actual_cdr << static_cast<uint8_t>(i);
  }

  for (const auto & point : points) {
    expected_cdr << point.x << point.y << point.z;
  }
  expected_cdr << uint8_t{1} << 42.0;
  cdr_serialize_flat_messages(actual_cdr, points.data(), 0);
  cdr_serialize_flat_messages(actual_cdr, points.data(), points.size());
  actual_cdr << uint8_t{1} << 42.0;

  EXPECT_EQ(expected_cdr.get_serialized_data_length(), actual_cdr.get_serialized_data_length());
  EXPECT_EQ(expected, actual);
  if (version == CdrVersion::XCDRv1) {
    size_t size = offset;
    size += get_serialized_size_flat_messages<Point>(points.size(), size);
    EXPECT_EQ(
      expected_cdr.get_serialized_data_length(), size + 1 + Cdr::alignment(size + 1, 8) + 8);
  }

  Cdr reader(expected_buffer, endianness, version);
  uint8_t byte;
  for (size_t i = 0; i < offset; i++) {
    reader >> byte;
  }
  std::vector<Point> result(points.size());
  cdr_deserialize_flat_messages(reader, result.data(), result.size());
  EXPECT_EQ(0, std::memcmp(points.data(), result.data(), points.size() * sizeof(Point)));
  double last;
  reader >> byte >> last;
  EXPECT_EQ(42.0, last);
}

INSTANTIATE_TEST_SUITE_P(
  All, TestFlatMessage,
  ::testing::Combine(
    ::testing::Values(Cdr::LITTLE_ENDIANNESS, Cdr::BIG_ENDIANNESS),
    ::testing::Values(CdrVersion::XCDRv1, CdrVersion::XCDRv2),
    ::testing::Range<size_t>(0, 9)));

TEST(TestFlatMessageErrors, truncated)
{
  std::vector<char> data(3 * sizeof(Point) - 1);
  FastBuffer buffer(data.data(), data.size());
  Cdr cdr(buffer, Cdr::DEFAULT_ENDIAN, CdrVersion::XCDRv1);
  std::vector<Point> points(3);
  EXPECT_ANY_THROW(cdr_deserialize_flat_messages(cdr, points.data(), points.size()));
}

TEST(TestFlatMessageErrors, empty)
{
  EXPECT_EQ(0u, get_serialized_size_flat_messages<Point>(0, 3));
}
